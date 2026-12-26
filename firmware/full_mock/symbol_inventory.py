"""Observed external symbol candidates in first-party relocatable objects.

A unique strong first-party definition is not a proof of final linker
resolution, direct calls, SDK exclusion, runtime execution or authority.
"""
import hashlib
import json
import re

STRONG = frozenset("TDBRSG")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def parse_nm(output):
    rows = {}
    for line in output.splitlines():
        if not line.strip():
            continue
        parts = line.split()
        require(2 <= len(parts) <= 4 and re.fullmatch(r"[A-Za-z?]", parts[1]) and
                all(re.fullmatch(r"[0-9a-fA-F]+", p) for p in parts[2:]),
                "external symbol row format")
        name, kind = parts[:2]
        require(name not in rows, "duplicate external symbol: " + name)
        require(kind not in STRONG or len(parts) >= 3, "strong definition without value")
        rows[name] = kind
    return rows


def observe(inventory, expected):
    require(set(inventory) == set(expected) and bool(inventory), "symbol source inventory")
    strong, other = {}, {}
    units = {}
    for source, row in sorted(inventory.items()):
        symbols = row["symbols"]
        require(re.fullmatch(r"[0-9a-f]{64}", row["object_sha256"]) is not None,
                "symbol object identity")
        for name, kind in symbols.items():
            if kind in STRONG:
                strong.setdefault(name, set()).add(source)
            elif kind not in ("U", "w", "v"):
                other.setdefault(name, set()).add(source)
        units[source] = {
            "object_sha256": row["object_sha256"],
            "symbol_table_sha256": hashlib.sha256(json.dumps(symbols, sort_keys=True).encode()).hexdigest(),
            "strong_definitions": sum(k in STRONG for k in symbols.values()),
            "other_symbols": sum(k not in STRONG and k not in ("U", "w", "v") for k in symbols.values()),
            "strong_undefined": sum(k == "U" for k in symbols.values()),
            "weak_undefined": sum(k in ("w", "v") for k in symbols.values()),
        }
    edges, unresolved, ambiguous, same_source = {}, 0, 0, 0
    remaining = []
    for consumer, row in sorted(inventory.items()):
        for name, kind in sorted(row["symbols"].items()):
            if kind in ("w", "v"):
                remaining.append({"consumer": consumer, "symbol": name, "category": "weak_undefined"})
            if kind != "U":
                continue
            candidates = strong.get(name, set())
            alternatives = other.get(name, set())
            if len(candidates) == 1 and not alternatives:
                provider = next(iter(candidates))
                if consumer == provider:
                    same_source += 1
                    remaining.append({"consumer": consumer, "symbol": name, "category": "same_object_candidate"})
                else:
                    edges.setdefault((consumer, provider), []).append(name)
            elif candidates or alternatives:
                ambiguous += 1
                remaining.append({"consumer": consumer, "symbol": name, "category": "ambiguous_or_other"})
            else:
                unresolved += 1
                remaining.append({"consumer": consumer, "symbol": name, "category": "no_first_party_candidate"})
    resolved = sum(len(names) for names in edges.values())
    require(resolved + unresolved + ambiguous + same_source ==
            sum(row["strong_undefined"] for row in units.values()), "symbol reference accounting")
    return {"scope": "RELOCATABLE_OBJECT_UNIQUE_STRONG_FIRST_PARTY_CANDIDATES_ONLY",
            "units": units, "unit_count": len(units),
            "candidate_edges": [{"consumer": a, "provider": b, "symbols": names}
                                for (a, b), names in sorted(edges.items())],
            "remaining_references": remaining,
            "cross_object_candidate_references": resolved,
            "same_object_candidate_references": same_source,
            "ambiguous_or_other_first_party_references": ambiguous,
            "no_first_party_candidate_references": unresolved,
            "weak_undefined_references": sum(row["weak_undefined"] for row in units.values()),
            "final_link_resolution_verified": False, "call_graph_verified": False,
            "sdk_provider_identity_verified": False, "runtime_measured": False,
            "physical_operation_authorized": False}


def observe_linked_names(observation, output):
    """Correlate reference names with global definitions present in the final ELF.

    A name can disappear with section GC, or survive through another provider.
    Presence is not relocation resolution, provider identity or a call graph.
    """
    records = [(edge["consumer"], name, "cross_object_candidate")
               for edge in observation["candidate_edges"] for name in edge["symbols"]]
    records += [(row["consumer"], row["symbol"], row["category"])
                for row in observation["remaining_references"]]
    counts = {
        "cross_object_candidate": observation["cross_object_candidate_references"],
        "same_object_candidate": observation["same_object_candidate_references"],
        "ambiguous_or_other": observation["ambiguous_or_other_first_party_references"],
        "no_first_party_candidate": observation["no_first_party_candidate_references"],
        "weak_undefined": observation["weak_undefined_references"],
    }
    require(len({(consumer, name) for consumer, name, _ in records}) == len(records) and
            all(consumer in observation["units"] and category in counts and
                isinstance(name, str) and name for consumer, name, category in records) and
            all(sum(category == key for _, _, category in records) == value
                for key, value in counts.items()), "linked name reference accounting")
    matches = {name: [] for _, name, _ in records}
    for line in output.splitlines():
        fields = line.split()
        if not fields or fields[0] not in matches:
            continue
        require(3 <= len(fields) <= 4 and re.fullmatch(r"[A-Za-z?]", fields[1]) and
                fields[1] not in ("U", "w", "v") and
                all(re.fullmatch(r"[0-9a-fA-F]+", p) for p in fields[2:]),
                "linked definition row format")
        matches[fields[0]].append(fields[1])
    by_category = {key: {"reference_occurrences": value, "name_present": 0,
                         "name_absent": 0, "multiple_definition_rows": 0}
                   for key, value in counts.items()}
    result = []
    for consumer, name, category in sorted(records):
        kinds = sorted(matches[name])
        metrics = by_category[category]
        metrics["name_present" if kinds else "name_absent"] += 1
        metrics["multiple_definition_rows"] += int(len(kinds) > 1)
        result.append({"consumer": consumer, "symbol": name, "category": category,
                       "linked_definition_kinds": kinds})
    return {"scope": "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY",
            "unique_reference_names": len(matches), "reference_occurrences": len(records),
            "categories": by_category, "references": result,
            "final_link_resolution_verified": False, "sdk_provider_identity_verified": False,
            "call_graph_verified": False, "physical_operation_authorized": False}


REFERENCE_COUNTS = ("cross_object_candidate_references", "same_object_candidate_references",
                    "ambiguous_or_other_first_party_references", "no_first_party_candidate_references",
                    "weak_undefined_references")


def require_reference(base, full, reference):
    """Protect observed candidate edges and reference categories, not final resolution."""
    require(reference["scope"] == "BOUNDED_MOCK_FIRST_PARTY_SYMBOL_CANDIDATE_REFERENCE_ONLY" and
            reference["tested_commit"] == "b794867062e9c6beab108cf093996974d2b7b861" and
            reference["run_id"] == 51962453809 and reference["job_id"] == 160658585154,
            "symbol reference identity")
    for name, receipt, units in (("baseline", base, 41), ("full", full, 57)):
        actual = receipt["symbol_observation"]
        expected = reference[name]
        require(receipt["sdkconfig_sha256"] == reference["sdkconfig_sha256"] and
                receipt["units"] == actual["unit_count"] == expected["unit_count"] == units and
                set(actual["units"]) == set(receipt["objects"]), "symbol reference context " + name)
        require(actual["scope"] == "RELOCATABLE_OBJECT_UNIQUE_STRONG_FIRST_PARTY_CANDIDATES_ONLY" and
                actual["final_link_resolution_verified"] is False, "symbol observation scope")
        for source, row in actual["units"].items():
            require(row["object_sha256"] == receipt["objects"][source]["object_sha256"],
                    "symbol observation object mismatch " + source)
        require(actual["candidate_edges"] == expected["candidate_edges"],
                "unreviewed symbol candidate edge drift " + name)
        require(all(type(actual[k]) is int and actual[k] == expected[k] for k in REFERENCE_COUNTS),
                "unreviewed symbol reference category drift " + name)
    return {"scope": reference["scope"], "reference_commit": reference["tested_commit"],
            "reference_run_id": reference["run_id"], "reference_job_id": reference["job_id"],
            "baseline_units_verified": 41, "full_units_verified": 57,
            "baseline_candidate_edges": len(reference["baseline"]["candidate_edges"]),
            "full_candidate_edges": len(reference["full"]["candidate_edges"]),
            "regressions": 0, "final_link_resolution_verified": False,
            "product_isolation_verified": False}


def require_linked_name_reference(base, full, reference):
    """Guard exact observed names, not linker/provider resolution."""
    require(reference["scope"] == "BOUNDED_MOCK_LINKED_SYMBOL_NAME_REFERENCE_ONLY" and
            reference["tested_commit"] == "af6d31d3c0d8a4cc92b5835ee126794004295b45" and
            reference["run_id"] == 51963677668 and reference["job_id"] == 160662462611,
            "linked name reference identity")
    for name, receipt, units in (("baseline", base, 41), ("full", full, 57)):
        require(receipt["sdkconfig_sha256"] == reference["sdkconfig_sha256"] and
                receipt["units"] == units, "linked name reference context " + name)
        actual = receipt["linked_symbol_names"]
        require(actual["scope"] == "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY" and
                actual["final_link_resolution_verified"] is False and
                actual["sdk_provider_identity_verified"] is False and
                actual["call_graph_verified"] is False and
                actual["physical_operation_authorized"] is False,
                "linked name observation scope " + name)
        require(actual == reference[name], "unreviewed linked name inventory drift " + name)
    return {"scope": reference["scope"], "reference_commit": reference["tested_commit"],
            "reference_run_id": reference["run_id"], "reference_job_id": reference["job_id"],
            "baseline_reference_occurrences": base["linked_symbol_names"]["reference_occurrences"],
            "full_reference_occurrences": full["linked_symbol_names"]["reference_occurrences"],
            "regressions": 0, "final_link_resolution_verified": False,
            "sdk_provider_identity_verified": False, "product_isolation_verified": False}
