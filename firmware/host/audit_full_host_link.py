"""Check actual GNU link map archive inclusion in full-host fixture, not target or physical proof."""
import json
import pathlib
import re
import sys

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
    pairs = re.findall(r"\blib(thm_[a-z_]+)\.a\(([^)]+)\)", extracted)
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


def main():
    content = pathlib.Path(sys.argv[1]).read_text()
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
    print("THERMION_FULL_HOST_LINK_AUDIT " + json.dumps({**result, "negative_cases": len(negatives)}, sort_keys=True))


if __name__ == "__main__":
    main()
