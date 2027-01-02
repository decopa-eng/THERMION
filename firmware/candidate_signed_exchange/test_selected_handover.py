"""Historical real receipt identity and synthetic local-only failure boundaries."""
import copy
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import selected_handover as h

RECEIPT = Path(__file__).resolve().parents[2] / "spec/review/CANDIDATE-PRODUCT-OFFLINE-RECOVERY-REV738-VERIFIED.json"
DIGEST = "df7cbac7d502711edd75e9148af88c33f6698678dde92e426a0ac1dc29ab506d"


class HandoverTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = RECEIPT.read_bytes()
        assert h.sha(cls.raw) == DIGEST
        cls.r = json.loads(cls.raw)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.repo = Path(tmp.name)
        self.docs = {p: {"bytes":1, "sha256":"a"*64, "git_blob":"b"*40} for p in h.DOCUMENTS}
        self.source = self.r["tested_commit"]
        self.tree = self.r["tested_tree"]

    def make(self, target=None):
        with patch.object(h, "source_documents", return_value=(self.tree,self.docs)):
            return h.make_manifest(self.repo,self.source,target or self.r["target"])

    def test_exact_historical_projection_is_deterministic(self):
        m = self.make()
        self.assertEqual(h.canonical(m),h.canonical(self.make()))
        self.assertEqual(set(m["outputs"]),set(h.OUTPUTS))
        self.assertEqual(m["clean_outputs_equal"],10)
        self.assertEqual(m["legal"]["unresolved_archive_retention_count"],25)
        self.assertTrue(all(m[k] is False for k in h.NO_AUTHORITY))

    def test_wrong_source_or_profile_refused(self):
        for key, field, value in (("local_recovery","source_commit","f"*40),
                                  ("selected_runtime","scope","PRODUCT"),
                                  ("observed_license_notices","source_commit","b"*40)):
            target=copy.deepcopy(self.r["target"]);target[key][field]=value
            with self.subTest(key=key),self.assertRaises(ValueError):self.make(target)

    def test_output_mismatch_even_when_both_attempts_are_rebound(self):
        for name in h.OUTPUTS:
            t=copy.deepcopy(self.r["target"])
            for a in t["clean_reproducibility"]["attempts"]:
                a["outputs"][name]["sha256"]="f"*64
            with self.subTest(name=name),self.assertRaises(ValueError):self.make(t)

    def test_context_and_comparison_drift(self):
        for key,value in (("sdk_commit","f"*40),("sdk_image","wrong"),("clean_build",1),
                          ("compile_time_enabled",True),("attempt",2)):
            t=copy.deepcopy(self.r["target"])
            t["clean_reproducibility"]["attempts"][0][key]=value
            with self.subTest(key=key),self.assertRaises(ValueError):self.make(t)
        t=copy.deepcopy(self.r["target"]);t["clean_reproducibility"]["byte_identical"]["map"]=1
        with self.assertRaises(ValueError):self.make(t)

    def test_authority_and_legal_drift(self):
        for row,key,value in (("quarantine_package","release_authorized",True),
                              ("spdx_export","complete_sbom",True),
                              ("observed_license_notices","effective_license_determined",True),
                              ("load_preamble","license_review_complete",True),
                              ("spdx_export","unresolved_archive_retention_count",0),
                              ("local_recovery","network_acquisition",True)):
            t=copy.deepcopy(self.r["target"]);t[row][key]=value
            with self.subTest(key=key),self.assertRaises(ValueError):self.make(t)

    def test_receipt_requires_exact_new_witness_not_historical_reuse(self):
        with patch.object(h, "source_documents", return_value=(self.tree,self.docs)):
            with self.assertRaisesRegex(ValueError,"handover witness"):
                h.from_receipt(self.repo,self.raw,DIGEST)
            r=copy.deepcopy(self.r);r["revision"]=739;r["target"]["handover"]=h.witness(self.make())
            raw=json.dumps(r).encode()
            self.assertEqual(h.from_receipt(self.repo,raw,h.sha(raw)),self.make())
            with self.assertRaises(ValueError):h.from_receipt(self.repo,raw,DIGEST)
            r["target"]["handover"]["manifest"]["source_tree"]="f"*40
            raw=json.dumps(r).encode()
            with self.assertRaises(ValueError):h.from_receipt(self.repo,raw,h.sha(raw))

    def test_committed_documents_not_dirty_or_symlink(self):
        def git(*args):return subprocess.check_output(["git","-C",str(self.repo),*args])
        git("init","-q");git("config","user.email","test@example.invalid");git("config","user.name","Test")
        for path in h.DOCUMENTS:
            p=self.repo/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(path.encode())
        git("add",".");git("commit","-qm","docs");source=git("rev-parse","HEAD").decode().strip()
        tree,docs=h.source_documents(self.repo,source)
        self.assertEqual(tree,git("rev-parse","HEAD^{tree}").decode().strip())
        p=self.repo/h.DOCUMENTS[0];p.write_text("dirty")
        self.assertEqual(h.source_documents(self.repo,source),(tree,docs))
        p.unlink();p.symlink_to(h.DOCUMENTS[1]);git("add",".");git("commit","-qm","symlink")
        with self.assertRaises(ValueError):h.source_documents(self.repo,git("rev-parse","HEAD").decode().strip())

    def test_local_outputs_exact_missing_corrupt_and_symlink(self):
        workspace=self.repo/"recovery";m={"outputs":{},"build_context":{}}
        for name,rel in h.OUTPUTS.items():
            raw=name.encode();p=workspace/"selected"/h.PROJECT/"build"/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
            m["outputs"][name]={"path":rel,**h.identity(raw)}
        for name,key in (("sdkconfig","sdkconfig"),("dependencies.lock","dependency_lock")):
            p=workspace/"selected"/h.PROJECT/name;p.write_bytes(name.encode());m["build_context"][key]=h.identity(name.encode())
        published=workspace/h.OUTPUTS["zip"];published.write_bytes(b"zip");m["offline_recovered_archive"]=h.identity(b"zip")
        h.verify_workspace(workspace,m)
        p=workspace/"selected"/h.PROJECT/"build"/h.OUTPUTS["map"]
        p.write_bytes(b"bad")
        with self.assertRaises(ValueError):h.verify_workspace(workspace,m)
        p.unlink()
        with self.assertRaises(OSError):h.verify_workspace(workspace,m)
        p.symlink_to(published)
        with self.assertRaises(OSError):h.verify_workspace(workspace,m)
        p.unlink();p.write_bytes(b"map");published.write_bytes(b"bad")
        with self.assertRaises(ValueError):h.verify_workspace(workspace,m)

    def test_audit_and_qualification_publication_exclusive(self):
        t=self.r["target"]
        (self.repo/"selected-link.log").write_text("\n".join(prefix+json.dumps(t[key]) for key,prefix in h.AUDIT.items()))
        out=self.repo/h.NAME
        with patch.object(h,"source_documents",return_value=(self.tree,self.docs)), patch.object(h,"verify_workspace") as verify:
            w=h.qualify(self.repo,self.source,self.repo,t["clean_reproducibility"],t["local_recovery"],self.repo/"recovery",out)
            verify.assert_called_once_with(self.repo/"recovery",w["manifest"])
            self.assertEqual(w,h.witness(self.make()));self.assertEqual(out.read_bytes(),h.canonical(w["manifest"]))
            with self.assertRaises(FileExistsError):h.qualify(self.repo,self.source,self.repo,t["clean_reproducibility"],t["local_recovery"],self.repo/"recovery",out)
            self.assertEqual(out.read_bytes(),h.canonical(w["manifest"]))
        for lines in ([],["M {\"x\":1}","M {\"x\":1}"],["M {\"x\":1,\"x\":2}"]):
            with self.assertRaises(ValueError):h.audit_rows(lines,"M ")


if __name__ == "__main__":
    unittest.main()
