import struct
import tempfile
import unittest
from pathlib import Path
from stack_evidence import parse_stack_usage, stack_for_command, compare_resources, RESOURCE_SECTIONS, verify_resource_environment, parse_layout_evidence, resource_regression_report


class StackEvidenceTests(unittest.TestCase):
    def test_classification_and_sort(self):
        summary = parse_stack_usage("file.cpp:2:1:f()\t32\tstatic\n"
                                    "file.cpp:3:1:g()\t128\tdynamic,bounded\n"
                                    "file.cpp:4:1:h()\t16\tdynamic\n")
        self.assertEqual(summary["functions"], 3)
        self.assertEqual(summary["dynamic_unbounded"], 1)
        self.assertEqual(summary["dynamic_bounded"], 1)
        self.assertEqual([x["bytes"] for x in summary["largest_frames"]], [128, 32, 16])

    def test_named_records_beyond_top_five(self):
        data = "".join(f"file.cpp:{i}:1:large_{i}()\t128\tstatic\n" for i in range(6))
        data += "file.cpp:7:1:Root::evaluate()\t32\tstatic\n"
        data += "file.cpp:8:1:Root::evaluate() [clone]\t16\tstatic\n"
        result = parse_stack_usage(data, ("Root::evaluate(",), ("Root::inlined(",))
        matches = result["matched_function_records"]
        self.assertEqual([f["bytes"] for f in matches["Root::evaluate("]], [32, 16])
        self.assertEqual(matches["Root::inlined("], [])
        self.assertNotIn(matches["Root::evaluate("][0], result["largest_frames"])
        with self.assertRaises(ValueError):
            parse_stack_usage(data, ("Root::missing(",))
        with self.assertRaises(ValueError):
            parse_stack_usage(data, ("Root::evaluate(",), ("Root::evaluate(",))
        with self.assertRaises(ValueError):
            parse_stack_usage(data, ("",))

    def test_bad_records_fail_closed(self):
        for data in ("", "bad", "f()\t-1\tstatic", "f()\t1\tunknown"):
            with self.subTest(data=data), self.assertRaises(ValueError):
                parse_stack_usage(data)

    def test_exact_object_association(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            obj = build / "a.cpp.obj"
            obj.touch()
            command = {"directory": directory}
            args = ["g++", "-fstack-usage", "-o", "a.cpp.obj"]
            with self.assertRaises(ValueError):
                stack_for_command(command, args, build)
            obj.with_suffix(".su").write_text("a.cpp:1:1:f()\t16\tstatic\n")
            self.assertEqual(stack_for_command(command, args, build)["functions"], 1)
            with self.assertRaises(ValueError):
                stack_for_command(command, ["g++", "-o", "a.cpp.obj"], build)
            with self.assertRaises(ValueError):
                stack_for_command(command, args + ["-o", "a.cpp.obj"], build)

    def test_resource_comparison(self):
        before = dict(max_frame_bytes=64, largest_function="old.cpp:1:1:old()",
                      functions=2, dynamic_unbounded=1, dynamic_bounded=0)
        sections = dict.fromkeys(RESOURCE_SECTIONS, 100)
        baseline = dict(schema_version=1, scope="ISOLATED_FIRST_PARTY_COMPILER_EVIDENCE",
                        revision=377, commit="baseline", job_id=1,
                        component_tree_sha256="pinned", section_bytes=sections,
                        units={"a.cpp": before, "removed.cpp": before})
        after = parse_stack_usage("new.cpp:2:1:new()\t32\tstatic\n")
        current = dict(sections)
        current[".dram0.bss"] = 90
        current[".flash.text"] = 104
        delta = compare_resources(baseline, current, {"a.cpp": after, "added.cpp": after}, "pinned")
        self.assertEqual(delta["static_dram_delta_bytes"], -10)
        self.assertEqual(delta["flash_text_rodata_delta_bytes"], 4)
        self.assertEqual(delta["common_units"]["a.cpp"]["delta_max_frame_bytes"], -32)
        self.assertEqual(delta["common_units"]["a.cpp"]["delta_dynamic_unbounded"], -1)
        self.assertEqual(delta["added_units"], ["added.cpp"])
        self.assertEqual(delta["removed_units"], ["removed.cpp"])
        self.assertFalse(delta["runtime_executed"])
        with self.assertRaises(ValueError):
            compare_resources(baseline, current, {"a.cpp": after}, "changed")
        current[".dram0.bss"] = -1
        with self.assertRaises(ValueError):
            compare_resources(baseline, current, {"a.cpp": after}, "pinned")

    def test_resource_environment(self):
        baseline = dict(sdk_commit="sdk", compiler_version="15.2.0",
                        toolchain_release="esp-15.2.0_20251204",
                        target="esp32c3", libc="picolibc", optimization="size")
        self.assertEqual(verify_resource_environment(baseline, dict(baseline)), baseline)
        for key in baseline:
            changed = dict(baseline)
            changed[key] = "different"
            with self.subTest(key=key), self.assertRaises(ValueError):
                verify_resource_environment(baseline, changed)
            del changed[key]
            with self.subTest(missing=key), self.assertRaises(ValueError):
                verify_resource_environment(baseline, changed)

    def test_target_layout_evidence(self):
        words = [0x54484d31, 1, 600, 608, 500, 780, 800, 960, 1100, 280, 344]
        raw = struct.pack("<11I", *words)
        evidence = parse_layout_evidence(raw)
        self.assertEqual(evidence["objects"]["signed_server"]["saved_bytes"], 300)
        self.assertFalse(evidence["runtime_executed"])
        self.assertFalse(evidence["additive"])
        for malformed in (raw[:-1], raw+b"\x00"):
            with self.assertRaises(ValueError):
                parse_layout_evidence(malformed)
        for index, value in ((0, 0), (1, 2), (2, 0), (3, 607), (5, 755),
                             (7, 927), (8, 1055), (10, 319)):
            bad = words.copy()
            bad[index] = value
            with self.subTest(index=index), self.assertRaises(ValueError):
                parse_layout_evidence(struct.pack("<11I", *bad))

    def test_resource_regression_report(self):
        environment = dict(sdk_commit="sdk", compiler_version="15.2.0",
                           toolchain_release="release", target="esp32c3",
                           libc="picolibc", optimization="size")
        sections = dict.fromkeys(RESOURCE_SECTIONS, 100)
        before = dict(max_frame_bytes=32, largest_function="f",
                      functions=1, dynamic_unbounded=0, dynamic_bounded=0)
        baseline = dict(environment, schema_version=1,
                        scope="ISOLATED_FIRST_PARTY_COMPILER_EVIDENCE",
                        revision=398, commit="baseline", job_id=1,
                        component_tree_sha256="tree", section_bytes=sections,
                        units={"a.cpp": before})
        same = parse_stack_usage("f()\t32\tstatic\n")
        report = resource_regression_report(baseline, sections, {"a.cpp": same}, "tree", environment)
        self.assertFalse(report["growth_requires_review"])
        self.assertEqual(report["first_party_dynamic_unbounded"], 0)
        current = dict(sections)
        current[".flash.text"] += 4
        grown = parse_stack_usage("f()\t48\tdynamic,bounded\n")
        report = resource_regression_report(baseline, current, {"a.cpp": grown}, "tree", environment)
        self.assertTrue(report["growth_requires_review"])
        self.assertEqual(report["growth"]["sections"], {".flash.text": 4})
        self.assertEqual(report["growth"]["unit_max_frames"], {"a.cpp": 16})
        self.assertEqual(report["growth"]["bounded_dynamic_frame_count"], {"a.cpp": 1})
        report = resource_regression_report(baseline, sections, {"b.cpp": same}, "tree", environment)
        self.assertTrue(report["growth_requires_review"])
        self.assertEqual(report["added_units"], ["b.cpp"])
        self.assertEqual(report["removed_units"], ["a.cpp"])
        unbounded = parse_stack_usage("g()\t16\tdynamic\n")
        for units in ({"a.cpp": unbounded}, {"a.cpp": same, "b.cpp": unbounded}):
            with self.assertRaises(ValueError):
                resource_regression_report(baseline, sections, units, "tree", environment)
        with self.assertRaises(ValueError):
            resource_regression_report(baseline, sections, {"a.cpp": same}, "tree",
                                       dict(environment, compiler_version="different"))


if __name__ == "__main__":
    unittest.main()
