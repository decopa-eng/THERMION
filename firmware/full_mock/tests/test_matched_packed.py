"""Matched packed mock receipt tests; all hashes and sizes are synthetic."""
import copy
import unittest
from full_link import compare_matched_packed


class MatchedPackedTests(unittest.TestCase):
    def setUp(self):
        self.base = {"first_party_units": 41, "sdkconfig_sha256": "c"*64, "elf_sha256": "a"*64}
        self.full = {"first_party_units": 57, "sdkconfig_sha256": "c"*64, "elf_sha256": "b"*64}
        self.a = {"profile": 12, "image_bytes": 156288, "elf_sha256": "a"*64,
                  "image_sha256": "d"*64, "segments": 6, "appended_hash_verified": True,
                  "embedded_elf_sha256_verified": True}
        self.b = dict(self.a, elf_sha256="b"*64, image_sha256="e"*64, image_bytes=170096)

    def verify(self):
        return compare_matched_packed(self.base, self.full, self.a, self.b)

    def test_actual_pair_delta(self):
        result = self.verify()
        self.assertEqual(result["delta_bytes"], 13808)
        self.assertFalse(result["partition_capacity_verified"])
        self.assertFalse(result["product_image_measured"])

    def test_smaller_baseline_changes_delta(self):
        self.a["image_bytes"] -= 16
        self.assertEqual(self.verify()["delta_bytes"], 13824)

    def test_growth_cannot_hide_in_other_image(self):
        self.a["image_bytes"] += 1
        self.b["image_bytes"] -= 32
        with self.assertRaisesRegex(ValueError, "matched packed ceiling"):
            self.verify()
        self.a["image_bytes"] -= 32
        self.b["image_bytes"] = 170097
        with self.assertRaisesRegex(ValueError, "matched packed ceiling"):
            self.verify()

    def test_wrong_elf_association(self):
        self.a["elf_sha256"] = self.b["elf_sha256"]
        with self.assertRaisesRegex(ValueError, "matched packed identity"):
            self.verify()

    def test_duplicate_packed_digest(self):
        self.b["image_sha256"] = self.a["image_sha256"]
        with self.assertRaisesRegex(ValueError, "matched packed duplicate"):
            self.verify()

    def test_missing_proof(self):
        self.b["embedded_elf_sha256_verified"] = False
        with self.assertRaisesRegex(ValueError, "matched packed proof"):
            self.verify()

    def test_config_mismatch(self):
        self.full["sdkconfig_sha256"] = "f"*64
        with self.assertRaisesRegex(ValueError, "matched packed context"):
            self.verify()

    def test_bad_metadata(self):
        for key, value in (("image_bytes", True), ("segments", 0), ("profile", False)):
            with self.subTest(key=key):
                good = copy.deepcopy(self.a)
                self.a[key] = value
                with self.assertRaises(ValueError):
                    self.verify()
                self.a = good


if __name__ == "__main__":
    unittest.main()
