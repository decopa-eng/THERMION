"""Host refusal tests; exact real-package round trip is in PackageTests."""
import copy
from dataclasses import replace
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import subprocess
import sys
import zipfile

import selected_build as driver
from selected_receipt import extract_anchor, load_anchor, verify_bound_archive, MAX_RECEIPT
from selected_quarantine_package import sha
from selected_observed_notices import FLAGS, PATH as NOTICE_PATH, SCOPE as NOTICE_SCOPE, MARKER as NOTICE_MARKER, build_notices, canonical, identity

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

    def test_exact_web_asset_receipt_and_target_association(self):
        path = RECEIPT.with_name("CANDIDATE-SELECTED-CONNECTIVITY-REV713-VERIFIED.json")
        anchor = load_anchor(path, "2f750227f7031a81d16144186f44c7e5dc77a93dd21468e917ab8bc71481d4e4")
        record = json.loads(path.read_bytes())
        self.assertEqual(anchor.revision, 713)
        self.assertFalse(anchor.summary()["archive_verified"])
        jobs = record["workflows"]["jobs"]
        other = next(j for j in jobs if j["name"] == "isolated-link"
                     and j["id"] != record["target"]["job_id"])
        for mutate in (
            lambda r: r["target"].update(job_id=other["id"]),
            lambda r: r["workflows"]["runs"][0].update(name="unknown workflow"),
            lambda r: r["workflows"]["runs"][0].update(name=r["workflows"]["runs"][1]["name"]),
            lambda r: r["workflows"]["jobs"][0].update(run_id=r["workflows"]["jobs"][-1]["run_id"]),
            lambda r: r["workflows"]["jobs"][0].update(id=r["workflows"]["jobs"][-1]["id"]),
            lambda r: r["workflows"]["jobs"][0].update(run_id=True),
            lambda r: r["workflows"]["jobs"][0].update(conclusion="failure"),
            lambda r: r["workflows"]["jobs"].pop(),
        ):
            changed = copy.deepcopy(record)
            mutate(changed)
            with self.assertRaises((ValueError, KeyError, TypeError)):
                self.extract_record(changed)

    def test_historical_web_profile_without_plan_job(self):
        path = RECEIPT.with_name("CANDIDATE-SELECTED-PRODUCT-WEB-UI-REV710-VERIFIED.json")
        raw = path.read_bytes()
        self.assertEqual(extract_anchor(raw, "7d16346d2cf46b184940624910d7539224ebf141c9e2e23511458d2e05d1a9b8").revision, 710)
        record = json.loads(raw)
        record["revision"] = 715
        with self.assertRaisesRegex(ValueError, "workflow profile"):
            self.extract_record(record)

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


    def future_receipt(self):
        # Synthetic receipt shape, never an assertion that a later real SDK
        # build has been independently accepted.
        record = copy.deepcopy(self.r)
        record["revision"] = 708
        target = record["target"]
        marker = {"path": NOTICE_PATH, "scope": NOTICE_SCOPE, "source_commit":record["tested_commit"],
                  "inventory_sha256":target["spdx_export"]["inventory_sha256"], "bytes": 2400000,
                  "sha256":"d"*64,"file_count":107,"file_counts":{"sdk":17,"managed":1,"toolchain":89},
                  "empty_file_count":1,"raw_bytes":1800000,**FLAGS}
        target["observed_license_notices"] = marker
        repro = target["clean_reproducibility"]
        repro["byte_identical"]["notices"] = True
        for attempt in repro["attempts"]:
            attempt["outputs"]["notices"] = {"bytes": marker["bytes"], "sha256": marker["sha256"]}
        return record

    def extract_record(self, record):
        raw = json.dumps(record).encode()
        return extract_anchor(raw, sha(raw))

    def test_rev708_receipt_requires_notice_and_exact_comparator(self):
        anchor = self.extract_record(self.future_receipt())
        self.assertEqual(anchor.revision,708)
        self.assertEqual(anchor.notices["file_count"],107)
        self.assertFalse(anchor.summary()["notices_verified"])
        for change in (
            lambda r:r["target"].pop("observed_license_notices"),
            lambda r:r["target"]["observed_license_notices"].update(source_commit="b"*40),
            lambda r:r["target"]["observed_license_notices"].update(inventory_sha256="b"*64),
            lambda r:r["target"]["observed_license_notices"].update(effective_license_determined=True),
            lambda r:r["target"]["observed_license_notices"].update(file_counts={"sdk":18,"managed":1,"toolchain":88}),
            lambda r:r["target"]["observed_license_notices"].update(raw_bytes=1),
            lambda r:r["target"]["observed_license_notices"].update(empty_file_count=0),
            lambda r:r["target"]["clean_reproducibility"]["byte_identical"].pop("notices"),
            lambda r:r["target"]["clean_reproducibility"]["byte_identical"].update(notices=False),
            lambda r:r["target"]["clean_reproducibility"]["attempts"][0]["outputs"]["notices"].update(sha256="e"*64),
            lambda r:r["target"]["clean_reproducibility"]["attempts"][1]["outputs"].pop("notices"),
            lambda r:r.update(revision=707),
        ):
            record=self.future_receipt()
            change(record)
            with self.assertRaises((ValueError,KeyError,TypeError)):
                self.extract_record(record)

    def test_historical_receipt_stays_compatible_without_notice(self):
        record = copy.deepcopy(self.r)
        record["revision"] = 707
        anchor=self.extract_record(record)
        self.assertIsNone(anchor.notices)
        self.assertFalse(anchor.summary()["notices_verified"])
        program = str(Path(__file__).with_name("selected_receipt.py"))
        result=subprocess.run([sys.executable,"-B",program,"--receipt",str(RECEIPT),
            "--expected-receipt-sha256",DIGEST,"--notices",str(self.tmp/"unknown")],
            capture_output=True,text=True)
        self.assertEqual(result.returncode,1)
        self.assertIn("--notices requires --archive",result.stderr)

    def notice_archive_fixture(self):
        # ZIP fixture is just an input to the notice semantic replay; no
        # claim that its synthetic metadata-only entries are a valid app.
        original=self.extract_record(self.future_receipt())
        roots={name:self.tmp/name for name in ("sdk","managed","toolchain")}
        for root in roots.values():
            root.mkdir()
        (roots["sdk"]/"LICENSE").write_bytes(b"a")
        inv=canonical({"source_commit":original.source_commit,
            "license_file_evidence":{"sdk/LICENSE":identity(b"a")},
            "sdk_component_dispositions":{},"sbom_evidence":{"toolchain_license_file_evidence":{}}})
        sidecar,marker=build_notices(inv,roots)
        sink=io.BytesIO()
        with zipfile.ZipFile(sink,"w",compression=zipfile.ZIP_STORED) as archive:
            archive.writestr("selected-dependency-inventory.json",inv)
        raw=sink.getvalue()
        digest=sha(raw)
        package=dict(original.package,archive_sha256=digest,archive_bytes=len(raw),
                     member_sha256={**original.package["member_sha256"],
                         "selected-dependency-inventory.json":sha(inv)})
        return replace(original,archive_sha256=digest,package=package,notices=marker),raw,sidecar

    def test_notice_semantic_replay_against_exact_archive_snapshot(self):
        anchor,raw,sidecar=self.notice_archive_fixture()
        p=self.tmp/"archive.zip";p.write_bytes(raw)
        n=self.tmp/"notices.json";n.write_bytes(sidecar)
        with patch("selected_receipt.verify_archive_bytes",return_value=anchor.package):
            result=verify_bound_archive(p,anchor,n)
            self.assertTrue(result["archive_verified"])
            self.assertTrue(result["notices_verified"])
            self.assertFalse(verify_bound_archive(p,anchor)["notices_verified"])
            for bad in (b"wrong",sidecar+b" "):
                n.write_bytes(bad)
                with self.assertRaisesRegex(ValueError,"notice sidecar differs"):
                    verify_bound_archive(p,anchor,n)
            # A self-consistent new receipt hash cannot make altered
            # observed bytes valid against the exact ZIP inventory.
            n.write_bytes(sidecar.replace(b"YQ==",b"Yg=="))
            altered=replace(anchor,notices={**anchor.notices,"sha256":sha(n.read_bytes())})
            with self.assertRaisesRegex(ValueError,"observed notice byte mismatch"):
                verify_bound_archive(p,altered,n)

    def test_notice_recovery_refuses_missing_duplicate_or_changed_before_publication(self):
        anchor,raw,sidecar=self.notice_archive_fixture()
        selected=self.tmp/"selected";build=selected/driver.PROJECT/"build";build.mkdir(parents=True)
        (build/driver.ARCHIVE).write_bytes(raw)
        notice=build/NOTICE_PATH;notice.write_bytes(sidecar)
        log=selected/"selected-link.log"
        pre="THERMION_SELECTED_QUARANTINE_ANCHORED_VERIFY "+json.dumps(dict(
            source_commit=anchor.source_commit,archive_sha256=anchor.archive_sha256,
            canonical_encoding_verified=True,expected_identity_verified=True,
            physical_operation_authorized=False,release_authorized=False))+"\n"
        pre+="THERMION_SELECTED_QUARANTINE_PACKAGE "+json.dumps(anchor.package)+"\n"
        marker=NOTICE_MARKER+json.dumps(anchor.notices)+"\n"
        out=self.tmp/"output.zip"
        for lines in ("",marker+marker,NOTICE_MARKER+json.dumps(dict(anchor.notices,release_authorized=True))+"\n"):
            log.write_text(pre+lines)
            with self.assertRaisesRegex(ValueError,"recovered notice observations"):
                driver.publish_recovery(selected,out,anchor.source_commit,anchor.archive_sha256,anchor)
            self.assertFalse(out.exists())
        log.write_text(pre+marker)
        notice.write_bytes(sidecar+b" ")
        with self.assertRaisesRegex(ValueError,"notice sidecar differs"):
            driver.publish_recovery(selected,out,anchor.source_commit,anchor.archive_sha256,anchor)
        self.assertFalse(out.exists())
        notice.write_bytes(sidecar)
        self.assertTrue(driver.publish_recovery(selected,out,anchor.source_commit,anchor.archive_sha256,anchor)["notices_verified"])
        self.assertEqual(out.read_bytes(),raw)
        self.assertEqual(notice.read_bytes(),sidecar)


if __name__ == "__main__":
    unittest.main()
