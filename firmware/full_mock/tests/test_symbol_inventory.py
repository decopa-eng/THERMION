"""Synthetic symbol observation tests; no target measurements fabricated."""
import unittest
from symbol_inventory import parse_nm, observe


def unit(symbols):
    return {"symbols": symbols, "object_sha256": "a" * 64}


class SymbolInventoryTests(unittest.TestCase):
    def test_nm_portable_format(self):
        self.assertEqual(parse_nm("_Z3foov T 0 10\nmemcpy U         \nweak w\nobj V 0 4\n"),
                         {"_Z3foov": "T", "memcpy": "U", "weak": "w", "obj": "V"})
        self.assertEqual(parse_nm(""), {})

    def test_malformed_rows(self):
        for raw in ("name TT 0", "name T", "name U invalid", "name U\nname T 0",
                    "name T 0 1 extra", "name"):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                parse_nm(raw)

    def test_accounting_and_unique_candidate(self):
        inventory = {"host/a.cpp": unit({"foo": "U", "external": "U", "other": "U", "weak": "w"}),
                     "host/b.cpp": unit({"foo": "T", "other": "V"})}
        result = observe(inventory, inventory)
        self.assertEqual(result["candidate_edges"],
                         [{"consumer": "host/a.cpp", "provider": "host/b.cpp", "symbols": ["foo"]}])
        self.assertEqual(result["cross_object_candidate_references"], 1)
        self.assertEqual(result["no_first_party_candidate_references"], 1)
        self.assertEqual(result["ambiguous_or_other_first_party_references"], 1)
        self.assertEqual(result["weak_undefined_references"], 1)
        self.assertFalse(result["final_link_resolution_verified"])

    def test_multiple_definitions_are_not_unique(self):
        inventory = {"a.cpp": unit({"foo": "U"}), "b.cpp": unit({"foo": "T"}),
                     "c.cpp": unit({"foo": "T"})}
        self.assertEqual(observe(inventory, inventory)["ambiguous_or_other_first_party_references"], 1)
        inventory["c.cpp"] = unit({"foo": "W"})
        self.assertEqual(observe(inventory, inventory)["candidate_edges"], [])

    def test_source_and_object_identity(self):
        inventory = {"a.cpp": unit({})}
        with self.assertRaisesRegex(ValueError, "symbol source inventory"):
            observe(inventory, {"b.cpp"})
        inventory["a.cpp"]["object_sha256"] = "invalid"
        with self.assertRaisesRegex(ValueError, "symbol object identity"):
            observe(inventory, inventory)
