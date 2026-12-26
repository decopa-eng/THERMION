"""Bounded archive candidate tests; no fabricated target evidence."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from archive_member_inventory import candidate, observe, unique_member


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
