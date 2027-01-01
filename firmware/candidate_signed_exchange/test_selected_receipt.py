"""Host refusal tests; exact real-package round trip is in PackageTests."""
import copy
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import subprocess
import sys

import selected_build as driver
from selected_receipt import extract_anchor, load_anchor, verify_bound_archive, MAX_RECEIPT
from selected_quarantine_package import sha

RECEIPT = Path(__file__).resolve().parents[2] / "spec/review/CANDIDATE-SELECTED-SPDX-EXPORT-REV706-VERIFIED.json"
DIGEST = "c92a8ef5a0c01093c20a8b40ffeafcc12062769d9b7c8ba63965e3b4fda97364"


class ReceiptTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = RECEIPT.read_bytes()
        assert sha(cls.raw) == DIGEST
        cls.r = json.loads(cls.raw)

    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.tmp = Path(t.name)

    def changed(self, fn):
        r = copy.deepcopy(self.r)
        fn(r)
        raw = json.dumps(r).encode()
        with self.assertRaises((ValueError, KeyError, TypeError)):
            extract_anchor(raw, sha(raw))

    def test_exact_historical_receipt(self):
        anchor = load_anchor(RECEIPT, DIGEST)
        self.assertEqual(anchor.revision, 706)
        self.assertEqual(anchor.source_commit, self.r["tested_commit"])
        self.assertEqual(anchor.archive_sha256, self.r["target"]["quarantine_package"]["archive_sha256"])
        self.assertFalse(anchor.summary()["archive_verified"])
        self.assertFalse(anchor.summary()["receipt_authenticity_independently_established"])

    def test_cli_inspect_and_wrong_digest(self):
        program = str(Path(__file__).with_name("selected_receipt.py"))
        args = [sys.executable, "-B", program, "--receipt", str(RECEIPT), "--expected-receipt-sha256"]
        good = subprocess.run(args+[DIGEST], capture_output=True, check=True, text=True)
        self.assertFalse(json.loads(good.stdout)["archive_verified"])
        bad = subprocess.run(args+["0"*64], capture_output=True, text=True)
        self.assertEqual(bad.returncode, 1)
        self.assertEqual(bad.stdout, "")

    def test_tampered_receipt_and_noncanonical_sha(self):
        for raw,digest in ((self.raw+b" ",DIGEST), (self.raw,DIGEST.upper()), (self.raw,"0"*64)):
            with self.assertRaisesRegex(ValueError,"SHA-256"):
                extract_anchor(raw,digest)

    def test_duplicate_key_and_resource_bound(self):
        for raw in (b'{"schema_version":1,"schema_version":1}',b" "* (MAX_RECEIPT+1)):
            with self.assertRaises(ValueError):
                extract_anchor(raw,sha(raw))

    def test_scope_and_authority(self):
        for name,value in (("release_authorized",True),("write_authorized",True),("product_acceptance",1),
                           ("independent_acceptance",True),("physical_operation_authorized",True),("status","PENDING_EXACT_CI")):
            self.changed(lambda r,name=name,value=value:r.__setitem__(name,value))

    def test_exact_job_binding(self):
        self.changed(lambda r:r["workflows"]["jobs"][0].update(head_sha="a"*40))
        self.changed(lambda r:r["workflows"]["jobs"][0].update(exact_checkout_verified=False))
        self.changed(lambda r:r["target"].update(job_id=999))
        self.changed(lambda r:r["workflows"]["run_ids"].pop())

    def test_package_and_spdx_binding(self):
        self.changed(lambda r:r["target"]["quarantine_package"].update(source_commit="a"*40))
        self.changed(lambda r:r["target"]["quarantine_package"].update(flash_authorized=True))
        self.changed(lambda r:r["target"]["quarantine_package"]["member_sha256"].pop("selected-build-inputs.spdx.json"))
        self.changed(lambda r:r["target"]["spdx_export"].update(complete_sbom=True))
        self.changed(lambda r:r["target"]["quarantine_manifest"]["manifest"].update(schema_version=6))
        self.changed(lambda r:r["target"]["selected_runtime"].update(image_sha256="a"*64))

    def test_repro_and_recovery_binding(self):
        self.changed(lambda r:r["target"]["clean_reproducibility"]["byte_identical"].update(spdx=False))
        self.changed(lambda r:r["target"]["clean_reproducibility"]["attempts"][0]["outputs"]["zip"].update(sha256="0"*64))
        self.changed(lambda r:r["target"]["local_recovery"].update(network_acquisition=True))

    def test_symlink_receipt_and_ancestry(self):
        p = self.tmp/"alias";p.symlink_to(RECEIPT)
        with self.assertRaises(OSError):
            load_anchor(p,DIGEST)
        p.unlink();p.symlink_to(RECEIPT.parent,target_is_directory=True)
        with self.assertRaises(OSError):
            load_anchor(p/RECEIPT.name,DIGEST)

    def test_wrong_archive_refused_before_semantics(self):
        p = self.tmp/"archive.zip";p.write_bytes(b"wrong")
        with patch("selected_receipt.verify_archive_bytes") as verify:
            with self.assertRaisesRegex(ValueError,"differs from trusted receipt"):
                verify_bound_archive(p,load_anchor(RECEIPT,DIGEST))
            verify.assert_not_called()

    def test_recovery_parser_binds_before_execute(self):
        args=["recover-receipt","--receipt",str(RECEIPT),"--dependency-project",str(self.tmp),
              "--workspace",str(self.tmp/"new"),"--expected-receipt-sha256"]
        with patch.object(driver,"execute") as execute:
            self.assertEqual(driver.main(args+["0"*64]),1)
            execute.assert_not_called()
            self.assertEqual(driver.main(args+[DIGEST]),0)
            parsed=execute.call_args.args[0]
            self.assertEqual(parsed.mode,"recover")
            self.assertEqual(parsed.expected_source,self.r["tested_commit"])
            self.assertEqual(parsed.expected_sha256,self.r["target"]["quarantine_package"]["archive_sha256"])
            self.assertEqual(parsed.receipt_anchor.tested_tree,self.r["tested_tree"])
        self.assertFalse((self.tmp/"new").exists())

    def test_recovery_refuses_observation_drift_before_publication(self):
        # This is a synthetic log/publication fixture, not an SDK receipt.
        anchor=load_anchor(RECEIPT,DIGEST)
        raw=b"fixture bytes, not firmware"
        digest=sha(raw)
        from dataclasses import replace
        package=dict(anchor.package,archive_sha256=digest,archive_bytes=len(raw))
        anchor=replace(anchor,archive_sha256=digest,package=package)
        selected=self.tmp/"selected";build=selected/driver.PROJECT/"build";build.mkdir(parents=True)
        (build/driver.ARCHIVE).write_bytes(raw)
        log=selected/"selected-link.log"
        pre="THERMION_SELECTED_QUARANTINE_ANCHORED_VERIFY "+json.dumps(dict(source_commit=anchor.source_commit,
            archive_sha256=digest,canonical_encoding_verified=True,expected_identity_verified=True,
            physical_operation_authorized=False,release_authorized=False))+"\n"
        out=self.tmp/"out.zip"
        for rows in ("", "THERMION_SELECTED_QUARANTINE_PACKAGE "+json.dumps(dict(package,release_authorized=True))+"\n"):
            log.write_text(pre+rows)
            with self.assertRaisesRegex(ValueError,"observations differ"):
                driver.publish_recovery(selected,out,anchor.source_commit,digest,anchor)
            self.assertFalse(out.exists())
        log.write_text(pre+"THERMION_SELECTED_QUARANTINE_PACKAGE "+json.dumps(package)+"\n")
        self.assertTrue(driver.publish_recovery(selected,out,anchor.source_commit,digest,anchor)["local_publication_verified"])
        self.assertEqual(out.read_bytes(),raw)


if __name__ == "__main__":
    unittest.main()
