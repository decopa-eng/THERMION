"""Synthetic retained-resource savings tests, not runtime measurements."""
import unittest
from full_link import compare_rev206_savings, compare_websocket_object_savings


class RetainedSavingsTests(unittest.TestCase):
    def setUp(self):
        def link(total, text):
            return {"resources": {"allocated_file_backed_section_bytes": total,
                    "sections": [{"name": ".flash.text", "bytes": text,
                                  "allocated": True, "nobits": False}]}}
        self.base = link(154988, 90458)
        self.full = link(168954, 104264)
        self.pair = {"baseline": {"image_bytes": 156064}, "full": {"image_bytes": 169872}}

    def verify(self):
        return compare_rev206_savings(self.base, self.full, self.pair)

    def test_equal_limits(self):
        self.assertEqual(self.verify()["metrics_checked"], 6)

    def test_further_savings(self):
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 2
        self.full["resources"]["sections"][0]["bytes"] -= 2
        self.pair["full"]["image_bytes"] -= 16
        self.assertEqual(self.verify()["observed"]["full"]["packed"], 169856)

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
        # Every Rev246 ceiling is now too high.
        for name, link in (("baseline", self.base), ("full", self.full)):
            for key, owner, field in (
                ("file_backed", link["resources"], "allocated_file_backed_section_bytes"),
                ("flash_text", link["resources"]["sections"][0], "bytes"),
                ("packed", self.pair[name], "image_bytes"),
            ):
                with self.subTest(name=name, key=key):
                    delta = 32 if key == "packed" else 22
                    owner[field] += delta
                    with self.assertRaisesRegex(ValueError, "growth " + name + " " + key):
                        self.verify()
                    owner[field] -= delta

    def test_latest_reference_identity(self):
        result = self.verify()
        self.assertEqual(result["reference_commit"], "2766507e308ad1798d9b520b1990e7df622d302c")
        self.assertEqual(result["reference_run_id"], 51981745893)
        self.assertEqual(result["reference_job_id"], 160719573133)
        self.assertEqual(result["prior_reference_commit"], "163d8ed8d6dc87e5e4bccea7e672e9039cfde6df")

    def test_full_packed_alignment_does_not_relax_elf(self):
        self.assertEqual(self.verify()["observed"]["full"]["packed"], 169872)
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
                self.full["resources"]["sections"][0]["bytes"] = 104268
                with self.assertRaises(ValueError) as err:
                    self.verify()
                self.assertEqual(str(err.exception),
                    "Rev206 retained saving growth baseline file_backed (invalid positive integer measurement); "
                    "growth full flash_text (observed=104268 B, limit=104264 B, delta=+4 B)")

    def test_duplicate_text_section(self):
        self.base["resources"]["sections"].append(dict(self.base["resources"]["sections"][0]))
        with self.assertRaisesRegex(ValueError, "flash text inventory"):
            self.verify()

    def test_boolean_size(self):
        self.pair["baseline"]["image_bytes"] = True
        with self.assertRaisesRegex(ValueError, "growth baseline packed"):
            self.verify()


class WebSocketObjectSavingsTests(unittest.TestCase):
    def setUp(self):
        self.path = "network_mock/components/thm_websocket/mock_websocket.cpp"
        def receipt():
            return {"objects": {self.path: {"text": 1978, "data": 0,
                    "bss": 0, "maximum_frame_bytes": 96}}}
        self.base, self.full = receipt(), receipt()

    def test_exact_and_lower_owner_limits(self):
        self.assertEqual(compare_websocket_object_savings(self.base, self.full)["regressions"], 0)
        self.full["objects"][self.path]["text"] -= 2
        self.assertEqual(compare_websocket_object_savings(self.base, self.full)["observed"]["full"]["text"], 1976)

    def test_each_owner_growth_rejected(self):
        for name, receipt in (("baseline", self.base), ("full", self.full)):
            for key, value in tuple(receipt["objects"][self.path].items()):
                with self.subTest(name=name, key=key):
                    receipt["objects"][self.path][key] = value + 1
                    with self.assertRaisesRegex(ValueError, "owner growth " + name + " " + key):
                        compare_websocket_object_savings(self.base, self.full)
                    receipt["objects"][self.path][key] = value

    def test_missing_or_invalid_owner_measurement(self):
        for value in (False, -1, 0, 1.0, None):
            with self.subTest(value=value):
                self.base["objects"][self.path]["text"] = value
                with self.assertRaisesRegex(ValueError, "owner growth baseline text"):
                    compare_websocket_object_savings(self.base, self.full)
        self.base["objects"].clear()
        with self.assertRaisesRegex(ValueError, "owner missing baseline"):
            compare_websocket_object_savings(self.base, self.full)


if __name__ == "__main__":
    unittest.main()
