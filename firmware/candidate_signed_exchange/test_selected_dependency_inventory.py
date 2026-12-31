import hashlib
import tempfile
import unittest
from pathlib import Path
from selected_dependency_inventory import compile_inventory, link_archive_inventory, license_files, validate_license_observations

class InventoryTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root=Path(self.tmp.name)
        self.build=root/"build";self.sdk=root/"sdk";self.first=root/"first"
        for p in (self.build,self.sdk,self.first):p.mkdir()
        self.roots=[("build",self.build),("sdk",self.sdk),("first_party",self.first)]
        self.src=self.sdk/"components"/"freertos"/"task.c"
        self.src.parent.mkdir(parents=True);self.src.write_text("synthetic")
        self.archive=self.build/"esp-idf"/"freertos"/"libfreertos.a"
        self.archive.parent.mkdir(parents=True);self.archive.write_bytes(b"archive")
        self.header="Linker script and memory map\n"
        self.commands=[{"file":str(self.src),"directory":str(self.build)}]

    def test_compile(self):
        files, groups=compile_inventory(self.commands,self.roots)
        self.assertEqual(groups,{"sdk/components/freertos":1})
        self.assertEqual(files["sdk/components/freertos/task.c"]["bytes"],9)

    def test_duplicate(self):
        with self.assertRaises(ValueError):compile_inventory(self.commands*2,self.roots)

    def test_unclassified(self):
        outside=Path(self.tmp.name)/"outside.c";outside.write_text("x")
        with self.assertRaises(ValueError):compile_inventory([{"file":str(outside),"directory":str(self.build)}],self.roots)

    def test_load_dedup(self):
        row="LOAD esp-idf/freertos/libfreertos.a\n"
        out=link_archive_inventory(self.header+row+row,self.build,self.roots)
        self.assertEqual(len(out),1)
        self.assertEqual(out["build/esp-idf/freertos/libfreertos.a"]["bytes"],7)

    def test_missing_section(self):
        with self.assertRaises(ValueError):link_archive_inventory("LOAD esp-idf/freertos/libfreertos.a",self.build,self.roots)

    def test_missing_archive(self):
        with self.assertRaises(ValueError):link_archive_inventory(self.header,self.build,self.roots)

    def test_license_escape(self):
        outside=Path(self.tmp.name)/"LICENSE";outside.write_text("synthetic")
        (self.sdk/"LICENSE").symlink_to(outside)
        with self.assertRaises(ValueError):license_files(self.sdk,"sdk")

    def test_license_selection(self):
        (self.sdk/"LICENSE.md").write_text("synthetic")
        (self.sdk/"unrelated.txt").write_text("synthetic")
        self.assertEqual(list(license_files(self.sdk,"sdk")),["sdk/LICENSE.md"])

    def test_observed_license_identity_domains(self):
        empty={"bytes":0,"sha256":hashlib.sha256(b"").hexdigest()}
        validate_license_observations({"sdk/LICENSE":empty,"sdk/components/freertos/x/COPYING":empty,
                                       "managed/libsodium/LICENSE":empty},"build_distribution",{"freertos"})
        validate_license_observations({"toolchain/share/licenses/gcc/testsuite/LICENSE":empty},"toolchain")

    def test_unassociated_observed_license_refusals(self):
        identity={"bytes":4,"sha256":"a"*64}
        for name,record,label in (
            ("toolchain/share/licenses/gcc/../LICENSE",identity,"toolchain"),
            ("toolchain/share/licenses/gcc/not-license.txt",identity,"toolchain"),
            ("sdk/LICENSE",identity,"toolchain"),
            ("toolchain/LICENSE",identity,"build_distribution"),
            ("sdk/components/unobserved/LICENSE",identity,"build_distribution"),
            ("toolchain/LICENSE",{"bytes":True,"sha256":"a"*64},"toolchain"),
            ("toolchain/LICENSE",{"bytes":0,"sha256":"a"*64},"toolchain"),
            ("toolchain/LICENSE",{**identity,"license_concluded":"MIT"},"toolchain"),
        ):
            with self.subTest(name=name,record=record),self.assertRaises(ValueError):
                validate_license_observations({name:record},label,{"freertos"})

if __name__=="__main__":unittest.main()
