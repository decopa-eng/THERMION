"""Disposable ESP32-C3 extension link, preserving canonical mock profiles.

Retain original WF11/WF14 APIs without calling them; no device or transport.
Measure only the new isolated static link, not a product or matched saving.
"""
import ast
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

ROOT=Path(__file__).resolve().parent
WORK=ROOT.parent
MOCK=WORK/"target_mock"
SDK_COMMIT="051e4c4eb20346e043cdd47bc388fde75ff8af63"
PRINTER=("printer_observation","moonraker_mapping","prusalink_mapping","bambu_mapping",
         "snapmaker_u1","snapmaker_sm2_status","snapmaker_bed","sacp_frame","sacp_stream","sacp_bed_request")
UPDATE=("update_assessment","update_lifecycle","update_checkpoint","update_reconciliation","update_maintenance")
OWNERS={"printer_mock":PRINTER,"update_mock":UPDATE}
sys.path.insert(0,str(MOCK))
from measure_elf import summarize

def require(ok,reason):
    if not ok: raise ValueError(reason)

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def run(*args):
    p=subprocess.run(args,cwd=MOCK,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode or "warning:" in p.stdout.lower() or "cmake warning" in p.stdout.lower():
        print(p.stdout,flush=True)
        raise ValueError("command failed or warned: "+repr(args))
    return p.stdout

def replace(text,old,new):
    require(text.count(old)==1,"template anchor "+old)
    return text.replace(old,new,1)

def literal(name):
    tree=ast.parse((MOCK/"verify_link.py").read_text())
    rows=[n for n in tree.body if isinstance(n,ast.Assign) and
          any(isinstance(t,ast.Name) and t.id==name for t in n.targets)]
    require(len(rows)==1,"foundation inventory")
    return ast.literal_eval(rows[0].value)

def prepare(*, alternate_root=False):
    root=Path("/work-alt" if alternate_root else "/work")
    require(ROOT==root/"extended_mock","not disposable")
    extension=set()
    for area,names in OWNERS.items():
        actual={p.stem for p in (WORK/area).glob("*.cpp")}
        require(actual==set(names),"owner inventory "+area)
        component=MOCK/"components"/("thm_"+area+"_extension")
        component.mkdir()
        sources=" ".join('"../../../'+area+"/"+name+'.cpp"' for name in names)
        (component/"CMakeLists.txt").write_text(
            'idf_component_register(SRCS '+sources+' INCLUDE_DIRS "../../../'+area+'/include")\n'
            'target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fstack-usage)\n')
        extension.update(area+"/"+name+".cpp" for name in names)
    entry=MOCK/"main/entry.cpp"
    entry.write_text(replace(replace(entry.read_text(),"int unavailable_composition() noexcept;",
        "int unavailable_composition() noexcept;\nvoid retain_extension() noexcept;"),
        "if(unavailable_composition()!=0) std::abort();",
        "if(unavailable_composition()!=0) std::abort();\n    retain_extension();"))
    main=MOCK/"main/CMakeLists.txt"
    main.write_text(replace(replace(main.read_text(),'SRCS "entry.cpp"',
        'SRCS "entry.cpp" "../../extended_mock/retention.cpp"'),
        "PRIV_REQUIRES ",
        "PRIV_REQUIRES thm_printer_mock_extension thm_update_mock_extension "))
    extension.add("extended_mock/retention.cpp")
    return extension

# Some generic SDK functions may be linked by the unchanged foundation.
# Treat their entire name/type/size inventory as evidence, not as a waiver.
FORBIDDEN=("esp_wifi_","esp_netif_","esp_mqtt_","esp_http_client_","esp_websocket_",
           "esp_ota_","esp_partition_write","esp_flash_write","nvs_set_","gpio_set_level")
def backend_inventory(lines):
    rows=[]
    for line in lines:
        if not line.startswith(FORBIDDEN): continue
        fields=line.split()
        require(len(fields) in (3,4) and len(fields[1])==1 and
                all(re.fullmatch(r"[0-9a-fA-F]+",x) for x in fields[2:]),"invalid symbol row "+line)
        rows.append((fields[0],fields[1],int(fields[3],16) if len(fields)==4 else None))
    return sorted(rows,key=lambda r:(r[0],r[1],-1 if r[2] is None else r[2]))

def audit_backend(baseline,observed):
    require(baseline==observed,"backend inventory drift: baseline="+repr(baseline)+" observed="+repr(observed))

def selftest():
    base=backend_inventory(["esp_flash_write T 1000 20","ordinary T 2000 10"])
    audit_backend(base,backend_inventory(["esp_flash_write T 3000 20"]))
    bad=[
        ["esp_flash_write T 3000 21"],
        [],
        ["esp_flash_write T 3000 20","esp_ota_begin T 4000 40"],
        ["esp_flash_write T 3000 20","esp_flash_write T 3000 20"],
        ["esp_flash_write D 3000 20"],
        ["esp_flash_write T garbage 20"],
    ]
    for rows in bad:
        try: audit_backend(base,backend_inventory(rows))
        except ValueError: continue
        raise ValueError("invalid backend inventory accepted")
    print("THERMION_WF04_EXTENSION_BACKEND_SELFTEST "+json.dumps({"negative_cases":len(bad)}),flush=True)

def inspect(sdk,extension,baseline):
    build=MOCK/"build"
    expected=set(literal("EXPECTED"))|extension
    generated=set(literal("GENERATED"))
    require(len(expected)==34 and len(extension)==16,"first-party inventory")
    seen=set()
    source_hashes={}
    stack={}
    rows=json.loads((build/"compile_commands.json").read_text())
    for row in rows:
        cwd=Path(row["directory"])
        src=(cwd/row["file"]).resolve()
        require(src not in seen,"duplicate source "+str(src))
        seen.add(src)
        if src.is_relative_to(sdk): continue
        require(src.is_relative_to(WORK),"external source")
        rel=src.relative_to(WORK).as_posix()
        require(rel in expected or rel in generated,"unexpected source "+rel)
        if rel in generated: continue
        args=row.get("arguments") or shlex.split(row["command"])
        require(any(Path(a).name=="riscv32-esp-elf-g++" for a in args[:3]),"compiler "+rel)
        require([a for a in args if a.startswith("-std=")][-1:]==["-std=gnu++23"] and
                [a for a in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",a)][-1:]==["-Os"] and
                "-Werror" in args,"compile flags "+rel)
        source_hashes[rel]=digest(src)
        if rel in extension and rel!="extended_mock/retention.cpp":
            require(args.count("-fstack-usage")==1,"stack flag "+rel)
            indexes=[i for i,a in enumerate(args) if a=="-o"]
            require(len(indexes)==1,"object path "+rel)
            obj=(cwd/args[indexes[0]+1]).resolve()
            report=obj.with_suffix(".su")
            require(obj.is_relative_to(build) and obj.is_file() and report.is_file(),"object/report "+rel)
            frames=[]
            for line in report.read_text().splitlines():
                fields=line.rsplit("\t",2)
                require(len(fields)==3 and fields[1].isdigit() and fields[2] in
                        ("static","dynamic,bounded"),"stack evidence "+rel)
                frames.append(int(fields[1]))
            require(frames,"empty stack evidence "+rel)
            stack[rel]={"rows":len(frames),"maximum_single_frame_bytes":max(frames),
                        "object_sha256":digest(obj),"report_sha256":digest(report)}
    require(set(source_hashes)==expected,"missing first-party source")
    require({p.relative_to(WORK).as_posix() for p in seen if p.is_relative_to(WORK)}==expected|generated,
            "generated source inventory")
    require(len(stack)==15,"stack inventory")
    config=(MOCK/"sdkconfig").read_text().splitlines()
    require("CONFIG_LIBC_PICOLIBC=y" in config and 'CONFIG_IDF_TARGET="esp32c3"' in config,"config")
    elf=build/"thm_target_mock.elf"
    lines=run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf)).splitlines()
    # Exact public retained prefixes derived from the independently declared
    # witness; method names verified as defined symbols, never invoked.
    witness=(ROOT/"retention.cpp").read_text()
    names=re.findall(r"retain\(&([pu])::([A-Za-z0-9_:]+)\);",witness)
    require(len(names)==42 and len(set(names))==42,"public API inventory")
    for ns,name in names:
        prefix="thm::"+("printer_mock" if ns=="p" else "update_mock")+"::"+name+"("
        require(any(line.startswith(prefix) for line in lines),"missing API "+prefix)
    for name in ("app_main ","unavailable_composition() ","thm::MockSafety::evaluate(",
                 "thm::MockOutputGate::observe(","thm::MockUnavailableStorage::config("):
        require(any(line.startswith(name) for line in lines),"missing foundation "+name)
    observed=backend_inventory(lines)
    print("THERMION_WF04_EXTENSION_BACKENDS "+json.dumps({"baseline":baseline["backend_symbols"],
          "extension":observed},sort_keys=True),flush=True)
    audit_backend(baseline["backend_symbols"],observed)
    require(digest(MOCK/"sdkconfig")==baseline["sdkconfig_sha256"],"baseline config drift")
    require("thm_actuator_hal" not in (build/"thm_target_mock.map").read_text(),"physical backend")
    require(not (build/"thm_target_mock.bin").exists(),"unexpected packaging")
    resources=summarize(elf.read_bytes())
    print("THERMION_WF04_EXTENSION_LINK "+json.dumps({
        "scope":"UNAVAILABLE_FOUNDATION_PRINTER_UPDATE_STATIC_RETENTION_ONLY",
        "sdk_commit":SDK_COMMIT,"first_party_units":len(expected),"extension_owner_units":len(stack),
        "retained_public_apis":len(names),"source_sha256":source_hashes,"stack":stack,
        "resources":resources,"sdkconfig_sha256":digest(MOCK/"sdkconfig"),
        "baseline":baseline,"backend_symbols":observed,
        "static_file_backed_delta":resources["allocated_file_backed_section_bytes"]-baseline["resources"]["allocated_file_backed_section_bytes"],
        "runtime_measured":False,"product_image_measured":False,
        "physical_operation_authorized":False},sort_keys=True),flush=True)

def main():
    sdk=Path(os.environ["IDF_PATH"]).resolve()
    require(run("git","-C",str(sdk),"rev-parse","HEAD").strip()==SDK_COMMIT,"SDK drift")
    require(ROOT==Path("/work/extended_mock"),"not disposable")
    require(not (MOCK/"build").exists() and not (MOCK/"sdkconfig").exists(),"not fresh")
    selftest()
    print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure"),flush=True)
    print(run("ninja","-C","build","thm_target_mock.elf"),flush=True)
    elf=MOCK/"build/thm_target_mock.elf"
    baseline_lines=run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf)).splitlines()
    require(not any(x.startswith(("thm::printer_mock::","thm::update_mock::")) for x in baseline_lines),
            "unexpected baseline extension")
    require(not (MOCK/"build/thm_target_mock.bin").exists(),"unexpected baseline packaging")
    baseline={"backend_symbols":backend_inventory(baseline_lines),
              "sdkconfig_sha256":digest(MOCK/"sdkconfig"),
              "resources":summarize(elf.read_bytes())}
    print("THERMION_WF04_EXTENSION_BASELINE "+json.dumps(baseline,sort_keys=True),flush=True)
    extension=prepare()
    print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure"),flush=True)
    print(run("ninja","-C","build","thm_target_mock.elf"),flush=True)
    inspect(sdk,extension,baseline)

if __name__=="__main__":
    main()
