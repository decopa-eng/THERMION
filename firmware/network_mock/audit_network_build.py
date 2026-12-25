"""Audit the actual isolated network mock compile inventory.

This is a compile-command/include-root guard, not a link, runtime, SDK or
security audit. Test compositions may include Wi-Fi and the tested owner.
"""
import copy
import json
import pathlib
import shlex
import sys

ROOT = pathlib.Path(__file__).resolve().parent
GRAPH = json.loads((ROOT.parent.parent / "spec/MODULE-GRAPH.json").read_text())
MODULES = {x["id"]: x for x in GRAPH["modules"]}
OWNERS = {"thm_wifi", "thm_http", "thm_mqtt", "thm_websocket", "thm_tls", "thm_auth", "thm_api"}
CONTRACT_ROOTS = {
    (ROOT / "components/thm_contracts/include").resolve(),
    (ROOT.parent / "host/components/thm_contracts/include").resolve(),
}
ROOTS = {p: "thm_contracts" for p in CONTRACT_ROOTS}
ROOTS.update({(ROOT / "components" / m / "include").resolve(): m for m in OWNERS})
TEST_OWNERS = {
    "wifi_tests.cpp": {"thm_wifi"},
    "http_session_tests.cpp": {"thm_http", "thm_wifi"},
    "http_request_tests.cpp": {"thm_http", "thm_wifi"},
    "mqtt_tests.cpp": {"thm_mqtt", "thm_wifi"},
    "websocket_tests.cpp": {"thm_websocket", "thm_wifi"},
    "tls_tests.cpp": {"thm_wifi", "thm_http", "thm_mqtt", "thm_websocket", "thm_tls"},
    "auth_api_tests.cpp": {"thm_auth", "thm_api"},
    "network_resource_tests.cpp": OWNERS,
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def audit(entries):
    seen, built = set(), set()
    for owner in OWNERS:
        require("thm_contracts" in MODULES[owner]["public_deps"], "contract graph mismatch")
        require(not MODULES[owner].get("physical_only"), "physical-only owner")
        for profile in ("host_mock", "target_mock"):
            require(owner not in GRAPH["profiles"][profile]["enabled"], "fixture profile promoted")
    for entry in entries:
        cwd = pathlib.Path(entry["directory"])
        path = (cwd / entry["file"]).resolve().relative_to(ROOT)
        require(path not in seen, "duplicate source")
        seen.add(path)
        args = entry.get("arguments") or shlex.split(entry["command"])
        require("-std=gnu++23" in args, "wrong language mode")
        require("-Werror" in args, "warnings not fatal")
        includes = set()
        i = 0
        while i < len(args):
            arg = args[i]
            if arg == "-I":
                i += 1
                require(i < len(args), "missing include")
                inc = args[i]
            elif arg.startswith("-I"):
                inc = arg[2:]
            else:
                require(not arg.startswith(("-isystem", "-iquote", "-idirafter",
                                           "-include", "-imacros", "@")),
                        "unreviewed include/response option")
                i += 1
                continue
            root = (cwd / inc).resolve()
            require(root in ROOTS, "unexpected include root")
            includes.add(ROOTS[root])
            i += 1
        if path.parts[0] == "components":
            owner = path.parts[1]
            require(owner in OWNERS, "unexpected compiled owner")
            require(includes == {owner, "thm_contracts"}, "owner dependency mismatch")
            built.add(owner)
        else:
            require(len(path.parts) == 2 and path.parts[0] == "tests"
                    and path.name in TEST_OWNERS, "unexpected test")
            require(includes == TEST_OWNERS[path.name] | {"thm_contracts"}, "test composition mismatch")
    require(seen == {p.relative_to(ROOT) for p in ROOT.rglob("*.cpp")}, "source inventory mismatch")
    require(built == OWNERS, "incomplete owner inventory")
    require({p.name for p in seen if p.parts[0] == "tests"} == set(TEST_OWNERS), "test inventory mismatch")
    return {"translation_units": len(seen), "compiled_owners": sorted(built),
            "fixture_only": True, "cross_owner_private_include": False}


def main():
    entries = json.loads(pathlib.Path(sys.argv[1]).read_text())
    result = audit(entries)
    negatives = 0
    for case in range(8):
        bad = copy.deepcopy(entries)
        row = next(x for x in bad if "/components/thm_wifi/" in x["file"])
        if case == 0:
            bad.pop()
        elif case == 1:
            bad.append(copy.deepcopy(bad[0]))
        elif case == 2:
            row["command"] += " -I" + str(ROOT / "components/thm_http/include")
        elif case == 3:
            row["command"] += " -I" + str(ROOT.parent / "target")
        elif case == 4:
            row["command"] = row["command"].replace("-std=gnu++23", "-std=gnu++20")
        elif case == 5:
            row["command"] += " -include forbidden.hpp"
        elif case == 6:
            row["command"] = row["command"].replace("-Werror", "-Wall")
        else:
            target = next(x for x in bad if x["file"].endswith("/mqtt_tests.cpp"))
            target["command"] += " -I" + str(ROOT / "components/thm_websocket/include")
        try:
            audit(bad)
        except ValueError:
            negatives += 1
        else:
            raise ValueError(f"negative fixture accepted: {case}")
    print("THERMION_NETWORK_BUILD_AUDIT " + json.dumps({**result, "negative_cases": negatives}, sort_keys=True))


if __name__ == "__main__":
    main()
