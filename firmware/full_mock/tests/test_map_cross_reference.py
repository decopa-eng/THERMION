"""Synthetic map-row checks; the target map remains separately observed."""
import unittest
from copy import deepcopy
import json
from pathlib import Path
from map_cross_reference import FILE_COLUMN, observe, require_reference


def input_names(*names):
    return {"scope": "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY",
            "references": [{"symbol": name, "category": "no_first_party_candidate",
                            "linked_definition_kinds": ["T"]} for name in names]}


def table(*rows):
    return "\n".join(["Cross Reference Table", "", "Symbol".ljust(FILE_COLUMN) + "File",
                      *rows])


def row(name, file):
    return name.ljust(FILE_COLUMN) + file


class MapCrossReferenceTests(unittest.TestCase):
    def test_exact_names_and_following_rows(self):
        report = observe(input_names("memcpy", "memset", "memcpy"), """Cross Reference Table

Symbol                                            File
memcpy_extra                                      unused.a(x.o)
memcpy                                            /work/build/lib.a(copy.o)
                                                  /work/build/main.o
memset                                            esp-idf/lib.a(set.o)
unrelated(int)                                    other.o
                                                  ignore.o
""", "/work")
        self.assertEqual(report["selected_names"], 2)
        self.assertEqual(report["observed_names"], 2)
        self.assertEqual(report["records"][0]["first_listed_file"], "<WORK>/build/lib.a(copy.o)")
        self.assertEqual(report["records"][0]["following_listed_files"], ["<WORK>/build/main.o"])
        self.assertEqual(report["records"][1]["following_listed_files"], [])
        self.assertFalse(report["provider_identity_verified"])

    def test_missing_table_and_unmatched_name(self):
        r = observe(input_names("foo"), "Linker script and memory map", "/work")
        self.assertFalse(r["table_present"])
        self.assertEqual(r["records"][0]["status"], "TABLE_NOT_PRESENT")
        r = observe(input_names("foo"), table(row("foobar", "file.o")), "/work")
        self.assertTrue(r["table_present"])
        self.assertEqual(r["records"][0]["status"], "NAME_NOT_FOUND")

    def test_mapped_root_and_unsupported_names(self):
        r = observe(input_names("foo", "bar(int)"), table(row("foo", "/work-alt/a.o")), "/work-alt")
        self.assertEqual(r["eligible_exact_names"], 1)
        self.assertEqual(r["records"][0]["status"], "UNSUPPORTED_EXACT_NAME")
        self.assertEqual(r["records"][1]["first_listed_file"], "<WORK>/a.o")

    def test_invalid_table_and_duplicate_name(self):
        for raw in ("Cross Reference Table\nNot Header",
                    "Cross Reference Table\nSymbol File",
                    table("foo"),
                    table(row("foo", "a.o"), row("foo", "b.o")),
                    table("Cross Reference Table")):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                observe(input_names("foo"), raw, "/work")

    def test_filter_by_category_and_defined_name(self):
        names = input_names("foo", "bar", "baz")
        names["references"][1]["category"] = "cross_object_candidate"
        names["references"][2]["linked_definition_kinds"] = []
        r = observe(names, table(row("foo", "a.o"), row("bar", "b.o"), row("baz", "c.o")), "/work")
        self.assertEqual([x["symbol"] for x in r["records"]], ["foo"])
        with self.assertRaisesRegex(ValueError, "work root"):
            observe(names, "", "/other")
        names["scope"] = "invalid"
        with self.assertRaisesRegex(ValueError, "input scope"):
            observe(names, "", "/work")

    def test_demangled_prefix_never_matches_simple_identifier(self):
        long_name = "x" * FILE_COLUMN
        raw = table(row("int test<int>(int)", "template.o"),
                    row("", "template-user.o"),
                    row("int", "exact.o"),
                    row("", "exact-user.o"),
                    long_name + " long.o",
                    row("int test<double>(double)", "other.o"))
        r = observe(input_names("int", "test", long_name), raw, "/work")
        names = {item["symbol"]: item for item in r["records"]}
        self.assertEqual(names["int"]["first_listed_file"], "exact.o")
        self.assertEqual(names["int"]["following_listed_files"], ["exact-user.o"])
        self.assertEqual(names["test"]["status"], "NAME_NOT_FOUND")
        self.assertEqual(names[long_name]["status"], "UNSUPPORTED_EXACT_NAME")
        r = observe(input_names("int"), table(row("int test<int>(int)", "template.o")), "/work")
        self.assertEqual(r["observed_names"], 0)

    def test_misaligned_continuation_rejected(self):
        for continuation in ("  misplaced.o", " " * (FILE_COLUMN - 1) + "x file.o",
                             " " * FILE_COLUMN + "\tbad\tpath.o"):
            with self.subTest(continuation=continuation), self.assertRaises(ValueError):
                observe(input_names("foo"), table(row("foo", "a.o"), continuation), "/work")

    def reference_fixture(self):
        ref = json.loads((Path(__file__).resolve().parents[1] /
                          "map-cross-reference-rev240.json").read_text())
        def receipt(name, units):
            return {"sdkconfig_sha256": ref["sdkconfig_sha256"], "units": units,
                    "map_cross_reference": deepcopy(ref[name])}
        return ref, receipt("baseline", 41), receipt("full", 57)

    def test_reference_match(self):
        ref, base, full = self.reference_fixture()
        result = require_reference(base, full, ref)
        self.assertEqual((result["baseline_names"], result["full_names"]), (9, 17))
        self.assertFalse(result["provider_identity_verified"])

    def test_reference_first_file_and_same_count_name_drift(self):
        for field in ("first_listed_file", "symbol"):
            with self.subTest(field=field):
                ref, base, full = self.reference_fixture()
                full["map_cross_reference"]["records"][0][field] += "_changed"
                with self.assertRaisesRegex(ValueError, "drift full"):
                    require_reference(base, full, ref)

    def test_reference_following_file_drift(self):
        ref, base, full = self.reference_fixture()
        row = next(r for r in base["map_cross_reference"]["records"]
                   if r["following_listed_files"])
        row["following_listed_files"][0] += "_changed"
        with self.assertRaisesRegex(ValueError, "drift baseline"):
            require_reference(base, full, ref)

    def test_reference_missing_coverage(self):
        for field, value in (("table_present", False), ("observed_names", 16),
                             ("selected_names", True)):
            with self.subTest(field=field):
                ref, base, full = self.reference_fixture()
                full["map_cross_reference"][field] = value
                with self.assertRaisesRegex(ValueError, "coverage full"):
                    require_reference(base, full, ref)

    def test_reference_identity_context_scope(self):
        ref, base, full = self.reference_fixture()
        ref["job_id"] = 0
        with self.assertRaisesRegex(ValueError, "reference identity"):
            require_reference(base, full, ref)
        ref, base, full = self.reference_fixture()
        base["units"] = 40
        with self.assertRaisesRegex(ValueError, "reference context baseline"):
            require_reference(base, full, ref)
        ref, base, full = self.reference_fixture()
        full["map_cross_reference"]["provider_identity_verified"] = True
        with self.assertRaisesRegex(ValueError, "observation scope full"):
            require_reference(base, full, ref)
