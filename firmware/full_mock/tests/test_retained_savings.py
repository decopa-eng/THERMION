"""Synthetic retained-resource savings tests, not runtime measurements."""
import unittest
from full_link import compare_rev206_savings


class RetainedSavingsTests(unittest.TestCase):
    def setUp(self):
        def link(total, text):
            return {"resources": {"allocated_file_backed_section_bytes": total,
                    "sections": [{"name": ".flash.text", "bytes": text,
                                  "allocated": True, "nobits": False}]}}
        self.base = link(155048, 90518)
        self.full = link(169014, 104324)
        self.pair = {"baseline": {"image_bytes": 156128}, "full": {"image_bytes": 169936}}

    def verify(self):
        return compare_rev206_savings(self.base, self.full, self.pair)

    def test_equal_limits(self):
        self.assertEqual(self.verify()["metrics_checked"], 6)

    def test_further_savings(self):
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 2
        self.full["resources"]["sections"][0]["bytes"] -= 2
        self.pair["full"]["image_bytes"] -= 16
        self.assertEqual(self.verify()["observed"]["full"]["packed"], 169920)

    def test_each_ceiling_rejects_growth(self):
        for name, link in (("baseline", self.base), ("full", self.full)):
            for key, owner, field in (
                ("file_backed", link["resources"], "allocated_file_backed_section_bytes"),
                ("flash_text", link["resources"]["sections"][0], "bytes"),
                ("packed", self.pair[name], "image_bytes"),
            ):
                with self.subTest(name=name, key=key):
                    owner[field] += 1
                    with self.assertRaisesRegex(ValueError, "growth " + name + " " + key):
                        self.verify()
                    owner[field] -= 1

    def test_previous_accepted_limits_no_longer_admitted(self):
        # Each formerly accepted Rev208 ceiling is now too high.
        for name, link in (("baseline", self.base), ("full", self.full)):
            for key, owner, field in (
                ("file_backed", link["resources"], "allocated_file_backed_section_bytes"),
                ("flash_text", link["resources"]["sections"][0], "bytes"),
                ("packed", self.pair[name], "image_bytes"),
            ):
                with self.subTest(name=name, key=key):
                    delta = 16 if key == "packed" else 14
                    owner[field] += delta
                    with self.assertRaisesRegex(ValueError, "growth " + name + " " + key):
                        self.verify()
                    owner[field] -= delta

    def test_latest_reference_identity(self):
        result = self.verify()
        self.assertEqual(result["reference_commit"], "c847df8037af37a8cba01f06913546d5ebfaf310")
        self.assertEqual(result["reference_run_id"], 51887817507)
        self.assertEqual(result["reference_job_id"], 160421976030)
        self.assertEqual(result["prior_reference_commit"], "34527e3bb092d4123b027cc2af41f3c863833df8")

    def test_growth_not_hidden_by_aggregate_saving(self):
        self.full["resources"]["allocated_file_backed_section_bytes"] -= 16
        self.full["resources"]["sections"][0]["bytes"] += 2
        with self.assertRaisesRegex(ValueError, "growth full flash_text"):
            self.verify()

    def test_duplicate_text_section(self):
        self.base["resources"]["sections"].append(dict(self.base["resources"]["sections"][0]))
        with self.assertRaisesRegex(ValueError, "flash text inventory"):
            self.verify()

    def test_boolean_size(self):
        self.pair["baseline"]["image_bytes"] = True
        with self.assertRaisesRegex(ValueError, "growth baseline packed"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
