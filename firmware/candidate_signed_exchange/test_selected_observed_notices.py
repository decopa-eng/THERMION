"""Host adversarial tests for the bounded observed byte corpus."""
import copy
import json
import os
from pathlib import Path
import tempfile
import unittest

from selected_observed_notices import (
    FLAGS, MAX_FILE, MAX_PATH, MAX_ROWS, MAX_SIDECAR, MAX_TOTAL, ROOTS,
    build_notices, canonical, identity, inventory_observations, validate_notice_summary,
    verify_notices,
)

SOURCE = "a" * 40
CONTENTS = {
    "sdk/LICENSE": b"a",
    "sdk/components/first/NOTICE.txt": b"first\r\n\xff",
    "managed/COPYING": b"managed",
    "toolchain/share/licenses/NOTICE": b"",
}


class NoticeTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.roots = {name: Path(tmp.name) / name for name in ROOTS}
        for root in self.roots.values():
            root.mkdir()
        for name, raw in CONTENTS.items():
            p = self.file(name)
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(raw)
        self.inv = {
            "source_commit": SOURCE,
            "license_file_evidence": {name: identity(raw) for name,raw in CONTENTS.items()
                                      if not name.startswith("toolchain/")},
            "sdk_component_dispositions": {"first": {}},
            "sbom_evidence": {"toolchain_license_file_evidence": {
                name: identity(raw) for name,raw in CONTENTS.items() if name.startswith("toolchain/")}},
        }
        self.inventory_raw = canonical(self.inv)

    def file(self, name):
        root, rel = name.split("/", 1)
        return self.roots[root] / rel

    def test_exact_raw_bytes_and_determinism(self):
        raw, summary = build_notices(self.inventory_raw, self.roots)
        self.assertEqual((raw, summary), build_notices(self.inventory_raw, dict(reversed(list(self.roots.items())))))
        self.assertEqual(verify_notices(raw, self.inventory_raw), summary)
        self.assertEqual(summary["file_counts"], {"sdk": 2, "managed": 1, "toolchain": 1})
        self.assertEqual(summary["file_count"], 4)
        self.assertEqual(summary["empty_file_count"], 1)
        self.assertEqual(summary["raw_bytes"], sum(map(len, CONTENTS.values())))
        self.assertTrue(all(summary[k] is False for k in FLAGS))
        self.assertEqual(json.loads(raw)["files"]["sdk/components/first/NOTICE.txt"]["base64"], "Zmlyc3QNCv8=")
        validate_notice_summary(summary, SOURCE, identity(self.inventory_raw)["sha256"])

    def test_unobserved_file_never_added(self):
        original = build_notices(self.inventory_raw, self.roots)
        self.file("sdk/NOTICE.extra").write_bytes(b"not inventoried")
        self.assertEqual(build_notices(self.inventory_raw,self.roots), original)

    def test_missing_and_replaced_bytes(self):
        path = self.file("sdk/LICENSE")
        path.write_bytes(b"b")
        with self.assertRaisesRegex(ValueError, "identity changed"):
            build_notices(self.inventory_raw,self.roots)
        path.write_bytes(b"extra")
        with self.assertRaises(ValueError):
            build_notices(self.inventory_raw,self.roots)
        path.unlink()
        with self.assertRaises(OSError):
            build_notices(self.inventory_raw,self.roots)

    def test_truncated_file_refused(self):
        self.file("managed/COPYING").write_bytes(b"")
        with self.assertRaisesRegex(ValueError,"identity changed"):
            build_notices(self.inventory_raw,self.roots)

    def test_leaf_symlink_refused_even_with_exact_bytes(self):
        path = self.file("sdk/LICENSE")
        replacement = path.with_name("COPYING")
        replacement.write_bytes(path.read_bytes())
        path.unlink()
        path.symlink_to(replacement)
        with self.assertRaises(OSError):
            build_notices(self.inventory_raw,self.roots)

    def test_ancestor_symlink_refused(self):
        directory = self.file("sdk/components/first")
        alternate = directory.with_name("alternate")
        directory.rename(alternate)
        directory.symlink_to(alternate,target_is_directory=True)
        with self.assertRaises(OSError):
            build_notices(self.inventory_raw,self.roots)

    def test_nonregular_file_refused_without_blocking(self):
        path = self.file("sdk/LICENSE")
        path.unlink()
        os.mkfifo(path)
        with self.assertRaises(ValueError):
            build_notices(self.inventory_raw,self.roots)

    def test_path_and_root_refusals(self):
        for bad in ("sdk/../LICENSE", "managed/./COPYING", "managed/x//NOTICE",
                    "managed/x\\NOTICE", "sdk/components/unknown/LICENSE", "toolchain/LICENSE",
                    "sdk/NOTICE\x7f", "managed/" + "x"*MAX_PATH + "/LICENSE"):
            with self.subTest(path=bad):
                inv = copy.deepcopy(self.inv)
                inv["license_file_evidence"][bad] = identity(b"x")
                with self.assertRaises(ValueError):
                    inventory_observations(canonical(inv))
        for roots in ({"sdk": self.roots["sdk"]}, {**self.roots,"sdk": Path("relative")},
                      {**self.roots,"sdk": self.roots["managed"]}):
            with self.assertRaises(ValueError):
                build_notices(self.inventory_raw, roots)

    def test_file_row_and_aggregate_bounds(self):
        for records in (
            {"managed/NOTICE": {"bytes": MAX_FILE+1, "sha256": "a"*64}},
            {f"managed/x{i}/NOTICE": identity(b"") for i in range(MAX_ROWS+1)},
            {f"managed/x{i}/NOTICE": {"bytes": MAX_FILE,"sha256": "a"*64}
             for i in range(MAX_TOTAL//MAX_FILE+1)},
        ):
            inv = copy.deepcopy(self.inv)
            inv["license_file_evidence"] = records
            with self.assertRaises(ValueError):
                inventory_observations(canonical(inv))
        with self.assertRaisesRegex(ValueError,"sidecar outside limits"):
            verify_notices(b" "*(MAX_SIDECAR+1), self.inventory_raw)

    def test_missing_extra_and_duplicate_rows(self):
        raw, _ = build_notices(self.inventory_raw,self.roots)
        for change in (
            lambda x: x["files"].pop("managed/COPYING"),
            lambda x: x["files"].update({"sdk/COPYING":x["files"]["sdk/LICENSE"]}),
            lambda x: x["files"].update({"sdk/./LICENSE":x["files"].pop("sdk/LICENSE")}),
        ):
            obj = json.loads(raw)
            change(obj)
            with self.assertRaisesRegex(ValueError,"coverage"):
                verify_notices(canonical(obj),self.inventory_raw)
        duplicate = raw.replace(b'"schema_version":1', b'"schema_version":1,"schema_version":1')
        with self.assertRaisesRegex(ValueError,"duplicate JSON key"):
            verify_notices(duplicate, self.inventory_raw)

    def test_corrupted_and_noncanonical_base64(self):
        raw, _ = build_notices(self.inventory_raw,self.roots)
        for data in ("Yg==", "YR==", "Y*==", "YQ==\n", "YQ", ""):
            obj = json.loads(raw)
            obj["files"]["sdk/LICENSE"]["base64"] = data
            with self.assertRaises(ValueError):
                verify_notices(canonical(obj),self.inventory_raw)

    def test_scope_types_and_inventory_binding(self):
        raw, _ = build_notices(self.inventory_raw,self.roots)
        for key,value in (("schema_version",True),("effective_license_determined",True),
                          ("license_review_complete",0),("source_commit","b"*40),
                          ("inventory_sha256","b"*64)):
            obj = json.loads(raw)
            obj[key] = value
            with self.assertRaises(ValueError):
                verify_notices(canonical(obj),self.inventory_raw)
        # A raw inventory formatting change is still a different identity.
        with self.assertRaises(ValueError):
            verify_notices(raw,self.inventory_raw+b" ")
        with self.assertRaisesRegex(ValueError,"noncanonical"):
            verify_notices(raw+b" ",self.inventory_raw)

    def test_marker_scope_and_counts_refused(self):
        _, summary = build_notices(self.inventory_raw,self.roots)
        for key,val in (("release_authorized",True),("file_count",True),
                        ("file_count",5),("empty_file_count",5),
                        ("raw_bytes",MAX_TOTAL+1),("bytes",MAX_SIDECAR+1),
                        ("sha256","G"*64)):
            with self.assertRaises(ValueError):
                validate_notice_summary(dict(summary,**{key:val}),SOURCE,summary["inventory_sha256"])


if __name__ == "__main__":
    unittest.main()
