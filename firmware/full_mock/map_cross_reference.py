"""Bounded exact-name observations from an existing GNU ld cross-reference table.

The first file listed by ld is an attribution lead, not a verified provider,
archive-member identity, relocation, or runtime call. Do not demangle or infer.
"""
import re


SCOPE = "GNU_LD_MAP_EXACT_EXTERNAL_NAME_ROWS_ONLY"


def observe(linked_names, map_text, work_root):
    if work_root not in ("/work", "/work-alt"):
        raise ValueError("cross-reference work root")
    if linked_names["scope"] != "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY":
        raise ValueError("cross-reference input scope")
    names = sorted({row["symbol"] for row in linked_names["references"]
                    if row["category"] == "no_first_party_candidate"
                    and row["linked_definition_kinds"]})
    eligible = {name for name in names
                if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name)}
    lines = map_text.splitlines()
    starts = [i for i, line in enumerate(lines)
              if line.strip() == "Cross Reference Table"]
    if len(starts) > 1:
        raise ValueError("duplicate cross-reference table")
    found = {}
    if starts:
        tail = lines[starts[0] + 1:]
        header = next((i for i, line in enumerate(tail) if line.strip()), None)
        if header is None or tail[header].split() != ["Symbol", "File"]:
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
                    found[active].append(normalize(line))
                continue
            active = None
            fields = line.split(maxsplit=1)
            if fields[0] not in eligible:
                continue
            if fields[0] in found:
                raise ValueError("duplicate cross-reference name: " + fields[0])
            if len(fields) != 2:
                raise ValueError("cross-reference file row")
            active = fields[0]
            found[active] = [normalize(fields[1])]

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
