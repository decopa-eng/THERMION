"""Synthetic same-path bootloader receipts; no device or image artifacts."""
import copy
import unittest
from repro_probe import SCOPE, SDK, IMAGE, CONFIG, FIXED_EPOCH, CROSS_SCOPE, debug_map_flag
from bootloader_repro import compare_boot, require_match, validate_boot, MAPPED_SCOPE


class BootloaderReproTests(unittest.TestCase):
    def setUp(self):
        self.app = {"scope": SCOPE, "attempt": 1, "source_commit": "a"*40,
                    "initial_sources_sha256": "b"*64, "prepared_sources_sha256": "c"*64,
                    "sdk_commit": SDK, "sdk_image": IMAGE, "config_sha256": CONFIG,
                    "compile_commands_sha256": "d"*64, "compiler_sha256": "e"*64,
                    "work_path": "/work", "timezone": "UTC", "locale": "C.UTF-8",
                    "source_date_epoch": FIXED_EPOCH, "compile_time_enabled": True,
                    "reproducible_config_enabled": False, "compile_time": "00:00:00",
                    "compile_date": "Dec 25 2026", "elf_sha256": "1"*64, "map_sha256": "2"*64,
                    "image_sha256": "3"*64, "appdesc_sha256": "4"*64, "elf_bytes": 1000000,
                    "image_bytes": 169920, "file_backed_bytes": 169006, "units": 57,
                    "segments": 6, "embedded_elf_sha256_verified": True,
                    "appended_hash_verified": True, "artifacts_retained": False,
                    "physical_operation_authorized": False}
        self.app2 = dict(self.app, attempt=2)
        self.a = {"scope": "SDK_GENERATED_BOUNDED_MOCK_BOOTLOADER_AND_APP_FOOTPRINT_ONLY",
                  "bootloader_measured_once_after_full_link": True, "appended_hash_verified": True,
                  "bootloader_reproducibility_verified": False, "merged_image_measured": False,
                  "device_geometry_verified": False, "product_image_measured": False,
                  "authenticated": False, "write_authorized": False,
                  "physical_operation_authorized": False, "artifacts_published": False,
                  "bootloader_sha256": "5"*64, "bootloader_elf_sha256": "6"*64,
                  "bootloader_map_sha256": "7"*64, "table_sha256": "8"*64,
                  "application_elf_sha256": self.app["elf_sha256"],
                  "application_map_sha256": self.app["map_sha256"], "sdkconfig_sha256": CONFIG,
                  "bootloader_bytes": 20624, "bootloader_segments": 3,
                  "bootloader_reserved_bytes": 32768, "bootloader_remaining_bytes": 12144,
                  "table_bytes": 3072, "baseline_app_bytes": 156128, "full_app_bytes": 169920,
                  "baseline_component_sum_bytes": 179824, "full_component_sum_bytes": 193616}
        self.b = copy.deepcopy(self.a)

    def verify(self):
        return compare_boot(self.a, self.b, self.app, self.app2, "a"*40)

    def test_match(self):
        result = self.verify()
        require_match(result)
        self.assertTrue(result["bootloader_reproducibility_verified"])
        self.assertFalse(result["product_reproducibility_verified"])

    def test_individual_digest_difference(self):
        for key in ("bootloader_sha256", "bootloader_elf_sha256", "bootloader_map_sha256", "table_sha256"):
            with self.subTest(key=key):
                self.b = dict(self.a, **{key: "9"*64})
                result = self.verify()
                self.assertFalse(result["digest_equal"][key])
                with self.assertRaisesRegex(ValueError, "reproducibility mismatch"):
                    require_match(result)

    def mapped_pair(self):
        self.app2.update(work_path="/work-alt", compile_commands_sha256="9"*64)
        for row in (self.app, self.app2):
            row.update(scope=CROSS_SCOPE, path_normalized_command_sha256="f"*64,
                       debug_mapping_enabled=True, debug_mapping_flag=debug_map_flag(row["work_path"]),
                       debug_mapping_commands=515, dummy_source_empty_verified=True)
            row["elf_payload"] = {"sections": {".flash.text": {
                "allocated": True, "nobits": False, "address": "0x42000000",
                "bytes": 169006, "sha256": "1"*64}}, "load_segments": [{
                "offset": 0, "file_bytes": 169006, "memory_bytes": 169006,
                "flags": 5, "sha256": "2"*64}]}

    def test_mapped_match_is_observation_not_acceptance(self):
        self.mapped_pair()
        result = compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)
        self.assertEqual(result["scope"], MAPPED_SCOPE)
        self.assertEqual(result["status"], "MATCHED_BOOTLOADER_AND_TABLE")
        self.assertTrue(result["cross_path_bootloader_measured"])
        self.assertFalse(result["bootloader_reproducibility_verified"])
        self.assertFalse(result["bootloader_debug_mapping_audited"])
        with self.assertRaisesRegex(ValueError, "fixed bootloader reproducibility mismatch"):
            require_match(result)

    def test_mapped_difference_is_observation(self):
        self.mapped_pair()
        self.b["bootloader_elf_sha256"] = "9"*64
        result = compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)
        self.assertEqual(result["status"], "DIFFERENCES_OBSERVED")
        self.assertFalse(result["digest_equal"]["bootloader_elf_sha256"])

    def test_mapped_application_gate_still_required(self):
        self.mapped_pair()
        self.app2["map_sha256"] = "9"*64
        with self.assertRaisesRegex(ValueError, "mapped reproducibility mismatch"):
            compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)

    def test_mapped_command_observation(self):
        self.mapped_pair()
        for boot, app, raw in ((self.a, self.app, "a"*64), (self.b, self.app2, "b"*64)):
            boot["command_observation"] = {"scope": "BOOTLOADER_COMPILE_DATABASE_OBSERVATION",
                "root": app["work_path"], "actual_execution_attested": False,
                "matched": 2, "missing": 0, "duplicate": 0, "conflicting": 0, "total": 2,
                "all_commands_mapped": True, "raw_sha256": raw, "normalized_sha256": "c"*64}
        result = compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)
        self.assertTrue(result["command_observation"]["normalized_commands_equal"])
        self.assertTrue(result["command_observation"]["all_commands_mapped"])
        self.assertFalse(result["bootloader_reproducibility_verified"])
        self.b["command_observation"]["missing"] = 1
        with self.assertRaisesRegex(ValueError, "observation inventory"):
            compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)

    def test_mapped_exception_details(self):
        self.mapped_pair()
        for boot, app in ((self.a, self.app), (self.b, self.app2)):
            boot["command_observation"] = {
                "scope": "BOOTLOADER_COMPILE_DATABASE_OBSERVATION", "root": app["work_path"],
                "actual_execution_attested": False, "matched": 1, "missing": 1,
                "duplicate": 0, "conflicting": 0, "total": 2, "all_commands_mapped": False,
                "raw_sha256": "a"*64, "normalized_sha256": "c"*64,
                "exceptions": [{"category": "missing", "source": "/opt/idf/a.S", "object": "a.obj"}]}
        def result():
            return compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)
        self.assertTrue(result()["command_observation"]["exceptions_equal"])
        self.assertFalse(result()["bootloader_reproducibility_verified"])
        self.b["command_observation"]["exceptions"][0]["source"] = "/opt/idf/b.S"
        self.assertFalse(result()["command_observation"]["exceptions_equal"])
        self.b["command_observation"]["exceptions"][0]["object"] = "../a.obj"
        with self.assertRaisesRegex(ValueError, "exception object"):
            result()
        self.b["command_observation"]["exceptions"] = []
        with self.assertRaisesRegex(ValueError, "exception counts"):
            result()
        del self.b["command_observation"]["exceptions"]
        with self.assertRaisesRegex(ValueError, "exception evidence missing"):
            result()

    def test_generated_exception_pair(self):
        self.mapped_pair()
        source = "/thm-work/target_mock/build/bootloader/project_elf_src_esp32c3.c"
        obj = "CMakeFiles/bootloader.elf.dir/project_elf_src_esp32c3.c.obj"
        for boot, app in ((self.a, self.app), (self.b, self.app2)):
            boot["command_observation"] = {
                "scope": "BOOTLOADER_COMPILE_DATABASE_OBSERVATION", "root": app["work_path"],
                "actual_execution_attested": False, "matched": 114, "missing": 1,
                "duplicate": 0, "conflicting": 0, "total": 115, "all_commands_mapped": False,
                "raw_sha256": "a"*64, "normalized_sha256": "c"*64,
                "exceptions": [{"category": "missing", "source": source, "object": obj}]}
            boot["generated_exception"] = {
                "scope": "LOCALIZED_GENERATED_SOURCE_OBSERVATION",
                "source": source, "object": obj, "source_bytes": 0, "source_empty": True,
                "source_sha256": "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
                "object_bytes": 128, "object_sha256": "f"*64, "actual_execution_attested": False}
        def result():
            return compare_boot(self.a, self.b, self.app, self.app2, "a"*40, mapped=True)
        self.assertTrue(result()["generated_exception"]["both_sources_empty"])
        self.assertFalse(result()["bootloader_debug_mapping_audited"])
        self.assertFalse(result()["bootloader_reproducibility_verified"])
        self.b["generated_exception"]["object_sha256"] = "e"*64
        self.assertFalse(result()["generated_exception"]["object_hashes_equal"])
        self.b["generated_exception"]["source_sha256"] = "9"*64
        with self.assertRaisesRegex(ValueError, "content evidence"):
            result()
        self.b["generated_exception"].update(source_bytes=1, source_empty=False)
        self.assertFalse(result()["generated_exception"]["both_sources_empty"])
        self.b["generated_exception"]["object"] = "other.obj"
        with self.assertRaisesRegex(ValueError, "exception binding"):
            result()
        del self.b["generated_exception"]
        with self.assertRaisesRegex(ValueError, "pair missing"):
            result()

    def test_binding(self):
        self.b["application_elf_sha256"] = "9"*64
        with self.assertRaisesRegex(ValueError, "application binding"):
            self.verify()

    def test_application_gate(self):
        self.app2["map_sha256"] = "9"*64
        with self.assertRaisesRegex(ValueError, "fixed-epoch reproducibility mismatch"):
            self.verify()

    def test_wrong_checkout(self):
        with self.assertRaisesRegex(ValueError, "checkout receipt mismatch"):
            compare_boot(self.a, self.b, self.app, self.app2, "b"*40)

    def test_budget_growth(self):
        self.b.update(bootloader_bytes=20625, bootloader_remaining_bytes=12143,
                      baseline_component_sum_bytes=179825, full_component_sum_bytes=193617)
        with self.assertRaisesRegex(ValueError, "resource budget"):
            self.verify()

    def test_sum(self):
        self.b["full_component_sum_bytes"] += 1
        with self.assertRaisesRegex(ValueError, "component sum"):
            self.verify()

    def test_authority(self):
        self.b["write_authorized"] = True
        with self.assertRaisesRegex(ValueError, "receipt scope"):
            self.verify()

    def test_metric_type(self):
        self.b["bootloader_segments"] = True
        with self.assertRaisesRegex(ValueError, "metric type"):
            validate_boot(self.b, self.app2)


if __name__ == "__main__":
    unittest.main()
