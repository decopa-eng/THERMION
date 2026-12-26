"""Synthetic receipt comparison tests; no measured image in fixtures."""
import copy
import unittest
from repro_probe import (compare, validate, require_fixed_match, SCOPE, SDK, IMAGE,
                         CONFIG, FIXED_EPOCH, CROSS_SCOPE, elf_payload_evidence,
                         validate_payload, compare_payload, debug_map_flag, audit_debug_mapping,
                         debug_mapping_report, mapped_executable_cmake, audit_dummy_source,
                         require_mapped_match)


class ReproTests(unittest.TestCase):
    def setUp(self):
        self.a = {"scope": SCOPE, "attempt": 1, "source_commit": "a"*40,
                  "initial_sources_sha256": "b"*64, "prepared_sources_sha256": "c"*64,
                  "sdk_commit": SDK, "sdk_image": IMAGE, "config_sha256": CONFIG,
                  "compile_commands_sha256": "d"*64, "compiler_sha256": "e"*64,
                  "work_path": "/work", "timezone": "UTC", "locale": "C.UTF-8",
                  "source_date_epoch": None, "compile_time_enabled": True,
                  "reproducible_config_enabled": False, "compile_time": "00:01:02",
                  "compile_date": "Dec 26 2026", "elf_sha256": "1"*64, "map_sha256": "2"*64,
                  "image_sha256": "3"*64, "appdesc_sha256": "4"*64, "elf_bytes": 1000000,
                  "image_bytes": 170096, "file_backed_bytes": 169178, "units": 57,
                  "segments": 6, "embedded_elf_sha256_verified": True,
                  "appended_hash_verified": True, "artifacts_retained": False,
                  "physical_operation_authorized": False}
        self.b = copy.deepcopy(self.a)
        self.b["attempt"] = 2

    def test_equal(self):
        result = compare(self.a, self.b)
        self.assertEqual(result["status"], "MATCHED_ELF_AND_BIN")
        self.assertFalse(result["product_reproducibility_verified"])

    def test_timestamp_and_digest_difference(self):
        self.b.update(compile_time="00:02:02", appdesc_sha256="5"*64, elf_sha256="6"*64,
                      image_sha256="7"*64)
        result = compare(self.a, self.b)
        self.assertEqual(result["status"], "DIFFERENCES_OBSERVED")
        self.assertTrue(result["sizes_equal"])
        self.assertFalse(result["timestamp_equal"])

    def test_map_difference_separate(self):
        self.b["map_sha256"] = "5"*64
        result = compare(self.a, self.b)
        self.assertFalse(result["digest_equal"]["map_sha256"])
        self.assertEqual(result["status"], "MATCHED_ELF_AND_BIN")

    def test_context_mismatch(self):
        self.b["prepared_sources_sha256"] = "f"*64
        with self.assertRaisesRegex(ValueError, "context mismatch"):
            compare(self.a, self.b)

    def test_same_attempt(self):
        self.b["attempt"] = 1
        with self.assertRaisesRegex(ValueError, "attempt order"):
            compare(self.a, self.b)

    def test_digest_invalid(self):
        self.b["elf_sha256"] = "z"*64
        with self.assertRaisesRegex(ValueError, "digest"):
            validate(self.b)

    def test_growth(self):
        self.b["image_bytes"] += 1
        with self.assertRaisesRegex(ValueError, "resource ceiling"):
            validate(self.b)

    def test_unverified_image(self):
        self.b["embedded_elf_sha256_verified"] = False
        with self.assertRaisesRegex(ValueError, "evidence scope"):
            validate(self.b)

    def test_configuration_changed(self):
        self.b["reproducible_config_enabled"] = True
        with self.assertRaisesRegex(ValueError, "baseline profile changed"):
            validate(self.b)


    def test_fixed_epoch(self):
        for row in (self.a, self.b):
            row.update(source_date_epoch=FIXED_EPOCH, compile_time="00:00:00", compile_date="Dec 25 2026")
        result = compare(self.a, self.b)
        self.assertTrue(result["fixed_epoch_experiment"])
        self.assertEqual(result["status"], "MATCHED_ELF_AND_BIN")

    def test_epoch_not_honored(self):
        self.b["source_date_epoch"] = FIXED_EPOCH
        with self.assertRaisesRegex(ValueError, "fixed epoch not honored"):
            validate(self.b)

    def test_unapproved_epoch(self):
        self.b["source_date_epoch"] = "1"
        with self.assertRaisesRegex(ValueError, "pinned context"):
            validate(self.b)

    def test_same_elf_different_descriptor(self):
        self.b["appdesc_sha256"] = "5"*64
        with self.assertRaisesRegex(ValueError, "contradictory ELF"):
            compare(self.a, self.b)

    def test_same_image_different_elf(self):
        self.b["elf_sha256"] = "6"*64
        with self.assertRaisesRegex(ValueError, "contradictory image"):
            compare(self.a, self.b)

    def test_same_descriptor_different_time(self):
        self.b.update(elf_sha256="6"*64, image_sha256="7"*64, compile_time="00:02:02")
        with self.assertRaisesRegex(ValueError, "contradictory descriptor"):
            compare(self.a, self.b)

    def test_same_image_different_size(self):
        self.b["image_bytes"] -= 16
        with self.assertRaisesRegex(ValueError, "contradictory image"):
            compare(self.a, self.b)


    def fixed_pair(self):
        for row in (self.a, self.b):
            row.update(source_date_epoch=FIXED_EPOCH, compile_time="00:00:00",
                       compile_date="Dec 25 2026")

    def test_acceptance_fixed_match(self):
        self.fixed_pair()
        require_fixed_match(compare(self.a, self.b), "a"*40)

    def test_acceptance_unset_epoch(self):
        with self.assertRaisesRegex(ValueError, "fixed epoch required"):
            require_fixed_match(compare(self.a, self.b), "a"*40)

    def test_acceptance_wrong_checkout(self):
        self.fixed_pair()
        with self.assertRaisesRegex(ValueError, "checkout receipt mismatch"):
            require_fixed_match(compare(self.a, self.b), "b"*40)

    def test_acceptance_elf_bin_difference(self):
        self.fixed_pair()
        self.b.update(elf_sha256="6"*64, image_sha256="7"*64)
        with self.assertRaisesRegex(ValueError, "reproducibility mismatch"):
            require_fixed_match(compare(self.a, self.b), "a"*40)

    def test_acceptance_map_difference(self):
        self.fixed_pair()
        self.b["map_sha256"] = "5"*64
        with self.assertRaisesRegex(ValueError, "reproducibility mismatch"):
            require_fixed_match(compare(self.a, self.b), "a"*40)


    def cross_pair(self):
        self.fixed_pair()
        for row in (self.a, self.b):
            row.update(scope=CROSS_SCOPE, path_normalized_command_sha256="f"*64)
        self.b.update(work_path="/work-alt", compile_commands_sha256="9"*64)
        for row in (self.a, self.b):
            row["elf_payload"] = {"sections": {".flash.text": {
                "allocated": True, "nobits": False, "address": "0x42000000",
                "bytes": 169178, "sha256": "1"*64}}, "load_segments": [{
                "offset": 0, "file_bytes": 169178, "memory_bytes": 169178,
                "flags": 5, "sha256": "2"*64}]}

    def test_cross_path_observation(self):
        self.cross_pair()
        self.b.update(elf_sha256="6"*64, image_sha256="7"*64, map_sha256="8"*64)
        result = compare(self.a, self.b, cross_path=True)
        self.assertTrue(result["cross_path_experiment"])
        self.assertEqual(result["status"], "DIFFERENCES_OBSERVED")
        self.assertFalse(result["product_reproducibility_verified"])

    def test_cross_path_wrong_root(self):
        self.cross_pair()
        self.b["work_path"] = "/work"
        with self.assertRaisesRegex(ValueError, "pinned context"):
            compare(self.a, self.b, cross_path=True)

    def test_cross_path_normalized_command_difference(self):
        self.cross_pair()
        self.b["path_normalized_command_sha256"] = "8"*64
        with self.assertRaisesRegex(ValueError, "path-normalized command mismatch"):
            compare(self.a, self.b, cross_path=True)

    def test_cross_path_raw_command_equal(self):
        self.cross_pair()
        self.b["compile_commands_sha256"] = self.a["compile_commands_sha256"]
        with self.assertRaisesRegex(ValueError, "compiler-visible path difference missing"):
            compare(self.a, self.b, cross_path=True)

    def test_cross_path_unset_epoch(self):
        self.cross_pair()
        self.b["source_date_epoch"] = None
        with self.assertRaisesRegex(ValueError, "cross-path context"):
            compare(self.a, self.b, cross_path=True)

    def test_cross_path_cannot_satisfy_same_path_gate(self):
        self.cross_pair()
        result = compare(self.a, self.b, cross_path=True)
        with self.assertRaisesRegex(ValueError, "same-path acceptance scope"):
            require_fixed_match(result, "a"*40)


    def test_elf_payload_fixture(self):
        # Use the existing bounds-checked ELF32 parser and synthetic fixture.
        import full_link
        from measure_elf import fixture, parse
        data = fixture()
        original = elf_payload_evidence(data, parse)
        validate_payload(original, 16)
        self.assertIsNone(original["sections"][".dram0.bss"]["sha256"])
        data[420] ^= 1
        changed = compare_payload(original, elf_payload_evidence(data, parse))
        self.assertEqual(changed["debug_section_differences"], [".debug_info"])
        self.assertEqual(changed["allocated_section_differences"], [])
        self.assertTrue(changed["load_payload_hashes_equal"])

    def test_elf_payload_allocated_difference(self):
        import full_link
        from measure_elf import fixture, parse
        data = fixture()
        original = elf_payload_evidence(data, parse)
        data[400] ^= 1
        changed = compare_payload(original, elf_payload_evidence(data, parse))
        self.assertEqual(changed["allocated_section_differences"], [".flash.text"])
        self.assertFalse(changed["load_payload_hashes_equal"])
        self.assertTrue(changed["load_geometry_equal"])

    def test_payload_size_mismatch(self):
        self.cross_pair()
        self.b["elf_payload"]["sections"][".flash.text"]["bytes"] -= 1
        with self.assertRaisesRegex(ValueError, "ELF payload size mismatch"):
            compare(self.a, self.b, cross_path=True)

    def test_payload_equal_elf_contradiction(self):
        self.cross_pair()
        self.b["elf_payload"]["sections"][".flash.text"]["sha256"] = "3"*64
        with self.assertRaisesRegex(ValueError, "contradictory ELF payload"):
            compare(self.a, self.b, cross_path=True)

    def test_payload_invalid_digest(self):
        self.cross_pair()
        self.b["elf_payload"]["load_segments"][0]["sha256"] = "invalid"
        with self.assertRaisesRegex(ValueError, "ELF load receipt"):
            compare(self.a, self.b, cross_path=True)


    def mapped_pair(self):
        self.cross_pair()
        for row in (self.a, self.b):
            row.update(debug_mapping_enabled=True, debug_mapping_flag=debug_map_flag(row["work_path"]),
                       debug_mapping_commands=100, dummy_source_empty_verified=True)

    def test_debug_mapping_commands(self):
        flag = debug_map_flag("/work")
        self.assertEqual(audit_debug_mapping([{"arguments": ["gcc", flag]},
                                               {"command": "gcc " + flag}], "/work"), 2)

    def test_debug_mapping_missing_flag(self):
        with self.assertRaisesRegex(ValueError, "debug mapping command mismatch"):
            audit_debug_mapping([{"arguments": ["gcc", "-g"]}], "/work")

    def test_debug_mapping_duplicate_flag(self):
        flag = debug_map_flag("/work")
        with self.assertRaisesRegex(ValueError, "debug mapping command mismatch"):
            audit_debug_mapping([{"arguments": ["gcc", flag, flag]}], "/work")

    def test_debug_mapping_matched_elf_and_bin(self):
        self.mapped_pair()
        self.b["map_sha256"] = "8"*64
        result = compare(self.a, self.b, cross_path=True, mapped=True)
        self.assertTrue(result["debug_mapping_experiment"])
        self.assertEqual(result["status"], "MATCHED_ELF_AND_BIN")
        self.assertFalse(result["digest_equal"]["map_sha256"])

    def test_debug_mapping_wrong_receipt_flag(self):
        self.mapped_pair()
        self.b["debug_mapping_flag"] = debug_map_flag("/work")
        with self.assertRaisesRegex(ValueError, "debug mapping receipt"):
            compare(self.a, self.b, cross_path=True, mapped=True)

    def test_debug_mapping_count_mismatch(self):
        self.mapped_pair()
        self.b["debug_mapping_commands"] += 1
        with self.assertRaisesRegex(ValueError, "debug mapping count mismatch"):
            compare(self.a, self.b, cross_path=True, mapped=True)

    def test_debug_mapping_mode_mismatch(self):
        self.mapped_pair()
        with self.assertRaisesRegex(ValueError, "debug mapping mode mismatch"):
            compare(self.a, self.b, cross_path=True)


    def test_mapped_stack_location(self):
        from full_link import c
        flag = debug_map_flag("/work")
        raw = b"/thm-source/extended_mock/retention.cpp:9:2:void f()\t16\tstatic\n"
        result = c.frame_records(raw, "/work", [flag], flag)
        self.assertEqual(result, [{"function": "extended_mock/retention.cpp:9:2:void f()",
                                  "bytes": 16, "kind": "static"}])

    def test_mapped_stack_preserves_signature_and_kind(self):
        from full_link import c
        flag = debug_map_flag("/work-alt")
        raw = b"/work-alt/host/a.cpp:1:2:void f(/thm-source/b)\t32\tdynamic,bounded\n"
        result = c.frame_records(raw, "/work-alt", [flag], flag)[0]
        self.assertEqual(result["function"], "host/a.cpp:1:2:void f(/thm-source/b)")
        self.assertEqual((result["bytes"], result["kind"]), (32, "dynamic,bounded"))

    def test_mapped_stack_requires_command_flag(self):
        from full_link import c
        flag = debug_map_flag("/work")
        with self.assertRaisesRegex(ValueError, "debug stack mapping command mismatch"):
            c.frame_records(b"/thm-source/a.cpp:1:2:f()\t16\tstatic\n", "/work", [], flag)

    def test_unmapped_stack_does_not_alias_canonical_root(self):
        from full_link import c
        raw = b"/thm-source/a.cpp:1:2:f()\t16\tstatic\n"
        self.assertEqual(c.frame_records(raw, "/work", [], "")[0]["function"],
                         "/thm-source/a.cpp:1:2:f()")


    def test_debug_mapping_full_failure_inventory(self):
        flag = debug_map_flag("/work")
        rows = [
            {"file": "good.cpp", "arguments": ["gcc", flag]},
            {"file": "missing.S", "arguments": ["gcc", "-g"]},
            {"file": "duplicate.c", "arguments": ["gcc", flag, flag]},
            {"file": "conflict.c", "arguments": ["gcc", flag, "-fdebug-prefix-map=/sdk=/other"]},
        ]
        report = debug_mapping_report(rows, "/work")
        self.assertEqual([report[k] for k in ("matched", "missing", "duplicate", "conflicting")],
                         [1, 1, 1, 1])
        self.assertEqual(report["by_suffix"][".S"]["missing"], 1)
        self.assertEqual([x["source"] for x in report["mismatch_examples"]],
                         ["missing.S", "duplicate.c", "conflict.c"])
        with self.assertRaisesRegex(ValueError, "debug mapping command mismatch"):
            audit_debug_mapping(rows, "/work")

    def test_debug_mapping_diagnostic_bounded(self):
        rows = [{"file": str(i) + ".c", "arguments": ["gcc"]} for i in range(30)]
        report = debug_mapping_report(rows, "/work")
        self.assertEqual(report["missing"], 30)
        self.assertEqual(len(report["mismatch_examples"]), 16)

    def test_debug_mapping_wrong_root_not_accepted(self):
        rows = [{"file": "wrong.cpp", "arguments": ["gcc", debug_map_flag("/work-alt"),
                 "-ffile-prefix-map=/work=/other"]}]
        report = debug_mapping_report(rows, "/work")
        self.assertEqual(report["conflicting"], 1)
        self.assertEqual(report["mismatch_examples"][0]["other_prefix_flags"],
                         ["-ffile-prefix-map=/work=/other"])
        with self.assertRaisesRegex(ValueError, "debug mapping command mismatch"):
            audit_debug_mapping(rows, "/work")


    def test_dummy_target_mapping_only(self):
        original = "project(thm_target_mock)\nif(TRUE)\nendif()\n"
        self.assertEqual(mapped_executable_cmake(original),
            'project(thm_target_mock)\ntarget_compile_options(thm_target_mock.elf PRIVATE "$ENV{EXTRA_CPPFLAGS}")\nif(TRUE)\nendif()\n')

    def test_dummy_target_mapping_not_repeated(self):
        with self.assertRaisesRegex(ValueError, "dummy executable CMake anchor"):
            mapped_executable_cmake(mapped_executable_cmake("project(thm_target_mock)\n"))

    def test_dummy_source_inventory_and_empty(self):
        import tempfile
        from pathlib import Path
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            source = build / "project_elf_src_esp32c3.c"
            source.touch()
            rows = [{"directory": directory, "file": source.name}]
            audit_dummy_source(build, rows)
            with self.assertRaisesRegex(ValueError, "dummy compile inventory"):
                audit_dummy_source(build, rows + rows)
            source.write_text("int unexpected;")
            with self.assertRaisesRegex(ValueError, "dummy source is not empty"):
                audit_dummy_source(build, rows)

    def test_dummy_source_receipt_required(self):
        self.mapped_pair()
        self.b["dummy_source_empty_verified"] = False
        with self.assertRaisesRegex(ValueError, "dummy source evidence"):
            compare(self.a, self.b, cross_path=True, mapped=True)


    def accepted_mapped_pair(self):
        self.mapped_pair()
        for row in (self.a, self.b):
            row["debug_mapping_commands"] = 515
        return compare(self.a, self.b, cross_path=True, mapped=True)

    def test_mapped_acceptance_exact_match(self):
        require_mapped_match(self.accepted_mapped_pair(), "a"*40)

    def test_mapped_acceptance_wrong_checkout(self):
        with self.assertRaisesRegex(ValueError, "mapped checkout or path mismatch"):
            require_mapped_match(self.accepted_mapped_pair(), "b"*40)

    def test_mapped_acceptance_wrong_scope(self):
        self.cross_pair()
        with self.assertRaisesRegex(ValueError, "mapped cross-path acceptance scope"):
            require_mapped_match(compare(self.a, self.b, cross_path=True), "a"*40)

    def test_mapped_acceptance_command_inventory(self):
        self.mapped_pair()
        with self.assertRaisesRegex(ValueError, "mapped command inventory mismatch"):
            require_mapped_match(compare(self.a, self.b, cross_path=True, mapped=True), "a"*40)

    def test_mapped_acceptance_map_mismatch(self):
        self.accepted_mapped_pair()
        self.b["map_sha256"] = "8"*64
        with self.assertRaisesRegex(ValueError, "mapped reproducibility mismatch"):
            require_mapped_match(compare(self.a, self.b, cross_path=True, mapped=True), "a"*40)

    def test_mapped_acceptance_payload_mismatch(self):
        result = self.accepted_mapped_pair()
        result["elf_payload_comparison"]["load_payload_hashes_equal"] = False
        with self.assertRaisesRegex(ValueError, "mapped ELF payload mismatch"):
            require_mapped_match(result, "a"*40)


if __name__ == "__main__":
    unittest.main()
