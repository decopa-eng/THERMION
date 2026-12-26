"""Synthetic retained-resource savings tests, not runtime measurements."""
import unittest
from full_link import compare_rev206_savings


class RetainedSavingsTests(unittest.TestCase):
    def setUp(self):
        def link(total, text):
            return {"resources": {"allocated_file_backed_section_bytes": total,
                    "sections": [{"name": ".flash.text", "bytes": text,
                                  "allocated": True, "nobits": False}]}}
        self.base = link(155030, 90500)
        self.full = link(168996, 104306)
        self.pair = {"baseline": {"image_bytes": 156112}, "full": {"image_bytes": 169920}}

    def verify(self):
        return compare_rev206_savings(self.base, self.full, self.pair)

    def test_equal_limits(self):
        self.assertEqual(self.verify()["metrics_checked"], 6)

    def test_further_savings(self):
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 2
        self.full["resources"]["sections"][0]["bytes"] -= 2
        self.pair["full"]["image_bytes"] -= 16
        self.assertEqual(self.verify()["observed"]["full"]["packed"], 169904)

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
        # Five Rev215 ceilings are now too high; full BIN is unchanged.
        for name, link in (("baseline", self.base), ("full", self.full)):
            for key, owner, field in (
                ("file_backed", link["resources"], "allocated_file_backed_section_bytes"),
                ("flash_text", link["resources"]["sections"][0], "bytes"),
                ("packed", self.pair[name], "image_bytes"),
            ):
                with self.subTest(name=name, key=key):
                    if name == "full" and key == "packed":
                        self.assertEqual(owner[field], 169920)
                        self.verify()
                        continue
                    delta = 16 if key == "packed" else 10
                    owner[field] += delta
                    with self.assertRaisesRegex(ValueError, "growth " + name + " " + key):
                        self.verify()
                    owner[field] -= delta

    def test_latest_reference_identity(self):
        result = self.verify()
        self.assertEqual(result["reference_commit"], "55d07aed6b3ad55bf546e4440f82744d0541e73f")
        self.assertEqual(result["reference_run_id"], 51954214181)
        self.assertEqual(result["reference_job_id"], 160632750719)
        self.assertEqual(result["prior_reference_commit"], "1e2f70c0d5de3b98e9f395246ed5393c07e7df54")

    def test_full_packed_alignment_does_not_relax_elf(self):
        self.assertEqual(self.verify()["observed"]["full"]["packed"], 169920)
        self.full["resources"]["allocated_file_backed_section_bytes"] += 10
        with self.assertRaisesRegex(ValueError, "growth full file_backed"):
            self.verify()

    def test_growth_not_hidden_by_aggregate_saving(self):
        self.full["resources"]["allocated_file_backed_section_bytes"] -= 16
        self.full["resources"]["sections"][0]["bytes"] += 2
        with self.assertRaisesRegex(ValueError, "growth full flash_text"):
            self.verify()

    def test_all_growth_details_reported_together(self):
        expected = []
        for name, link in (("baseline", self.base), ("full", self.full)):
            for delta, (key, owner, field) in enumerate((
                ("file_backed", link["resources"], "allocated_file_backed_section_bytes"),
                ("flash_text", link["resources"]["sections"][0], "bytes"),
                ("packed", self.pair[name], "image_bytes"),
            ), 1):
                limit = owner[field]
                owner[field] += delta
                expected.append(f"growth {name} {key} (observed={limit+delta} B, limit={limit} B, delta=+{delta} B)")
        with self.assertRaises(ValueError) as err:
            self.verify()
        self.assertEqual(str(err.exception), "Rev206 retained saving " + "; ".join(expected))

    def test_invalid_measurements_do_not_hide_other_growth(self):
        for value in (True, False, 0, -1, 1.0, "invalid", None):
            with self.subTest(value=value):
                self.base["resources"]["allocated_file_backed_section_bytes"] = value
                self.full["resources"]["sections"][0]["bytes"] = 104310
                with self.assertRaises(ValueError) as err:
                    self.verify()
                self.assertEqual(str(err.exception),
                    "Rev206 retained saving growth baseline file_backed (invalid positive integer measurement); "
                    "growth full flash_text (observed=104310 B, limit=104306 B, delta=+4 B)")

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
