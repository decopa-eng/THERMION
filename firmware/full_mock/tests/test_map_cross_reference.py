"""Synthetic map-row checks; the target map remains separately observed."""
import unittest
from map_cross_reference import FILE_COLUMN, observe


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
