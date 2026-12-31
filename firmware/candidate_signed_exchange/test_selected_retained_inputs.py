import tempfile
import unittest
from pathlib import Path
from selected_dependency_inventory import evidence
from selected_retained_inputs import allocated_sections, attribution, sbom_evidence, toolchain_license_evidence, union_bytes

HEADER = "Linker script and memory map\n"
ELF = """  [ 1] .flash.text PROGBITS 42000000 001000 000040 00 AX 0 0 4
  [ 2] .dram0.bss NOBITS 3fc80000 002000 000010 00 WA 0 0 4
  [ 3] .debug_info PROGBITS 00000000 003000 000100 00 0 0 1
"""
TEXT = """.flash.text  0x42000000 0x40
 .text.a 0x42000000 0x10 esp-idf/a/liba.a(a.o)
 .text.really_long_name
         0x42000010 0x10 esp-idf/a/liba.a(b.obj)
 .text.alias 0x42000008 0x08 esp-idf/a/liba.a(a.o)
 .text.direct 0x42000020 0x08 direct.o
 *fill* 0x42000028 0x18
.dram0.bss 0x3fc80000 0x10
 .bss.x 0x3fc80000 0x4 esp-idf/a/liba.a(b.obj)
.debug_info 0x0 0x100
 .debug 0x0 0x5 esp-idf/a/liba.a(dead.o)
"""

class AttributionTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.build=Path(tmp.name)/"build";self.build.mkdir()
        self.toolchain=Path(tmp.name)/"toolchain";self.toolchain.mkdir()
        self.archive=self.build/"esp-idf/a/liba.a";self.archive.parent.mkdir(parents=True)
        self.archive.write_bytes(b"fixture archive");(self.build/"direct.o").write_bytes(b"fixture object")
        self.archives={"build/esp-idf/a/liba.a":evidence(self.archive)}
        self.roots=[("build",self.build),("toolchain",self.toolchain)]
        self.sections=allocated_sections(ELF)
        self.list_members=lambda p:["a.o","b.obj","dead.o"]

    def run_map(self,text=TEXT):
        return attribution(HEADER+text,self.sections,self.build,self.roots,self.archives,self.list_members)

    def test_elf_alloc_only(self):
        self.assertEqual(self.sections,{".flash.text":(0x42000000,64),".dram0.bss":(0x3fc80000,16)})

    def test_no_elf_text(self):
        with self.assertRaises(ValueError):allocated_sections(ELF.replace(".flash.text",".not_text"))

    def test_retained_not_loaded_or_discarded(self):
        pre="Discarded input sections\n .text 0x0 0x4 esp-idf/a/liba.a(dead.o)\n"
        link=attribution(pre+HEADER+TEXT,self.sections,self.build,self.roots,self.archives,self.list_members)
        self.assertEqual({x["member"] for x in link["retained_inputs"]},{"a.o","b.obj",None})
        self.assertEqual(link["allocated_sections"][".flash.text"]["attributed_union_bytes"],40)
        self.assertEqual(link["allocated_sections"][".flash.text"]["unattributed_bytes"],24)

    def test_nonzero_bounds(self):
        out=self.run_map(TEXT.replace(" .text.direct 0x42000020 0x08 direct.o"," .text.direct 0x4200003c 0x08 direct.o"))
        self.assertEqual(out["unresolved_map_rows"],{"outside_elf_section":1})
        self.assertFalse(out["direct_object_evidence"])

    def test_member_not_present(self):
        self.list_members=lambda p:["a.o"]
        out=self.run_map()
        self.assertEqual(out["unresolved_map_rows"]["archive_member_missing_or_ambiguous"],2)

    def test_duplicate_member(self):
        self.list_members=lambda p:["a.o","b.obj","b.obj"]
        self.assertEqual(self.run_map()["unresolved_map_rows"]["archive_member_missing_or_ambiguous"],2)

    def test_unclassified_path(self):
        p=self.build.parent/"outside.o";p.write_bytes(b"x")
        out=self.run_map(TEXT.replace("direct.o",str(p)))
        self.assertEqual(out["unresolved_map_rows"]["unresolved_input_path"],1)

    def test_archive_changed(self):
        self.archive.write_bytes(b"changed")
        with self.assertRaises(ValueError):self.run_map()

    def test_no_retained(self):
        with self.assertRaises(ValueError):self.run_map(TEXT.replace("esp-idf/a/liba.a","missing.a"))

    def test_coverage_union(self):
        self.assertEqual(union_bytes([(2,3),(0,5),(7,9),(0,5)]),7)

    def test_license_evidence(self):
        (self.toolchain/"COPYING3.LIB").write_text("synthetic")
        (self.toolchain/"LICENSE.txt").write_text("synthetic")
        (self.toolchain/"not-license.txt").write_text("synthetic")
        self.assertEqual(len(toolchain_license_evidence(self.toolchain)),2)

    def test_no_license_conclusion(self):
        other="build/esp-idf/unused/libunused.a"
        inv={"link_archive_inputs":{**self.archives,other:{"sha256":"b"*64,"bytes":123}}}
        sbom=sbom_evidence(self.run_map(),inv,{})
        self.assertFalse(sbom["complete_sbom"])
        self.assertEqual(sbom["toolchain_license_disposition"],"NO_LICENSE_FILES_OBSERVED")
        self.assertTrue(all(x["license_concluded"]=="NOASSERTION" for x in sbom["components"]))
        self.assertEqual(next(x for x in sbom["components"] if x["build_input"]==other)["retention"],"LOAD_INPUT_RETENTION_UNRESOLVED")

if __name__=="__main__":unittest.main()
