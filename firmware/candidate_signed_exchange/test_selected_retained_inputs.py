import tempfile
from collections import defaultdict
import hashlib
import subprocess
import shutil
import json
import unittest
from pathlib import Path
from selected_dependency_inventory import evidence
from selected_archive_occurrences import (archive_occurrences, allocated_member_sections, compile_object_index,
                                          compile_match, symbol_evidence, member_symbol_evidence,
                                          corroborate_duplicate)
from selected_retained_inputs import (allocated_sections, attribution, sbom_evidence, toolchain_license_evidence,
                                      union_bytes, uncovered_spans, classify_provenance, observed_source_license_tags,
                                      allocated_section_records, recompute_linker_gap)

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
        self.sections_by_offset={}
        self.compiled={}
    def inspect(self,p):
        out=defaultdict(list)
        for i,name in enumerate(self.list_members(p)):
            out[name].append({"occurrence":len(out[name])+1,"payload_offset":100+i*100,
                              "bytes":10,"sha256":hashlib.sha256(str(i).encode()).hexdigest()})
        return dict(out)
    def inspect_sections(self,p,occurrence):
        return self.sections_by_offset.get(occurrence["payload_offset"],set())

    def run_map(self,text=TEXT):
        return attribution(HEADER+text,self.sections,self.build,self.roots,self.archives,self.inspect,self.inspect_sections,self.compiled,
                           elf_section_rows={k:v[2] for k,v in allocated_section_records(ELF).items()})

    def test_elf_alloc_only(self):
        self.assertEqual(self.sections,{".flash.text":(0x42000000,64),".dram0.bss":(0x3fc80000,16)})

    def test_no_elf_text(self):
        with self.assertRaises(ValueError):allocated_sections(ELF.replace(".flash.text",".not_text"))

    def test_retained_not_loaded_or_discarded(self):
        pre="Discarded input sections\n .text 0x0 0x4 esp-idf/a/liba.a(dead.o)\n"
        link=attribution(pre+HEADER+TEXT,self.sections,self.build,self.roots,self.archives,self.inspect,self.inspect_sections,self.compiled)
        self.assertEqual({x["member"] for x in link["retained_inputs"]},{"a.o","b.obj",None})
        self.assertEqual(link["allocated_sections"][".flash.text"]["attributed_union_bytes"],40)
        self.assertEqual(link["allocated_sections"][".flash.text"]["unattributed_bytes"],24)

    def test_exact_map_spans_and_gap(self):
        link=self.run_map()
        row=next(r for r in link["retained_inputs"] if r["member"]=="a.o")
        self.assertEqual(row["sections"][".flash.text"]["map_spans"],
                         [[0x42000000,0x42000010],[0x42000008,0x42000010]])
        self.assertEqual(row["sections"][".flash.text"]["map_row_bytes"],24)
        self.assertEqual(row["sections"][".flash.text"]["union_bytes"],16)
        self.assertEqual(link["allocated_sections"][".flash.text"]["unattributed_spans"],[[0x42000028,0x42000040]])

    def test_explicit_fill_and_remaining_unknown(self):
        sections=self.run_map()["allocated_sections"]
        text=sections[".flash.text"]["linker_gap_evidence"]
        bss=sections[".dram0.bss"]["linker_gap_evidence"]
        self.assertEqual((text["elf_section_type"],text["explicit_fill_bytes"],text["unexplained_bytes"]),("PROGBITS",24,0))
        self.assertEqual(text["explicit_fill_spans"],[[0x42000028,0x42000040]])
        self.assertEqual((bss["elf_section_type"],bss["explicit_fill_bytes"],bss["unexplained_bytes"]),("NOBITS",0,12))

    def test_nobits_only_positive_fill_not_section_name(self):
        text=TEXT.replace(".debug_info 0x0"," *fill* 0x3fc80004 0x4 0000\n.debug_info 0x0")
        bss=self.run_map(text)["allocated_sections"][".dram0.bss"]["linker_gap_evidence"]
        self.assertEqual((bss["non_file_backed_fill_bytes"],bss["other_fill_bytes"],bss["unexplained_bytes"]),(4,0,8))

    def test_overlap_union_and_member_conflict(self):
        text=TEXT.replace(" *fill* 0x42000028 0x18"," *fill* 0x42000024 0x10\n *fill* 0x42000030 0x10\n *fill* 0x42000030 0x10")
        gap=self.run_map(text)["allocated_sections"][".flash.text"]["linker_gap_evidence"]
        self.assertEqual((gap["observed_fill_union_bytes"],gap["fill_conflict_bytes"],gap["explicit_fill_bytes"],gap["unexplained_bytes"]),(28,4,24,0))
        self.assertEqual(gap["fill_conflict_spans"],[[0x42000024,0x42000028]])

    def test_unresolved_input_blocks_explicit_fill(self):
        text=TEXT.replace(" *fill* 0x42000028 0x18"," .unknown 0x42000030 0x8 absent.o\n *fill* 0x42000028 0x18")
        gap=self.run_map(text)["allocated_sections"][".flash.text"]["linker_gap_evidence"]
        self.assertEqual((gap["explicit_fill_bytes"],gap["fill_conflict_bytes"],gap["unexplained_bytes"]),(16,8,8))
        self.assertEqual(gap["unexplained_spans"],[[0x42000030,0x42000038]])

    def test_malformed_outside_and_zero_fill_not_promoted(self):
        text=TEXT.replace(" *fill* 0x42000028 0x18"," *fill* 0x42000028 malformed\n *fill* 0x42000030 0x20\n *fill* 0x42000028 0x0\n 0x42000028 . = ALIGN (0x40)")
        out=self.run_map(text)
        self.assertEqual(out["unresolved_map_rows"],{"unparsed_linker_fill_row":1,"outside_elf_fill_section":1})
        gap=out["allocated_sections"][".flash.text"]["linker_gap_evidence"]
        self.assertEqual((gap["explicit_fill_bytes"],gap["unexplained_bytes"]),(0,24))

    def test_partial_outside_input_blocks_in_bounds_fill(self):
        text=TEXT.replace(" *fill* 0x42000028 0x18"," .unknown 0x42000038 0x10 absent.o\n *fill* 0x42000028 0x18")
        gap=self.run_map(text)["allocated_sections"][".flash.text"]["linker_gap_evidence"]
        self.assertEqual((gap["explicit_fill_bytes"],gap["fill_conflict_bytes"],gap["unexplained_bytes"]),(16,8,8))

    def test_elf_record_replay_rejects_wrong_bounds(self):
        row=allocated_section_records(ELF)[".flash.text"][2]
        with self.assertRaisesRegex(ValueError,"invalid ELF gap section record"):
            recompute_linker_gap(".flash.text",0x42000000,0x42000041,row,[],[],[])

    def test_uncovered_spans_overlap_and_empty(self):
        self.assertEqual(uncovered_spans(0,10,[(1,4),(3,7),(9,10)]),[[0,1],[7,9]])
        self.assertEqual(uncovered_spans(0,10,[]),[[0,10]])
        with self.assertRaises(ValueError):uncovered_spans(0,10,[(9,11)])

    def test_nonzero_bounds(self):
        out=self.run_map(TEXT.replace(" .text.direct 0x42000020 0x08 direct.o"," .text.direct 0x4200003c 0x08 direct.o"))
        self.assertEqual(out["unresolved_map_rows"],{"outside_elf_section":1})
        self.assertFalse(out["direct_object_evidence"])

    def test_member_not_present(self):
        self.list_members=lambda p:["a.o"]
        out=self.run_map()
        self.assertEqual(out["unresolved_map_rows"]["archive_member_missing"],2)

    def test_duplicate_member(self):
        self.list_members=lambda p:["a.o","b.obj","b.obj"]
        self.assertEqual(self.run_map()["unresolved_map_rows"]["archive_member_duplicate_unresolved"],2)

    def test_duplicate_unique_section(self):
        self.list_members=lambda p:["a.o","b.obj","b.obj"]
        self.sections_by_offset={200:{".text.really_long_name"},300:{".bss.x"}}
        out=self.run_map()
        self.assertEqual(out["historical_name_ambiguous_or_missing_rows"],2)
        self.assertEqual(len(out["resolved_duplicate_rows"]),2)
        self.assertFalse(out["unresolved_member_rows"])
        b=[x for x in out["retained_inputs"] if x["member"]=="b.obj"]
        self.assertEqual([x["archive_occurrence"]["occurrence"] for x in b],[1,2])

    def test_duplicate_no_guess_by_size_or_order(self):
        self.list_members=lambda p:["a.o","b.obj","b.obj"]
        self.sections_by_offset={200:{".text.really_long_name",".bss.x"},300:{".text.really_long_name",".bss.x"}}
        out=self.run_map()
        self.assertEqual(len(out["unresolved_member_rows"]),2)
        self.assertFalse(out["resolved_duplicate_rows"])

    def test_missing_wrapped_section_not_reused(self):
        self.list_members=lambda p:["a.o","b.obj","b.obj"]
        self.sections_by_offset={200:{".text.really_long_name"},300:{".bss.x"}}
        text=TEXT.replace(" .text.really_long_name\n"," .text.really_long_name\n *(intervening)\n")
        out=self.run_map(text)
        self.assertEqual(len(out["resolved_duplicate_rows"]),1)
        self.assertIsNone(out["unresolved_member_rows"][0]["input_section"])

    def test_compile_match_exact_hash_not_name(self):
        occ=self.inspect(self.archive)["a.o"][0]
        one={"source":"sdk/components/a/a.c","object":"build/a.o","source_sha256":"1"*64}
        self.compiled={(occ["sha256"],occ["bytes"]):[one]}
        row=next(x for x in self.run_map()["retained_inputs"] if x["member"]=="a.o")
        self.assertEqual(row["compile_match"],{"status":"UNIQUE_EXACT_COMPILE_OUTPUT_BYTES","candidates":[one]})
        self.assertEqual(compile_match(occ,{(occ["sha256"],occ["bytes"]):[one,{**one,"object":"build/other.o"}]})["status"],"AMBIGUOUS_IDENTICAL_COMPILE_OUTPUTS")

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

    def test_license_association_not_global(self):
        inv={"link_archive_inputs":self.archives,"sdk_component_dispositions":{"a":{}},
             "license_file_evidence":{"sdk/components/a/LICENSE":{"bytes":1},"sdk/components/b/LICENSE":{"bytes":2},"sdk/LICENSE":{"bytes":3}}}
        sbom=sbom_evidence(self.run_map(),inv,{"toolchain/share/licenses/gcc/COPYING":{"bytes":4}})
        a=next(x for x in sbom["components"] if x["kind"]=="archive")
        self.assertEqual(a["license_observations"]["observed_license_paths"],["sdk/components/a/LICENSE"])
        self.assertEqual(a["license_concluded"],"NOASSERTION")
    def test_no_license_conclusion(self):
        other="build/esp-idf/unused/libunused.a"
        inv={"link_archive_inputs":{**self.archives,other:{"sha256":"b"*64,"bytes":123}}}
        sbom=sbom_evidence(self.run_map(),inv,{})
        self.assertFalse(sbom["complete_sbom"])
        self.assertEqual(sbom["toolchain_license_disposition"],"NO_LICENSE_FILES_OBSERVED")
        self.assertTrue(all(x["license_concluded"]=="NOASSERTION" for x in sbom["components"]))
        self.assertEqual(next(x for x in sbom["components"] if x["build_input"]==other)["retention"],"LOAD_INPUT_RETENTION_UNRESOLVED")

class ProvenanceTests(unittest.TestCase):
    def test_source_license_table_coverage_and_declaration_shape(self):
        from selected_retained_inputs import validate_source_license_observations
        source="sdk/components/a/a.c"
        rows=[{"compile_match":{"status":"UNIQUE_EXACT_COMPILE_OUTPUT_BYTES","candidates":[{"source":source}]}}]
        inventory={"compile_input_files":{source:{"bytes":10,"sha256":"a"*64}}}
        record={"source":source,"source_sha256":"a"*64,"scope":"EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY","observed_spdx_identifiers":[]}
        validate_source_license_observations({source:record},rows,inventory)
        validate_source_license_observations({source:{**record,"observed_spdx_identifiers":["MIT","Zlib"]}},rows,inventory)
        for records in ({},{source:{**record,"observed_spdx_identifiers":"MIT"}},
                        {source:{**record,"observed_spdx_identifiers":["MIT","MIT"]}},
                        {source:{**record,"observed_spdx_identifiers":["Zlib","MIT"]}},
                        {source:{**record,"source_sha256":"b"*64}},
                        {source:{**record,"observed_spdx_identifiers":["x"*257]}}):
            with self.subTest(records=records),self.assertRaises(ValueError):
                validate_source_license_observations(records,rows,inventory)

    def test_exact_toolchain_input(self):
        row={"input":"toolchain/lib/libc.a","member":"same.o","compile_match":{"status":"NO_EXACT_COMPILE_OUTPUT"}}
        identity={"sha256":"a"*64,"bytes":200}
        self.assertEqual(classify_provenance(row,{"link_archive_inputs":{row["input"]:identity}}),
                         {"status":"EXACT_TOOLCHAIN_DISTRIBUTION_ARCHIVE_MEMBER","archive_identity":identity})
    def test_build_archive_without_match_is_unknown(self):
        row={"input":"build/esp-idf/a/liba.a","member":"same.o","compile_match":{"status":"NO_EXACT_COMPILE_OUTPUT"}}
        self.assertEqual(classify_provenance(row,{"link_archive_inputs":{row["input"]:{"sha256":"a"*64}}})["status"],
                         "UNKNOWN_SOURCE_NO_EXACT_COMPILE_OUTPUT")
    def test_source_header_only_exact_bytes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);path=root/"a.c"
            path.write_text("/* SPDX-License-Identifier: MIT OR Apache-2.0 */\nint a;")
            self.assertEqual(observed_source_license_tags("sdk/a.c",evidence(path),[("sdk",root)])["observed_spdx_identifiers"],
                             ["MIT OR Apache-2.0"])
            with self.assertRaises(ValueError):
                observed_source_license_tags("sdk/a.c",{"sha256":"a"*64,"bytes":1},[("sdk",root)])
    def test_toolchain_direct_notices_not_nested_fixtures(self):
        archive="toolchain/lib/gcc/riscv32-esp-elf/14/libgcc.a"
        direct="toolchain/share/licenses/gcc/COPYING.RUNTIME"
        nested=["toolchain/share/licenses/gcc/gcc/testsuite/LICENSE",
                "toolchain/share/licenses/gcc/libgo/LICENSE",
                "toolchain/share/licenses/gcc/zlib/LICENSE"]
        licenses={k:{"bytes":4,"sha256":"b"*64} for k in [direct,*nested]}
        inv={"link_archive_inputs":{archive:{"sha256":"a"*64,"bytes":200}}}
        link={"retained_inputs":[],"direct_object_evidence":{}}
        result=sbom_evidence(link,inv,licenses)
        self.assertEqual(result["components"][0]["license_observations"]["observed_license_paths"],[direct])
        self.assertEqual(result["toolchain_license_file_evidence"],licenses)
        self.assertEqual(result["components"][0]["license_concluded"],"NOASSERTION")

    def test_toolchain_libc_without_family_marker_remains_unknown(self):
        archive="toolchain/riscv32-esp-elf/lib/libc.a"
        licenses={"toolchain/share/licenses/newlib/COPYING":{"bytes":4},
                  "toolchain/share/licenses/picolibc/COPYING.NEWLIB":{"bytes":4}}
        result=sbom_evidence({"retained_inputs":[],"direct_object_evidence":{}},
                             {"link_archive_inputs":{archive:{"bytes":200}}},licenses)
        self.assertEqual(result["components"][0]["license_observations"]["observed_license_paths"],[])
        self.assertEqual(result["toolchain_license_file_evidence"],licenses)

    def test_sdk_root_not_component_license(self):
        inv={"link_archive_inputs":{"sdk/components/a/lib.a":{"sha256":"a"*64,"bytes":1}},
             "license_file_evidence":{"sdk/LICENSE":{"bytes":1}}}
        link={"retained_inputs":[],"direct_object_evidence":{}}
        obs=sbom_evidence(link,inv,{})["components"][0]["license_observations"]
        self.assertEqual(obs["observed_license_paths"],[])
        self.assertEqual(obs["observed_sdk_distribution_license_paths"],["sdk/LICENSE"])

class SymbolCorroborationTests(unittest.TestCase):
    def setUp(self):
        self.final = {"name":"exact", "section":".flash.text", "value":0x42000000,
                      "bytes":6, "type":"FUNC", "binding":"GLOBAL", "section_index":1}
        self.object = {**self.final, "section":".iram1.0", "value":0, "section_index":4}
        self.candidates = [({"occurrence":1}, {"symbols":[self.object],
                            "relocations_by_target_section":{".iram1.0":2}}),
                           ({"occurrence":2}, {"symbols":[{**self.object,"name":"other"}],
                            "relocations_by_target_section":{}})]
    def run_match(self, names=("exact",), final=None, candidates=None):
        return corroborate_duplicate(".iram1.0", ".flash.text", 0x42000000, 8,
              set(names), [self.final] if final is None else final,
              self.candidates if candidates is None else candidates)
    def test_unique_symbol_all_three(self):
        selected, proof = self.run_match()
        self.assertEqual(selected, 1)
        self.assertEqual(proof["candidates"][0]["target_section_relocations"], 2)
    def test_no_map_name_refuses(self):
        self.assertIsNone(self.run_match(names=())[0])
    def test_moved_final_symbol_refuses(self):
        self.assertIsNone(self.run_match(final=[{**self.final,"value":0x42000002}])[0])
    def test_both_candidates_refuse(self):
        self.assertIsNone(self.run_match(candidates=[self.candidates[0],
              ({"occurrence":2}, self.candidates[0][1])])[0])
    def test_uninspectable_candidate_refuses(self):
        self.assertIsNone(self.run_match(candidates=[self.candidates[0],({"occurrence":2},None)])[0])
    def test_readelf_symbol_and_relocation_parsing(self):
        meta = symbol_evidence("  [ 4] .iram1.0 PROGBITS 00000000 000040 000008 00 AX 0 0 2\n"
              "  12: 00000000 8 FUNC GLOBAL DEFAULT 4 exact\n"
              "  13: 00000000 4 FUNC GLOBAL DEFAULT UND external\n"
              "Relocation section '.rela.iram1.0' at offset 0x48 contains 2 entries:\n")
        self.assertEqual(len(meta["symbols"]),1)
        self.assertEqual(meta["symbols"][0]["name"],"exact")
        self.assertEqual(meta["relocations_by_target_section"],{".iram1.0":2})

class RealArchiveTests(unittest.TestCase):
    def test_real_duplicate_archive_occurrences(self):
        # Test on the actual pinned toolchain in C3 CI, or host GNU tools locally.
        prefix="riscv32-esp-elf-" if shutil.which("riscv32-esp-elf-gcc") else ""
        compiler=prefix+"gcc";ar=prefix+"ar";readelf=prefix+"readelf"
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);(root/"a").mkdir();(root/"b").mkdir()
            cmds=[]
            for name,func in (("a","foo"),("b","bar")):
                src=root/name/"same.c";obj=root/name/"same.o"
                src.write_text(f"int {func}(void){{return 1;}}\n")
                args=[compiler,"-ffunction-sections","-c",str(src),"-o",str(obj)]
                subprocess.run(args,check=True)
                cmds.append({"directory":str(root),"file":str(src),"arguments":args})
            archive=root/"liba.a"
            subprocess.run([ar,"qc",str(archive),str(root/"a/same.o"),str(root/"b/same.o")],check=True)
            rows=archive_occurrences(archive,ar)["same.o"]
            self.assertEqual(len(rows),2)
            self.assertNotEqual(rows[0]["payload_offset"],rows[1]["payload_offset"])
            self.assertIn(".text.foo",allocated_member_sections(archive,rows[0],readelf))
            self.assertIn(".text.bar",allocated_member_sections(archive,rows[1],readelf))
            meta=member_symbol_evidence(archive,rows[0],readelf)
            self.assertTrue(any(s["name"]=="foo" and s["section"]==".text.foo" and s["value"]==0
                                for s in meta["symbols"]))
            self.assertEqual(rows[0]["sha256"],evidence(root/"a/same.o")["sha256"])
            (root/"compile_commands.json").write_text(json.dumps(cmds))
            roots=[("build",root)]
            inv={"compile_input_files":{f"build/{n}/same.c":evidence(root/n/"same.c") for n in ("a","b")}}
            match,missing=compile_object_index(root,roots,inv)
            self.assertEqual(missing,0)
            self.assertEqual(compile_match(rows[1],match)["candidates"][0]["source"],"build/b/same.c")

if __name__=="__main__":unittest.main()
