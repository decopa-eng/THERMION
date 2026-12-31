import json
from pathlib import Path
import tempfile
import unittest
import zipfile
from selected_quarantine_package import (build_archive, verify_archive, sha, FALSE_FLAGS, NAMES)

class PackageTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup);self.root=Path(t.name)
        self.app=self.root/"app.bin";self.app.write_bytes(b"quarantine")
        self.manifest=self.root/"manifest.json";self.inventory=self.root/"inventory.json"
        self.output=self.root/"package.zip"
        self.inv={"scope":"SELECTED_BUILD_INPUT_INVENTORY_NOT_LINKED_CODE_OR_LICENSE_ACCEPTANCE",
                  "source_commit":"1"*40,"complete_sbom":False,"license_review_complete":False,
                  "release_authorized":False,"write_authorized":False,"artifact_uploaded":False}
        self.m={"scope":"QUARANTINED_SELECTED_APP_BUILD_MANIFEST_ONLY","archive_created":False,
                "source_commit":"1"*40,"app_payload":{"bytes":10,"sha256":sha(self.app.read_bytes())},
                "image_identity":{"image_sha256":sha(self.app.read_bytes())},
                "generated_partition_fit":{"image_bytes":10,"remaining_app_bytes":90,
                    "app_slot":{"kind":0,"subtype":0,"flags":0,"size":100},
                    "device_geometry_verified":False,"ota_admitted":False,"write_authorized":False},
                **{k:False for k in FALSE_FLAGS}}
        self.write_inputs()

    def write_inputs(self):
        self.inventory.write_text(json.dumps(self.inv))
        self.m["dependency_inventory"]={"sha256":sha(self.inventory.read_bytes()),
                                        "bytes":self.inventory.stat().st_size}
        self.manifest.write_text(json.dumps(self.m))

    def create(self):
        return build_archive(self.app,self.manifest,self.inventory,self.output)

    def test_roundtrip(self):
        result=self.create()
        self.assertEqual(result,verify_archive(self.output))
        self.assertFalse(result["flash_authorized"])
        self.assertFalse(result["ota_admitted"])
        with zipfile.ZipFile(self.output) as z:self.assertEqual(tuple(z.namelist()),NAMES)

    def test_determinism(self):
        first=self.create()
        other=self.root/"other.zip"
        second=build_archive(self.app,self.manifest,self.inventory,other)
        self.assertEqual(first["archive_sha256"],second["archive_sha256"])

    def test_no_overwrite(self):
        self.create()
        with self.assertRaises(FileExistsError):self.create()

    def test_app_tamper(self):
        self.app.write_bytes(b"tampered")
        with self.assertRaises(ValueError):self.create()

    def test_invented_authority(self):
        self.m["ota_admitted"]=True;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_bad_inventory_binding(self):
        self.inventory.write_text("{}")
        with self.assertRaises(ValueError):self.create()

    def test_wrong_inventory_source(self):
        self.inv["source_commit"]="2"*40;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_bad_slot(self):
        self.m["generated_partition_fit"]["app_slot"]["subtype"]=16;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_extra_member(self):
        self.create()
        with zipfile.ZipFile(self.output,"a") as z:z.writestr("unexpected.bin",b"bad")
        with self.assertRaises(ValueError):verify_archive(self.output)

    def test_symlink(self):
        link=self.root/"link";link.symlink_to(self.app)
        with self.assertRaises(ValueError):build_archive(link,self.manifest,self.inventory,self.output)

if __name__=="__main__":unittest.main()
