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
    for consumer, row in sorted(inventory.items()):
        for name, kind in sorted(row["symbols"].items()):
            if kind != "U":
                continue
            candidates = strong.get(name, set())
            alternatives = other.get(name, set())
            if len(candidates) == 1 and not alternatives:
                provider = next(iter(candidates))
                if consumer == provider:
                    same_source += 1
                else:
                    edges.setdefault((consumer, provider), []).append(name)
            elif candidates or alternatives:
                ambiguous += 1
            else:
                unresolved += 1
    resolved = sum(len(names) for names in edges.values())
    require(resolved + unresolved + ambiguous + same_source ==
            sum(row["strong_undefined"] for row in units.values()), "symbol reference accounting")
    return {"scope": "RELOCATABLE_OBJECT_UNIQUE_STRONG_FIRST_PARTY_CANDIDATES_ONLY",
            "units": units, "unit_count": len(units),
            "candidate_edges": [{"consumer": a, "provider": b, "symbols": names}
                                for (a, b), names in sorted(edges.items())],
            "cross_object_candidate_references": resolved,
            "same_object_candidate_references": same_source,
            "ambiguous_or_other_first_party_references": ambiguous,
            "no_first_party_candidate_references": unresolved,
            "weak_undefined_references": sum(row["weak_undefined"] for row in units.values()),
            "final_link_resolution_verified": False, "call_graph_verified": False,
            "sdk_provider_identity_verified": False, "runtime_measured": False,
            "physical_operation_authorized": False}
