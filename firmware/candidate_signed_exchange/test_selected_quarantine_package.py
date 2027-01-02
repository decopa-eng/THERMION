import json
import os
from unittest import mock
import hashlib
import struct
from selected_image_identity import audit_image_identity, audit_static_web_payload, audit_elf_image_sections, recompute_elf_image_sections
from selected_image_fit import audit_image_fit, audit_flash_parameters, recompute_partition_fit
from selected_retained_inputs import recompute_linker_gap, allocated_section_records
import subprocess
import sys
from pathlib import Path
import tempfile
import unittest
import zipfile
from selected_quarantine_package import (build_archive, assemble_archive, verify_archive, verify_archive_bytes,
                                         encode_archive, sums, sha, FALSE_FLAGS, NAMES)
from selected_spdx import PATH as SPDX_PATH, build_spdx, canonical

class PackageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Use the exact CI-local target build once per suite.
        build=Path(__file__).resolve().parent/"build"
        cls.real_app=(build/"thm_selected_runtime.bin").read_bytes()
        cls.real_elf=(build/"thm_selected_runtime.elf").read_bytes()
        cls.elf_identity=sha(cls.real_elf)
        cls.elf_records=allocated_section_records(subprocess.check_output(["riscv32-esp-elf-readelf","-SW",str(build/"thm_selected_runtime.elf")],text=True))
        cls.table=(build/"partition_table/partition-table.bin").read_bytes()
        cls.config=(build.parent/"sdkconfig").read_text()
        # Positive fixture uses the exact build-time asset and its actual BIN
        # segment, not arbitrary matching-looking digest strings.
        web=build.parent.parent/"web_ui"
        sys.path.insert(0,str(web))
        from pack_asset import encode
        from esptool.bin_image import LoadFirmwareImage
        raw=(web/"assets/index.html").read_bytes()
        gzip=encode(raw)
        image=LoadFirmwareImage("esp32c3",cls.real_app)
        matches=[(i,s.data.find(gzip)) for i,s in enumerate(image.segments) if gzip in s.data]
        assert len(matches)==1
        cls.preview_witness=audit_static_web_payload(cls.real_app,*matches[0],len(gzip),len(raw))


    def setUp(self):
        t=tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup);self.root=Path(t.name)
        self.elf_sha=self.elf_identity
        self.fit=audit_image_fit(self.config,self.table,len(self.real_app))
        self.app=self.root/"app.bin";self.app.write_bytes(self.real_app)
        self.manifest=self.root/"manifest.json";self.inventory=self.root/"inventory.json"
        self.output=self.root/"package.zip"
        self.real_text_address,_,real_row=self.elf_records[".flash.text"]
        self.real_text_file_offset=int(real_row.split("]",1)[1].split()[3],16)
        self.elf_section_row=f"[ 1] .flash.text PROGBITS {self.real_text_address:08x} {self.real_text_file_offset:06x} 00000a 00 AX 0 0 4"
        self.base_section={"address":self.real_text_address,"elf_bytes":10,"attributed_union_bytes":8,"unattributed_bytes":2,"unattributed_spans":[[self.real_text_address+8,self.real_text_address+10]],
                           "linker_gap_evidence":recompute_linker_gap(".flash.text",self.real_text_address,self.real_text_address+10,self.elf_section_row,[[self.real_text_address+0,self.real_text_address+8]],[],[])}
        self.inv={"scope":"SELECTED_BUILD_INPUT_INVENTORY_NOT_LINKED_CODE_OR_LICENSE_ACCEPTANCE",
                  "source_commit":"1"*40,"schema_version":6,"complete_sbom":False,"license_review_complete":False,
                  "compile_commands_sha256":"a"*64,
                  "compile_input_files":{"first_party/firmware/candidate_signed_exchange/main/selected_runtime.cpp":{"sha256":"a"*64,"bytes":20},
                                         "sdk/components/a/a.c":{"sha256":"b"*64,"bytes":20}},
                  "compile_groups":{"first_party":1,"sdk/components/a":1},"compile_command_count":2,
                  "sdk_component_dispositions":{"a":{"compile_units":1,"component_license_files":0,"license_review_complete":False}},
                  "license_file_evidence":{"managed/LICENSE":{"sha256":"d"*64,"bytes":20}},
                  "toolchain_license_review_complete":False,"linked_code_attribution_complete":False,"runtime_executed":False,
                  "link_archive_inputs":{"build/lib.a":{"sha256":"d"*64,"bytes":200}},
                  "link_map_sha256":"a"*64,
                  "retained_link_evidence":{"scope":"SELECTED_ELF_ALLOCATED_MAP_INPUT_ATTRIBUTION_PARTIAL",
                      "elf_sha256":self.elf_sha,"link_map_sha256":"a"*64,"linked_code_attribution_complete":False,
                      "direct_object_evidence":{},
                      "retained_inputs":[{"input":"build/lib.a","member":"a.o","archive_occurrence":{"occurrence":1,"payload_offset":100,"sha256":"c"*64,"bytes":10},
                          "compile_match":{"status":"NO_EXACT_COMPILE_OUTPUT","candidates":[]},"source_provenance":{"status":"UNKNOWN_SOURCE_NO_EXACT_COMPILE_OUTPUT","archive_identity":None},"sections":{".flash.text":{"map_rows":1,"map_row_bytes":8,"union_bytes":8,"map_spans":[[self.real_text_address+0,self.real_text_address+8]]}}}],"allocated_sections":{".flash.text":json.loads(json.dumps(self.base_section))},"unresolved_map_rows":{},
                      "historical_name_ambiguous_or_missing_rows":0,"resolved_duplicate_rows":[],"unresolved_member_rows":[],"compile_output_unavailable_count":0,
                      "source_provenance_scope":"EXACT_ARCHIVE_DISTRIBUTION_OR_COMPILE_BYTES_NOT_BUILD_OR_LICENSE_CONCLUSION"},
                  "sbom_evidence":{"scope":"MACHINE_READABLE_PARTIAL_BUILD_SBOM_EVIDENCE","components":[{"license_concluded":"NOASSERTION","retention":"MATCHED_ALLOCATED_MAP_MEMBER",
                          "build_input":"build/lib.a","kind":"archive","identity":{"sha256":"d"*64,"bytes":200},
                          "retained_members":[{"member":"a.o","occurrence":1}],
                          "license_observations":{"scope":"OBSERVED_COMPONENT_LOCATION_OR_MATCHED_SOURCE_NO_LICENSE_CONCLUSION","component_families":[],"observed_license_paths":[],"observed_source_license_tags":[],"observed_sdk_distribution_license_paths":[],"disposition":"NO_COMPONENT_LICENSE_FILE_MATCHED"}}],
                      "complete_sbom":False,"license_review_complete":False,"toolchain_license_review_complete":False,
                      "linked_code_attribution_complete":False,"source_license_observations":{},"toolchain_license_file_evidence":{},"toolchain_license_disposition":"NO_LICENSE_FILES_OBSERVED"},
                  "release_authorized":False,"write_authorized":False,"artifact_uploaded":False}
        self.m={"scope":"QUARANTINED_SELECTED_APP_BUILD_MANIFEST_ONLY","archive_created":False,
                "schema_version":7,"profile":"SELECTED_NON_ACTUATING_RUNTIME",
                "sdk":{"commit":"051e4c4eb20346e043cdd47bc388fde75ff8af63",
                       "container":"espressif/idf@sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91",
                       "compiler_version":"15.2.0","target":"esp32c3","language":"gnu++23","libc":"picolibc","optimization":"size"},
                "inputs":{"sdkconfig_sha256":"b"*64,"compile_commands_sha256":"a"*64,"dependency_lock_sha256":"c"*64,
                          "first_party_source_sha256":{"candidate_signed_exchange/main/selected_runtime.cpp":"a"*64},
                          "static_web_preview":{"scope":"STATIC_PREVIEW_ASSET_IN_SELECTED_APP_DROM_ONLY","runtime_executed":False,
                            "network_transport_admitted":False,"generated_header_path":"generated/thermion_web/web_asset_data.hpp",
                            "asset_build_sha256":"b"*64,"generated_header_sha256":"b"*64,"packer_sha256":"b"*64,
                            **{k:self.preview_witness[k] for k in ("gzip_sha256","raw_sha256","gzip_bytes","raw_bytes")},
                            "payload_witness":dict(self.preview_witness),
                            "header_sha256":{"web_asset.hpp":"c"*64,"web_response.hpp":"c"*64}}},
                "dependency_evidence":{"name":"espressif/libsodium","version":"1.0.22~1","component_hash":"a"*64,"tree_sha256":"b"*64,
                    "file_count":1,"scope":"RESOLVED_COMPONENT_TREE_AND_LICENSE_FILE_OBSERVATIONS_ONLY","complete_sbom":False,
                    "license_review_complete":False,"license_file_sha256":{"LICENSE":"d"*64}},
                "source_commit":"1"*40,"app_payload":{"bytes":len(self.real_app),"sha256":sha(self.real_app),"path":"thm_selected_runtime.bin"},
                "image_identity":audit_image_identity(self.real_app,self.elf_sha),
                "companion_evidence":{"linked_elf":{"sha256":self.elf_sha,"bytes":len(self.real_elf),"path":"thm_selected_runtime.elf"},
                                      "partition_table":{"sha256":sha(self.table),"bytes":len(self.table),"path":"partition_table/partition-table.bin"}},
                "generated_partition_fit":self.fit,
                "generated_flash_parameters":audit_flash_parameters(self.config,self.real_app,self.fit),
                **{k:False for k in FALSE_FLAGS}}
        self.m["elf_image_section_binding"]=recompute_elf_image_sections(self.real_app,self.m["image_identity"]["app_segment_layout"],
            self.inv["retained_link_evidence"]["allocated_sections"],len(self.real_elf),self.elf_sha)
        self.row_digest=sha(json.dumps(self.inv["retained_link_evidence"]["retained_inputs"],sort_keys=True,separators=(",",":")).encode())
        self.component_digest=sha(json.dumps(self.inv["sbom_evidence"]["components"],sort_keys=True,separators=(",",":")).encode())
        self.write_inputs()

    def write_inputs(self):
        self.inventory.write_text(json.dumps(self.inv))
        self.m["dependency_inventory"]={"sha256":sha(self.inventory.read_bytes()),
                                        "bytes":self.inventory.stat().st_size,
                                        "scope":self.inv["scope"],"link_map_sha256":self.inv["link_map_sha256"],
                                        "compile_commands":self.inv["compile_command_count"],"unique_compile_sources":len(self.inv["compile_input_files"]),
                                        "empty_compile_input_files":sorted(k for k,v in self.inv["compile_input_files"].items() if v["bytes"]==0),
                                        "sdk_component_count":len(self.inv["sdk_component_dispositions"]),"archive_input_count":len(self.inv["link_archive_inputs"]),
                                        "license_file_count":len(self.inv["license_file_evidence"]),
                                        "complete_sbom":False,"license_review_complete":False,"linked_code_attribution_complete":False,"artifact_uploaded":False,
                                        "retained_link_evidence":{"elf_sha256":self.elf_sha,"link_map_sha256":"a"*64,
                                            "sbom_components":1,"toolchain_license_file_count":len(self.inv["sbom_evidence"]["toolchain_license_file_evidence"]),"retained_archive_members":1,
                                            "allocated_sections":{".flash.text":json.loads(json.dumps(self.base_section))},"unresolved_map_rows":{},"toolchain_license_file_evidence":self.inv["sbom_evidence"]["toolchain_license_file_evidence"],
                                            "toolchain_license_disposition":self.inv["sbom_evidence"]["toolchain_license_disposition"],
                                            "matched_archive_count":1,"retained_direct_objects":0,
                                            "complete_sbom":False,"license_review_complete":False,"linked_code_attribution_complete":False,
                                            "license_conclusion":"NOASSERTION","retained_rows_sha256":self.row_digest,"sbom_components_sha256":self.component_digest,
                                            "compile_match_counts":{"NO_EXACT_COMPILE_OUTPUT":1},"historical_name_ambiguous_or_missing_rows":0,
                                            "resolved_duplicate_rows":[],"unresolved_member_rows":[],"compile_output_unavailable_count":0,
                                            "retained_components_with_license_observations":0,"retained_components_without_license_observations":1,
                                            "source_provenance_scope":"EXACT_ARCHIVE_DISTRIBUTION_OR_COMPILE_BYTES_NOT_BUILD_OR_LICENSE_CONCLUSION",
                                            "source_provenance_counts":{"UNKNOWN_SOURCE_NO_EXACT_COMPILE_OUTPUT":1},
                                            "source_license_observation_count":len(self.inv["sbom_evidence"]["source_license_observations"]),
                                            "source_license_declaration_count":sum(bool(row["observed_spdx_identifiers"]) for row in self.inv["sbom_evidence"]["source_license_observations"].values()),
                                            "source_license_observations_sha256":sha(json.dumps(self.inv["sbom_evidence"]["source_license_observations"],sort_keys=True,separators=(",",":")).encode()),
                                            "retained_components_with_source_license_tags":0,"retained_components_with_sdk_distribution_license_paths":0}}
        # Negative inventory fixtures intentionally violate earlier
        # semantic checks. Keep their existing binding if they cannot
        # produce a projection; create() must refuse those inputs first.
        try:
            _, binding=build_spdx(self.real_app,self.inv,self.inventory.read_bytes())
        except (ValueError, KeyError, TypeError, AttributeError):
            if "spdx_export" not in self.m:
                raise
        else:
            self.m["spdx_export"]=binding
        self.manifest.write_text(json.dumps(self.m))

    def create(self):
        return build_archive(self.app,self.manifest,self.inventory,self.output)

    def add_preamble_fixture(self):
        from test_selected_load_preamble import synthetic_preamble_fixture
        summary=synthetic_preamble_fixture(self.inv)
        self.write_inputs()
        self.m["dependency_inventory"]["retained_link_evidence"]["load_preamble"]=summary
        self.manifest.write_text(json.dumps(self.m))
        return summary

    def test_preamble_bound_real_app_roundtrip(self):
        # Test-only map witness and actual target BIN from the SDK build.
        summary=self.add_preamble_fixture()
        result=self.create()
        self.assertEqual(result,verify_archive(self.output))
        self.assertEqual(result["spdx_export"]["load_preamble_observations_sha256"],summary["observations_sha256"])
        self.assertFalse(result["spdx_export"]["linked_code_attribution_complete"])

    def test_preamble_schema7_requires_observations(self):
        self.inv["schema_version"]=7
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"missing required preamble evidence"):
            self.create()

    def test_preamble_schema7_requires_manifest_summary(self):
        self.add_preamble_fixture()
        del self.m["dependency_inventory"]["retained_link_evidence"]["load_preamble"]
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"missing required preamble evidence"):
            self.create()

    def test_preamble_rebound_summary_drift_refused(self):
        self.add_preamble_fixture()
        self.m["dependency_inventory"]["retained_link_evidence"]["load_preamble"]["archive_extraction_observed_count"]=0
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"preamble summary mismatch"):
            self.create()

    def test_preamble_legacy_schema_cannot_claim_new_evidence(self):
        self.add_preamble_fixture()
        self.inv["schema_version"]=6
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"legacy inventory cannot claim"):
            self.create()

    def test_roundtrip(self):
        result=self.create()
        self.assertEqual(result,verify_archive(self.output))
        self.assertFalse(result["flash_authorized"])
        self.assertFalse(result["ota_admitted"])
        with zipfile.ZipFile(self.output) as z:self.assertEqual(tuple(z.namelist()),NAMES)

    def receipt_fixture(self, result, notice_marker=None):
        # Test-only receipt fixture, NOT an assertion of actual CI or acceptance.
        from selected_receipt import NO_AUTHORITY
        from selected_observed_notices import identity
        src=result["source_commit"]; spdx=result["spdx_export"]
        names=["isolated-link","native (ON)","native (OFF)","linux-sdk",
               "docs-consistency","neutral-specification","review-preparation","plan-consistency"]
        run_ids=[1,2,3,4,5,6]
        workflows=["Software isolated signed HTTP exchange","Software actual SDK TLS runtime",
                   "Documentation consistency","Neutral specification consistency",
                   "Independent review preparation","Development workflow consistency"]
        jobs=[{"id":i+10,"name":name,"head_sha":src,"conclusion":"success",
               "exact_checkout_verified":True,"run_id":max(1,i-1)} for i,name in enumerate(names)]
        outputs={"zip":{"bytes":result["archive_bytes"],"sha256":result["archive_sha256"]},
                 "spdx":{"bytes":spdx["bytes"],"sha256":spdx["sha256"]},
                 "app":{"bytes":result["app_bytes"],"sha256":spdx["app_sha256"]},
                 "elf":identity(self.real_elf), "inventory":identity(self.inventory.read_bytes()),
                 "manifest":identity(self.manifest.read_bytes()), "partition_table":identity(self.table),
                 # These are explicitly synthetic corroborations, not a
                 # claim of exact map/command evidence for this fixture.
                 "compile_commands":identity(b"test-only compile commands"),
                 "map":identity(b"test-only linker map")}
        if notice_marker is not None:
            outputs["notices"]={k:notice_marker[k] for k in ("bytes","sha256")}
        r={"schema_version":1,"revision":708 if notice_marker is not None else 707,"policy":"THM-POL-002","task":"INT-344-B",
           "status":"VERIFIED_SCOPED","conclusion":"success","tested_commit":src,"tested_tree":"2"*40,
           "review":{"classification":"TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT"},
           **{k:False for k in NO_AUTHORITY},
           "workflows":{"total":6,"success":6,"exact_checkout_verified":True,"jobs":jobs,
                        "run_ids":run_ids,"runs":[{"id":i,"name":workflow,"conclusion":"success"}
                                                  for i,workflow in zip(run_ids,workflows)]},
           "target":{"job_id":10,"exact_checkout_commit":src,"exact_checkout_verified":True,
                     "conclusion":"success","runtime_executed":False,"quarantine_package":result,
                     "selected_runtime":{"runtime_executed":False,"artifact_uploaded":False,
                                         "image_sha256":spdx["app_sha256"],"image_bytes":result["app_bytes"],
                                         "elf_sha256":spdx["elf_sha256"]},
                     "spdx_export":spdx,"quarantine_manifest":{"file":{"sha256":result["member_sha256"]["selected-quarantine-manifest.json"]},"manifest":self.m},
                     "clean_reproducibility":{"source_commit":src,"all_outputs_equal":True,"runtime_executed":False,
                                              "release_authorized":False,"byte_identical":{x:True for x in outputs},
                                              "attempts":[{"source_commit":src,"clean_build":True,"outputs":outputs} for _ in range(2)]},
                     "local_recovery":{"source_commit":src,"archive_sha256":result["archive_sha256"],
                                       "archive_bytes":result["archive_bytes"],"expected_identity_verified":True,
                                       "local_publication_verified":True,"network_acquisition":False,
                                       "physical_operation_authorized":False,"release_authorized":False}}}
        if notice_marker is not None:
            r["target"].update(observed_license_notices=notice_marker,
                dependency_inventory=self.m["dependency_inventory"],
                retained_input_evidence=self.m["dependency_inventory"]["retained_link_evidence"])
        return r

    def test_receipt_bound_real_app_roundtrip(self):
        from selected_receipt import load_anchor, verify_bound_archive
        result=self.create()
        r=self.receipt_fixture(result)
        path=self.root/"receipt.json";raw=json.dumps(r).encode();path.write_bytes(raw)
        anchor=load_anchor(path,sha(raw))
        self.assertEqual(verify_bound_archive(self.output,anchor)["package"],result)
        # CLI must exercise semantic verification against the actual selected BIN.
        proc=subprocess.run([sys.executable,"-B",str(Path(__file__).with_name("selected_receipt.py")),
                             "--receipt",str(path),"--expected-receipt-sha256",sha(raw),
                             "--archive",str(self.output)],capture_output=True,text=True)
        self.assertEqual(proc.returncode,0,proc.stderr)
        self.assertTrue(json.loads(proc.stdout)["archive_verified"])
        r["target"]["quarantine_package"]["actual_app_integrity_recomputed"]=False
        raw=json.dumps(r).encode();path.write_bytes(raw)
        with self.assertRaisesRegex(ValueError,"archive observations differ"):
            verify_bound_archive(self.output,load_anchor(path,sha(raw)))

    def test_receipt_bound_real_app_notice_roundtrip(self):
        from selected_receipt import load_anchor, verify_bound_archive
        from selected_observed_notices import build_notices, identity
        roots={key:self.root/key for key in ("sdk","managed","toolchain")}
        for root in roots.values():
            root.mkdir()
        content=b"fixture notice, not a license conclusion"
        (roots["managed"]/"LICENSE").write_bytes(content)
        self.inv["license_file_evidence"]["managed/LICENSE"]=identity(content)
        self.m["dependency_evidence"]["license_file_sha256"]["LICENSE"]=sha(content)
        self.write_inputs()
        result=self.create()
        notices,marker=build_notices(self.inventory.read_bytes(),roots)
        sidecar=self.root/"notices.json";sidecar.write_bytes(notices)
        r=self.receipt_fixture(result,marker)
        path=self.root/"receipt.json";raw=json.dumps(r).encode();path.write_bytes(raw)
        anchor=load_anchor(path,sha(raw))
        replay=verify_bound_archive(self.output,anchor,sidecar)
        self.assertTrue(replay["archive_verified"])
        self.assertTrue(replay["notices_verified"])
        self.assertEqual(replay["notices"],marker)
        # Exercise the public CLI on exact actual BIN + synthetic observed
        # notice inventory; never mistake the fixture for license proof.
        proc=subprocess.run([sys.executable,"-B",str(Path(__file__).with_name("selected_receipt.py")),
                             "--receipt",str(path),"--expected-receipt-sha256",sha(raw),
                             "--archive",str(self.output),"--notices",str(sidecar)],capture_output=True,text=True)
        self.assertEqual(proc.returncode,0,proc.stderr)
        self.assertTrue(json.loads(proc.stdout)["notices_verified"])
        sidecar.write_bytes(notices+b" ")
        with self.assertRaisesRegex(ValueError,"notice sidecar differs"):
            verify_bound_archive(self.output,anchor,sidecar)

    def test_spdx_exact_archive_binding(self):
        result=self.create()
        binding=self.m["spdx_export"]
        self.assertTrue(result["spdx_projection_recomputed"])
        self.assertEqual(result["spdx_export"],binding)
        with zipfile.ZipFile(self.output) as z:
            raw=z.read(SPDX_PATH)
            self.assertEqual(raw,build_spdx(self.real_app,self.inv,self.inventory.read_bytes())[0])
            self.assertEqual(result["member_sha256"][SPDX_PATH],sha(raw))
        self.assertFalse(binding["complete_sbom"])
        self.assertFalse(binding["license_review_complete"])

    def test_missing_spdx_manifest_binding(self):
        del self.m["spdx_export"]
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"SBOM manifest binding mismatch"):
            self.create()
        self.assertFalse(self.output.exists())

    def test_legacy_schema_six_refused(self):
        self.m["schema_version"]=6
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"selected manifest profile"):self.create()

    def test_rebound_spdx_package_omission(self):
        self.create()
        with zipfile.ZipFile(self.output) as z:
            entries={name:z.read(name) for name in NAMES}
        doc=json.loads(entries[SPDX_PATH])
        omitted=doc["packages"].pop()["SPDXID"]
        doc["relationships"]=[r for r in doc["relationships"]
                               if omitted not in (r["spdxElementId"],r["relatedSpdxElement"])]
        del doc["documentNamespace"]
        doc["documentNamespace"]="https://spdx.org/spdxdocs/thermion-selected-"+sha(canonical(doc).encode("ascii"))
        raw=(canonical(doc)+"\n").encode("ascii")
        manifest=json.loads(entries[NAMES[2]])
        manifest["spdx_export"].update(sha256=sha(raw),bytes=len(raw),
            package_count=len(doc["packages"]),relationship_count=len(doc["relationships"]),
            document_namespace=doc["documentNamespace"],retained_archive_member_count=0)
        entries[SPDX_PATH]=raw
        entries[NAMES[2]]=json.dumps(manifest).encode()
        entries[NAMES[-1]]=sums(entries)
        with self.assertRaisesRegex(ValueError,"SBOM exact projection mismatch"):
            verify_archive_bytes(encode_archive(entries))

    def test_rebound_spdx_manifest_digest(self):
        self.m["spdx_export"]["sha256"]="0"*64
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"SBOM manifest binding mismatch"):
            self.create()

    def test_determinism(self):
        first=self.create()
        other=self.root/"other.zip"
        second=build_archive(self.app,self.manifest,self.inventory,other)
        self.assertEqual(first["archive_sha256"],second["archive_sha256"])

    def test_internal_producer_interrupted_write_then_retry(self):
        other=self.root/"second.zip"
        first=self.create()
        with mock.patch("selected_quarantine_package.os.fsync",side_effect=OSError("injected producer interruption")):
            with self.assertRaises(OSError):
                build_archive(self.app,self.manifest,self.inventory,other)
        self.assertFalse(other.exists())
        self.assertEqual(list(self.root.glob(".thermion-evidence-*")),[])
        second=build_archive(self.app,self.manifest,self.inventory,other)
        self.assertEqual(other.stat().st_mode & 0o777,0o644)
        self.assertEqual(first,second)
        with self.assertRaises(FileExistsError):
            build_archive(self.app,self.manifest,self.inventory,other)
        self.assertEqual(verify_archive(other),first)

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

    def test_retained_elf_drift(self):
        self.inv["retained_link_evidence"]["elf_sha256"]="c"*64;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_sbom_license_promotion(self):
        self.inv["sbom_evidence"]["components"][0]["license_concluded"]="MIT";self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_sbom_completion_promotion(self):
        self.inv["sbom_evidence"]["complete_sbom"]=True;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_retained_detail_drift(self):
        self.inv["retained_link_evidence"]["allocated_sections"]={".text":{"elf_bytes":20}};self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_occurrence_digest_drift(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["archive_occurrence"]["payload_offset"]=200
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_unbound_component_license(self):
        self.inv["sbom_evidence"]["components"][0]["license_observations"]["observed_license_paths"]=["toolchain/imaginary/LICENSE"]
        self.component_digest=sha(json.dumps(self.inv["sbom_evidence"]["components"],sort_keys=True,separators=(",",":")).encode())
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_disposition_drift(self):
        self.inv["retained_link_evidence"]["historical_name_ambiguous_or_missing_rows"]=1
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_invented_archive_origin(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["source_provenance"]={"status":"EXACT_TOOLCHAIN_DISTRIBUTION_ARCHIVE_MEMBER","archive_identity":None}
        self.row_digest=sha(json.dumps(self.inv["retained_link_evidence"]["retained_inputs"],sort_keys=True,separators=(",",":")).encode())
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def rebind_mutated_inventory(self):
        self.row_digest=sha(json.dumps(self.inv["retained_link_evidence"]["retained_inputs"],sort_keys=True,separators=(",",":")).encode())
        self.component_digest=sha(json.dumps(self.inv["sbom_evidence"]["components"],sort_keys=True,separators=(",",":")).encode())
        self.write_inputs()

    def test_rebound_wrong_component_member(self):
        self.inv["sbom_evidence"]["components"][0]["retained_members"][0]["occurrence"]=2
        self.rebind_mutated_inventory()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_wrong_archive_identity(self):
        self.inv["sbom_evidence"]["components"][0]["identity"]["sha256"]="e"*64
        self.rebind_mutated_inventory()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_outside_archive_occurrence(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["archive_occurrence"]["payload_offset"]=195
        self.rebind_mutated_inventory()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_bad_span_accounting(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["sections"][".flash.text"]["union_bytes"]=9
        self.rebind_mutated_inventory()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_wrong_compile_cardinality(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["compile_match"]["candidates"]=[{"source":"sdk/unknown","object":"build/x.o","source_sha256":"a"*64}]
        self.rebind_mutated_inventory()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_cross_component_license_route(self):
        self.inv["license_file_evidence"]={"sdk/components/other/LICENSE":{"bytes":7,"sha256":"1"*64}}
        self.inv["sbom_evidence"]["components"][0]["license_observations"]["observed_license_paths"]=["sdk/components/other/LICENSE"]
        self.rebind_mutated_inventory()
        self.m["dependency_inventory"]["retained_link_evidence"]["retained_components_with_license_observations"]=1
        self.m["dependency_inventory"]["retained_link_evidence"]["retained_components_without_license_observations"]=0
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaises(ValueError):self.create()

    def test_unassociated_toolchain_license_observed_roundtrip(self):
        sbom=self.inv["sbom_evidence"]
        sbom["toolchain_license_file_evidence"]={"toolchain/share/licenses/gcc/testsuite/LICENSE":{"bytes":1,"sha256":"a"*64}}
        sbom["toolchain_license_disposition"]="OBSERVED_FILES_NO_LICENSE_CONCLUSION"
        self.write_inputs()
        self.create()

    def test_rebound_unassociated_toolchain_license_malformed(self):
        sbom=self.inv["sbom_evidence"]
        sbom["toolchain_license_file_evidence"]={"toolchain/share/licenses/gcc/testsuite/LICENSE":{"bytes":True,"sha256":"a"*64}}
        sbom["toolchain_license_disposition"]="OBSERVED_FILES_NO_LICENSE_CONCLUSION"
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_toolchain_map_namespace_collision(self):
        sbom=self.inv["sbom_evidence"]
        sbom["toolchain_license_file_evidence"]={"managed/LICENSE":{"bytes":20,"sha256":"e"*64}}
        sbom["toolchain_license_disposition"]="OBSERVED_FILES_NO_LICENSE_CONCLUSION"
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_toolchain_disposition_drift(self):
        self.inv["sbom_evidence"]["toolchain_license_disposition"]="OBSERVED_FILES_NO_LICENSE_CONCLUSION"
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def source_declaration_fixture(self, tags):
        from selected_retained_inputs import sbom_evidence, classify_provenance
        row=self.inv["retained_link_evidence"]["retained_inputs"][0]
        source="first_party/firmware/candidate_signed_exchange/main/selected_runtime.cpp"
        row["compile_match"]={"status":"UNIQUE_EXACT_COMPILE_OUTPUT_BYTES","candidates":[{"source":source,"source_sha256":"a"*64,"object":"build/a.o"}]}
        row["source_provenance"]=classify_provenance(row,self.inv)
        record={"source":source,"source_sha256":"a"*64,"scope":"EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY","observed_spdx_identifiers":tags}
        self.inv["retained_link_evidence"]["direct_object_evidence"]={}
        self.inv["sbom_evidence"]=sbom_evidence(self.inv["retained_link_evidence"],self.inv,{}, {source:record})
        self.rebind_mutated_inventory()
        return source

    def rebind_declaration_fixture(self):
        self.rebind_mutated_inventory()
        summary=self.m["dependency_inventory"]["retained_link_evidence"]
        summary.update(compile_match_counts={"UNIQUE_EXACT_COMPILE_OUTPUT_BYTES":1},
                       source_provenance_counts={"EXACT_COMPILED_OBJECT_SOURCE":1},
                       retained_components_with_source_license_tags=int(bool(self.inv["sbom_evidence"]["components"][0]["license_observations"]["observed_source_license_tags"])))
        self.manifest.write_text(json.dumps(self.m))

    def test_observed_source_declaration_roundtrip(self):
        self.source_declaration_fixture(["MIT"])
        self.rebind_declaration_fixture()
        self.create()

    def test_rebound_source_declaration_table_omission(self):
        self.source_declaration_fixture([])
        self.inv["sbom_evidence"]["source_license_observations"]={}
        self.rebind_declaration_fixture()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_component_source_declaration_forgery(self):
        self.source_declaration_fixture(["MIT"])
        # Component objects and table share references at build time.
        # Replace only the component observation while retaining the table.
        obs=self.inv["sbom_evidence"]["components"][0]["license_observations"]
        obs["observed_source_license_tags"]=[{**obs["observed_source_license_tags"][0],"observed_spdx_identifiers":["Apache-2.0"]}]
        self.rebind_declaration_fixture()
        with self.assertRaises(ValueError):self.create()

    def test_legacy_manifest_without_payload_binding_refused(self):
        self.m["schema_version"]=1
        self.m["inputs"]["static_web_preview"].pop("payload_witness")
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_actual_static_web_payload_roundtrip(self):
        result=self.create()
        self.assertTrue(result["static_web_payload_recomputed"])

    def test_rebound_static_preview_gzip_digest(self):
        preview=self.m["inputs"]["static_web_preview"]
        preview["gzip_sha256"]=preview["payload_witness"]["gzip_sha256"]="e"*64
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_static_preview_raw_digest(self):
        preview=self.m["inputs"]["static_web_preview"]
        preview["raw_sha256"]=preview["payload_witness"]["raw_sha256"]="e"*64
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_static_preview_wrong_segment_offset(self):
        self.m["inputs"]["static_web_preview"]["payload_witness"]["segment_offset"]+=1
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_static_preview_gzip_trailer(self):
        preview=self.m["inputs"]["static_web_preview"]
        preview["gzip_bytes"]+=1
        preview["payload_witness"]["gzip_bytes"]=preview["gzip_bytes"]
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_static_preview_decompression_bounds(self):
        preview=self.m["inputs"]["static_web_preview"]
        preview["raw_bytes"]=16385
        preview["payload_witness"]["raw_bytes"]=preview["raw_bytes"]
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_expected_identity(self):
        result=self.create()
        self.assertEqual(result,verify_archive(self.output,result["source_commit"],result["archive_sha256"]))
        for source,digest in (("2"*40,result["archive_sha256"]),(result["source_commit"],"0"*64)):
            with self.assertRaises(ValueError):verify_archive(self.output,source,digest)
        with self.assertRaises(ValueError):verify_archive(self.output,result["source_commit"])

    def test_trailing_bytes_refused(self):
        self.create()
        with self.output.open("ab") as sink:sink.write(b"unbound trailer")
        with self.assertRaises(ValueError):verify_archive(self.output)

    def test_archive_comment_refused(self):
        self.create()
        with zipfile.ZipFile(self.output,"a") as archive:archive.comment=b"unbound comment"
        with self.assertRaises(ValueError):verify_archive(self.output)

    def test_duplicate_manifest_json_key_refused(self):
        raw=self.manifest.read_text()
        self.manifest.write_text('{"source_commit":"'+("1"*40)+'",'+raw[1:])
        with self.assertRaises(ValueError):self.create()

    def test_nonfinite_json_refused(self):
        raw=self.inventory.read_text()
        self.inventory.write_text('{"unrecognized":NaN,'+raw[1:])
        self.m["dependency_inventory"]["sha256"]=sha(self.inventory.read_bytes())
        self.m["dependency_inventory"]["bytes"]=self.inventory.stat().st_size
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaises(ValueError):self.create()

    def test_read_only_cli_anchor(self):
        result=self.create()
        script=Path(__file__).with_name("selected_quarantine_package.py")
        cmd=[sys.executable,str(script),str(self.output),"--expected-source",result["source_commit"],
             "--expected-sha256",result["archive_sha256"]]
        success=subprocess.run(cmd,capture_output=True,text=True,check=True)
        self.assertEqual(json.loads(success.stdout),result)
        cmd[-1]="0"*64
        failure=subprocess.run(cmd,capture_output=True,text=True)
        self.assertNotEqual(failure.returncode,0)
        self.assertIn("REFUSED",failure.stderr)
        self.assertEqual(sha(self.output.read_bytes()),result["archive_sha256"])

    def assembly_args(self,result,output=None):
        return [sys.executable,str(Path(__file__).with_name("selected_quarantine_package.py")),
                "assemble","--app",str(self.app),"--manifest",str(self.manifest),
                "--inventory",str(self.inventory),"--output",str(output or self.root/"assembled.zip"),
                "--expected-source",result["source_commit"],"--expected-sha256",result["archive_sha256"]]

    def assemble(self,result,output=None,app=None,manifest=None,inventory=None):
        return assemble_archive(app or self.app,manifest or self.manifest,inventory or self.inventory,
                                output or self.root/"assembled.zip",expected_source=result["source_commit"],
                                expected_sha256=result["archive_sha256"])

    def assert_no_publication(self,output):
        self.assertFalse(output.exists() or output.is_symlink())
        self.assertEqual(list(output.parent.glob(".thermion-evidence-*")),[])

    def test_anchored_assembly_cli_byte_parity(self):
        result=self.create()
        output=self.root/"assembled.zip"
        run=subprocess.run(self.assembly_args(result),capture_output=True,text=True,check=True)
        self.assertEqual(json.loads(run.stdout),result)
        self.assertEqual(output.read_bytes(),self.output.read_bytes())
        self.assertEqual(verify_archive(output,result["source_commit"],result["archive_sha256"]),result)
        self.assertEqual(output.stat().st_mode&0o777,0o600)
        self.assertEqual(list(self.root.glob(".thermion-evidence-*")),[])

    def test_assembly_mandatory_and_malformed_anchors(self):
        result=self.create();output=self.root/"assembled.zip"
        cmd=self.assembly_args(result)
        for bad in (cmd[:-2],cmd[:-4]+cmd[-2:],cmd[:-1]+["bad"],
                    cmd[:-3]+["0"*40]+cmd[-2:]):
            with self.subTest(bad=bad[-4:]):
                failed=subprocess.run(bad,capture_output=True,text=True)
                self.assertNotEqual(failed.returncode,0)
                self.assert_no_publication(output)
        with self.assertRaises(ValueError):
            assemble_archive(self.app,self.manifest,self.inventory,output,expected_source=None,expected_sha256=None)
        self.assert_no_publication(output)

    def test_assembly_wrong_trusted_source_or_hash(self):
        result=self.create();output=self.root/"assembled.zip"
        for wrong in (dict(result,source_commit="2"*40),dict(result,archive_sha256="0"*64)):
            with self.subTest(wrong=wrong):
                failed=subprocess.run(self.assembly_args(wrong),capture_output=True,text=True)
                self.assertNotEqual(failed.returncode,0)
                self.assertIn("REFUSED",failed.stderr)
                self.assert_no_publication(output)

    def test_assembly_tampered_input_no_output(self):
        result=self.create();output=self.root/"assembled.zip"
        self.app.write_bytes(b"tampered")
        with self.assertRaises(ValueError):
            self.assemble(result)
        self.assert_no_publication(output)

    def test_assembly_refuses_leaf_and_ancestor_input_symlinks(self):
        result=self.create();output=self.root/"assembled.zip"
        parent=self.root/"alias";parent.symlink_to(self.root,target_is_directory=True)
        for key,path in (("app",self.app),("manifest",self.manifest),("inventory",self.inventory)):
            link=self.root/(key+"-link");link.symlink_to(path)
            for alias in (link,parent/path.name):
                with self.subTest(key=key,alias=alias),self.assertRaises((OSError,ValueError)):
                    self.assemble(result,**{key:alias})
                self.assert_no_publication(output)

    def test_assembly_refuses_output_overwrite_and_dangling_symlink(self):
        result=self.create();output=self.root/"assembled.zip"
        output.write_bytes(b"existing")
        with self.assertRaises(FileExistsError):
            self.assemble(result)
        self.assertEqual(output.read_bytes(),b"existing")
        output.unlink()
        target=self.root/"not-created"
        output.symlink_to(target)
        with self.assertRaises(FileExistsError):
            self.assemble(result)
        self.assertTrue(output.is_symlink())
        self.assertFalse(target.exists())
        self.assertEqual(list(self.root.glob(".thermion-evidence-*")),[])

    def test_assembly_refuses_output_symlink_ancestor(self):
        result=self.create()
        directory=self.root/"actual";directory.mkdir()
        alias=self.root/"alias";alias.symlink_to(directory,target_is_directory=True)
        with self.assertRaises((OSError,ValueError)):
            self.assemble(result,output=alias/"assembled.zip")
        self.assertEqual(list(directory.iterdir()),[])

    def test_assembly_write_error_no_publication_or_temporary_file(self):
        result=self.create();output=self.root/"assembled.zip"
        with mock.patch("selected_quarantine_package.os.fsync",side_effect=OSError("fixture write failure")):
            with self.assertRaises(OSError):
                self.assemble(result)
        self.assert_no_publication(output)

    def test_assembly_nonregular_or_oversized_input_refused(self):
        result=self.create();output=self.root/"assembled.zip"
        fifo=self.root/"pipe";os.mkfifo(fifo)
        large=self.root/"large";large.write_bytes(bytes(1024*1024+1))
        before=len(os.listdir("/proc/self/fd"))
        for invalid in (fifo,large,self.root,self.root,self.root):
            with self.subTest(invalid=invalid),self.assertRaises((OSError,ValueError)):
                self.assemble(result,app=invalid)
            self.assert_no_publication(output)
        self.assertEqual(len(os.listdir("/proc/self/fd")),before)

    def test_legacy_inventory(self):
        self.inv["schema_version"]=1;self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_symlink(self):
        link=self.root/"link";link.symlink_to(self.app)
        with self.assertRaises(ValueError):build_archive(link,self.manifest,self.inventory,self.output)

    def rebind_app_bytes(self,data):
        self.app.write_bytes(data)
        self.m["app_payload"].update(bytes=len(data),sha256=sha(data))
        self.m["image_identity"]["image_sha256"]=sha(data)
        self.m["generated_partition_fit"]["image_bytes"]=len(data)
        self.m["generated_partition_fit"]["remaining_app_bytes"]=self.fit["app_slot"]["size"]-len(data)
        self.write_inputs()

    def test_rehashed_invalid_image_checksum(self):
        prefix=bytearray(self.real_app[:-32]);prefix[-1]^=1
        self.rebind_app_bytes(bytes(prefix)+hashlib.sha256(prefix).digest())
        with self.assertRaisesRegex(ValueError,"selected image checksum"):self.create()

    def test_rehashed_invalid_image_digest(self):
        self.rebind_app_bytes(self.real_app[:-1]+bytes([self.real_app[-1]^1]))
        with self.assertRaisesRegex(ValueError,"selected image validation digest"):self.create()

    def test_rehashed_image_trailer(self):
        self.rebind_app_bytes(self.real_app+b"\x00")
        with self.assertRaisesRegex(ValueError,"selected image trailing bytes"):self.create()

    def test_rebound_wrong_companion_elf(self):
        other=("0" if self.elf_sha[0]!="0" else "1")+self.elf_sha[1:]
        self.m["companion_evidence"]["linked_elf"]["sha256"]=other
        self.m["image_identity"]["embedded_elf_sha256"]=other
        self.inv["retained_link_evidence"]["elf_sha256"]=other
        self.elf_sha=other;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"selected image ELF identity"):self.create()

    def test_rebound_false_image_witness(self):
        self.m["image_identity"]["segment_count"]+=1;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"recomputed image identity mismatch"):self.create()

    def test_rebound_slot_outside_geometry(self):
        self.m["generated_partition_fit"]["app_slot"]["offset"]=self.fit["configured_flash_bytes"]
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_rebound_table_companion(self):
        self.m["companion_evidence"]["partition_table"]["sha256"]="0"*64;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_rebound_boolean_slot_kind(self):
        self.m["generated_partition_fit"]["app_slot"]["kind"]=False;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_complete_partition_witness_roundtrip(self):
        result=self.create()
        self.assertTrue(result["generated_partition_table_recomputed"])
        self.assertEqual(self.fit["table_sha256"],sha(self.table))
        self.assertEqual(self.fit["partition_count"],len(self.fit["partition_records"]))
        with zipfile.ZipFile(self.output) as archive:
            self.assertEqual(tuple(archive.namelist()),NAMES)

    def test_rebound_same_forged_partition_digests(self):
        self.fit["table_sha256"]=self.m["companion_evidence"]["partition_table"]["sha256"]="0"*64
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_rebound_partition_order(self):
        self.fit["partition_records"].reverse()
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_rebound_partition_omission(self):
        self.fit["partition_records"]=[self.fit["app_slot"]]
        self.fit["partition_count"]=1
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"not a fitting factory app"):self.create()

    def test_rebound_overlapping_non_app_partition_with_matching_digests(self):
        # Independently re-seal a synthetic corrupted table in memory.
        # Even mutually matching digests must not admit overlap.
        data=next(r for r in self.fit["partition_records"] if r["kind"]==1)
        data["offset"]=self.fit["app_slot"]["offset"]
        body=b"".join(struct.pack("<HBBII16sI",0x50aa,r["kind"],r["subtype"],r["offset"],
                                  r["size"],r["label"].encode("ascii"),r["flags"])
                      for r in self.fit["partition_records"])
        table=(body+bytes.fromhex("ebeb"+"ff"*14)+hashlib.md5(body,usedforsecurity=False).digest()).ljust(3072,b"\xff")
        self.fit["table_sha256"]=self.m["companion_evidence"]["partition_table"]["sha256"]=sha(table)
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"partition_overlap"):self.create()

    def test_legacy_manifest_without_complete_partition_witness_refused(self):
        self.m["schema_version"]=2
        self.fit.pop("partition_records")
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_actual_flash_declaration_witness(self):
        result=self.create()
        self.assertTrue(result["app_flash_declarations_recomputed"])
        witness=self.m["generated_flash_parameters"]
        self.assertEqual(witness["declared_capacity_bytes"],self.fit["configured_flash_bytes"])
        self.assertIs(witness["device_geometry_verified"],False)
        self.assertIs(witness["table_offset_corroborated_by_header"],False)

    def test_rebound_config_flash_mode(self):
        witness=self.m["generated_flash_parameters"]
        witness["sdkconfig_observation"]["mode"]="dout" if witness["sdkconfig_observation"]["mode"]!="dout" else "dio"
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"differs from sdkconfig"):self.create()

    def test_rebound_valid_larger_table_capacity(self):
        self.m["generated_partition_fit"]=recompute_partition_fit(
            self.fit["configured_flash_bytes"]*2,self.fit["configured_table_offset"],
            self.fit["partition_records"],len(self.real_app))
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"differs from partition capacity"):self.create()

    def test_rebound_false_header_codes(self):
        self.m["generated_flash_parameters"]["header_codes"]["frequency"]=256
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"recomputed selected app flash declaration mismatch"):self.create()

    def test_refuse_legacy_manifest_without_flash_declarations(self):
        self.m["schema_version"]=3
        self.m.pop("generated_flash_parameters")
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def reseal_app_header_field(self, offset, value):
        prefix=bytearray(self.real_app[:-32])
        struct.pack_into("<I",prefix,offset,value)
        self.rebind_app_bytes(bytes(prefix)+hashlib.sha256(prefix).digest())

    def test_actual_app_virtual_segment_layout(self):
        result=self.create()
        layout=self.m["image_identity"]["app_segment_layout"]
        self.assertTrue(result["app_virtual_segment_layout_recomputed"])
        self.assertIn(layout["entry_region"],("IRAM","IROM"))
        self.assertEqual(len(layout["segments"]),self.real_app[1])
        self.assertFalse(layout["physical_alias_overlap_checked"])

    def test_rehashed_entrypoint_in_drom_data(self):
        self.reseal_app_header_field(4,self.m["image_identity"]["app_segment_layout"]["segments"][0]["load_address"])
        with self.assertRaisesRegex(ValueError,"entrypoint outside loaded code"):self.create()

    def test_rehashed_segment_outside_virtual_range(self):
        seg=next(s for s in self.m["image_identity"]["app_segment_layout"]["segments"][1:] if s["bytes"]>0)
        self.reseal_app_header_field(seg["header_offset"],0x80000000)
        with self.assertRaisesRegex(ValueError,"segment virtual range"):self.create()

    def test_rehashed_overlapping_virtual_segment(self):
        layout=self.m["image_identity"]["app_segment_layout"]["segments"]
        first=layout[0]
        seg=next(s for s in layout[1:] if 0<s["bytes"]<=first["bytes"])
        self.reseal_app_header_field(seg["header_offset"],first["load_address"])
        with self.assertRaisesRegex(ValueError,"overlapping virtual segments"):self.create()

    def test_rehashed_nonzero_padding_segment(self):
        seg=next(s for s in self.m["image_identity"]["app_segment_layout"]["segments"][1:]
                 if s["region"]!="PADDING" and any(self.real_app[s["payload_offset"]:s["payload_offset"]+s["bytes"]]))
        self.reseal_app_header_field(seg["header_offset"],0)
        with self.assertRaisesRegex(ValueError,"nonzero padding segment"):self.create()

    def test_rebound_false_segment_digest(self):
        self.m["image_identity"]["app_segment_layout"]["segments"][0]["payload_sha256"]="0"*64
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"recomputed image identity mismatch"):self.create()

    def test_refuse_legacy_manifest_without_segment_layout(self):
        self.m["schema_version"]=4
        self.m["image_identity"].pop("app_segment_layout")
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def actual_elf_sections(self):
        return {name:{"address":addr,"elf_bytes":size,"linker_gap_evidence":{"elf_section_row":row}}
                for name,(addr,size,row) in self.elf_records.items()}

    def test_exact_actual_elf_app_bytes(self):
        witness=audit_elf_image_sections(self.real_app,self.m["image_identity"]["app_segment_layout"],
            self.actual_elf_sections(),self.real_elf,self.elf_sha)
        self.assertGreater(witness["file_backed_sections"],1)
        self.assertGreater(witness["nobits_metadata_sections"],0)
        self.assertEqual(witness["sections"][".flash.appdesc"]["disposition"],
                         "APP_DESCRIPTOR_ELF_HASH_PLACEHOLDER_NORMALIZED")
        self.assertFalse(witness["elf_contents_in_archive"])
        # A real image may encode this section in one or several records.
        # Verify contiguous coverage and exact companion bytes, not the
        # number of records chosen by the pinned converter.
        dram=witness["sections"][".dram0.data"]
        cursor=dram["address"]
        payload=[]
        self.assertGreater(len(dram["app_chunks"]),0)
        for chunk in dram["app_chunks"]:
            self.assertEqual(chunk["address"],cursor)
            self.assertGreater(chunk["bytes"],0)
            part=self.real_app[chunk["app_file_offset"]:chunk["app_file_offset"]+chunk["bytes"]]
            self.assertEqual(len(part),chunk["bytes"])
            self.assertEqual(hashlib.sha256(part).hexdigest(),chunk["sha256"])
            payload.append(part)
            cursor+=chunk["bytes"]
        self.assertEqual(cursor,dram["address"]+dram["bytes"])
        self.assertEqual(b"".join(payload),self.real_elf[dram["elf_file_offset"]:dram["elf_file_offset"]+dram["bytes"]])
        self.assertTrue(self.create()["elf_app_section_correlation_recomputed"])

    def test_synthetic_split_elf_app_section(self):
        # Preserve a deterministic two-record regression even when
        # this exact build's real DRAM section fits in a single record.
        addr=0x3fc80000
        app=b"abcd" + b"separator" + b"efgh"
        elf=b"abcdefgh"
        elf_sha=hashlib.sha256(elf).hexdigest()
        sections={".dram0.data":{"address":addr,"elf_bytes":len(elf),"linker_gap_evidence":{
            "elf_section_row":"[ 1] .dram0.data PROGBITS 3fc80000 000000 000008 00 WA 0 0 4"}}}
        layout={"segments":[
            {"index":0,"region":"DRAM","load_address":addr,"bytes":4,"payload_offset":0},
            {"index":1,"region":"DRAM","load_address":addr+4,"bytes":4,"payload_offset":13}]}
        witness=audit_elf_image_sections(app,layout,sections,elf,elf_sha)
        chunks=witness["sections"][".dram0.data"]["app_chunks"]
        self.assertEqual([(c["address"],c["app_file_offset"],c["bytes"]) for c in chunks],
                         [(addr,0,4),(addr+4,13,4)])
        with self.assertRaisesRegex(ValueError,"actual linked ELF section differs"):
            audit_elf_image_sections(app[:-1]+b"x",layout,sections,elf,elf_sha)
        layout["segments"][1]["load_address"]+=1
        with self.assertRaisesRegex(ValueError,"outside contiguous app payload"):
            recompute_elf_image_sections(app,layout,sections,len(elf),elf_sha)

    def test_actual_elf_wrong_file_offset(self):
        sections=self.actual_elf_sections()
        row=sections[".flash.text"]["linker_gap_evidence"]["elf_section_row"]
        fields=row.split("]",1)[1].split()
        fields[3]="000000"
        sections[".flash.text"]["linker_gap_evidence"]["elf_section_row"]="[ 1] "+" ".join(fields)
        with self.assertRaisesRegex(ValueError,"actual linked ELF section differs"):
            audit_elf_image_sections(self.real_app,self.m["image_identity"]["app_segment_layout"],
                sections,self.real_elf,self.elf_sha)

    def test_actual_dram_gap_refused(self):
        layout=json.loads(json.dumps(self.m["image_identity"]["app_segment_layout"]))
        sections=self.actual_elf_sections()
        dram=sections[".dram0.data"]
        covering=next(r for r in layout["segments"] if r["region"]!="PADDING" and
                      r["load_address"]<=dram["address"]<r["load_address"]+r["bytes"])
        layout["segments"].remove(covering)
        with self.assertRaisesRegex(ValueError,"outside contiguous app payload"):
            recompute_elf_image_sections(self.real_app,layout,sections,len(self.real_elf),self.elf_sha)

    def test_rebound_false_elf_section_payload_hash(self):
        self.m["elf_image_section_binding"]["sections"][".flash.text"]["app_sha256"]="0"*64
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"recomputed ELF app section binding mismatch"):self.create()

    def test_rebound_elf_section_offset_beyond_companion(self):
        section=self.inv["retained_link_evidence"]["allocated_sections"][".flash.text"]
        gap=section["linker_gap_evidence"]
        gap["elf_section_row"]=self.elf_section_row.replace(f"{self.real_text_file_offset:06x}",f"{len(self.real_elf):x}")
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"ELF file-backed section bounds"):self.create()

    def test_rebound_elf_section_omission(self):
        self.m["elf_image_section_binding"]["sections"]={}
        self.write_inputs()
        with self.assertRaisesRegex(ValueError,"recomputed ELF app section binding mismatch"):self.create()

    def test_refuse_legacy_manifest_without_elf_section_binding(self):
        self.m["schema_version"]=5
        self.m.pop("elf_image_section_binding")
        self.write_inputs()
        with self.assertRaises(ValueError):self.create()

    def test_rebound_wrong_selected_profile(self):
        self.m["profile"]="PRODUCT_RELEASE";self.write_inputs()
        with self.assertRaisesRegex(ValueError,"selected manifest profile"):self.create()

    def test_rebound_wrong_sdk(self):
        self.m["sdk"]["target"]="esp32";self.write_inputs()
        with self.assertRaisesRegex(ValueError,"selected SDK profile mismatch"):self.create()

    def test_rebound_compile_command_hash(self):
        self.m["inputs"]["compile_commands_sha256"]="c"*64;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"compile command digest mismatch"):self.create()

    def test_rebound_compile_group_mismatch(self):
        self.inv["compile_groups"]["first_party"]=2;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"compile group accounting mismatch"):self.create()

    def test_rebound_wrong_first_party_hash(self):
        self.m["inputs"]["first_party_source_sha256"]["candidate_signed_exchange/main/selected_runtime.cpp"]="c"*64;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"first-party compile source binding mismatch"):self.create()

    def test_rebound_wrong_component_count(self):
        self.inv["sdk_component_dispositions"]["a"]["component_license_files"]=1;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"SDK component disposition mismatch"):self.create()

    def test_rebound_managed_license_drift(self):
        self.m["dependency_evidence"]["license_file_sha256"]["LICENSE"]="e"*64;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"managed dependency observation mismatch"):self.create()

    def test_rebound_preview_authority(self):
        self.m["inputs"]["static_web_preview"]["network_transport_admitted"]=True;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"selected static preview disposition mismatch"):self.create()

    def test_rebound_companion_path(self):
        self.m["companion_evidence"]["linked_elf"]["path"]="other.elf";self.write_inputs()
        with self.assertRaisesRegex(ValueError,"companion artifact identity mismatch"):self.create()

    def rebind_section_summary(self):
        self.rebind_mutated_inventory()
        self.m["dependency_inventory"]["retained_link_evidence"]["allocated_sections"]=self.inv["retained_link_evidence"]["allocated_sections"]
        self.manifest.write_text(json.dumps(self.m))

    def test_rebound_span_outside_elf(self):
        self.inv["retained_link_evidence"]["retained_inputs"][0]["sections"][".flash.text"]["map_spans"]=[[self.real_text_address+3,self.real_text_address+11]]
        self.rebind_mutated_inventory()
        with self.assertRaisesRegex(ValueError,"invalid exact retained map spans"):self.create()

    def gap_fixture(self, fill_rows=(), unresolved_rows=()):
        section=self.inv["retained_link_evidence"]["allocated_sections"][".flash.text"]
        section["linker_gap_evidence"]=recompute_linker_gap(".flash.text",self.real_text_address,self.real_text_address+10,self.elf_section_row,[[self.real_text_address+0,self.real_text_address+8]],list(fill_rows),list(unresolved_rows))
        self.rebind_section_summary()
        return section["linker_gap_evidence"]

    def test_explicit_fill_roundtrip(self):
        gap=self.gap_fixture([{"line":8,"span":[self.real_text_address+8,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+8:x} 0x2"}])
        self.assertEqual((gap["explicit_fill_bytes"],gap["unexplained_bytes"]),(2,0))
        self.assertTrue(self.create()["linker_gap_disposition_recomputed"])

    def test_rebound_fill_raw_span_drift(self):
        gap=self.gap_fixture([{"line":8,"span":[self.real_text_address+8,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+8:x} 0x2"}])
        gap["fill_rows"][0]["raw"]=f"*fill* 0x{self.real_text_address+9:x} 0x1"
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"invalid explicit linker fill row"):self.create()

    def test_rebound_fill_overlaps_member(self):
        gap=self.gap_fixture([{"line":8,"span":[self.real_text_address+6,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+6:x} 0x4"}])
        gap.update(explicit_fill_spans=[[self.real_text_address+6,self.real_text_address+10]],explicit_fill_bytes=4,fill_conflict_bytes=0,fill_conflict_spans=[])
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"linker gap disposition mismatch"):self.create()

    def test_rebound_false_nobits_disposition(self):
        gap=self.gap_fixture([{"line":8,"span":[self.real_text_address+8,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+8:x} 0x2"}])
        gap.update(elf_section_type="NOBITS",non_file_backed_fill_bytes=2,other_fill_bytes=0)
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"linker gap disposition mismatch"):self.create()

    def test_rebound_unexplained_bytes(self):
        gap=self.gap_fixture()
        gap.update(unexplained_spans=[],unexplained_bytes=0)
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"linker gap disposition mismatch"):self.create()

    def test_rebound_duplicate_fill_line(self):
        gap=self.gap_fixture([{"line":8,"span":[self.real_text_address+8,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+8:x} 0x2"}])
        gap["fill_rows"].append(dict(gap["fill_rows"][0]))
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"invalid linker gap row bounds or order"):self.create()

    def test_rebound_unresolved_count_drift(self):
        self.gap_fixture([{"line":8,"span":[self.real_text_address+8,self.real_text_address+10],"raw":f"*fill* 0x{self.real_text_address+8:x} 0x2"}],
                         [{"line":9,"span":[self.real_text_address+9,self.real_text_address+10],"reason":"unresolved_input_path"}])
        with self.assertRaisesRegex(ValueError,"unresolved linker input accounting mismatch"):self.create()

    def test_rebound_false_row_union(self):
        s=self.inv["retained_link_evidence"]["retained_inputs"][0]["sections"][".flash.text"]
        s.update(map_rows=2,map_row_bytes=8,union_bytes=8,map_spans=[[self.real_text_address+0,self.real_text_address+4],[self.real_text_address+2,self.real_text_address+6]])
        self.rebind_mutated_inventory()
        with self.assertRaisesRegex(ValueError,"invalid exact retained map spans"):self.create()

    def test_rebound_false_global_union(self):
        s=self.inv["retained_link_evidence"]["allocated_sections"][".flash.text"]
        s.update(attributed_union_bytes=9,unattributed_bytes=1,unattributed_spans=[[self.real_text_address+9,self.real_text_address+10]])
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"allocated section union or gap mismatch"):self.create()

    def test_rebound_false_uncovered_span(self):
        s=self.inv["retained_link_evidence"]["allocated_sections"][".flash.text"]
        s["unattributed_spans"]=[[self.real_text_address+0,self.real_text_address+2]]
        self.rebind_section_summary()
        with self.assertRaisesRegex(ValueError,"allocated section union or gap mismatch"):self.create()

    def test_rebound_unsorted_map_spans(self):
        s=self.inv["retained_link_evidence"]["retained_inputs"][0]["sections"][".flash.text"]
        s.update(map_rows=2,map_row_bytes=8,union_bytes=8,map_spans=[[self.real_text_address+4,self.real_text_address+8],[self.real_text_address+0,self.real_text_address+4]])
        self.rebind_mutated_inventory()
        with self.assertRaisesRegex(ValueError,"invalid exact retained map spans"):self.create()

    def test_rebound_resolved_row_wrong_span(self):
        l=self.inv["retained_link_evidence"];r=l["retained_inputs"][0]
        detail={"input":r["input"],"member":r["member"],"occurrence":r["archive_occurrence"],
                "input_section":".text.x","output_section":".flash.text","address":self.real_text_address+1,"bytes":8,
                "reason":"UNIQUE_POSITIVE_ALLOCATED_INPUT_SECTION"}
        l["historical_name_ambiguous_or_missing_rows"]=1;l["resolved_duplicate_rows"]=[detail]
        self.rebind_mutated_inventory()
        binding=self.m["dependency_inventory"]["retained_link_evidence"]
        binding.update(historical_name_ambiguous_or_missing_rows=1,resolved_duplicate_rows=[detail])
        self.manifest.write_text(json.dumps(self.m))
        with self.assertRaisesRegex(ValueError,"resolved occurrence span mismatch"):self.create()

    def test_exact_empty_compile_source(self):
        self.inv["compile_input_files"]["build/generated_empty.c"]={"bytes":0,"sha256":sha(b"")}
        self.inv["compile_groups"]["build"]=1
        self.inv["compile_command_count"]+=1;self.write_inputs()
        self.assertTrue(self.create()["build_manifest_inventory_binding_checked"])

    def test_false_empty_compile_source_digest(self):
        self.inv["compile_input_files"]["build/generated_empty.c"]={"bytes":0,"sha256":"1"*64}
        self.inv["compile_groups"]["build"]=1
        self.inv["compile_command_count"]+=1;self.write_inputs()
        with self.assertRaisesRegex(ValueError,"invalid compile source inventory"):self.create()

if __name__=="__main__":unittest.main()
