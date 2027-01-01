"""Deterministic SPDX 2.3 JSON metadata projection of selected C3 evidence.

Packages describe single observed artifacts (including exact archive member
occurrences); no SPDX File records, file-analysis/verification code, inferred
dependency tree, effective license or claim of a complete SBOM. Comments
retain observation semantics and bind to the authoritative raw inventory.
No network, source-file access, archive extraction or hardware operation.
"""
from collections import defaultdict
from selected_retained_inputs import validate_source_license_observations
from selected_load_preamble import summarize_preamble, DISPOSITIONS
import hashlib
import json
import re

PATH = "selected-build-inputs.spdx.json"
SCOPE = "SPDX_2_3_SELECTED_BUILD_INPUT_METADATA_PARTIAL"
MAX_SBOM = 4 * 1024 * 1024
# Fixed SOURCE_DATE_EPOCH of the selected build, not the actual build date.
CREATED = "2026-12-25T00:00:00Z"
DOC = "SPDXRef-DOCUMENT"
APP = "SPDXRef-SelectedApp"


def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                      allow_nan=False)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def parse_inventory(raw):
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, "duplicate SBOM inventory key")
            result[key] = value
        return result

    def invalid(value):
        raise ValueError("nonfinite SBOM inventory value")

    return json.loads(raw, object_pairs_hook=pairs, parse_constant=invalid)


def digest(value, length=64):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{%d}" % length, value) is not None


def identity(value, *, allow_empty=False):
    require(isinstance(value, dict) and type(value.get("bytes")) is int and
            value["bytes"] >= (0 if allow_empty else 1) and digest(value.get("sha256")) and
            (value["bytes"] != 0 or value["sha256"] == sha(b"")), "invalid SBOM artifact identity")
    return {"bytes": value["bytes"], "sha256": value["sha256"]}


def artifact_id(kind, *key):
    # Structural identity, not basename or hash alone: identical bytes
    # in distinct archive occurrences remain separate metadata elements.
    return "SPDXRef-" + kind + "-" + sha(canonical(key).encode("ascii"))


def package(spdx_id, name, artifact, info, licenses):
    return {"SPDXID": spdx_id, "name": name, "downloadLocation": "NOASSERTION",
            "filesAnalyzed": False, "checksums": [{"algorithm": "SHA256", "checksumValue": artifact["sha256"]}],
            "licenseConcluded": "NOASSERTION", "licenseDeclared": "NOASSERTION",
            "copyrightText": "NOASSERTION", "sourceInfo": canonical(info),
            "licenseComments": canonical(licenses)}


def build_spdx(app, inv, inventory_raw):
    require(type(app) is bytes and bool(app) and type(inventory_raw) is bytes,
            "invalid SBOM input snapshot")
    require(canonical(parse_inventory(inventory_raw)) == canonical(inv),
            "SBOM inventory snapshot mismatch")
    source = inv["source_commit"]
    link = inv["retained_link_evidence"]
    old = inv["sbom_evidence"]
    require(digest(source, 40) and source != "0"*40 and digest(link["elf_sha256"]) and
            digest(inv["link_map_sha256"]) and
            link.get("link_map_sha256") == inv["link_map_sha256"],
            "SBOM source/ELF/map identity")
    require(all(old.get(k) is False for k in
                ("complete_sbom", "license_review_complete", "linked_code_attribution_complete",
                 "toolchain_license_review_complete")), "SBOM evidence scope promotion")
    preamble = None
    schema = inv.get("schema_version")
    require(type(schema) is int and schema in (6, 7), "invalid SBOM inventory schema")
    if schema == 7:
        require("load_preamble" in link, "missing SBOM preamble observations")
        preamble = summarize_preamble(link["load_preamble"], inv, link["retained_inputs"])
    else:
        require("load_preamble" not in link, "legacy SBOM cannot claim preamble observations")
    archives = inv["link_archive_inputs"]
    direct = link["direct_object_evidence"]
    require(not set(archives) & set(direct), "SBOM input identity overlap")
    inputs = {**archives, **direct}
    components = {}
    for comp in old["components"]:
        name = comp["build_input"]
        require(name in inputs and name not in components and comp["identity"] == inputs[name] and
                comp["license_concluded"] == "NOASSERTION", "SBOM component identity or license mismatch")
        components[name] = comp
    require(set(components) == set(inputs), "SBOM component coverage mismatch")
    rows = defaultdict(list)
    seen = set()
    offsets = set()
    for row in link["retained_inputs"]:
        name, member, occ = row["input"], row["member"], row["archive_occurrence"]
        if member is None:
            require(name in direct and occ is None, "SBOM direct object mismatch")
            key = (name, "", 0)
        else:
            require(name in archives and isinstance(member, str) and bool(member) and
                    isinstance(occ, dict) and type(occ.get("occurrence")) is int and occ["occurrence"] > 0 and
                    type(occ.get("payload_offset")) is int and occ["payload_offset"] >= 68 and
                    occ["payload_offset"] + identity(occ)["bytes"] <= identity(archives[name])["bytes"],
                    "SBOM archive occurrence mismatch")
            key = (name, member, occ["occurrence"])
            offset = (name, occ["payload_offset"])
            require(offset not in offsets, "duplicate SBOM archive offset")
            offsets.add(offset)
        require(key not in seen, "duplicate SBOM occurrence")
        seen.add(key)
        rows[name].append((key, row))
    require(set(direct) <= set(rows), "SBOM direct object coverage mismatch")

    source_observations = old["source_license_observations"]
    validate_source_license_observations(source_observations,link["retained_inputs"],inv)
    require(not set(inv["license_file_evidence"]) & set(old["toolchain_license_file_evidence"]),
            "SBOM license evidence namespace overlap")
    license_files = {**inv["license_file_evidence"], **old["toolchain_license_file_evidence"]}
    for name, record in license_files.items():
        identity(record, allow_empty=True)
    app_identity = {"bytes": len(app), "sha256": sha(app)}
    inventory_sha = sha(inventory_raw)

    def source_details(row):
        match = row["compile_match"]
        observed = []
        for candidate in match["candidates"]:
            name = candidate["source"]
            src = identity(inv["compile_input_files"][name], allow_empty=True)
            require(src["sha256"] == candidate["source_sha256"], "SBOM compile source identity mismatch")
            obs = source_observations.get(name)
            # Only a unique exact match warrants associating the observed
            # source header with this occurrence, never an ambiguous match.
            if match["status"] != "UNIQUE_EXACT_COMPILE_OUTPUT_BYTES":
                obs = None
            if obs is not None:
                require(obs["source"] == name and obs["source_sha256"] == src["sha256"],
                        "SBOM source license identity mismatch")
            observed.append({"source": name, "identity": src, "header_observation": obs})
        return {"compile_match": match, "source_provenance": row["source_provenance"],
                "source_observations": observed,
                "allocated_sections": sorted(row["sections"])}

    packages = [package(APP, "THERMION selected C3 app (quarantined evidence)", app_identity,
                        {"scope": SCOPE, "source_commit": source, "app": app_identity,
                         "inventory": {"sha256": inventory_sha, "bytes": len(inventory_raw)},
                         "elf_sha256": link["elf_sha256"], "link_map_sha256": inv["link_map_sha256"],
                         "unresolved_map_rows": link["unresolved_map_rows"],
                         "unresolved_member_count": len(link["unresolved_member_rows"]),
                         "complete_sbom": False, "linked_code_attribution_complete": False,
                         **({"load_preamble": preamble} if preamble is not None else {})},
                        {"scope": "OBSERVED_LICENSE_FILES_AND_SOURCE_HEADERS_NOT_EFFECTIVE_LICENSE",
                         "license_file_identities": license_files,
                         "source_license_observation_count": len(source_observations),
                         "license_review_complete": False})]
    relationships = [{"spdxElementId": DOC, "relationshipType": "DESCRIBES",
                      "relatedSpdxElement": APP}]

    def relate(left, right, comment):
        relationships.append({"spdxElementId": left, "relationshipType": "OTHER",
                              "relatedSpdxElement": right, "comment": comment})

    for name in sorted(inputs):
        component = components[name]
        is_archive = name in archives
        kind = "archive" if is_archive else "direct_object"
        retention = ("MATCHED_ALLOCATED_MAP_MEMBER" if rows[name] else
                     "LOAD_INPUT_RETENTION_UNRESOLVED") if is_archive else "MATCHED_ALLOCATED_MAP_OBJECT"
        members = [{"member": row["member"], "occurrence": row["archive_occurrence"]["occurrence"]}
                   for _, row in rows[name]] if is_archive else []
        require(component["kind"] == kind and component["retention"] == retention and
                sorted(component["retained_members"], key=canonical) == sorted(members, key=canonical),
                "SBOM retained component coverage mismatch")
        aid = artifact_id("Archive" if is_archive else "Object", name)
        art = identity(inputs[name])
        observations = component["license_observations"]
        observed_paths = (observations.get("observed_license_paths", []) +
                          observations.get("observed_sdk_distribution_license_paths", []))
        require(all(path in license_files for path in observed_paths), "SBOM license file identity missing")
        license_info = {"scope": "OBSERVATIONS_ONLY_NOT_EFFECTIVE_LICENSE",
                        "routing": observations,
                        "identities": {path: license_files[path] for path in sorted(set(observed_paths))}}
        info = {"kind": kind, "input": name, "identity": art, "retention": retention,
                "retained_member_count": len(members)}
        if is_archive and preamble is not None:
            observation = link["load_preamble"]["archives"][name]
            info["load_preamble"] = {"disposition": observation["disposition"],
                                     "extraction_observed": observation["extraction"] is not None,
                                     "positive_discard_observed": observation["positive_discard"] is not None,
                                     "member_occurrence_inferred": False}
        if not is_archive:
            info.update(source_details(rows[name][0][1]))
        packages.append(package(aid, name, art, info, license_info))
        relate(APP, aid, "Observed link LOAD archive; not proof of entire archive retention or complete dependencies."
               if is_archive else "Observed allocated-map direct object contribution; not whole-object inclusion.")
        for key, row in sorted(rows[name], key=lambda pair: pair[0]):
            if not is_archive:
                continue
            oid = artifact_id("Member", *key)
            occ = row["archive_occurrence"]
            info = {"kind": "retained_archive_member", "input": name, "member": row["member"],
                    "archive_occurrence": occ, "retention": retention, **source_details(row)}
            packages.append(package(oid, "%s(%s#%d)" % key, identity(occ), info,
                                    {"scope": "SOURCE_HEADER_OBSERVATION_ONLY_NO_LICENSE_CONCLUSION"}))
            relate(aid, oid, "Observed exact archive member occurrence; positive allocated-map evidence, not all members.")
            relate(APP, oid, "Observed positive allocated-map contribution; not a complete dependency or byte inclusion claim.")

    package_ids = [p["SPDXID"] for p in packages]
    require(len(package_ids) == len(set(package_ids)), "duplicate SBOM SPDX identity")
    document = {"spdxVersion": "SPDX-2.3", "dataLicense": "CC0-1.0",
                "SPDXID": DOC, "name": "THERMION selected C3 partial build evidence",
                "creationInfo": {"created": CREATED, "creators": ["Tool: THERMION selected_spdx-1"],
                                 "comment": "Fixed reproducible build epoch, not execution or release date."},
                "comment": "Metadata-only partial link-input evidence; no SPDX File records, complete dependency, "
                           "effective license, authentication, device compatibility or release claim. "
                           "Data license is for document metadata, not the represented artifacts.",
                "packages": packages, "relationships": relationships}
    # Content-bound namespace: any projection change produces a new
    # document identity. No network lookup or publication is implied.
    document["documentNamespace"] = ("https://spdx.org/spdxdocs/thermion-selected-" +
                                     sha(canonical(document).encode("ascii")))
    raw = (canonical(document) + "\n").encode("ascii")
    require(len(raw) <= MAX_SBOM, "SBOM outside policy")
    summary = {"scope": SCOPE, "path": PATH, "bytes": len(raw), "sha256": sha(raw),
               "spdx_version": "SPDX-2.3", "document_namespace": document["documentNamespace"],
               "inventory_sha256": inventory_sha, "app_sha256": app_identity["sha256"],
               "source_commit": source, "elf_sha256": link["elf_sha256"],
               "link_map_sha256": inv["link_map_sha256"], "package_count": len(packages),
               "relationship_count": len(relationships), "archive_input_count": len(archives),
               "retained_archive_member_count": sum(key[2] != 0 for key in seen),
               "retained_direct_object_count": len(direct),
               "source_license_observation_count": len(source_observations),
               "unresolved_archive_retention_count": sum(not rows[name] for name in archives),
               "files_analyzed": False, "complete_sbom": False, "license_review_complete": False,
               "linked_code_attribution_complete": False, "artifact_uploaded": False,
               "release_authorized": False}
    if preamble is not None:
        summary["load_preamble_observations_sha256"] = preamble["observations_sha256"]
        summary["unresolved_archive_with_preamble_observation_count"] = preamble["disposition_counts"][DISPOSITIONS[1]]
    return raw, summary


def validate_spdx(raw, app, inv, inventory_raw, binding):
    expected, summary = build_spdx(app, inv, inventory_raw)
    require(type(raw) is bytes and raw == expected, "SBOM exact projection mismatch")
    require(canonical(binding) == canonical(summary), "SBOM manifest binding mismatch")
    return summary
