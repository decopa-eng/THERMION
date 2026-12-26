"""Bounded exact-name observations from an existing GNU ld cross-reference table.

The first file listed by ld is an attribution lead, not a verified provider,
archive-member identity, relocation, or runtime call. Do not demangle or infer.
"""
import re


SCOPE = "GNU_LD_MAP_EXACT_EXTERNAL_NAME_ROWS_ONLY"
FILE_COLUMN = 50


def observe(linked_names, map_text, work_root):
    if work_root not in ("/work", "/work-alt"):
        raise ValueError("cross-reference work root")
    if linked_names["scope"] != "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY":
        raise ValueError("cross-reference input scope")
    names = sorted({row["symbol"] for row in linked_names["references"]
                    if row["category"] == "no_first_party_candidate"
                    and row["linked_definition_kinds"]})
    eligible = {name for name in names
                if len(name) < FILE_COLUMN
                and re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name)}
    lines = map_text.splitlines()
    starts = [i for i, line in enumerate(lines)
              if line.strip() == "Cross Reference Table"]
    if len(starts) > 1:
        raise ValueError("duplicate cross-reference table")
    found = {}
    if starts:
        tail = lines[starts[0] + 1:]
        header = next((i for i, line in enumerate(tail) if line.strip()), None)
        if header is None or tail[header].rstrip() != "Symbol".ljust(FILE_COLUMN) + "File":
            raise ValueError("cross-reference table header")

        def normalize(path):
            path = path.strip()
            if not path or any(ord(c) < 32 for c in path):
                raise ValueError("cross-reference file row")
            prefix = work_root + "/"
            return path.replace(prefix, "<WORK>/", 1) if path.startswith(prefix) else path

        active = None
        for line in tail[header + 1:]:
            if not line.strip():
                active = None
                continue
            if line[0].isspace():
                if active is not None:
                    if line[:FILE_COLUMN] != " " * FILE_COLUMN or len(line) <= FILE_COLUMN:
                        raise ValueError("cross-reference continuation column")
                    found[active].append(normalize(line[FILE_COLUMN:]))
                continue
            active = None
            # GNU ld prints the complete (possibly demangled) symbol in the
            # first column. Do not match just its first whitespace token:
            # e.g. "int test<int>(int)" must never be attributed to "int".
            symbol = line[:FILE_COLUMN].rstrip()
            if symbol not in eligible:
                continue
            if symbol in found:
                raise ValueError("duplicate cross-reference name: " + symbol)
            if len(line) <= FILE_COLUMN:
                raise ValueError("cross-reference file row")
            active = symbol
            found[active] = [normalize(line[FILE_COLUMN:])]

    records = [{"symbol": name,
                "status": ("ROW_OBSERVED" if name in found else
                           "UNSUPPORTED_EXACT_NAME" if name not in eligible else
                           "NAME_NOT_FOUND" if starts else "TABLE_NOT_PRESENT"),
                "first_listed_file": found[name][0] if name in found else None,
                "following_listed_files": found[name][1:] if name in found else []}
               for name in names]
    return {"scope": SCOPE, "table_present": bool(starts),
            "eligible_exact_names": len(eligible), "selected_names": len(names),
            "observed_names": len(found), "records": records,
            "provider_identity_verified": False, "final_link_resolution_verified": False,
            "runtime_measured": False, "physical_operation_authorized": False}


REFERENCE_SCOPE = "BOUNDED_MOCK_MAP_CROSS_REFERENCE_ROWS_ONLY"


def require_reference(base, full, reference):
    """Guard observed file strings and row identities, not resolved providers."""
    if (reference["scope"] != REFERENCE_SCOPE or
            reference["tested_commit"] != "981f6e7904cdd18babade0a48e849b32afb12ac3" or
            reference["run_id"] != 51977002201 or
            reference["job_id"] != 160704551255):
        raise ValueError("map reference identity")
    for name, receipt, units, count in (("baseline", base, 41, 9),
                                        ("full", full, 57, 17)):
        if (receipt["sdkconfig_sha256"] != reference["sdkconfig_sha256"] or
                receipt["units"] != units):
            raise ValueError("map reference context " + name)
        actual = receipt["map_cross_reference"]
        if (actual["scope"] != SCOPE or
                actual["provider_identity_verified"] is not False or
                actual["final_link_resolution_verified"] is not False or
                actual["runtime_measured"] is not False or
                actual["physical_operation_authorized"] is not False):
            raise ValueError("map observation scope " + name)
        if (actual["table_present"] is not True or
                any(type(actual[k]) is not int or actual[k] != count
                    for k in ("eligible_exact_names", "selected_names", "observed_names")) or
                len(actual["records"]) != count or
                any(row["status"] != "ROW_OBSERVED" for row in actual["records"])):
            raise ValueError("map observation coverage " + name)
        if actual != reference[name]:
            raise ValueError("unreviewed map cross-reference drift " + name)
    return {"scope": REFERENCE_SCOPE, "reference_commit": reference["tested_commit"],
            "reference_run_id": reference["run_id"], "reference_job_id": reference["job_id"],
            "baseline_names": 9, "full_names": 17, "regressions": 0,
            "provider_identity_verified": False, "final_link_resolution_verified": False,
            "runtime_measured": False, "physical_operation_authorized": False}
