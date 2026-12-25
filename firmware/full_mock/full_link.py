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

def compare_static(full,layout):
    ref=json.loads((ROOT/"static-baseline-rev160.json").read_text())
    require(ref["tested_commit"]=="dfd2108e670dcc945708021c3a4692fb6f252831" and
            ref["scope"]=="FULL_BOUNDED_MOCK_STATIC_REGRESSION_NOT_PRODUCT_BUDGET","reference identity")
    require(full["sdkconfig_sha256"]==ref["config_sha256"],"static reference config drift")
    resources=full["resources"]
    actual={r["name"]:r for r in resources["sections"] if r["allocated"]}
    expected={r["name"]:r for r in ref["sections"]}
    require(len(expected)==14 and len(actual)==14 and set(actual)==set(expected),"section inventory drift")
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
    require(resources["allocated_file_backed_section_bytes"]<=ref["file_backed_bytes"],
            "full ELF file-backed growth")
    # Tail growth may accompany IRAM code savings. Bound the shared region
    # using its alias section; never count the dummy as physical RAM.
    require(layout["combined"]["shared_dram_alias_bytes"]<=expected[".dram0.dummy"]["bytes"],
            "shared alias region growth")
    records=full["all_first_party_frames"]
    extension={k for k in records if k.startswith(("printer_mock/","update_mock/","extended_mock/"))}
    require(extension==set(ref["frames"]) and len(extension)==16,"extension frame owner inventory")
    rows=0
    reviewed_new=[]
    for name,old in ref["frames"].items():
        observed=records[name]["rows"]
        by={re.sub(r":\d+:\d+:",":",x["function"],count=1):x for x in observed}
        old_names={x["function"] for x in old}
        require(len(by)==len(observed) and len(old_names)==len(old) and old_names<=set(by),
                "missing or duplicate function "+name)
        extra=set(by)-old_names
        if extra:
            # Explicitly scoped Rev164 encoder experiment. All pre-existing
            # rows retain their original limits. The newly emitted private
            # helper receives a separate conservative static-frame limit;
            # log the exact compiler spelling and actual cost for review.
            print("THERMION_FULL_MOCK_NEW_FRAME_CANDIDATES "+json.dumps(
                {"owner":name,"rows":[by[k] for k in sorted(extra)]},sort_keys=True),flush=True)
            require(name=="update_mock/update_checkpoint.cpp" and len(extra)==1,
                    "unexpected new function inventory "+name)
            key=next(iter(extra))
            require(re.fullmatch(r"update_mock/update_checkpoint\.cpp:void thm::update_mock::\{anonymous\}::put64\([^\n]+\)",key),
                    "unexpected checkpoint helper "+key)
            row=by[key]
            require(row["kind"]=="static" and type(row["bytes"]) is int and 0<=row["bytes"]<=32,
                    "new checkpoint helper frame limit")
            require(by[next(x for x in old_names if "::put_image(" in x)]["bytes"]<=80,
                    "encoder helper frame not offset by caller reduction")
            reviewed_new.append({"function":key,"bytes":row["bytes"],"kind":row["kind"],"limit":32})
        require(len(by)==len(old)+len(extra),"function inventory drift "+name)
        for x in old:
            row=by[x["function"]]
            require(row["kind"]==x["kind"] and type(row["bytes"]) is int and 0<=row["bytes"]<=x["bytes"],
                    "function frame growth "+name+" "+x["function"])
            rows+=1
    require(rows==109 and limits==12 and len(reviewed_new)<=1,"reference metric inventory")
    return {"reference_commit":ref["tested_commit"],"section_limits":limits,
            "extension_function_limits":rows,"reviewed_new_function_limits":reviewed_new,
            "file_backed_limit":ref["file_backed_bytes"],
            "regressions":0,"product_budget":False,"runtime_measured":False}

def main():
    require(ROOT==Path("/work/full_mock"),"not disposable")
    sdk=Path(os.environ["IDF_PATH"]).resolve()
    require(c.run("git","-C",str(sdk),"rev-parse","HEAD").strip()==e.SDK_COMMIT,"SDK drift")
    for path,blob in c.PINNED_LAYOUT.items():
        if path!="sdk_commit":
            require(c.run("git","-C",str(sdk),"hash-object",str(sdk/path)).strip()==blob,"linker source drift")
    expected,marked,generated=c.prepare()
    gzip=c.encode((c.WEB/"assets/index.html").read_bytes())
    prepared=inventory()
    build()
    base=c.inspect(12,expected,marked,generated,sdk,gzip)
    require(inventory()==prepared,"baseline source drift")
    require(base["first_party_units"]==41,"baseline unit inventory")
    require(base["resources"]["allocated_file_backed_section_bytes"]==155212,
            "accepted baseline static size drift")
    baseline_symbols=symbols()
    require(not any(x.startswith(("thm::printer_mock::","thm::update_mock::")) for x in baseline_symbols),
            "extension already retained")
    backend=e.backend_inventory(baseline_symbols)
    extension=e.prepare()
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
    packed=c.measure_packed_image(12,full["elf_sha256"])
    require(inventory()==prepared_full,"source drift during packaging")
    # Rev163 actual SDK-generated full app receipt; independent of ELF sums.
    require(type(packed["image_bytes"]) is int and 0<packed["image_bytes"]<=170192,
            "full packed mock image growth")
    print("THERMION_FULL_MOCK_PACKED_BUDGET "+json.dumps({
        "reference_commit":"68a0ed0eb3da6acc8e2dbf560c891aa45534b524",
        "limit_bytes":170192,"observed_bytes":packed["image_bytes"],
        "regressions":0,"product_budget":False},sort_keys=True),flush=True)
    print("THERMION_FULL_MOCK_PACKED_IMAGE "+json.dumps({
        "scope":"DISPOSABLE_FULL_BOUNDED_MOCK_APP_BIN_ONLY","packed":packed,
        "profile12_reference_bytes":156288,
        "delta_from_verified_profile12_bytes":packed["image_bytes"]-156288,
        "product_image_measured":False,"runtime_measured":False,
        "physical_operation_authorized":False,"artifacts_retained":False},sort_keys=True),flush=True)
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_FULL_MOCK_LINK "+json.dumps({
        "scope":"FULL_BOUNDED_NETWORK_WEB_PRINTER_UPDATE_STATIC_RETENTION_ONLY",
        "sdk_commit":e.SDK_COMMIT,"baseline_units":41,"full_units":57,
        "retained_extension_apis":42,"backend_symbols":backend,
        "baseline":base,"full":full,"layout":layout,
        "delta":{k:full["resources"][k]-base["resources"][k] for k in keys},
        "product_image_measured":False,"runtime_measured":False,
        "physical_operation_authorized":False},sort_keys=True),flush=True)

if __name__=="__main__":
    main()
