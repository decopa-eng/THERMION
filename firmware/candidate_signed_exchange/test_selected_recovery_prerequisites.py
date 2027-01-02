"""Offline negative tests with anchored historical build and synthetic records."""
import copy
import hashlib
import json
from pathlib import Path
import unittest
from selected_recovery_prerequisites import inspect_build_identity, inspect_recovery_prerequisites

RECEIPT = Path(__file__).resolve().parents[2] / "spec/review/CANDIDATE-PRODUCT-ADVISORY-READINESS-REV728-VERIFIED.json"
DIGEST = "2e1f4287c8f97023c6225f999f514137a7783b69f723a10f30386d1c2f045fb6"

class RecoveryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = RECEIPT.read_bytes()
        cls.build = inspect_build_identity(cls.raw, DIGEST)
        cls.board = {"board": 1, "variant": 2, "hardware_revision": 3, "board_record_sha256": "1"*64}
        cls.evidence = {"board": cls.board, "build": cls.build,
            "boot": {"generation": 4, "observed_at": 10, "validation": "confirmed", "security": "verified",
                     "boot_record_sha256": "2"*64, "security_record_sha256": "3"*64},
            "local": {"generation": 4, "observed_at": 10, "board": cls.board, "build": cls.build,
                      "local_record_sha256": "4"*64}, "physical_reference_sha256": "5"*64}

    def verify(self, record, now=11, age=5, board=None, generation=4):
        return inspect_recovery_prerequisites(self.raw, DIGEST,
                self.board if board is None else board, record, now, age, generation)

    def test_historical_exact_identity(self):
        self.assertEqual(self.build["image_sha256"], "1e0ca56d3aeece1869a6128d6d09ca53196b6b1a302a4d6d980daa02cb204d89")
        self.assertEqual(self.build["partition_sha256"], "7f00b6c042a89b15b0cac534f82ed988caf29278ff5700b0c511eb1b5bb7c820")
        result = self.verify(self.evidence)
        self.assertTrue(result["reference_metadata_consistent"])
        self.assertIsNone(result["installed_image"])
        for k,v in result.items():
            if k.endswith(("verified","authorized","acceptance","admitted")):
                self.assertIs(v,False)

    def test_missing_and_stale(self):
        for r,now,age,board in ((None,11,5,self.board),(self.evidence,None,5,self.board),
                (self.evidence,9,5,self.board),(self.evidence,16,5,self.board),
                (self.evidence,11,5,{}),(self.evidence,True,5,self.board)):
            with self.subTest(now=now,board=board), self.assertRaises(ValueError):
                self.verify(r,now,age,board)
        self.assertTrue(self.verify(self.evidence,15)["reference_metadata_consistent"])
        with self.assertRaises(ValueError): self.verify(self.evidence,generation=5)
        with self.assertRaises(ValueError): self.verify(self.evidence,generation=None)

    def test_wrong_boot_and_local_context(self):
        for parent,key,value in (
            ("board","variant",99), ("board","hardware_revision",0), ("build","source_commit","f"*40),
            ("build","image_sha256","f"*64), ("build","partition_sha256","f"*64),
            ("build","receipt_sha256","f"*64), ("boot","generation",0), ("boot","generation",5), ("boot","security","unknown"),
            ("boot","validation","pending"), ("boot","security_record_sha256","0"*64),
            ("boot","boot_record_sha256","3"*64), ("local","generation",3),
            ("local","observed_at",11), ("local","local_record_sha256","0"*64),
            ("local","build",{}), ("local","board",{}), ("local","generation",True)):
            with self.subTest(parent=parent,key=key):
                r=json.loads(json.dumps(self.evidence)); r[parent][key]=value
                with self.assertRaises(ValueError): self.verify(r)
        for k in self.evidence:
            r=copy.deepcopy(self.evidence); del r[k]
            with self.subTest(missing=k), self.assertRaises(ValueError): self.verify(r)

    def test_build_receipt_cross_binding(self):
        for parent,key,value in (("image_identity","image_sha256","f"*64),
                ("image_identity","authenticated",True), ("generated_partition_fit","table_sha256","f"*64),
                ("generated_partition_fit","table_bytes",1024), ("generated_partition_fit","device_geometry_verified",True),
                ("generated_partition_fit","remaining_app_bytes",0)):
            r=json.loads(self.raw);r["target"]["selected_runtime"][parent][key]=value
            raw=json.dumps(r).encode()
            with self.subTest(key=key), self.assertRaises(ValueError):
                inspect_build_identity(raw, hashlib.sha256(raw).hexdigest())
        for name in ("image_identity", "generated_partition_fit"):
            r=json.loads(self.raw);del r["target"]["selected_runtime"][name]
            raw=json.dumps(r).encode()
            with self.assertRaises(ValueError): inspect_build_identity(raw,hashlib.sha256(raw).hexdigest())
        with self.assertRaises(ValueError): inspect_build_identity(self.raw+b" ",DIGEST)

if __name__ == "__main__":
    unittest.main()
