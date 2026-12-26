"""Synthetic map-row checks; the target map remains separately observed."""
import unittest
from map_cross_reference import observe


def input_names(*names):
    return {"scope": "FINAL_ELF_GLOBAL_DEFINED_NAME_PRESENCE_ONLY",
            "references": [{"symbol": name, "category": "no_first_party_candidate",
                            "linked_definition_kinds": ["T"]} for name in names]}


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
        r = observe(input_names("foo"), "Cross Reference Table\nSymbol File\nfoobar file.o", "/work")
        self.assertTrue(r["table_present"])
        self.assertEqual(r["records"][0]["status"], "NAME_NOT_FOUND")

    def test_mapped_root_and_unsupported_names(self):
        r = observe(input_names("foo", "bar(int)"), "Cross Reference Table\nSymbol File\nfoo /work-alt/a.o", "/work-alt")
        self.assertEqual(r["eligible_exact_names"], 1)
        self.assertEqual(r["records"][0]["status"], "UNSUPPORTED_EXACT_NAME")
        self.assertEqual(r["records"][1]["first_listed_file"], "<WORK>/a.o")

    def test_invalid_table_and_duplicate_name(self):
        for raw in ("Cross Reference Table\nNot Header",
                    "Cross Reference Table\nSymbol File\nfoo",
                    "Cross Reference Table\nSymbol File\nfoo a.o\nfoo b.o",
                    "Cross Reference Table\nSymbol File\nCross Reference Table"):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                observe(input_names("foo"), raw, "/work")

    def test_filter_by_category_and_defined_name(self):
        names = input_names("foo", "bar", "baz")
        names["references"][1]["category"] = "cross_object_candidate"
        names["references"][2]["linked_definition_kinds"] = []
        r = observe(names, "Cross Reference Table\nSymbol File\nfoo a.o\nbar b.o\nbaz c.o", "/work")
        self.assertEqual([x["symbol"] for x in r["records"]], ["foo"])
        with self.assertRaisesRegex(ValueError, "work root"):
            observe(names, "", "/other")
        names["scope"] = "invalid"
        with self.assertRaisesRegex(ValueError, "input scope"):
            observe(names, "", "/work")
