"""Synthetic Ninja dependency format and matching tests."""
from pathlib import Path
import unittest
from dependency_inventory import parse_deps, project_inputs, compare


class DependencyInventoryTests(unittest.TestCase):
    def test_valid_record(self):
        self.assertEqual(parse_deps("a.obj: #deps 2, deps mtime 123 (VALID)\n    ../a.cpp\n    /sdk/a.h\n\n", "a.obj"),
                         ["../a.cpp", "/sdk/a.h"])

    def test_bad_records(self):
        for raw in ("", "a.obj: #deps 1, deps mtime 123 (STALE)\n    a.cpp\n",
                    "b.obj: #deps 1, deps mtime 123 (VALID)\n    a.cpp\n",
                    "a.obj: #deps 2, deps mtime 123 (VALID)\n    a.cpp\n",
                    "a.obj: #deps 2, deps mtime 123 (VALID)\n    a.cpp\n    a.cpp\n",
                    "a.obj: #deps 1, deps mtime 123 (VALID)\na.cpp\n"):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                parse_deps(raw, "a.obj")

    def test_project_inputs_both_roots(self):
        for root in ("/work", "/work-alt"):
            work = Path(root)
            build = work / "target_mock/build"
            source = work / "host/a.cpp"
            self.assertEqual(project_inputs(["../../host/a.cpp", "../../host/a.hpp",
                                             "config/sdkconfig.h", "/sdk/a.h"], work, build, source),
                             ["host/a.cpp", "host/a.hpp"])

    def test_source_identity(self):
        work = Path("/work")
        build = work / "target_mock/build"
        source = work / "host/a.cpp"
        for paths in (["/sdk/a.h"], ["../../host/a.cpp", "/work/host/a.cpp"]):
            with self.subTest(paths=paths), self.assertRaises(ValueError):
                project_inputs(paths, work, build, source)

    def test_matched_composition_observation(self):
        entry = "target_mock/main/entry.cpp"
        a = {f"host/{i}.cpp": {"project_inputs": [f"host/{i}.cpp"]} for i in range(40)}
        a[entry] = {"project_inputs": [entry]}
        extension = {f"update_mock/{i}.cpp" for i in range(16)}
        b = {**a, **{p: {"project_inputs": [p]} for p in extension}}
        base = {"units": 41, "records": a, "sdkconfig_sha256": "same"}
        full = {"units": 57, "records": b, "sdkconfig_sha256": "same"}
        b[entry] = {"project_inputs": [entry, "update_mock/api.hpp"]}
        report = compare(base, full, extension)
        self.assertTrue(report["shared_nonentry_project_inputs_equal"])
        self.assertEqual(report["shared_project_input_sets_changed"], [entry])
        self.assertFalse(report["direct_module_edges_verified"])
        b["host/0.cpp"] = {"project_inputs": ["host/0.cpp", "host/b.hpp"]}
        self.assertFalse(compare(base, full, extension)["shared_nonentry_project_inputs_equal"])
        full["sdkconfig_sha256"] = "other"
        with self.assertRaises(ValueError):
            compare(base, full, extension)


if __name__ == "__main__":
    unittest.main()
