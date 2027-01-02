"""Verify the S12 trace against the original independent decision inventory.

Only checks trace completeness and fail-closed dispositions; no gate verifier,
device interface, or proof that a referenced fixture is qualified.
"""
import copy
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
TRACE = ROOT / "spec/review/S12-SAFETY-EVIDENCE-TRACE-REV731.json"
DECISIONS = ROOT / "spec/review/DECISIONS.json"
GATES = {"G-PHYSICAL", "G-INDEPENDENT", *(f"G-P0-{i:02d}" for i in range(1, 6))}
MOCKS = {f"firmware/host/tests/{name}_tests.cpp"
         for name in ("sensor", "safety", "gate", "chain", "mode_chain", "local_ui")}


def validate(trace, decisions):
    safety = [d for d in decisions["decisions"] if d["type"] == "SAFETY"]
    expected = {f"THM-SAF-{i:03d}" for i in range(1, 15)}
    original = {d["id"]: d["related"] for d in safety}
    if len(safety) != 14 or set(original) != expected:
        raise ValueError("original safety inventory drift")
    if (trace["schema_version"], trace["revision"], trace["plan_step"], trace["packet"],
        trace["scope"]) != (1, 731, "S12", "PF-10", "NON_ACTUATING_SOFTWARE_TRACE_ONLY"):
        raise ValueError("trace scope")
    for key in ("physical_operation_authorized", "independent_acceptance",
                "product_acceptance", "release_authorized"):
        if trace[key] is not False:
            raise ValueError("qualified claim")
    rows = trace["rows"]
    if len(rows) != 14 or {r["id"] for r in rows} != expected:
        raise ValueError("missing or duplicated SAF")
    for row in rows:
        rid = row["id"]
        if row["task"] != f"THM-WP-SAF-{int(rid[-3:]):02d}" or row["acceptance_domains"] != original[rid]:
            raise ValueError("task or acceptance domain drift")
        if row["qualified_status"] != "OPEN_NOT_AUTHORIZED" or not row["qualified_evidence_required"].strip():
            raise ValueError("no open independent evidence requirement")
        gates = row["required_gates"]
        if (len(gates) != len(set(gates)) or not set(gates) <= GATES or
            not {"G-PHYSICAL", "G-INDEPENDENT"} <= set(gates) or not any(g.startswith("G-P0-") for g in gates)):
            raise ValueError("independent and applicable qualified gate required")
        refs = row["mock_context"]
        if len(refs) != len(set(refs)) or not set(refs) <= MOCKS or any(not (ROOT / x).is_file() for x in refs):
            raise ValueError("mock inventory")
        if rid in {"THM-SAF-013", "THM-SAF-014"} and refs:
            raise ValueError("physical-only evidence must not be substituted")
        if not row["selected_fixture_context"].strip():
            raise ValueError("missing scope caveat")


class TraceTests(unittest.TestCase):
    def setUp(self):
        self.trace = json.loads(TRACE.read_text())
        self.decisions = json.loads(DECISIONS.read_text())

    def reject(self, change):
        record = copy.deepcopy(self.trace)
        change(record)
        with self.assertRaises(ValueError):
            validate(record, self.decisions)

    def test_complete_open_trace(self):
        validate(self.trace, self.decisions)

    def test_missing_duplicate_forged_identity(self):
        self.reject(lambda t: t["rows"].pop())
        self.reject(lambda t: t["rows"].__setitem__(1, t["rows"][0]))
        self.reject(lambda t: t["rows"][0].update(task="THM-WP-SAF-14"))
        self.reject(lambda t: t["rows"][0].update(acceptance_domains=["AC99"]))

    def test_qualified_claim_refused(self):
        self.reject(lambda t: t.update(physical_operation_authorized=True))
        self.reject(lambda t: t.update(independent_acceptance=True))
        self.reject(lambda t: t["rows"][0].update(qualified_status="PASS"))
        self.reject(lambda t: t["rows"][0].update(qualified_evidence_required=""))

    def test_required_independent_gates(self):
        self.reject(lambda t: t["rows"][0]["required_gates"].remove("G-INDEPENDENT"))
        self.reject(lambda t: t["rows"][0].update(required_gates=["G-PHYSICAL", "G-INDEPENDENT"]))
        self.reject(lambda t: t["rows"][0]["required_gates"].append("UNKNOWN"))

    def test_mock_not_qualified(self):
        self.reject(lambda t: t["rows"][0].update(mock_context=["missing.cpp"]))
        self.reject(lambda t: t["rows"][12].update(mock_context=[next(iter(MOCKS))]))
        self.reject(lambda t: t["rows"][13].update(selected_fixture_context=""))


if __name__ == "__main__":
    unittest.main()
