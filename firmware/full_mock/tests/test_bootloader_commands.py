"""Synthetic bootloader compile-command inventory tests."""
import copy
import unittest
import sys
from pathlib import Path

# The tests must also run alone, before full_link initializes sibling imports.
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "update_mock"))
from bootloader_commands import inspect_commands


def row(root):
    return {"directory":root+"/target_mock/build/bootloader", "file":"/opt/idf/a.c",
            "arguments":["gcc","-fdebug-prefix-map="+root+"=/thm-source","-o","a.obj","-c","/opt/idf/a.c"]}


class BootloaderCommandTests(unittest.TestCase):
    def test_mapped_paths(self):
        a,b = [inspect_commands([row(root)],root) for root in ("/work","/work-alt")]
        self.assertTrue(a["all_commands_mapped"])
        self.assertNotEqual(a["raw_sha256"],b["raw_sha256"])
        self.assertEqual(a["normalized_sha256"],b["normalized_sha256"])
        self.assertFalse(a["actual_execution_attested"])

    def test_missing_duplicate_conflicting(self):
        for flags,key in (([],"missing"),(["-fdebug-prefix-map=/work=/thm-source"]*2,"duplicate"),
                          (["-fdebug-prefix-map=/wrong=/thm-source"],"conflicting")):
            r=row("/work")
            r["arguments"][1:2]=flags
            q=inspect_commands([r],"/work")
            self.assertEqual(q[key],1)
            self.assertFalse(q["all_commands_mapped"])

    def test_inventory(self):
        r=row("/work")
        for rows in ([],[r,copy.deepcopy(r)]):
            with self.assertRaises(ValueError):
                inspect_commands(rows,"/work")

    def test_object_escape(self):
        r=row("/work")
        r["arguments"][3]="../../escape.obj"
        with self.assertRaisesRegex(ValueError,"object identity"):
            inspect_commands([r],"/work")

    def test_semantic_drift(self):
        a,b=row("/work"),row("/work-alt")
        b["arguments"].append("-DOTHER=1")
        self.assertNotEqual(inspect_commands([a],"/work")["normalized_sha256"],
                            inspect_commands([b],"/work-alt")["normalized_sha256"])


if __name__ == "__main__":
    unittest.main()
