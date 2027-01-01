"""GNU ld preamble presence observations, not additional retained code.

A map's archive-extraction and discarded-input sections provide different
information from allocated ELF attribution. Keep at most one positive witness
per LOAD archive per observation class. Never infer a duplicate member
occurrence, count retained bytes from discarded sections, or infer absence of
retention/extraction from missing preamble evidence.

Replay verifies witness structure, identity routing and the complete LOAD
partition. The actual map is not included in the package: only the producer
can compare against its original bytes; a trusted receipt must anchor the
package/map digests. Self-consistent observations are not authentication.
"""
from collections import Counter
import hashlib
import json
from pathlib import Path
import re

from selected_dependency_inventory import evidence, normalized

SCOPE = "SELECTED_GNU_LD_LOAD_PREAMBLE_PRESENCE_ONLY"
EXTRACT = "Archive member included to satisfy reference by file (symbol)"
DISCARD = "Discarded input sections"
MEMORY = "Memory Configuration"
BODY = "Linker script and memory map"
HEADINGS = {"extraction": EXTRACT, "discarded": DISCARD, "memory": MEMORY, "body": BODY}
EXTRACT_END = {DISCARD, "Merging program properties", "Allocating common symbols",
               "As-needed library included to satisfy reference by file (symbol)"}
MAX_MAP = 32 * 1024 * 1024  # Rev706 exact selected map: 7,342,273 B.
MAX_LINES = 1000000
MAX_LINE = 65536
MAX_ARCHIVES = 512
MAX_NAME = 4096
MAX_REFERENCE = 8192
UINT64 = (1 << 64) - 1
DISPOSITIONS = ("POSITIVE_ALLOCATED_MAP_ATTRIBUTION",
                "EXTRACTION_OR_DISCARD_OBSERVED_RETENTION_UNRESOLVED",
                "NO_POSITIVE_PREAMBLE_OBSERVATION_RETENTION_UNRESOLVED")
IGNORED = ("malformed_extraction_rows", "malformed_discarded_archive_rows",
           "unresolved_input_path", "archive_not_in_load_inventory")
EXTRACT_ROW = re.compile(r"^(.+?\.a)\(([^()]+)\)(?:[ \t]+(.+))?$")
MEMBER = re.compile(r"(.+\.a)\(([^()]+)\)")
SECTION = re.compile(r"(?:\.\S+|COMMON)")
WRAPPED = re.compile(r"^\s+(\.\S+|COMMON)\s*$")
ROW = re.compile(r"^\s+(?:(\S+)\s+)?(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+(.+?)\s*$")
LOAD = re.compile(r"\s*LOAD\s+(.+?\.a)\s*")


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True, allow_nan=False)


def digest(value, length=64):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{%d}" % length, value) is not None


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def text(value, bound):
    return isinstance(value, str) and 0 < len(value) <= bound and value == value.strip() and not any(
        ord(ch) < 32 or ord(ch) == 127 for ch in value)


def valid_name(value):
    return (text(value, MAX_NAME) and "\\" not in value
            and all(x not in ("", ".", "..") for x in value.split("/"))
            and value.split("/")[0] in ("build", "managed", "sdk", "first_party", "toolchain")
            and value.endswith(".a"))


def valid_member(value):
    return text(value, MAX_NAME) and not any(ch in value for ch in "()")


def valid_reference(value):
    # GNU ld records the referring file and (symbol), or (--whole-archive).
    # It is preserved as display context, not an authenticated input identity.
    return text(value, MAX_REFERENCE) and value.endswith(")") and "(" in value


def validate_archive_inputs(inv):
    archives = inv["link_archive_inputs"]
    require(isinstance(archives, dict) and 0 < len(archives) <= MAX_ARCHIVES and all(
        valid_name(name) and isinstance(row, dict) and set(row) == {"bytes", "sha256"} and
        integer(row["bytes"], 1, UINT64) and digest(row["sha256"]) for name, row in archives.items()),
        "invalid or oversized LOAD archive inventory")
    source = inv["source_commit"]
    require(digest(source, 40) and source != "0"*40 and digest(inv["link_map_sha256"]),
            "invalid preamble source/map identity")
    return archives


def map_snapshot(path, expected):
    # One bounded snapshot is used for both preamble and allocated-map
    # parsing. Requiring its digest prevents two reads mixing map versions.
    with Path(path).open("rb") as stream:
        raw = stream.read(MAX_MAP + 1)
    require(0 < len(raw) <= MAX_MAP and sha(raw) == expected,
            "selected link map identity changed or exceeds bound")
    return raw


def disposition(name, retained_archives, extraction, discarded):
    if name in retained_archives:
        return DISPOSITIONS[0]
    if extraction or discarded:
        return DISPOSITIONS[1]
    return DISPOSITIONS[2]


def observe_preamble(raw, build, roots, inv, retained_rows):
    archives = validate_archive_inputs(inv)
    require(type(raw) is bytes and 0 < len(raw) <= MAX_MAP and sha(raw) == inv["link_map_sha256"],
            "invalid preamble map snapshot")
    lines = raw.decode("utf-8").splitlines()
    require(0 < len(lines) <= MAX_LINES and all(len(x) <= MAX_LINE for x in lines),
            "oversized preamble map line inventory")
    positions = {}
    for label, heading in HEADINGS.items():
        matches = [i for i, line in enumerate(lines, 1) if line == heading]
        require(len(matches) == 1, "missing or ambiguous GNU ld preamble heading: " + label)
        positions[label] = matches[0]
    require(positions["extraction"] < positions["discarded"] < positions["memory"] < positions["body"],
            "out-of-order GNU ld preamble headings")
    extract_end = next(i for i in range(positions["extraction"]+1, positions["discarded"]+1)
                       if lines[i-1] in EXTRACT_END)
    retained = {r["input"] for r in retained_rows if r["member"] is not None}
    require(retained <= set(archives), "preamble retained archive outside LOAD inventory")
    groups = {name: {"identity": identity, "extraction": None, "positive_discard": None}
              for name, identity in sorted(archives.items())}
    ignored = Counter({key: 0 for key in IGNORED})
    path_cache = {}
    verified_names = set()

    def route(token):
        if token not in path_cache:
            # Bound cache to the archive inventory, not the number of raw rows.
            # Unknown archive tokens may repeat; do not grant them evidence.
            try:
                p = Path(token)
                if not p.is_absolute():
                    p = Path(build) / p
                name = normalized(p, roots)
            except (OSError, ValueError, RuntimeError):
                return None, "unresolved_input_path"
            if name not in archives:
                return None, "archive_not_in_load_inventory"
            if name not in verified_names:
                require(evidence(p.resolve(strict=True)) == archives[name], "preamble LOAD archive identity changed")
                verified_names.add(name)
            if len(path_cache) < MAX_ARCHIVES * 4:
                path_cache[token] = name
            return name, None
        return path_cache[token], None

    # Exact unique archive coverage from the same map snapshot, ignoring
    # repeated group-rescan LOAD records as in build_inventory.
    actual_loads = set()
    for line in lines[positions["body"]:]:
        match = LOAD.fullmatch(line)
        if match:
            name, reason = route(match[1])
            require(reason is None, "preamble map LOAD archive outside exact inventory")
            actual_loads.add(name)
    require(actual_loads == set(archives), "preamble map LOAD archive coverage mismatch")

    def credit(token, field, witness):
        name, reason = route(token)
        if reason:
            ignored[reason] += 1
        elif groups[name][field] is None:
            groups[name][field] = witness

    pending = None
    for num in range(positions["extraction"] + 1, extract_end):
        line = lines[num-1]
        if pending:
            row_line, token, member = pending
            pending = None
            ref = line.strip()
            if line and line[0].isspace() and valid_reference(ref):
                credit(token, "extraction", {"line": row_line, "member": member,
                       "reference": ref, "wrapped": True})
                continue
            ignored["malformed_extraction_rows"] += 1
        if not line.strip():
            continue
        m = EXTRACT_ROW.fullmatch(line.rstrip()) if not line[0].isspace() else None
        if not m or not text(m[1], MAX_NAME) or not valid_member(m[2]):
            ignored["malformed_extraction_rows"] += 1
            continue
        token, member, ref = m.groups()
        if ref is None:
            pending = (num, token, member)
        elif valid_reference(ref.strip()):
            credit(token, "extraction", {"line": num, "member": member,
                   "reference": ref.strip(), "wrapped": False})
        else:
            ignored["malformed_extraction_rows"] += 1
    if pending:
        ignored["malformed_extraction_rows"] += 1

    pending = None
    for num in range(positions["discarded"] + 1, positions["memory"]):
        line = lines[num-1]
        wrapped = WRAPPED.fullmatch(line)
        if wrapped:
            pending = (num, wrapped[1])
            continue
        m = ROW.fullmatch(line)
        prior, pending = pending, None
        if not m:
            if ".a(" in line:
                ignored["malformed_discarded_archive_rows"] += 1
            continue
        arc = MEMBER.fullmatch(m[4])
        if not arc:
            if ".a(" in m[4]:
                ignored["malformed_discarded_archive_rows"] += 1
            continue
        # Check digit limits before int conversion, not unbounded hex arithmetic.
        if len(m[2]) > 18 or len(m[3]) > 18:
            ignored["malformed_discarded_archive_rows"] += 1
            continue
        address, size = int(m[2], 16), int(m[3], 16)
        if size == 0:
            continue
        section = m[1] if m[1] else prior[1] if prior and prior[0] == num - 1 else None
        if (not text(arc[1], MAX_NAME) or not valid_member(arc[2]) or
                not text(section, MAX_NAME) or not SECTION.fullmatch(section)):
            ignored["malformed_discarded_archive_rows"] += 1
            continue
        credit(arc[1], "positive_discard",
               {"line": num if m[1] else prior[0], "member": arc[2], "input_section": section,
                "address": address, "bytes": size, "wrapped": m[1] is None})

    for name, group in groups.items():
        group["disposition"] = disposition(name, retained, group["extraction"], group["positive_discard"])
    result = {"scope": SCOPE, "source_commit": inv["source_commit"],
              "link_map_sha256": inv["link_map_sha256"], "map_bytes": len(raw), "map_lines": len(lines),
              "headings": positions, "extraction_end_line": extract_end,
              "ignored_archive_rows": dict(ignored), "archives": groups,
              "complete_sbom": False, "linked_code_attribution_complete": False,
              "license_review_complete": False, "member_occurrence_inferred": False}
    summarize_preamble(result, inv, retained_rows)
    return result


def summarize_preamble(observation, inv, retained_rows):
    """Strict structural replay; cannot authenticate the absent raw map."""
    archives = validate_archive_inputs(inv)
    retained = {r["input"] for r in retained_rows if r["member"] is not None}
    flags = ("complete_sbom", "linked_code_attribution_complete", "license_review_complete", "member_occurrence_inferred")
    require(isinstance(observation, dict) and set(observation) ==
            {"scope", "source_commit", "link_map_sha256", "map_bytes", "map_lines", "headings",
             "extraction_end_line", "ignored_archive_rows", "archives", *flags}
            and observation["scope"] == SCOPE and observation["source_commit"] == inv["source_commit"]
            and observation["link_map_sha256"] == inv["link_map_sha256"]
            and integer(observation["map_bytes"], 1, MAX_MAP)
            and integer(observation["map_lines"], 1, min(MAX_LINES, observation["map_bytes"]))
            and all(observation[k] is False for k in flags), "invalid preamble scope or source/map binding")
    headings = observation["headings"]
    require(isinstance(headings, dict) and set(headings) == set(HEADINGS)
            and all(integer(x, 1, observation["map_lines"]) for x in headings.values())
            and headings["extraction"] < headings["discarded"] < headings["memory"] < headings["body"]
            and integer(observation["extraction_end_line"], headings["extraction"]+1, headings["discarded"]),
            "invalid preamble heading boundaries")
    ignored = observation["ignored_archive_rows"]
    require(isinstance(ignored, dict) and set(ignored) == set(IGNORED)
            and all(integer(x, 0, headings["memory"]-headings["extraction"]) for x in ignored.values())
            and sum(ignored.values()) <= headings["memory"]-headings["extraction"],
            "invalid preamble ignored-row accounting")
    groups = observation["archives"]
    require(isinstance(groups, dict) and set(groups) == set(archives) and retained <= set(archives),
            "preamble archive coverage mismatch")
    classes = Counter({key: 0 for key in DISPOSITIONS})
    extraction_count = discarded_count = 0
    occupied = set()
    for name, group in groups.items():
        require(isinstance(group, dict) and set(group) == {"identity", "extraction", "positive_discard", "disposition"}
                and canonical(group["identity"]) == canonical(archives[name]), "preamble archive identity mismatch")
        for field, low, high, keys in (
                ("extraction", headings["extraction"]+1, observation["extraction_end_line"]-1,
                 {"line", "member", "reference", "wrapped"}),
                ("positive_discard", headings["discarded"]+1, headings["memory"]-1,
                 {"line", "member", "input_section", "address", "bytes", "wrapped"})):
            row = group[field]
            if row is None:
                continue
            require(isinstance(row, dict) and set(row) == keys and type(row["wrapped"]) is bool
                    and valid_member(row["member"]) and integer(row["line"], low, high-int(row["wrapped"])),
                    "invalid preamble witness shape or line")
            witness_lines = {row["line"]} | ({row["line"]+1} if row["wrapped"] else set())
            require(not occupied & witness_lines, "duplicate preamble witness line")
            occupied.update(witness_lines)
            if field == "extraction":
                require(valid_reference(row["reference"]), "invalid preamble extraction reference")
                extraction_count += 1
            else:
                require(text(row["input_section"], MAX_NAME) and SECTION.fullmatch(row["input_section"])
                        and integer(row["address"], 0, UINT64) and integer(row["bytes"], 1, UINT64),
                        "invalid positive discarded-section witness")
                discarded_count += 1
        expected = disposition(name, retained, group["extraction"], group["positive_discard"])
        require(group["disposition"] == expected, "preamble retention disposition promotion")
        classes[expected] += 1
    return {"scope": SCOPE, "source_commit": observation["source_commit"],
            "link_map_sha256": observation["link_map_sha256"], "map_bytes": observation["map_bytes"],
            "load_archive_count": len(groups), "archive_extraction_observed_count": extraction_count,
            "archive_positive_discard_observed_count": discarded_count, "disposition_counts": dict(classes),
            "ignored_archive_rows": ignored, "observations_sha256": sha(canonical(observation).encode("ascii")),
            **{k: False for k in flags}}


def validate_preamble_binding(inv, summary):
    # Legacy schema-6 packages remain inspectable but cannot masquerade as
    # schema-7 preamble evidence. New builds require both full and summary.
    link = inv["retained_link_evidence"]
    schema = inv["schema_version"]
    require(type(schema) is int and schema in (6, 7), "invalid preamble inventory schema")
    if schema == 6:
        require("load_preamble" not in link and "load_preamble" not in summary,
                "legacy inventory cannot claim preamble evidence")
        return None
    require("load_preamble" in link and "load_preamble" in summary, "missing required preamble evidence")
    actual = summarize_preamble(link["load_preamble"], inv, link["retained_inputs"])
    require(canonical(actual) == canonical(summary["load_preamble"]), "preamble summary mismatch")
    return actual


def validate_receipt_preamble(target, source):
    """For Rev709+ inspect-only receipt anchoring; full ZIP replays witnesses."""
    row = target["load_preamble"]
    inv = target["dependency_inventory"]
    retained = target["retained_input_evidence"]
    manifest = target["quarantine_manifest"]["manifest"]["dependency_inventory"]
    spdx = target["spdx_export"]
    require(all(canonical(row) == canonical(x["load_preamble"])
                for x in (retained, inv["retained_link_evidence"], manifest["retained_link_evidence"])),
            "receipt preamble summary mismatch")
    flags = ("complete_sbom", "linked_code_attribution_complete", "license_review_complete", "member_occurrence_inferred")
    require(row["scope"] == SCOPE and row["source_commit"] == source
            and digest(row["link_map_sha256"]) and row["link_map_sha256"] == inv["link_map_sha256"] == spdx["link_map_sha256"]
            and digest(row["observations_sha256"]) and row["observations_sha256"] == spdx["load_preamble_observations_sha256"]
            and integer(row["map_bytes"], 1, MAX_MAP) and all(row.get(k) is False for k in flags)
            and integer(row["load_archive_count"], 1, MAX_ARCHIVES)
            and row["load_archive_count"] == inv["archive_input_count"] == spdx["archive_input_count"],
            "receipt preamble source/map or archive binding mismatch")
    count = row["load_archive_count"]
    classes = row["disposition_counts"]
    require(isinstance(classes, dict) and set(classes) == set(DISPOSITIONS)
            and all(integer(n, 0, count) for n in classes.values()) and sum(classes.values()) == count
            and classes[DISPOSITIONS[0]] == retained["matched_archive_count"]
            and classes[DISPOSITIONS[1]] == spdx["unresolved_archive_with_preamble_observation_count"]
            and classes[DISPOSITIONS[1]] + classes[DISPOSITIONS[2]] == spdx["unresolved_archive_retention_count"]
            and all(integer(row[k], 0, count) for k in ("archive_extraction_observed_count","archive_positive_discard_observed_count"))
            and classes[DISPOSITIONS[1]] <= row["archive_extraction_observed_count"] + row["archive_positive_discard_observed_count"],
            "receipt preamble disposition count mismatch")
    for attempt in target["clean_reproducibility"]["attempts"]:
        require(canonical(attempt["outputs"]["map"]) == canonical({"bytes": row["map_bytes"], "sha256": row["link_map_sha256"]}),
                "receipt preamble reproduction map mismatch")
    return row
