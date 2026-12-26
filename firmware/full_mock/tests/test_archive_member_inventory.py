"""Bounded archive candidate tests; no fabricated target evidence."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import json
from copy import deepcopy

from archive_member_inventory import (candidate, observe, unique_member, canonical_digest,
                                      reference_mode, require_reference, ArchiveSnapshots)


def report(*rows):
    return {"scope": "GNU_LD_MAP_EXACT_EXTERNAL_NAME_ROWS_ONLY", "table_present": True,
            "observed_names": len(rows), "selected_names": len(rows),
            "records": [{"symbol": name, "first_listed_file": file,
                         "status": "ROW_OBSERVED"} for name, file in rows]}


class ArchiveMemberTests(unittest.TestCase):
    def setUp(self):
        self.tmp = TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.build = self.root / "build"
        self.tool = self.root / "tools"
        self.sdk = self.build / "esp-idf" / "lib.a"
        self.libc = self.tool / "picolibc" / "libc.a"
        for p in (self.sdk, self.libc):
            p.parent.mkdir(parents=True)
            p.touch()

    def test_candidate_roots_and_normalization(self):
        self.assertEqual(candidate("esp-idf/lib.a(foo.o)", self.build, self.tool),
                         (self.sdk, "foo.o", "<BUILD>/esp-idf/lib.a"))
        self.assertEqual(candidate(str(self.libc) + "(foo.o)", self.build, self.tool),
                         (self.libc, "foo.o", "<TOOLCHAIN>/picolibc/libc.a"))

    def test_reject_candidate_escape_and_unsafe_member(self):
        for raw in ("../lib.a(foo.o)", "esp-idf/lib.a(-x)", "esp-idf/lib.a(..)",
                    "esp-idf/lib.a(sub/foo.o)", str(self.sdk) + "(foo.o)",
                    "esp-idf/missing.a(foo.o)", "plain.o"):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                candidate(raw, self.build, self.tool)
        link = self.build / "esp-idf" / "escape.a"
        link.symlink_to(self.libc)
        with self.assertRaisesRegex(ValueError, "outside SDK build"):
            candidate("esp-idf/escape.a(foo.o)", self.build, self.tool)

    def test_unique_member_exact_name(self):
        unique_member(b"foo.o\nfoobar.o\n", "foo.o")
        for raw in (b"foobar.o\n", b"foo.o\nfoo.o\n"):
            with self.subTest(raw=raw), self.assertRaisesRegex(ValueError, "ambiguous"):
                unique_member(raw, "foo.o")

    def test_definition_observation_and_cache(self):
        calls = []
        def inspect(archive, member):
            calls.append((archive, member))
            return {"archive_sha256": "a"*64, "member_sha256": "b"*64,
                    "section_observation": {}, "definitions": {"foo": "T", "foobar": "D"}}
        data = report(("foo", "esp-idf/lib.a(x.o)"), ("bar", "esp-idf/lib.a(x.o)"))
        result = observe(data, self.build, self.tool, inspect)
        self.assertEqual(len(calls), 1)
        self.assertEqual(result["exact_definitions_observed"], 1)
        self.assertEqual(result["records"][1]["status"], "EXACT_GLOBAL_DEFINITION_NOT_OBSERVED")
        self.assertFalse(result["provider_identity_verified"])

    def test_reject_invalid_scope_coverage_and_duplicates(self):
        data = report(("foo", "esp-idf/lib.a(x.o)"))
        data["scope"] = "invalid"
        with self.assertRaisesRegex(ValueError, "scope"):
            observe(data, self.build, self.tool, None)
        data = report(("foo", "esp-idf/lib.a(x.o)"))
        data["observed_names"] = True
        with self.assertRaisesRegex(ValueError, "coverage"):
            observe(data, self.build, self.tool, None)
        data = report(("foo", "esp-idf/lib.a(x.o)"), ("foo", "esp-idf/lib.a(x.o)"))
        with self.assertRaisesRegex(ValueError, "input row"):
            observe(data, self.build, self.tool, lambda *_: {
                "archive_sha256": "a"*64, "member_sha256": "b"*64,
                "section_observation": {}, "definitions": {"foo": "T"}})

    def reference_fixture(self, mode):
        ref = json.loads((Path(__file__).resolve().parents[1] /
                          "archive-member-reference-rev243.json").read_text())
        def receipt(name, units, count):
            actual = {"scope": "MOCK_MAP_FIRST_LISTED_ARCHIVE_MEMBER_DEFINITION_OBSERVATION",
                      "selected_names": count, "exact_definitions_observed": count,
                      "records": [{"symbol": "sym" + str(i), "member_sha256": mode,
                                   "section_observation": {"sections": [{"sha256": "a"*64}]}}
                                  for i in range(count)],
                      "provider_identity_verified": False,
                      "final_link_resolution_verified": False,
                      "runtime_measured": False, "physical_operation_authorized": False}
            ref[mode][name] = {"report_sha256": canonical_digest(actual),
                               "members": [{"symbol": r["symbol"],
                                            "record_sha256": canonical_digest(r)}
                                           for r in actual["records"]]}
            return {"units": units, "sdkconfig_sha256": ref["sdkconfig_sha256"],
                    "archive_member_observation": actual}
        return ref, receipt("baseline", 41, 9), receipt("full", 57, 17)

    def test_reference_mode(self):
        self.assertEqual(reference_mode(Path("/work"), ""), "normal")
        self.assertEqual(reference_mode(Path("/work-alt"), "-fdebug-prefix-map=/work-alt=/thm-source"), "mapped")
        for root, flags in (("/else", ""), ("/work", "-fdebug-prefix-map=/work-alt=/thm-source"),
                            ("/work", "-O0")):
            with self.subTest(root=root, flags=flags), self.assertRaises(ValueError):
                reference_mode(Path(root), flags)

    def test_reference_canonical_digest_and_match(self):
        self.assertEqual(canonical_digest({}), "44136fa355b3678a1146ad16f7e8649e94fb4fc21fe77e8310c060f61caaff8a")
        for mode in ("normal", "mapped"):
            ref, base, full = self.reference_fixture(mode)
            result = require_reference(base, full, ref, mode)
            self.assertEqual(result["mode"], mode)
            self.assertEqual(result["full_names"], 17)

    def test_reference_rejects_section_and_mode_drift(self):
        ref, base, full = self.reference_fixture("normal")
        with self.assertRaisesRegex(ValueError, "member reference drift"):
            require_reference(base, full, ref, "mapped")
        full["archive_member_observation"]["records"][0]["section_observation"]["sections"][0]["sha256"] = "b"*64
        with self.assertRaisesRegex(ValueError, "member reference drift full"):
            require_reference(base, full, ref, "normal")

    def test_reference_identity_context_coverage_scope(self):
        ref, base, full = self.reference_fixture("normal")
        bad = deepcopy(ref)
        bad["normal_job_id"] = 0
        with self.assertRaisesRegex(ValueError, "reference identity"):
            require_reference(base, full, bad, "normal")
        bad = deepcopy(base)
        bad["units"] = 40
        with self.assertRaisesRegex(ValueError, "reference context"):
            require_reference(bad, full, ref, "normal")
        bad = deepcopy(full)
        bad["archive_member_observation"]["exact_definitions_observed"] = 16
        with self.assertRaisesRegex(ValueError, "reference coverage"):
            require_reference(base, bad, ref, "normal")
        bad = deepcopy(full)
        bad["archive_member_observation"]["runtime_measured"] = True
        with self.assertRaisesRegex(ValueError, "observation scope"):
            require_reference(base, bad, ref, "normal")

    def test_archive_snapshot_reuses_listing_and_preserves_bytes(self):
        private = self.root / "private"
        private.mkdir()
        self.sdk.write_bytes(b"!<arch>\noriginal")
        calls = []
        def run(tool, action, snapshot, *args):
            self.assertEqual(snapshot.read_bytes(), b"!<arch>\noriginal")
            calls.append((action, args))
            return b"first.o\nsecond.o\n" if action == "t" else args[0].encode()
        snapshots = ArchiveSnapshots(private, "ar", run)
        first = snapshots.member(self.sdk, "first.o")
        second = snapshots.member(self.sdk, "second.o")
        snapshots.verify()
        self.assertEqual(first[0], second[0])
        self.assertEqual(first[1], b"first.o")
        self.assertEqual(second[1], b"second.o")
        self.assertEqual([a for a, _ in calls], ["t", "p", "p"])

    def test_archive_snapshot_rejects_thin_and_ambiguous(self):
        private = self.root / "private"
        private.mkdir()
        self.sdk.write_bytes(b"!<thin>\n")
        snapshots = ArchiveSnapshots(private, "ar", lambda *_: b"")
        with self.assertRaisesRegex(ValueError, "not a regular archive"):
            snapshots.member(self.sdk, "first.o")
        self.sdk.write_bytes(b"!<arch>\n")
        snapshots = ArchiveSnapshots(private, "ar", lambda *_: b"first.o\nfirst.o\n")
        with self.assertRaisesRegex(ValueError, "ambiguous"):
            snapshots.member(self.sdk, "first.o")

    def test_archive_snapshot_detects_original_and_snapshot_drift(self):
        private = self.root / "private"
        private.mkdir()
        original = b"!<arch>\noriginal"
        self.sdk.write_bytes(original)
        snapshots = ArchiveSnapshots(private, "ar",
                                     lambda _, action, *args: b"x.o\n" if action == "t" else b"member")
        snapshots.member(self.sdk, "x.o")
        self.sdk.write_bytes(b"!<arch>\nchanged")
        with self.assertRaisesRegex(ValueError, "archive changed"):
            snapshots.verify()
        self.sdk.write_bytes(original)
        snapshots.snapshots[self.sdk][0].write_bytes(b"!<arch>\nchanged")
        with self.assertRaisesRegex(ValueError, "snapshot changed"):
            snapshots.verify()
