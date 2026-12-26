"""Full bounded mock static link; baseline profile 12 plus printer/update.

Reuse existing original source registration and inspections without modifying
the nine accepted profiles. Disposable app BIN measurement only; no execution or providers.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import sys

ROOT=Path(__file__).resolve().parent
WORK=ROOT.parent
sys.path.insert(0,str(WORK/"combined_mock"))
import combined_link as c
sys.path.insert(0,str(WORK/"extended_mock"))
import extension_link as e
sys.path.insert(0,str(WORK/"update_mock"))
import mock_partition_budget as partition_budget
import object_inventory
import map_cross_reference
import archive_member_inventory
import symbol_inventory
import dependency_inventory
import mock_bootloader_budget as bootloader_budget
import static_artifact_observation as static_observation

def require(ok,message):
    if not ok: raise ValueError(message)

def inventory():
    # Exclude build products, generated sdkconfig and caches; record every
    # original and generated source/header/CMake input in the disposable tree.
    out={}
    for area in ("host","target_mock","web_ui","network_mock","combined_mock",
                 "printer_mock","update_mock","extended_mock","full_mock"):
        base=WORK/area
        for p in sorted(base.rglob("*")):
            if p.is_file() and not any(x in ("build","__pycache__",".git") for x in p.relative_to(base).parts) and (
                    p.suffix in (".cpp",".hpp",".py",".json",".html") or p.name in ("CMakeLists.txt","sdkconfig.defaults")):
                out[p.relative_to(WORK).as_posix()]=hashlib.sha256(p.read_bytes()).hexdigest()
    return out

def build():
    print(c.run("idf.py","-B","build","-DIDF_TARGET=esp32c3","-DTHM_WEB_RETAIN=12","reconfigure"),flush=True)
    print(c.run("ninja","-C","build","thm_target_mock.elf"),flush=True)

def symbols():
    elf=c.MOCK/"build/thm_target_mock.elf"
    return c.run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf)).splitlines()

def compare_rev206_savings(base, full, pair):
    """Preserve cumulative measured mock savings without relaxing earlier guards."""
    # Rev248 saves another 22 B ELF/text and 32 B packed in both links.
    # The prior Rev246 ceilings remain historical, not alternative allowances.
    limits = {"baseline": {"file_backed": 154988, "flash_text": 90458, "packed": 156064},
              "full": {"file_backed": 168954, "flash_text": 104264, "packed": 169872}}
    measured = {}
    violations = []
    for name, link in (("baseline", base), ("full", full)):
        resources = link["resources"]
        rows = [row for row in resources["sections"] if row["name"] == ".flash.text"]
        require(len(rows) == 1 and rows[0]["allocated"] is True and
                rows[0]["nobits"] is False, "Rev206 flash text inventory")
        measured[name] = {"file_backed": resources["allocated_file_backed_section_bytes"],
                          "flash_text": rows[0]["bytes"], "packed": pair[name]["image_bytes"]}
        for key, limit in limits[name].items():
            value = measured[name][key]
            label = "growth " + name + " " + key
            if type(value) is not int or value <= 0:
                violations.append(label + " (invalid positive integer measurement)")
            elif value > limit:
                violations.append(f"{label} (observed={value} B, limit={limit} B, delta=+{value-limit} B)")
    require(not violations, "Rev206 retained saving " + "; ".join(violations))
    return {"reference_commit": "2766507e308ad1798d9b520b1990e7df622d302c",
            "reference_run_id": 51981745893, "reference_job_id": 160719573133,
            "prior_reference_commit": "163d8ed8d6dc87e5e4bccea7e672e9039cfde6df",
            "limits": limits, "observed": measured, "metrics_checked": 6,
            "regressions": 0, "product_budget": False, "runtime_measured": False}


def compare_websocket_object_savings(base_objects, full_objects):
    """Retain measured owner metrics separately from aggregate mock savings."""
    path = "network_mock/components/thm_websocket/mock_websocket.cpp"
    limits = {"text": 1978, "data": 0, "bss": 0, "maximum_frame_bytes": 96}
    observed = {}
    for name, receipt in (("baseline", base_objects), ("full", full_objects)):
        require(path in receipt["objects"], "Rev246 WebSocket owner missing " + name)
        owner = receipt["objects"][path]
        observed[name] = {}
        for key, limit in limits.items():
            value = owner[key]
            require(type(value) is int and 0 <= value <= limit and
                    (key != "text" or value > 0), "Rev246 WebSocket owner growth " + name + " " + key)
            observed[name][key] = value
    return {"reference_commit": "163d8ed8d6dc87e5e4bccea7e672e9039cfde6df",
            "reference_run_id": 51980537888, "reference_job_id": 160715728325,
            "scope": "BOUNDED_MOCK_OBJECT_RESOURCE_LIMITS_ONLY", "limits": limits,
            "observed": observed, "regressions": 0, "runtime_measured": False,
            "physical_operation_authorized": False}


def compare_matched_packed(base, full, baseline_image, full_image):
    """Compare two actual packed mock apps from the same link invocation."""
    require(base["first_party_units"] == 41 and full["first_party_units"] == 57 and
            base["sdkconfig_sha256"] == full["sdkconfig_sha256"],
            "matched packed context")
    for link, image, cap in ((base, baseline_image, 156288), (full, full_image, 170096)):
        require(type(image["profile"]) is int and image["profile"] == 12,
                "matched packed profile")
        require(image["elf_sha256"] == link["elf_sha256"] and
                all(type(image[k]) is str and re.fullmatch(r"[0-9a-f]{64}", image[k])
                    for k in ("elf_sha256", "image_sha256")),
                "matched packed identity")
        require(image["appended_hash_verified"] is True and
                image["embedded_elf_sha256_verified"] is True, "matched packed proof")
        require(type(image["image_bytes"]) is int and 0 < image["image_bytes"] <= cap,
                "matched packed ceiling")
        require(type(image["segments"]) is int and 1 <= image["segments"] <= 16,
                "matched packed segment inventory")
    require(baseline_image["elf_sha256"] != full_image["elf_sha256"] and
            baseline_image["image_sha256"] != full_image["image_sha256"],
            "matched packed duplicate identity")
    return {"scope": "SAME_INVOCATION_BOUNDED_MOCK_APP_PAIR_ONLY",
            "baseline": baseline_image, "full": full_image,
            "delta_bytes": full_image["image_bytes"] - baseline_image["image_bytes"],
            "historical_baseline_cap_bytes": 156288, "full_cap_bytes": 170096,
            "partition_capacity_verified": False, "product_image_measured": False,
            "runtime_measured": False, "physical_operation_authorized": False,
            "artifacts_retained": False}


def compare_baseline_static(base):
    # A historical ceiling, not a requirement to reproduce the old size.
    # Permit shared-code savings only with unchanged inventory/configuration.
    ref=json.loads((ROOT/"base-sections-rev189.json").read_text())
    require(ref["tested_commit"]=="95367161a701a2a2892fd19f9a747cce07a1964d" and
            ref["scope"]=="BOUNDED_MOCK_PROFILE12_SHARED_STATIC_REGRESSION_NOT_PRODUCT_BUDGET" and
            ref["run_id"]==51873113332 and ref["job_id"]==160374749646 and
            ref["file_backed_bytes"]==155212,"baseline static reference identity")
    require(base["first_party_units"]==ref["first_party_units"]==41 and
            base["sdkconfig_sha256"]==ref["config_sha256"],"baseline profile drift")
    resources=base["resources"]
    require(all(type(r["allocated"]) is bool for r in resources["sections"]),
            "baseline allocation flag type")
    allocated=[r for r in resources["sections"] if r["allocated"]]
    actual={r["name"]:r for r in allocated}
    expected={r["name"]:r for r in ref["sections"]}
    require(len(ref["sections"])==len(expected)==len(allocated)==len(actual)==14 and
            set(actual)==set(expected),"baseline section inventory drift")
    limits=0
    for name,old in expected.items():
        row=actual[name]
        require(row["nobits"] is old["nobits"] and type(row["bytes"]) is int and row["bytes"]>=0,
                "baseline section kind or size drift "+name)
        # Same virtual geometry exceptions as the full-image checker.
        # The matched layout comparison remains mandatory in main().
        if name in (".flash_rodata_dummy",".iram0.text_end"): continue
        require(row["bytes"]<=old["bytes"],"baseline section growth "+name)
        limits+=1
    total=resources["allocated_file_backed_section_bytes"]
    require(type(total) is int and total==sum(r["bytes"] for r in allocated if not r["nobits"]),
            "baseline file-backed section total mismatch")
    require(0<total<=ref["file_backed_bytes"],"baseline file-backed growth")
    require(limits==12,"baseline section metric inventory")
    return {"reference_commit":ref["tested_commit"],"section_limits":limits,
            "limit_bytes":ref["file_backed_bytes"],"observed_bytes":total,
            "regressions":0,"product_budget":False,"runtime_measured":False}

def compare_static(full,layout):
    ref=json.loads((ROOT/"static-baseline-rev160.json").read_text())
    require(ref["tested_commit"]=="dfd2108e670dcc945708021c3a4692fb6f252831" and
            ref["scope"]=="FULL_BOUNDED_MOCK_STATIC_REGRESSION_NOT_PRODUCT_BUDGET","reference identity")
    require(full["sdkconfig_sha256"]==ref["config_sha256"],"static reference config drift")
    resources=full["resources"]
    require(all(type(r["allocated"]) is bool for r in resources["sections"]),
            "section allocation flag type")
    allocated=[r for r in resources["sections"] if r["allocated"]]
    actual={r["name"]:r for r in allocated}
    expected={r["name"]:r for r in ref["sections"]}
    require(len(ref["sections"])==len(expected)==len(allocated)==len(actual)==14 and
            set(actual)==set(expected),"section inventory drift")
    limits=0
    for name,old in expected.items():
        row=actual[name]
        require(row["nobits"] is old["nobits"] and type(row["bytes"]) is int and row["bytes"]>=0,
                "section kind or size drift "+name)
        # Virtual mapping reservation and shared IRAM tail are classified by
        # pinned layout geometry, not treated as independent payload costs.
        if name in (".flash_rodata_dummy",".iram0.text_end"): continue
        require(row["bytes"]<=old["bytes"],"section growth "+name)
        limits+=1
    # Reconcile the aggregate against the unique, validated section rows.
    # A malformed or underreported total cannot bypass the tighter cap.
    file_backed=resources["allocated_file_backed_section_bytes"]
    require(type(file_backed) is int and
            file_backed==sum(r["bytes"] for r in allocated if not r["nobits"]),
            "file-backed section total mismatch")
    require(file_backed<=ref["file_backed_bytes"],"full ELF file-backed growth")
    # Rev187 exact target receipt; tighten the aggregate cap without
    # replacing the original independent section or function reference.
    require(resources["allocated_file_backed_section_bytes"]<=169178,
            "Rev187 full ELF file-backed growth")
    # Tail growth may accompany IRAM code savings. Bound the shared region
    # using its alias section; never count the dummy as physical RAM.
    alias=layout["combined"]["shared_dram_alias_bytes"]
    require(type(alias) is int and 0<=alias<=expected[".dram0.dummy"]["bytes"],
            "shared alias region growth")
    records=full["all_first_party_frames"]
    extension={k for k in records if k.startswith(("printer_mock/","update_mock/","extended_mock/"))}
    require(extension==set(ref["frames"]) and len(extension)==16,"extension frame owner inventory")
    rows=0
    for name,old in ref["frames"].items():
        observed=records[name]["rows"]
        by={re.sub(r":\d+:\d+:",":",x["function"],count=1):x for x in observed}
        require(len(by)==len(observed)==len(old) and set(by)=={x["function"] for x in old},
                "function inventory drift "+name+" missing="+repr(sorted({x["function"] for x in old}-set(by))[:3])+
                " unexpected="+repr(sorted(set(by)-{x["function"] for x in old})[:3]))
        for x in old:
            row=by[x["function"]]
            require(row["kind"]==x["kind"] and type(row["bytes"]) is int and 0<=row["bytes"]<=x["bytes"],
                    "function frame growth "+name+" "+x["function"])
            rows+=1
    # Rev173 measured private preflight improvement; keep all original limits.
    bambu_apply=[x for x in records["printer_mock/bambu_mapping.cpp"]["rows"]
                 if "::BambuObserver::apply(" in x["function"]]
    require(len(bambu_apply)==1 and bambu_apply[0]["kind"]=="static" and
            bambu_apply[0]["bytes"]<=192,"Rev173 Bambu apply frame growth")
    moonraker=[x for x in records["printer_mock/moonraker_mapping.cpp"]["rows"]
              if "::map_moonraker(" in x["function"]]
    require(len(moonraker)==1 and moonraker[0]["kind"]=="static" and
            moonraker[0]["bytes"]<=80,"Rev187 Moonraker mapping frame growth")
    require(rows==109 and limits==12,"reference metric inventory")
    # Compare shared owners against a historical full-link receipt, not
    # merely against the baseline compiled in this same invocation.
    shared=json.loads((ROOT/"shared-frames-rev180.json").read_text())
    require(shared["tested_commit"]=="683d83aefb8d22d0650661cd58627736710f2691" and
            shared["scope"]=="FULL_BOUNDED_MOCK_SHARED_STATIC_REGRESSION_NOT_PRODUCT_BUDGET" and
            shared["run_id"]==51869223444 and shared["job_id"]==160362109479 and
            shared["config_sha256"]==full["sdkconfig_sha256"],"shared frame reference identity")
    require(set(records)-extension==set(shared["frames"]) and
            len(shared["frames"])==shared["owners"]==41,"shared frame owner inventory")
    shared_rows=0
    for name,old in shared["frames"].items():
        observed=records[name]["rows"]
        by={re.sub(r":\d+:\d+:",":",x["function"],count=1):x for x in observed}
        require(len(by)==len(observed)==len(old) and set(by)=={x["function"] for x in old},
                "shared function inventory drift "+name+" missing="+repr(sorted({x["function"] for x in old}-set(by))[:3])+
                " unexpected="+repr(sorted(set(by)-{x["function"] for x in old})[:3]))
        for x in old:
            row=by[x["function"]]
            require(row["kind"]==x["kind"]=="static" and type(row["bytes"]) is int and
                    0<=row["bytes"]<=x["bytes"],"shared function frame growth or kind drift "+name+" "+x["function"])
            shared_rows+=1
    require(shared_rows==shared["function_limits"]==234,"shared function metric inventory")
    return {"reference_commit":ref["tested_commit"],"section_limits":limits,
            "extension_function_limits":rows,"shared_function_limits":shared_rows,
            "total_function_limits":rows+shared_rows,"shared_reference_commit":shared["tested_commit"],
            "file_backed_limit":ref["file_backed_bytes"],
            "tightened_file_backed_limit":169178,
            "tightened_reference_commit":"2f6c7ffc0f484556b0e63a17604201e7677f394d",
            "moonraker_mapping_frame_limit":80,
            "bambu_apply_frame_limit":192,
            "regressions":0,"product_budget":False,"runtime_measured":False}

def capture_static_bytes(sdk, link):
    """Capture exact immutable build bytes before existing disposable cleanup."""
    build = c.MOCK/"build"
    pair = {}
    packed = c.measure_packed_image(12, link["elf_sha256"],
                                    observe_bytes=lambda raw: pair.update(bin=raw))
    table = partition_budget.capture(c.MOCK, sdk, link, c.run,
                                     observe_bytes=lambda raw: pair.update(partition_table=raw))
    pair["elf"] = (build/"thm_target_mock.elf").read_bytes()
    pair["sdkconfig"] = (c.MOCK/"sdkconfig").read_bytes()
    for role, expected in (("elf", link["elf_sha256"]), ("bin", packed["image_sha256"]),
                           ("sdkconfig", link["sdkconfig_sha256"]),
                           ("partition_table", table["table_sha256"])):
        require(static_observation.digest(pair[role]) == expected, "static snapshot drift "+role)
    return packed, table, pair


def verify_static_observation(base, full, partition, matched_packed, base_bytes, full_bytes):
    # Different mock compositions: parser cross-check, NOT matched product optimization.
    observation = static_observation.observe({"baseline": base_bytes, "candidate": full_bytes},
                                            "factory")
    for side, link, packed in (("baseline", base, matched_packed["baseline"]),
                               ("candidate", full, matched_packed["full"])):
        row = observation["observed"][side]
        require(row["elf_sha256"] == link["elf_sha256"] and
                row["image_sha256"] == packed["image_sha256"] and
                row["image_bytes"] == packed["image_bytes"] and
                row["allocated_file_backed_bytes"] == link["resources"]["allocated_file_backed_section_bytes"] and
                row["allocated_nobits_bytes"] == link["resources"]["allocated_nobits_section_bytes"],
                "static parser cross-check drift "+side)
        code = row["executable_section_observation"]
        require(code["scope"] == "ALLOCATED_EXECUTABLE_SECTION_VMA_BYTES_ONLY" and
                code["complete_executable_section_match"] is True and
                code["entry_value_matches"] is True and
                code["entry_in_unique_matched_executable_section"] is True and
                code["executable_section_ranges_nonoverlapping"] is True and
                code["unambiguous_executable_section_and_entry_match"] is True and
                code["eligible_sections"] > 0 and
                code["eligible_sections"] == code["exact_matched_sections"] and
                code["eligible_bytes"] > 0 and
                code["eligible_bytes"] == code["exact_matched_bytes"] and
                code["elf_payload_equivalence_verified"] is False and
                code["bootability_verified"] is False and
                code["physical_operation_authorized"] is False,
                "mock executable section correspondence drift "+side)
    require(observation["application_capacity_bytes"] == partition["app_capacity_bytes"] and
            observation["partition_table_sha256"] == partition["table"]["table_sha256"],
            "static parser capacity drift")
    return {"scope": "SDK_GENERATED_MOCK_STATIC_PARSER_CROSSCHECK_ONLY",
            "observation": observation, "different_mock_compositions": True,
            "artifacts_retained": False, "product_acceptance": False,
            "physical_operation_authorized": False}


def main(*, alternate_root=False, measure_bootloader=False):
    root=Path("/work-alt" if alternate_root else "/work")
    require(ROOT==root/"full_mock","not disposable")
    sdk=Path(os.environ["IDF_PATH"]).resolve()
    require(c.run("git","-C",str(sdk),"rev-parse","HEAD").strip()==e.SDK_COMMIT,"SDK drift")
    for path,blob in c.PINNED_LAYOUT.items():
        if path!="sdk_commit":
            require(c.run("git","-C",str(sdk),"hash-object",str(sdk/path)).strip()==blob,"linker source drift")
    expected,marked,generated=c.prepare(alternate_root=alternate_root)
    gzip=c.encode((c.WEB/"assets/index.html").read_bytes())
    prepared=inventory()
    build()
    base=c.inspect(12,expected,marked,generated,sdk,gzip)
    require(inventory()==prepared,"baseline source drift")
    base_objects=object_inventory.capture(WORK,c.MOCK/"build",expected,base,c.run)
    base_dependencies=dependency_inventory.capture(WORK,c.MOCK/"build",expected,base,c.run)
    baseline_budget=compare_baseline_static(base)
    print("THERMION_FULL_MOCK_BASELINE_BUDGET "+json.dumps(baseline_budget,sort_keys=True),flush=True)
    baseline_image,baseline_table,baseline_bytes=capture_static_bytes(sdk,base)
    require(inventory()==prepared,"baseline source drift during packaging")
    baseline_symbols=symbols()
    require(not any(x.startswith(("thm::printer_mock::","thm::update_mock::")) for x in baseline_symbols),
            "extension already retained")
    backend=e.backend_inventory(baseline_symbols)
    extension=e.prepare(alternate_root=alternate_root)
    new={WORK/x for x in extension}
    witness=WORK/"extended_mock/retention.cpp"
    require(len(new)==16 and not new&expected and witness in new,"extension inventory")
    prepared_full=inventory()
    allowed_changes={"target_mock/main/entry.cpp","target_mock/main/CMakeLists.txt"}
    require({k for k in prepared if prepared_full.get(k)!=prepared[k]}==allowed_changes,
            "unexpected change to original owners")
    require(set(prepared_full)-set(prepared)=={
        "target_mock/components/thm_printer_mock_extension/CMakeLists.txt",
        "target_mock/components/thm_update_mock_extension/CMakeLists.txt"},"unexpected added sources")
    build()
    full=c.inspect(12,expected|new,marked|{witness},generated,sdk,gzip)
    require(inventory()==prepared_full,"full source drift")
    require(full["first_party_units"]==57,"full unit inventory")
    full_objects=object_inventory.capture(WORK,c.MOCK/"build",expected|new,full,c.run)
    full_dependencies=dependency_inventory.capture(WORK,c.MOCK/"build",expected|new,full,c.run)
    dependency_report=dependency_inventory.compare(base_dependencies,full_dependencies,extension)
    print("THERMION_FULL_MOCK_DEPENDENCY_INVENTORY "+json.dumps(dependency_report,sort_keys=True),flush=True)
    dependency_guard=dependency_inventory.require_reference(
        dependency_report,json.loads((ROOT/"dependency-reference-rev231.json").read_text()))
    print("THERMION_FULL_MOCK_DEPENDENCY_GUARD "+json.dumps(dependency_guard,sort_keys=True),flush=True)
    object_report=object_inventory.compare(base_objects,full_objects,extension)
    print("THERMION_FULL_MOCK_OBJECT_INVENTORY "+json.dumps(object_report,sort_keys=True),flush=True)
    websocket_guard=compare_websocket_object_savings(base_objects,full_objects)
    print("THERMION_FULL_MOCK_WEBSOCKET_OBJECT_GUARD "+json.dumps(websocket_guard,sort_keys=True),flush=True)
    symbol_guard=symbol_inventory.require_reference(
        base_objects,full_objects,json.loads((ROOT/"symbol-reference-rev235.json").read_text()))
    print("THERMION_FULL_MOCK_SYMBOL_GUARD "+json.dumps(symbol_guard,sort_keys=True),flush=True)
    linked_name_guard=symbol_inventory.require_linked_name_reference(
        base_objects,full_objects,json.loads((ROOT/"linked-name-reference-rev237.json").read_text()))
    print("THERMION_FULL_MOCK_LINKED_NAME_GUARD "+json.dumps(linked_name_guard,sort_keys=True),flush=True)
    map_guard=map_cross_reference.require_reference(
        base_objects,full_objects,json.loads((ROOT/"map-cross-reference-rev240.json").read_text()))
    print("THERMION_FULL_MOCK_MAP_REFERENCE_GUARD "+json.dumps(map_guard,sort_keys=True),flush=True)
    archive_guard=archive_member_inventory.require_reference(
        base_objects,full_objects,json.loads((ROOT/"archive-member-reference-rev243.json").read_text()),
        archive_member_inventory.reference_mode(WORK,os.environ.get("EXTRA_CPPFLAGS","")))
    print("THERMION_FULL_MOCK_ARCHIVE_REFERENCE_GUARD "+json.dumps(archive_guard,sort_keys=True),flush=True)
    for key in ("sdkconfig_sha256","mmu_page_bytes","modules","wifi_object","network_objects","mbedtls_symbols"):
        require(full[key]==base[key],"shared evidence drift: "+key)
    # Existing entry gains the address-retention call; all other previously
    # compiled first-party function frame rows must remain unchanged.
    a,b=base["all_first_party_frames"],full["all_first_party_frames"]
    require(set(b)-set(a)==extension,"extension stack inventory")
    for name,record in a.items():
        if name!="target_mock/main/entry.cpp":
            require(record["rows"]==b[name]["rows"],"shared frame drift "+name)
    lines=symbols()
    e.audit_backend(backend,e.backend_inventory(lines))
    names=re.findall(r"retain\(&([pu])::([A-Za-z0-9_:]+)\);",witness.read_text())
    require(len(names)==42 and len(set(names))==42,"public API inventory")
    for ns,name in names:
        prefix="thm::"+("printer_mock" if ns=="p" else "update_mock")+"::"+name+"("
        require(any(line.startswith(prefix) for line in lines),"missing API "+prefix)
    layout=c.compare_layout(base["resources"],full["resources"],base["mmu_page_bytes"])
    budget=compare_static(full,layout)
    print("THERMION_FULL_MOCK_STATIC_BUDGET "+json.dumps(budget,sort_keys=True),flush=True)
    # Same pinned SDK packing path already accepted for nine profiles.
    # Bind generated image to the exact full ELF; delete it immediately.
    packed,full_table,full_bytes=capture_static_bytes(sdk,full)
    require(inventory()==prepared_full,"source drift during packaging")
    # Rev163 original SDK-generated full app receipt; Rev187 tightened cap.
    # Packed size is independent of ELF sums.
    require(type(packed["image_bytes"]) is int and 0<packed["image_bytes"]<=170096,
            "full packed mock image growth")
    print("THERMION_FULL_MOCK_PACKED_BUDGET "+json.dumps({
        "reference_commit":"2f6c7ffc0f484556b0e63a17604201e7677f394d",
        "limit_bytes":170096,"observed_bytes":packed["image_bytes"],
        "regressions":0,"product_budget":False},sort_keys=True),flush=True)
    matched_packed=compare_matched_packed(base,full,baseline_image,packed)
    print("THERMION_FULL_MOCK_MATCHED_PACKED "+json.dumps(matched_packed,sort_keys=True),flush=True)
    savings=compare_rev206_savings(base,full,matched_packed)
    print("THERMION_FULL_MOCK_RETAINED_SAVINGS "+json.dumps(savings,sort_keys=True),flush=True)
    partition=partition_budget.compare_partition_capacity(baseline_table,full_table,matched_packed)
    print("THERMION_FULL_MOCK_PARTITION_BUDGET "+json.dumps(partition,sort_keys=True),flush=True)
    static_crosscheck=verify_static_observation(base,full,partition,matched_packed,baseline_bytes,full_bytes)
    del baseline_bytes,full_bytes
    print("THERMION_FULL_MOCK_FW03_STATIC_CROSSCHECK "+json.dumps(static_crosscheck,sort_keys=True),flush=True)
    if measure_bootloader:
        boot=bootloader_budget.capture(c.MOCK,sdk,full,full_table,matched_packed,c.run)
        require(inventory()==prepared_full,"source drift during bootloader measurement")
        print("THERMION_FULL_MOCK_BOOTLOADER_BUDGET "+json.dumps(boot,sort_keys=True),flush=True)
    print("THERMION_FULL_MOCK_PACKED_IMAGE "+json.dumps({
        "scope":"DISPOSABLE_FULL_BOUNDED_MOCK_APP_BIN_ONLY","packed":packed,
        "matched_profile12_bytes":baseline_image["image_bytes"],
        "matched_delta_bytes":matched_packed["delta_bytes"],
        "profile12_reference_bytes":156288,
        "delta_from_verified_profile12_bytes":packed["image_bytes"]-156288,
        "product_image_measured":False,"runtime_measured":False,
        "physical_operation_authorized":False,"artifacts_retained":False},sort_keys=True),flush=True)
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_FULL_MOCK_LINK "+json.dumps({
        "scope":"FULL_BOUNDED_NETWORK_WEB_PRINTER_UPDATE_STATIC_RETENTION_ONLY",
        "sdk_commit":e.SDK_COMMIT,"baseline_units":41,"full_units":57,
        "retained_extension_apis":42,"backend_symbols":backend,
        "baseline":base,"full":full,"layout":layout,"baseline_budget":baseline_budget,
        "delta":{k:full["resources"][k]-base["resources"][k] for k in keys},
        "product_image_measured":False,"runtime_measured":False,
        "physical_operation_authorized":False},sort_keys=True),flush=True)

    return full,packed

if __name__=="__main__":
    main(measure_bootloader=True)
