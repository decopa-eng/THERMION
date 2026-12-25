"""GNU host archive/link and static-resource witness; never target admission.

Inspect actual archive members, strong cross-owner references and extracted
first-party members for every network fixture executable. No claim about
weak/indirect call graphs, stack peaks, allocator internals or SDK linkage.
"""
import copy
import json
import pathlib
import re
import subprocess
import sys

ARCHIVES = {
    "thm_wifi": {"mock_wifi.cpp.o"},
    "thm_http": {"mock_http_session.cpp.o", "mock_http_request.cpp.o"},
    "thm_mqtt": {"mock_mqtt.cpp.o"},
    "thm_websocket": {"mock_websocket.cpp.o"},
    "thm_tls": {"mock_tls_policy.cpp.o"},
    "thm_auth": {"mock_auth.cpp.o"},
    "thm_api": {"mock_ingress.cpp.o"},
}
LINKS = {
    "thm_wifi_tests": {"thm_wifi": ARCHIVES["thm_wifi"]},
    "thm_http_session_tests": {"thm_http": {"mock_http_session.cpp.o"}, "thm_wifi": ARCHIVES["thm_wifi"]},
    "thm_http_request_tests": {"thm_http": ARCHIVES["thm_http"], "thm_wifi": ARCHIVES["thm_wifi"]},
    "thm_mqtt_tests": {k: ARCHIVES[k] for k in ("thm_mqtt", "thm_wifi")},
    "thm_websocket_tests": {k: ARCHIVES[k] for k in ("thm_websocket", "thm_wifi")},
    "thm_tls_tests": {**{k: ARCHIVES[k] for k in ("thm_tls", "thm_wifi", "thm_mqtt", "thm_websocket")},
                      "thm_http": {"mock_http_session.cpp.o"}},
    "thm_auth_api_tests": {k: ARCHIVES[k] for k in ("thm_auth", "thm_api")},
    "thm_network_resource_tests": ARCHIVES,
}
# Direct unresolved allocator symbols only; not proof of no heap in callees.
ALLOCATORS = {"malloc", "calloc", "realloc", "free", "aligned_alloc", "posix_memalign",
              "_Znwm", "_Znam", "_Znwj", "_Znaj", "_ZdlPv", "_ZdaPv",
              "_ZdlPvm", "_ZdaPvm"}


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def run(*args):
    return subprocess.check_output(args, text=True)


def archive_inventory(build):
    defined, refs, sizes = {}, {}, {}
    actual = {p.stem.removeprefix("lib") for p in build.glob("libthm_*.a")}
    require(actual == set(ARCHIVES), "unexpected first-party archive inventory")
    for owner, expected in ARCHIVES.items():
        path = str(build / ("lib" + owner + ".a"))
        members = run("ar", "t", path).splitlines()
        require(len(members) == len(expected) and set(members) == expected, "archive members: " + owner)
        defined[owner], refs[owner] = set(), set()
        for line in run("nm", "-P", "-g", path).splitlines():
            if not line.strip() or line.endswith("]:") or line.endswith("):"):
                continue
            fields = line.split()
            require(len(fields) >= 2 and len(fields[1]) == 1, "unexpected nm row: " + line)
            sym, kind = fields[:2]
            if kind in "TDBRSG":
                defined[owner].add(sym)
            elif kind == "U":
                refs[owner].add(sym)
        require(defined[owner], "empty strong symbol inventory: " + owner)
        rows = []
        for line in run("size", "-B", path).splitlines():
            fields = line.split()
            if not fields or fields[0] == "text":
                continue
            require(len(fields) >= 6 and all(x.isdecimal() for x in fields[:4]), "unexpected size row: " + line)
            text, data, bss, total = map(int, fields[:4])
            require(total == text + data + bss, "size arithmetic")
            rows.append((text, data, bss))
        require(len(rows) == len(expected), "size member count")
        sizes[owner] = dict(zip(("text", "data", "bss"), map(sum, zip(*rows))))
    return defined, refs, sizes


def audit_symbols(defined, refs):
    owners = {}
    for lib, symbols in defined.items():
        for sym in symbols:
            owners.setdefault(sym, set()).add(lib)
    for consumer, symbols in refs.items():
        require(not (symbols & ALLOCATORS), "direct allocator reference: " + consumer)
        for sym in symbols:
            providers = owners.get(sym, set())
            require(len(providers) <= 1, "ambiguous strong owner: " + sym)
            require(not providers or providers == {consumer}, "cross-owner strong reference: " + consumer + " -> " + str(providers))


def audit_map(content, expected):
    header = "Archive member included to satisfy reference by file (symbol)"
    require(header in content and "Memory Configuration" in content, "missing GNU map sections")
    extracted = content.split(header, 1)[1].split("Memory Configuration", 1)[0]
    actual = {}
    for lib, member in re.findall(r"\blib(thm_[a-z_0-9]+)\.a\(([^)]+)\)", extracted):
        actual.setdefault(lib, set()).add(member)
    require(actual == expected, "unexpected extracted members: " + str(actual))
    all_archives = set(re.findall(r"\blib(thm_[a-z_0-9]+)\.a\b", content))
    require(all_archives == set(expected), "unexpected first-party link inputs: " + str(all_archives))
    return sum(map(len, actual.values()))


def main():
    build = pathlib.Path(sys.argv[1])
    defined, refs, sizes = archive_inventory(build)
    audit_symbols(defined, refs)
    maps = {}
    for executable, expected in LINKS.items():
        content = (build / (executable + ".map")).read_text()
        maps[executable] = audit_map(content, expected)
    negatives = 0
    wifi_map = (build / "thm_wifi_tests.map").read_text()
    for bad in (
        wifi_map.replace("mock_wifi.cpp.o", "unexpected.cpp.o"),
        wifi_map.replace("libthm_wifi.a", "libthm_actuator_hal.a"),
        wifi_map.replace("Archive member included to satisfy reference by file (symbol)", "invalid"),
        wifi_map + "\nLOAD libthm_api.a\n",
    ):
        try:
            audit_map(bad, LINKS["thm_wifi_tests"])
        except ValueError:
            negatives += 1
        else:
            raise ValueError("negative map accepted")
    for mode in range(2):
        bad = copy.deepcopy(refs)
        if mode == 0:
            bad["thm_wifi"].add(sorted(defined["thm_http"])[0])
        else:
            bad["thm_wifi"].add("malloc")
        try:
            audit_symbols(defined, bad)
        except ValueError:
            negatives += 1
        else:
            raise ValueError("negative symbol inventory accepted")
    print("THERMION_NETWORK_LINK_AUDIT " + json.dumps({
        "archives": len(ARCHIVES), "archive_members": sum(map(len, ARCHIVES.values())),
        "executables": maps, "cross_owner_strong_edges": [],
        "direct_allocator_refs": [], "negative_cases": negatives,
        "archive_berkeley_size_bytes": sizes,
        "scope": "host_static_archive_and_map_only"
    }, sort_keys=True))


if __name__ == "__main__":
    main()
