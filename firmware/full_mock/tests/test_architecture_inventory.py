"""Synthetic bounded mock architecture owner checks."""
import unittest
from architecture_inventory import audit, owner, NETWORK, audit_symbol_candidates


def graph():
    ids = {"thm_contracts", "thm_app", "thm_platform", "thm_runtime", "thm_actuator_hal"} | NETWORK
    return {"schema_version": 1, "edge_direction": "consumer_to_provider",
            "modules": [{"id": name, "public_deps": [] if name == "thm_contracts" else ["thm_contracts"],
                         "private_deps": ["thm_platform"] if name == "thm_runtime" else []}
                        for name in sorted(ids)],
            "policy": {"physical_provider": "thm_actuator_hal", "sole_composition_root": "thm_app"},
            "profiles": {"target_mock": {"hardware_outputs": False, "entry": "thm_app",
                         "enabled": sorted(ids - NETWORK - {"thm_actuator_hal"})}}}


class ArchitectureInventoryTests(unittest.TestCase):
    def test_all_owner_classes(self):
        records = {p: [p] for p in ("host/components/thm_runtime/a.cpp", "network_mock/components/thm_api/a.cpp",
                   "target_mock/main/entry.cpp", "web_ui/a.cpp", "printer_mock/a.cpp",
                   "update_mock/a.cpp", "extended_mock/retention.cpp")}
        report = audit(records, graph(), extended=True)
        self.assertEqual((report["units"], report["module_units"], report["fixture_units"]), (7, 2, 5))
        self.assertEqual(report["physical_provider_paths"], 0)

    def test_declared_transitive_and_composition(self):
        records = {"host/components/thm_runtime/a.cpp": ["host/components/thm_platform/a.hpp",
                   "host/components/thm_runtime/a.cpp"],
                   "host/components/thm_app/a.cpp": ["host/components/thm_app/a.cpp",
                   "host/components/thm_runtime/a.hpp"]}
        self.assertEqual(len(audit(records, graph(), extended=False)["transitive_owner_pairs"]), 2)

    def test_disallowed_module_and_physical_paths(self):
        source = "network_mock/components/thm_api/a.cpp"
        for target in ("network_mock/components/thm_auth/a.hpp",
                       "target_mock/components/thm_actuator_hal/a.hpp", "web_ui/a.hpp"):
            with self.subTest(target=target), self.assertRaisesRegex(ValueError, "unapproved transitive"):
                audit({source: sorted([source, target])}, graph(), extended=True)

    def test_fixture_boundaries(self):
        for source, target in (("printer_mock/a.cpp", "update_mock/a.hpp"),
                               ("web_ui/a.cpp", "printer_mock/a.hpp"),
                               ("target_mock/main/a.cpp", "target_mock/components/thm_actuator_hal/a.hpp")):
            with self.subTest(source=source), self.assertRaisesRegex(ValueError, "unapproved transitive"):
                audit({source: sorted([source, target])}, graph(), extended=True)
        with self.assertRaisesRegex(ValueError, "unadmitted fixture"):
            audit({"printer_mock/a.cpp": ["printer_mock/a.cpp"]}, graph(), extended=False)

    def test_unclassified_and_graph_cycle(self):
        for path in ("unknown/a.cpp", "host/components/thm_unknown/a.cpp", "../web_ui/a.cpp"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                owner(path, {"thm_contracts"})
        g = graph()
        next(m for m in g["modules"] if m["id"] == "thm_contracts")["private_deps"] = ["thm_runtime"]
        with self.assertRaisesRegex(ValueError, "cycle"):
            audit({}, g, extended=False)


    def test_disabled_transitive_provider(self):
        g = graph()
        g["modules"].append({"id": "thm_provisioning", "public_deps": ["thm_contracts"], "private_deps": []})
        next(m for m in g["modules"] if m["id"] == "thm_api")["private_deps"] = ["thm_provisioning"]
        source = "network_mock/components/thm_api/a.cpp"
        with self.assertRaisesRegex(ValueError, "unadmitted dependency owner: thm_provisioning"):
            audit({source: [source, "network_mock/components/thm_provisioning/a.hpp"]}, g, extended=True)

    def test_profile_private_dependencies(self):
        g = graph()
        node = next(m for m in g["modules"] if m["id"] == "thm_runtime")
        node["profile_private_deps"] = {"product_candidate": ["thm_actuator_hal"]}
        source = "host/components/thm_runtime/a.cpp"
        self.assertEqual(audit({source: [source]}, g, extended=False)["units"], 1)
        node["profile_private_deps"]["target_mock"] = ["thm_actuator_hal"]
        with self.assertRaisesRegex(ValueError, "unadmitted dependency owner: thm_actuator_hal"):
            audit({source: [source]}, g, extended=False)

    def test_composition_root_boundary(self):
        g = graph()
        g["profiles"]["target_mock"]["enabled"].remove("thm_app")
        with self.assertRaisesRegex(ValueError, "composition root not enabled"):
            audit({}, g, extended=False)
        g = graph()
        next(m for m in g["modules"] if m["id"] == "thm_runtime")["private_deps"] = ["thm_app"]
        with self.assertRaisesRegex(ValueError, "dependency on composition root: thm_runtime"):
            audit({}, g, extended=False)


    def test_symbol_entry_retention_boundary(self):
        entry, retention, other = ("target_mock/main/entry.cpp", "extended_mock/retention.cpp",
                                  "target_mock/main/other.cpp")
        records = {p: [p] for p in (entry, retention, other)}
        edge = {"consumer": entry, "provider": retention, "symbols": ["_Z16retain_extensionv"]}
        self.assertEqual(audit_symbol_candidates(records, [edge], graph(), extended=True)["candidate_references"], 1)
        for invalid in ({**edge, "consumer": other}, {**edge, "symbols": ["unapproved"]}):
            with self.subTest(edge=invalid), self.assertRaisesRegex(ValueError, "unapproved symbol candidate"):
                audit_symbol_candidates(records, [invalid], graph(), extended=True)

    def test_symbol_direct_boundary_and_duplicate(self):
        a, b, c = ("host/components/thm_runtime/a.cpp", "host/components/thm_platform/a.cpp",
                   "network_mock/components/thm_auth/a.cpp")
        records = {p: [p] for p in (a, b, c)}
        edge = {"consumer": a, "provider": b, "symbols": ["foo"]}
        self.assertEqual(audit_symbol_candidates(records, [edge], graph(), extended=False)["candidate_edges"], 1)
        with self.assertRaisesRegex(ValueError, "edge inventory"):
            audit_symbol_candidates(records, [edge, edge], graph(), extended=False)
        with self.assertRaisesRegex(ValueError, "unapproved symbol candidate"):
            audit_symbol_candidates(records, [{**edge, "provider": c}], graph(), extended=False)
