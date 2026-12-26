"""Synthetic bootloader compile-command inventory tests."""
import copy
import unittest
import tempfile
import sys
from pathlib import Path

# The tests must also run alone, before full_link initializes sibling imports.
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "update_mock"))
from bootloader_commands import (inspect_commands, inspect_generated_exception,
                                 DUMMY_SOURCE, DUMMY_OBJECT, DUMMY_EXCEPTION)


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
            self.assertEqual(q["exceptions"], [{"category": key, "source": "/opt/idf/a.c",
                                                "object": "a.obj"}])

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

    def test_directory_boundary(self):
        for suffix in ("-sibling", "/../other"):
            r = row("/work")
            r["directory"] += suffix
            r["arguments"][3] = "/work/target_mock/build/bootloader/a.obj"
            with self.assertRaisesRegex(ValueError, "command location"):
                inspect_commands([r], "/work")

    def test_localized_exception_identity(self):
        results = []
        for root in ("/work", "/work-alt"):
            r = row(root)
            r["file"] = root + "/target_mock/generated.S"
            r["arguments"][1:2] = []
            q = inspect_commands([r], root)
            results.append(q["exceptions"])
            self.assertEqual(q["exceptions"], [{"category": "missing",
                "source": "/thm-work/target_mock/generated.S", "object": "a.obj"}])
        self.assertEqual(*results)

    def test_generated_exception_contents(self):
        observation = dict(exceptions=[DUMMY_EXCEPTION], missing=1, duplicate=0, conflicting=0)
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            source, obj = base / DUMMY_SOURCE, base / DUMMY_OBJECT
            obj.parent.mkdir(parents=True)
            obj.write_bytes(b"synthetic object")
            source.write_bytes(b"")
            result = inspect_generated_exception(base, observation)
            self.assertTrue(result["source_empty"])
            self.assertEqual(result["source_bytes"], 0)
            self.assertFalse(result["actual_execution_attested"])
            source.write_bytes(b"int unexpected;")
            result = inspect_generated_exception(base, observation)
            self.assertFalse(result["source_empty"])
            self.assertEqual(result["source_bytes"], 15)

    def test_generated_exception_rejects_wrong_identity(self):
        observation = dict(exceptions=[DUMMY_EXCEPTION], missing=1, duplicate=0, conflicting=0)
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            source, obj = base / DUMMY_SOURCE, base / DUMMY_OBJECT
            obj.parent.mkdir(parents=True)
            obj.write_bytes(b"synthetic object")
            with self.assertRaisesRegex(ValueError, "file identity"):
                inspect_generated_exception(base, observation)
            source.symlink_to(obj)
            with self.assertRaisesRegex(ValueError, "file identity"):
                inspect_generated_exception(base, observation)
            source.unlink()
            source.write_bytes(b"")
            with self.assertRaisesRegex(ValueError, "mapping exception"):
                inspect_generated_exception(base, dict(observation, missing=2))
            obj.write_bytes(b"")
            with self.assertRaisesRegex(ValueError, "file size"):
                inspect_generated_exception(base, observation)

    def test_semantic_drift(self):
        a,b=row("/work"),row("/work-alt")
        b["arguments"].append("-DOTHER=1")
        self.assertNotEqual(inspect_commands([a],"/work")["normalized_sha256"],
                            inspect_commands([b],"/work-alt")["normalized_sha256"])


if __name__ == "__main__":
    unittest.main()
