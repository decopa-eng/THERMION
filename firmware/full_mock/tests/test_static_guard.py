"""Synthetic guard mutation tests, not target or product measurements."""
import copy
import json
import unittest

from full_link import ROOT, compare_baseline_static, compare_static


class StaticGuardTests(unittest.TestCase):
    def setUp(self):
        ref = json.loads((ROOT / "static-baseline-rev160.json").read_text())
        sections = [dict(r, allocated=True) for r in ref["sections"]]
        next(r for r in sections if r["name"] == ".flash.text")["bytes"] -= 86
        shared = json.loads((ROOT / "shared-frames-rev180.json").read_text())
        frames = {k: {"rows": copy.deepcopy(v)} for k, v in ref["frames"].items()}
        frames.update({k: {"rows": copy.deepcopy(v)} for k, v in shared["frames"].items()})
        next(r for r in frames["printer_mock/bambu_mapping.cpp"]["rows"]
             if "::BambuObserver::apply(" in r["function"])["bytes"] = 192
        next(r for r in frames["printer_mock/moonraker_mapping.cpp"]["rows"]
             if "::map_moonraker(" in r["function"])["bytes"] = 80
        self.full = {
            "sdkconfig_sha256": ref["config_sha256"],
            "resources": {"sections": sections, "allocated_file_backed_section_bytes": 169178},
            "all_first_party_frames": frames,
        }
        self.layout = {"combined": {"shared_dram_alias_bytes": 31744}}

    def verify(self):
        return compare_static(self.full, self.layout)

    def section(self, name):
        return next(r for r in self.full["resources"]["sections"] if r["name"] == name)

    def test_valid(self):
        result = self.verify()
        self.assertEqual(result["regressions"], 0)
        self.assertEqual(result["extension_function_limits"], 109)
        self.assertEqual(result["shared_function_limits"], 234)
        self.assertEqual(result["total_function_limits"], 343)
        self.assertEqual(result["section_limits"], 12)

    def test_duplicate_section(self):
        self.full["resources"]["sections"].insert(0, dict(self.section(".flash.text"), bytes=999999))
        with self.assertRaisesRegex(ValueError, "section inventory drift"):
            self.verify()

    def test_missing_section(self):
        self.full["resources"]["sections"].remove(self.section(".noinit"))
        with self.assertRaisesRegex(ValueError, "section inventory drift"):
            self.verify()

    def test_nonboolean_allocation(self):
        self.section(".flash.text")["allocated"] = 1
        with self.assertRaisesRegex(ValueError, "allocation flag type"):
            self.verify()

    def test_underreported_total(self):
        self.full["resources"]["allocated_file_backed_section_bytes"] -= 1
        with self.assertRaisesRegex(ValueError, "total mismatch"):
            self.verify()

    def test_boolean_total(self):
        self.full["resources"]["allocated_file_backed_section_bytes"] = False
        with self.assertRaisesRegex(ValueError, "total mismatch"):
            self.verify()

    def test_tightened_total(self):
        self.section(".flash.text")["bytes"] += 1
        self.full["resources"]["allocated_file_backed_section_bytes"] += 1
        with self.assertRaisesRegex(ValueError, "Rev187 full ELF"):
            self.verify()

    def test_section_growth(self):
        self.section(".dram0.bss")["bytes"] += 1
        with self.assertRaisesRegex(ValueError, "section growth"):
            self.verify()

    def test_negative_alias(self):
        self.layout["combined"]["shared_dram_alias_bytes"] = -1
        with self.assertRaisesRegex(ValueError, "shared alias"):
            self.verify()

    def test_duplicate_frame(self):
        rows = self.full["all_first_party_frames"]["printer_mock/bambu_mapping.cpp"]["rows"]
        rows.append(dict(rows[0]))
        with self.assertRaisesRegex(ValueError, "function inventory drift"):
            self.verify()

    def test_bambu_frame_growth(self):
        rows = self.full["all_first_party_frames"]["printer_mock/bambu_mapping.cpp"]["rows"]
        next(r for r in rows if "::BambuObserver::apply(" in r["function"])["bytes"] = 193
        with self.assertRaisesRegex(ValueError, "Bambu apply frame growth"):
            self.verify()

    def test_moonraker_frame_growth(self):
        rows = self.full["all_first_party_frames"]["printer_mock/moonraker_mapping.cpp"]["rows"]
        next(r for r in rows if "::map_moonraker(" in r["function"])["bytes"] = 81
        with self.assertRaisesRegex(ValueError, "Moonraker mapping frame growth"):
            self.verify()

    def shared_rows(self):
        return self.full["all_first_party_frames"]["host/components/thm_runtime/runtime.cpp"]["rows"]

    def test_shared_frame_growth(self):
        self.shared_rows()[0]["bytes"] += 1
        with self.assertRaisesRegex(ValueError, "shared function frame growth"):
            self.verify()

    def test_shared_dynamic_frame(self):
        self.shared_rows()[0]["kind"] = "dynamic"
        with self.assertRaisesRegex(ValueError, "shared function frame growth"):
            self.verify()

    def test_shared_duplicate_function(self):
        self.shared_rows().append(dict(self.shared_rows()[0]))
        with self.assertRaisesRegex(ValueError, "shared function inventory drift"):
            self.verify()

    def test_shared_missing_owner(self):
        del self.full["all_first_party_frames"]["host/components/thm_runtime/runtime.cpp"]
        with self.assertRaisesRegex(ValueError, "shared frame owner inventory"):
            self.verify()

    def test_shared_missing_function(self):
        self.shared_rows().pop()
        with self.assertRaisesRegex(ValueError, "shared function inventory drift"):
            self.verify()

    def test_shared_line_numbers_not_identity(self):
        row = self.shared_rows()[0]
        row["function"] = row["function"].replace(".cpp:", ".cpp:123:45:", 1)
        self.assertEqual(self.verify()["shared_function_limits"], 234)


class BaselineGuardTests(unittest.TestCase):
    def setUp(self):
        ref = json.loads((ROOT / "base-sections-rev189.json").read_text())
        self.base = {
            "first_party_units": 41,
            "sdkconfig_sha256": ref["config_sha256"],
            "resources": {
                "sections": [dict(r, allocated=True) for r in ref["sections"]],
                "allocated_file_backed_section_bytes": 155212,
            },
        }

    def section(self, name):
        return next(r for r in self.base["resources"]["sections"] if r["name"] == name)

    def verify(self):
        return compare_baseline_static(self.base)

    def test_historical_equal(self):
        result = self.verify()
        self.assertEqual(result["observed_bytes"], 155212)
        self.assertEqual(result["section_limits"], 12)

    def test_smaller_base_accepted(self):
        self.section(".flash.text")["bytes"] -= 16
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 16
        self.assertEqual(self.verify()["observed_bytes"], 155196)

    def test_growth_rejected(self):
        self.section(".flash.text")["bytes"] += 1
        self.base["resources"]["allocated_file_backed_section_bytes"] += 1
        with self.assertRaisesRegex(ValueError, "baseline section growth"):
            self.verify()

    def test_growth_hidden_by_savings_rejected(self):
        self.section(".flash.text")["bytes"] += 1
        self.section(".flash.rodata")["bytes"] -= 2
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 1
        with self.assertRaisesRegex(ValueError, "baseline section growth"):
            self.verify()

    def test_underreported_total_rejected(self):
        self.base["resources"]["allocated_file_backed_section_bytes"] -= 1
        with self.assertRaisesRegex(ValueError, "baseline file-backed section total mismatch"):
            self.verify()

    def test_duplicate_section_rejected(self):
        self.base["resources"]["sections"].append(dict(self.section(".flash.text")))
        with self.assertRaisesRegex(ValueError, "baseline section inventory drift"):
            self.verify()

    def test_kind_drift_rejected(self):
        self.section(".flash.text")["nobits"] = True
        with self.assertRaisesRegex(ValueError, "baseline section kind or size drift"):
            self.verify()

    def test_config_drift_rejected(self):
        self.base["sdkconfig_sha256"] = "wrong"
        with self.assertRaisesRegex(ValueError, "baseline profile drift"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
