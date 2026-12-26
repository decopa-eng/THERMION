"""Synthetic symbol observation tests; no target measurements fabricated."""
import unittest
from copy import deepcopy
import json
from pathlib import Path
from symbol_inventory import parse_nm, observe, require_reference, observe_linked_names, require_linked_name_reference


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


    def reference_fixture(self):
        reference = json.loads((Path(__file__).resolve().parents[1] /
                                "symbol-reference-rev235.json").read_text())
        paths = json.loads((Path(__file__).resolve().parents[1] /
                            "dependency-reference-rev231.json").read_text())
        def receipt(name):
            objects = {p: {"object_sha256": "a"*64} for p in paths[name]}
            observation = {**reference[name], "scope": "RELOCATABLE_OBJECT_UNIQUE_STRONG_FIRST_PARTY_CANDIDATES_ONLY",
                           "final_link_resolution_verified": False, "units": dict(objects)}
            return {"units": len(objects), "objects": objects, "symbol_observation": observation,
                    "sdkconfig_sha256": reference["sdkconfig_sha256"]}
        return reference, receipt("baseline"), receipt("full")

    def test_reference_match(self):
        ref, base, full = self.reference_fixture()
        self.assertEqual(require_reference(base, full, ref)["full_candidate_edges"], 69)

    def test_reference_edge_drift(self):
        ref, base, full = self.reference_fixture()
        full["symbol_observation"]["candidate_edges"] = full["symbol_observation"]["candidate_edges"][:-1]
        with self.assertRaisesRegex(ValueError, "candidate edge drift full"):
            require_reference(base, full, ref)

    def test_reference_category_drift(self):
        ref, base, full = self.reference_fixture()
        base["symbol_observation"]["no_first_party_candidate_references"] += 1
        with self.assertRaisesRegex(ValueError, "category drift baseline"):
            require_reference(base, full, ref)

    def test_reference_object_mismatch(self):
        ref, base, full = self.reference_fixture()
        source = next(iter(full["objects"]))
        full["symbol_observation"]["units"][source] = {"object_sha256": "b"*64}
        with self.assertRaisesRegex(ValueError, "object mismatch"):
            require_reference(base, full, ref)

    def test_reference_context_and_identity(self):
        ref, base, full = self.reference_fixture()
        full["sdkconfig_sha256"] = "bad"
        with self.assertRaisesRegex(ValueError, "reference context full"):
            require_reference(base, full, ref)
        ref["run_id"] = 0
        with self.assertRaisesRegex(ValueError, "reference identity"):
            require_reference(base, full, ref)


    def test_remaining_reference_identity(self):
        rows = {"a.cpp": unit({"foo": "U", "memcpy": "U", "weak": "w", "other": "U"}),
                "b.cpp": unit({"foo": "T", "other": "W"})}
        first = observe(rows, rows)
        self.assertEqual(first["remaining_references"], [
            {"consumer": "a.cpp", "symbol": "memcpy", "category": "no_first_party_candidate"},
            {"consumer": "a.cpp", "symbol": "other", "category": "ambiguous_or_other"},
            {"consumer": "a.cpp", "symbol": "weak", "category": "weak_undefined"}])
        rows["a.cpp"]["symbols"]["memset"] = rows["a.cpp"]["symbols"].pop("memcpy")
        second = observe(rows, rows)
        self.assertEqual(first["no_first_party_candidate_references"], second["no_first_party_candidate_references"])
        self.assertNotEqual(first["remaining_references"], second["remaining_references"])

    def test_linked_name_presence_and_absence(self):
        rows = {"a.cpp": unit({"foo": "U", "memcpy": "U", "lost": "U", "weak": "w"}),
                "b.cpp": unit({"foo": "T", "memcpy": "U"})}
        obs = observe(rows, rows)
        report = observe_linked_names(obs, "foo T 100 4\nmemcpy T 200 8\nunused R 300 1\n")
        self.assertEqual(report["reference_occurrences"], 5)
        self.assertEqual(report["unique_reference_names"], 4)
        self.assertEqual(report["categories"]["no_first_party_candidate"],
                         {"reference_occurrences": 3, "name_present": 2, "name_absent": 1,
                          "multiple_definition_rows": 0})
        self.assertFalse(report["final_link_resolution_verified"])

    def test_linked_name_multiple_rows(self):
        rows = {"a.cpp": unit({"foo": "U"})}
        report = observe_linked_names(observe(rows, rows), "foo T 100 4\nfoo W 200 4\n")
        self.assertEqual(report["references"][0]["linked_definition_kinds"], ["T", "W"])
        self.assertEqual(report["categories"]["no_first_party_candidate"]["multiple_definition_rows"], 1)

    def test_linked_name_rejects_bad_matching_row_and_accounting(self):
        rows = {"a.cpp": unit({"foo": "U"})}
        obs = observe(rows, rows)
        for raw in ("foo U", "foo T invalid", "foo T", "foo w 100"):
            with self.subTest(raw=raw), self.assertRaisesRegex(ValueError, "linked definition row format"):
                observe_linked_names(obs, raw)
        obs["remaining_references"].append(dict(obs["remaining_references"][0]))
        with self.assertRaisesRegex(ValueError, "linked name reference accounting"):
            observe_linked_names(obs, "")

    def linked_name_reference_fixture(self):
        ref = json.loads((Path(__file__).resolve().parents[1] /
                          "linked-name-reference-rev237.json").read_text())
        def receipt(name, units):
            return {"units": units, "sdkconfig_sha256": ref["sdkconfig_sha256"],
                    "linked_symbol_names": deepcopy(ref[name])}
        return ref, receipt("baseline", 41), receipt("full", 57)

    def test_linked_name_reference_match(self):
        ref, base, full = self.linked_name_reference_fixture()
        result = require_linked_name_reference(base, full, ref)
        self.assertEqual(result["baseline_reference_occurrences"], 197)
        self.assertEqual(result["full_reference_occurrences"], 293)
        self.assertFalse(result["final_link_resolution_verified"])

    def test_linked_name_reference_same_count_identity_drift(self):
        ref, base, full = self.linked_name_reference_fixture()
        row = next(r for r in full["linked_symbol_names"]["references"]
                   if r["category"] == "no_first_party_candidate")
        row["symbol"] += "_unreviewed"
        with self.assertRaisesRegex(ValueError, "inventory drift full"):
            require_linked_name_reference(base, full, ref)

    def test_linked_name_reference_definition_drift(self):
        for kinds in ([], ["W"], ["T", "W"]):
            with self.subTest(kinds=kinds):
                ref, base, full = self.linked_name_reference_fixture()
                row = next(r for r in base["linked_symbol_names"]["references"]
                           if r["linked_definition_kinds"] == ["T"])
                row["linked_definition_kinds"] = kinds
                with self.assertRaisesRegex(ValueError, "inventory drift baseline"):
                    require_linked_name_reference(base, full, ref)

    def test_linked_name_reference_identity_context_scope(self):
        ref, base, full = self.linked_name_reference_fixture()
        full["linked_symbol_names"]["sdk_provider_identity_verified"] = True
        with self.assertRaisesRegex(ValueError, "observation scope full"):
            require_linked_name_reference(base, full, ref)
        ref, base, full = self.linked_name_reference_fixture()
        full["sdkconfig_sha256"] = "bad"
        with self.assertRaisesRegex(ValueError, "reference context full"):
            require_linked_name_reference(base, full, ref)
        ref, base, full = self.linked_name_reference_fixture()
        ref["job_id"] = 0
        with self.assertRaisesRegex(ValueError, "reference identity"):
            require_linked_name_reference(base, full, ref)
