import tempfile
import unittest
from pathlib import Path
from stack_evidence import parse_stack_usage, stack_for_command


class StackEvidenceTests(unittest.TestCase):
    def test_classification_and_sort(self):
        summary = parse_stack_usage("file.cpp:2:1:f()\t32\tstatic\n"
                                    "file.cpp:3:1:g()\t128\tdynamic,bounded\n"
                                    "file.cpp:4:1:h()\t16\tdynamic\n")
        self.assertEqual(summary["functions"], 3)
        self.assertEqual(summary["dynamic_unbounded"], 1)
        self.assertEqual(summary["dynamic_bounded"], 1)
        self.assertEqual([x["bytes"] for x in summary["largest_frames"]], [128, 32, 16])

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


if __name__ == "__main__":
    unittest.main()
