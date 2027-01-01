"""Offline SPDX evidence projection regressions; no release/license acceptance."""
import copy
import hashlib
import json
import unittest

from selected_retained_inputs import classify_provenance, sbom_evidence
from selected_spdx import build_spdx, validate_spdx


def identity(raw):
    return {"bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest()}


def encode(value):
    return (json.dumps(value, sort_keys=True, separators=(",", ":")) + "\n").encode("utf-8")


def fixture():
    # Two indistinguishable payload bytes at different real archive
    # occurrences must not be folded together by basename or SHA alone.
    loaded = "build/esp-idf/a/liba.a"
    unresolved = "toolchain/lib/libunused.a"
    direct = "build/direct.o"
    source = "sdk/components/a/a.c"
    source_identity = identity(b"/* SPDX-License-Identifier: MIT */\n")
    source_tag = {
        "source": source, "source_sha256": source_identity["sha256"],
        "scope": "EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY",
        "observed_spdx_identifiers": ["MIT"],
    }
    inv = {
        "schema_version": 6,
        "scope": "SELECTED_BUILD_INPUT_INVENTORY_NOT_LINKED_CODE_OR_LICENSE_ACCEPTANCE",
        "source_commit": "1" * 40,
        "link_map_sha256": "2" * 64,
        "compile_commands_sha256": "3" * 64,
        "compile_input_files": {source: source_identity},
        "sdk_component_dispositions": {"a": {
            "compile_units": 1, "component_license_files": 1,
            "license_review_complete": False,
        }},
        "license_file_evidence": {
            "sdk/components/a/LICENSE": identity(b"component license observation"),
            "sdk/LICENSE": identity(b"distribution license observation"),
        },
        "link_archive_inputs": {
            loaded: identity(b"a" * 512),
            unresolved: identity(b"b" * 512),
        },
        "complete_sbom": False, "license_review_complete": False,
        "linked_code_attribution_complete": False,
        "toolchain_license_review_complete": False, "artifact_uploaded": False,
        "runtime_executed": False, "write_authorized": False,
        "release_authorized": False,
    }
    member_identity = identity(b"same exact object payload")
    def member(ordinal, offset, begin):
        return {
            "input": loaded, "member": "same.o",
            "archive_occurrence": {**member_identity, "occurrence": ordinal, "payload_offset": offset},
            "compile_match": {
                "status": "UNIQUE_EXACT_COMPILE_OUTPUT_BYTES", "candidates": [{
                    "source": source, "object": "build/a.o",
                    "source_sha256": source_identity["sha256"],
                }],
            },
            "sections": {".flash.text": {
                "map_rows": 1, "map_row_bytes": 4, "union_bytes": 4,
                "map_spans": [[begin, begin + 4]],
            }},
        }
    rows = [
        {"input": direct, "member": None, "archive_occurrence": None,
         "compile_match": {"status": "NO_EXACT_COMPILE_OUTPUT", "candidates": []},
         "sections": {".flash.text": {
             "map_rows": 1, "map_row_bytes": 4, "union_bytes": 4,
             "map_spans": [[0x42000008, 0x4200000c]],
         }}},
        member(1, 100, 0x42000000),
        member(2, 200, 0x42000004),
    ]
    for row in rows:
        row["source_provenance"] = classify_provenance(row, inv)
    link = {
        "scope": "SELECTED_ELF_ALLOCATED_MAP_INPUT_ATTRIBUTION_PARTIAL",
        "elf_sha256": "4" * 64, "link_map_sha256": inv["link_map_sha256"],
        "retained_inputs": rows, "direct_object_evidence": {direct: identity(b"direct object")},
        "unresolved_map_rows": {"unresolved_input_path": 1},
        "unresolved_member_rows": [],
        "allocated_sections": {".flash.text": {
            "address": 0x42000000, "elf_bytes": 16, "attributed_union_bytes": 12,
            "unattributed_bytes": 4, "unattributed_spans": [[0x4200000c, 0x42000010]],
        }},
        "historical_name_ambiguous_or_missing_rows": 0, "resolved_duplicate_rows": [],
        "compile_output_unavailable_count": 0,
        "source_provenance_scope": "EXACT_ARCHIVE_DISTRIBUTION_OR_COMPILE_BYTES_NOT_BUILD_OR_LICENSE_CONCLUSION",
        "coverage_scope": "ELF_ALLOC_SECTION_ADDRESS_UNIONS_NOT_FLASH_OR_RUNTIME_BYTES",
        "linked_code_attribution_complete": False,
    }
    inv["retained_link_evidence"] = link
    inv["sbom_evidence"] = sbom_evidence(
        link, inv, {"toolchain/share/licenses/gcc/COPYING": identity(b"toolchain notice")},
        {source: source_tag},
    )
    return inv


class SelectedSpdxTests(unittest.TestCase):
    def setUp(self):
        self.app = b"synthetic app identity only"
        self.inv = fixture()
        self.inventory_raw = encode(self.inv)
        self.raw, self.summary = build_spdx(self.app, self.inv, self.inventory_raw)
        self.doc = json.loads(self.raw)
        self.assertEqual(encode(self.doc), self.raw)

    def test_preamble_projection_preserves_unresolved_retention(self):
        from test_selected_load_preamble import synthetic_preamble_fixture
        summary=synthetic_preamble_fixture(self.inv)
        raw,binding=build_spdx(self.app,self.inv,encode(self.inv))
        self.assertEqual(binding["load_preamble_observations_sha256"],summary["observations_sha256"])
        self.assertEqual(binding["unresolved_archive_with_preamble_observation_count"],1)
        self.assertEqual(binding["unresolved_archive_retention_count"],1)
        self.assertEqual(binding["package_count"],self.summary["package_count"])
        self.assertEqual(binding["relationship_count"],self.summary["relationship_count"])
        package=next(p for p in json.loads(raw)["packages"] if p["name"]=="toolchain/lib/libunused.a")
        info=json.loads(package["sourceInfo"])
        self.assertEqual(info["retention"],"LOAD_INPUT_RETENTION_UNRESOLVED")
        self.assertTrue(info["load_preamble"]["extraction_observed"])
        self.assertFalse(info["load_preamble"]["member_occurrence_inferred"])
        self.assertEqual(package["licenseConcluded"],"NOASSERTION")

    def test_preamble_projection_requires_schema_and_observations(self):
        from test_selected_load_preamble import synthetic_preamble_fixture
        self.inv["schema_version"]=7
        with self.assertRaisesRegex(ValueError,"missing SBOM preamble"):
            build_spdx(self.app,self.inv,encode(self.inv))
        synthetic_preamble_fixture(self.inv)
        self.inv["schema_version"]=6
        with self.assertRaisesRegex(ValueError,"legacy SBOM"):
            build_spdx(self.app,self.inv,encode(self.inv))

    def test_preamble_projection_refuses_promoted_rebound_inventory(self):
        from test_selected_load_preamble import synthetic_preamble_fixture
        from selected_load_preamble import DISPOSITIONS
        synthetic_preamble_fixture(self.inv)
        self.inv["retained_link_evidence"]["load_preamble"]["archives"]["toolchain/lib/libunused.a"]["disposition"]=DISPOSITIONS[0]
        with self.assertRaisesRegex(ValueError,"retention disposition promotion"):
            build_spdx(self.app,self.inv,encode(self.inv))

    def assert_refused(self, doc):
        # Update the derived ZIP/manifest-level digest and counts to mimic an
        # attacker who can refresh those self-reported identities. Exact
        # re-projection against the independently validated input still fails.
        del doc["documentNamespace"]
        doc["documentNamespace"] = ("https://spdx.org/spdxdocs/thermion-selected-" +
                                    hashlib.sha256(encode(doc).rstrip(b"\n")).hexdigest())
        raw = encode(doc)
        binding = {**self.summary, **identity(raw),
                   "document_namespace": doc["documentNamespace"],
                   "package_count": len(doc["packages"]),
                   "relationship_count": len(doc["relationships"])}
        with self.assertRaisesRegex(ValueError, "SBOM exact projection mismatch"):
            validate_spdx(raw, self.app, self.inv, self.inventory_raw, binding)

    def test_roundtrip_and_scoped_summary(self):
        self.assertEqual(validate_spdx(self.raw, self.app, self.inv,
                                       self.inventory_raw, self.summary), self.summary)
        self.assertEqual(self.summary["sha256"], identity(self.raw)["sha256"])
        self.assertEqual(self.summary["bytes"], len(self.raw))
        self.assertEqual(self.summary["package_count"], 6)
        self.assertEqual(self.summary["relationship_count"], len(self.doc["relationships"]))
        self.assertEqual(self.summary["archive_input_count"], 2)
        self.assertEqual(self.summary["retained_archive_member_count"], 2)
        self.assertEqual(self.summary["retained_direct_object_count"], 1)
        for key in ("complete_sbom", "license_review_complete", "linked_code_attribution_complete"):
            self.assertIs(self.summary[key], False)

    def test_exact_repeat_bytes(self):
        self.assertEqual(build_spdx(self.app, copy.deepcopy(self.inv), self.inventory_raw),
                         (self.raw, self.summary))
        self.assertEqual(build_spdx(self.app, dict(reversed(list(self.inv.items()))), self.inventory_raw),
                         (self.raw, self.summary))

    def test_spdx_document_package_and_relationship_shapes(self):
        self.assertEqual(self.doc["spdxVersion"], "SPDX-2.3")
        self.assertEqual(self.doc["dataLicense"], "CC0-1.0")
        self.assertEqual(self.doc["SPDXID"], "SPDXRef-DOCUMENT")
        self.assertTrue(self.doc["documentNamespace"])
        packages = self.doc["packages"]
        self.assertFalse(self.doc.get("files", []))
        ids = {p["SPDXID"] for p in packages}
        self.assertEqual(len(ids), len(packages))
        self.assertTrue(all(p["SPDXID"].startswith("SPDXRef-") for p in packages))
        for p in packages:
            for key in ("licenseDeclared", "licenseConcluded", "copyrightText", "downloadLocation"):
                self.assertEqual(p[key], "NOASSERTION")
            self.assertIs(p["filesAnalyzed"], False)
            self.assertEqual(len(p["checksums"]), 1)
            ck = p["checksums"][0]
            self.assertEqual(ck["algorithm"], "SHA256")
            self.assertRegex(ck["checksumValue"], r"^[0-9a-f]{64}$")
        root_ids = ids | {"SPDXRef-DOCUMENT"}
        relationships = self.doc["relationships"]
        self.assertTrue(all(r["spdxElementId"] in root_ids and r["relatedSpdxElement"] in root_ids
                            for r in relationships))
        described = [r for r in relationships if r["relationshipType"] == "DESCRIBES"]
        self.assertEqual(len(described), 1)
        self.assertEqual(described[0]["spdxElementId"], "SPDXRef-DOCUMENT")
        app = next(p for p in packages if p["SPDXID"] == described[0]["relatedSpdxElement"])
        self.assertEqual(app["checksums"][0]["checksumValue"], identity(self.app)["sha256"])
        self.assertTrue(all(r["relationshipType"] in {"DESCRIBES", "OTHER"}
                            for r in relationships))

    def test_identical_payload_distinct_occurrence(self):
        member_sha = self.inv["retained_link_evidence"]["retained_inputs"][1]["archive_occurrence"]["sha256"]
        occurrences = [p for p in self.doc["packages"]
                       if p["checksums"][0]["checksumValue"] == member_sha]
        self.assertEqual(len(occurrences), 2)
        self.assertNotEqual(occurrences[0]["SPDXID"], occurrences[1]["SPDXID"])

    def test_unresolved_loaded_archive_kept(self):
        missing_sha = self.inv["link_archive_inputs"]["toolchain/lib/libunused.a"]["sha256"]
        unresolved = [p for p in self.doc["packages"]
                      if p["checksums"][0]["checksumValue"] == missing_sha]
        self.assertEqual(len(unresolved), 1)
        self.assertIn("LOAD_INPUT_RETENTION_UNRESOLVED", json.dumps(unresolved[0]))

    def test_source_observation_is_not_effective_license(self):
        # MIT is an actual synthetic source-header observation; it has not
        # been accepted or converted into any package license conclusion.
        serialized = json.dumps(self.doc)
        self.assertIn("EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY", serialized)
        self.assertIn("MIT", serialized)
        self.assertIn("sdk/components/a/LICENSE", serialized)
        for p in self.doc["packages"]:
            self.assertEqual(p["licenseDeclared"], "NOASSERTION")
            self.assertEqual(p["licenseConcluded"], "NOASSERTION")

    def test_refuse_missing_unresolved_archive_even_rebound(self):
        missing_sha = self.inv["link_archive_inputs"]["toolchain/lib/libunused.a"]["sha256"]
        remove = next(p["SPDXID"] for p in self.doc["packages"]
                      if p["checksums"][0]["checksumValue"] == missing_sha)
        self.doc["packages"] = [p for p in self.doc["packages"] if p["SPDXID"] != remove]
        self.doc["relationships"] = [r for r in self.doc["relationships"]
                                     if r["spdxElementId"] != remove and r["relatedSpdxElement"] != remove]
        self.assert_refused(self.doc)
        inv = copy.deepcopy(self.inv)
        inv["sbom_evidence"]["components"] = [
            c for c in inv["sbom_evidence"]["components"] if c["build_input"] != "toolchain/lib/libunused.a"
        ]
        with self.assertRaisesRegex(ValueError, "SBOM component coverage mismatch"):
            build_spdx(self.app, inv, encode(inv))

    def test_refuse_duplicate_occurrence_even_rebound(self):
        member_sha = self.inv["retained_link_evidence"]["retained_inputs"][1]["archive_occurrence"]["sha256"]
        member = next(p for p in self.doc["packages"] if p["checksums"][0]["checksumValue"] == member_sha)
        self.doc["packages"].append(copy.deepcopy(member))
        self.assert_refused(self.doc)
        inv = copy.deepcopy(self.inv)
        rows = inv["retained_link_evidence"]["retained_inputs"]
        rows.append(copy.deepcopy(rows[1]))
        with self.assertRaisesRegex(ValueError, "duplicate SBOM archive offset"):
            build_spdx(self.app, inv, encode(inv))

    def test_refuse_checksum_drift_even_rebound(self):
        self.doc["packages"][0]["checksums"][0]["checksumValue"] = "e" * 64
        self.assert_refused(self.doc)

    def test_refuse_license_promotion_even_rebound(self):
        self.doc["packages"][0]["licenseConcluded"] = "MIT"
        self.doc["packages"][0]["licenseDeclared"] = "MIT"
        self.assert_refused(self.doc)

    def test_refuse_relationship_drift_even_rebound(self):
        row = next(r for r in self.doc["relationships"] if r["relationshipType"] == "OTHER")
        row["relationshipType"] = "CONTAINS"
        self.assert_refused(self.doc)

    def test_refuse_forged_scope_binding(self):
        binding = {**self.summary, "complete_sbom": True}
        with self.assertRaises(ValueError):
            validate_spdx(self.raw, self.app, self.inv, self.inventory_raw, binding)

    def test_refuse_missing_partial_scope(self):
        inv = copy.deepcopy(self.inv)
        del inv["sbom_evidence"]["complete_sbom"]
        with self.assertRaisesRegex(ValueError, "SBOM evidence scope promotion"):
            build_spdx(self.app, inv, encode(inv))

    def test_refuse_missing_map_identity(self):
        inv = copy.deepcopy(self.inv)
        del inv["retained_link_evidence"]["link_map_sha256"]
        with self.assertRaisesRegex(ValueError, "SBOM source/ELF/map identity"):
            build_spdx(self.app, inv, encode(inv))

    def test_refuse_missing_exact_source_observation(self):
        inv = copy.deepcopy(self.inv)
        inv["sbom_evidence"]["source_license_observations"] = {}
        with self.assertRaisesRegex(ValueError, "source license observation coverage mismatch"):
            build_spdx(self.app, inv, encode(inv))

    def test_refuse_app_identity_drift(self):
        with self.assertRaises(ValueError):
            validate_spdx(self.raw, self.app + b"changed", self.inv, self.inventory_raw, self.summary)

    def test_refuse_source_identity_drift(self):
        inv = copy.deepcopy(self.inv)
        inv["source_commit"] = "7" * 40
        with self.assertRaises(ValueError):
            validate_spdx(self.raw, self.app, inv, encode(inv), self.summary)

    def test_refuse_exact_inventory_bytes_drift(self):
        # JSON semantics unchanged, bytes are not exact.
        with self.assertRaises(ValueError):
            validate_spdx(self.raw, self.app, self.inv, self.inventory_raw + b"\n", self.summary)


if __name__ == "__main__":
    unittest.main()
