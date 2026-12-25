"""Check actual GNU link map archive inclusion in full-host fixture, not target or physical proof."""
import json
import pathlib
import re
import sys
import subprocess
import copy

EXPECTED = {
    "thm_foundation": {"foundation.cpp.o"},
    "thm_runtime": {"runtime.cpp.o"},
    "thm_sensor": {"mock_sensor.cpp.o"},
    "thm_safety": {"mock_safety.cpp.o"},
    "thm_output_gate": {"mock_output_gate.cpp.o"},
    "thm_modes": {"mock_modes.cpp.o"},
    "thm_regulation": {"mock_regulation.cpp.o"},
    "thm_heater": {"mock_heater.cpp.o"},
    "thm_fan": {"mock_fan.cpp.o"},
    "thm_config": {"mock_config.cpp.o", "mock_fault_journal.cpp.o"},
    "thm_diagnostics": {"mock_diagnostics.cpp.o"},
    "thm_local_ui": {"mock_local_ui.cpp.o"},
}


def audit(content):
    # GNU ld records actual archive member extraction in this section.
    section = content.split("Archive member included to satisfy reference by file (symbol)", 1)
    if len(section) != 2 or "Memory Configuration" not in section[1]:
        raise ValueError("missing GNU link map sections")
    extracted = section[1].split("Memory Configuration", 1)[0]
    pairs = re.findall(r"\blib(thm_[a-z_0-9]+)\.a\(([^)]+)\)", extracted)
    actual = {}
    for library, member in pairs:
        actual.setdefault(library, set()).add(member)
    if actual != EXPECTED:
        raise ValueError("unexpected extracted first-party archives or objects: " + str(actual))
    if "libthm_actuator_hal.a" in content:
        raise ValueError("physical archive in link map")
    return {"archives": len(actual), "objects": sum(map(len, actual.values())),
            "archive_members": {k: sorted(v) for k, v in sorted(actual.items())},
            "physical_archive_selected": False}


def symbol_inventory(build):
    """GNU nm strong external definition and unresolved reference inventory."""
    defined, refs = {}, {}
    for lib in EXPECTED:
        output = subprocess.check_output(
            ["nm", "-P", "-g", str(build / ("lib" + lib + ".a"))], text=True
        )
        defined[lib], refs[lib] = set(), set()
        for line in output.splitlines():
            if not line.strip() or line.endswith("]:"):
                continue
            fields = line.split()
            if len(fields) < 2 or len(fields[1]) != 1:
                raise ValueError("unrecognized nm row")
            symbol, kind = fields[:2]
            if kind in "TDBRSG":
                defined[lib].add(symbol)
            elif kind == "U":
                refs[lib].add(symbol)
        if not defined[lib]:
            raise ValueError("empty strong symbol inventory: " + lib)
    return defined, refs


def symbol_edges(defined, refs, graph):
    """Only uniquely resolved strong first-party symbols; not a call graph."""
    owners = {}
    for lib, symbols in defined.items():
        for sym in symbols:
            owners.setdefault(sym, set()).add(lib)
    by_id = {row["id"]: row for row in graph["modules"]}
    def module(lib):
        return "thm_app" if lib == "thm_foundation" else lib
    edges = set()
    for consumer, symbols in refs.items():
        for sym in symbols:
            providers = owners.get(sym, set())
            if len(providers) != 1:
                continue
            provider = next(iter(providers))
            if consumer == provider:
                continue
            row = by_id[module(consumer)]
            allowed = set(row["public_deps"]) | set(row["private_deps"])
            if row.get("composition_root"):
                allowed |= set(graph["profiles"]["host_mock"]["enabled"])
            if module(provider) not in allowed:
                raise ValueError("undeclared strong symbol dependency: " + consumer + " -> " + provider)
            edges.add((consumer, provider))
    if ("thm_foundation", "thm_runtime") not in edges:
        raise ValueError("missing known foundation/runtime edge")
    return sorted(edges)


def main():
    map_path = pathlib.Path(sys.argv[1])
    content = map_path.read_text()
    result = audit(content)
    negatives = [
        content.replace("libthm_sensor.a(mock_sensor.cpp.o)", "libthm_sensor.a(unexpected.cpp.o)"),
        content.replace("libthm_fan.a(mock_fan.cpp.o)", "libthm_actuator_hal.a(mock_fan.cpp.o)"),
        content.replace("Archive member included to satisfy reference by file (symbol)", "invalid"),
        content.replace("libthm_config.a(mock_fault_journal.cpp.o)", "libthm_config.a(mock_config.cpp.o)"),
    ]
    for bad in negatives:
        try:
            audit(bad)
        except ValueError:
            continue
        raise ValueError("negative link map accepted")
    graph = json.loads((pathlib.Path(__file__).resolve().parents[2] / "spec/MODULE-GRAPH.json").read_text())
    defined, refs = symbol_inventory(map_path.parent)
    edges = symbol_edges(defined, refs, graph)
    # Inject a real strong sensor symbol into an unrelated config archive's
    # reference inventory. No implementation or real link is changed.
    unique_sensor = sorted(sym for sym in defined["thm_sensor"]
                           if sum(sym in v for v in defined.values()) == 1)
    if not unique_sensor:
        raise ValueError("no unique sensor symbol for negative fixture")
    bad_refs = copy.deepcopy(refs)
    bad_refs["thm_config"].add(unique_sensor[0])
    try:
        symbol_edges(defined, bad_refs, graph)
    except ValueError:
        pass
    else:
        raise ValueError("undeclared symbol edge accepted")
    print("THERMION_FULL_HOST_LINK_AUDIT " + json.dumps({
        **result, "negative_cases": len(negatives)+1,
        "strong_symbol_edges": edges, "symbol_audit_scope": "unique_strong_first_party"
    }, sort_keys=True))


if __name__ == "__main__":
    main()
