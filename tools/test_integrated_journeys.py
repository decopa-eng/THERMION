"""Test S17 intake against historical exact evidence (not a new runtime run)."""
import copy
import json
import unittest
from check_integrated_journeys import (
    MATRIX, read, validate_matrix, validate_lane, strict_json,
)

BASE = "spec/review/CANDIDATE-PRODUCT-PROPOSED-COMPOSITION-REV735-VERIFIED.json"


class TestJourneys(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.matrix = read(MATRIX)
        r = read(BASE)
        cls.source = r["tested_commit"]
        cls.asset_sha = r["linux_runtime"]["browser"]["asset_sha256"]
        cls.logs = {
            "sdk": r["linux_runtime"]["markers"],
            "native": r["native"]["jobs"][0]["markers"],
            "target": ["THERMION_OFFLINE_RECOVERY_PREREQUISITES 4/4 PASS"] + [
                prefix + " " + json.dumps(r["target"][key]) for prefix, key in (
                    ("THERMION_SELECTED_RUNTIME_LINK", "selected_runtime"),
                    ("THERMION_SELECTED_QUARANTINE_PACKAGE", "quarantine_package"),
                    ("THERMION_SELECTED_CLEAN_REPRODUCIBILITY", "clean_reproducibility"),
                    ("THERMION_SELECTED_BUILD_DRIVER", "build_driver"),
                    ("THERMION_SELECTED_OBSERVED_LICENSE_NOTICES", "observed_license_notices"),
                )
            ],
        }

    def test_historical_evidence_intake(self):
        validate_matrix(self.matrix)
        result = [j for lane, lines in self.logs.items()
                  for j in validate_lane(self.matrix, lane, lines, self.source, asset_sha=self.asset_sha)]
        self.assertEqual(sorted(result), [f"UJ-{n:02}" for n in range(1, 12)])

    def test_matrix_refusals(self):
        for change in (
            lambda m: m["journeys"].pop(),
            lambda m: m["journeys"][0].update(actual_product="PASS"),
            lambda m: m["journeys"][0]["criteria"].pop(),
            lambda m: m["journeys"][0]["packet_requirement_ids"].clear(),
            lambda m: m["workflow_trace"].pop(),
            lambda m: m["source_inputs"].clear(),
            lambda m: m.update(product_acceptance=True),
        ):
            with self.subTest(change=change):
                matrix = copy.deepcopy(self.matrix)
                change(matrix)
                with self.assertRaises(ValueError):
                    validate_matrix(matrix)

    def test_missing_or_duplicate_witness(self):
        for row in self.matrix["journeys"]:
            lane = row["lane"]
            marker = row["required_markers"][0]
            original = self.logs[lane]
            for lines in ([x for x in original if x != marker], original + [marker]):
                with self.subTest(journey=row["id"]):
                    with self.assertRaises(ValueError):
                        validate_lane(self.matrix, lane, lines, self.source, asset_sha=self.asset_sha)

    def test_false_authority_and_mismatched_identity(self):
        for lane, prefix, key, value in (
            ("sdk", "THERMION_PRODUCT_WIFI_EVIDENCE ", "radio_activated", True),
            ("sdk", "THERMION_BROWSER_STATUS_EVIDENCE ", "asset_sha256", "0" * 64),
            ("sdk", "THERMION_PRODUCT_PREFERENCES_EVIDENCE ", "device_write", True),
            ("target", "THERMION_SELECTED_QUARANTINE_PACKAGE ", "source_commit", "0" * 40),
            ("target", "THERMION_SELECTED_BUILD_DRIVER ", "release_authorized", True),
            ("target", "THERMION_SELECTED_RUNTIME_LINK ", "runtime_executed", True),
        ):
            with self.subTest(field=key):
                lines = []
                for line in self.logs[lane]:
                    if line.startswith(prefix):
                        row = strict_json(line[len(prefix):])
                        row[key] = value
                        line = prefix + json.dumps(row)
                    lines.append(line)
                with self.assertRaises(ValueError):
                    validate_lane(self.matrix, lane, lines, self.source, asset_sha=self.asset_sha)

    def test_duplicate_json_fields(self):
        with self.assertRaises(ValueError):
            strict_json('{"scope":"fixture","scope":"product"}')


if __name__ == "__main__":
    unittest.main(verbosity=2)
