"""Compile only a separate task-counter diagnostic profile (no app link).
Normal and bounded adapter comparison stays untouched.
"""
import json
import pathlib
import re
import shlex
import sys
from target_object_experiment import (ROOT,FLAGS,write,quote,run,require,sha,compile_args,
    image_inventory,is_configure_probe,parse_stack,validate_elf)
from sdk_wifi_config_compare import parse

# Exact demangled imports for the pinned RV32 SDK and compiler.
# Do not match substrings, or reuse a loop variable from the ABI audit.
SESSION_IMPORTS = frozenset((
    "thm::SdkTaskSampler::sample_since(thm::TaskSnapshot&, unsigned long long, unsigned long long, unsigned long long)",
    "thm::ResourcePhaseTracker::fail()",
    "thm::ResourcePhaseTracker::stamp(unsigned long long)",
    "thm::ResourceCaptureCoordinator::capture(thm::ResourceCapture&, thm::ResourceCapturePolicy, thm::ResourceCapturePort)",
    "thm::sample_internal_heap_pair_since(thm::HeapPairSample&, unsigned long long, unsigned long long)",
    "esp_timer_get_time",
))
HEAP_IMPORTS = frozenset(("heap_caps_get_info","esp_timer_get_time"))
WIFI_DIAGNOSTIC_IMPORTS = frozenset((
    "thm::SdkWifiPreparedSession::diagnostic_checkpoint(unsigned long long)",
    "thm::ResourcePhaseTracker::observe(thm::ResourcePhase, unsigned long long, unsigned long long)",
    "esp_timer_get_time",
))
MEMORY_HELPERS = frozenset(("memcpy","memset","memmove"))

def audit_extra_imports(lines,required):
    found=set()
    for line in lines:
        fields=line.strip().split(maxsplit=1)
        require(len(fields)==2 and fields[0]=="U","invalid undefined-symbol row: "+line)
        name=fields[1]
        require(name not in found,"duplicate undefined symbol: "+name)
        found.add(name)
    require(required<=found and found<=required|MEMORY_HELPERS,
            "import mismatch: missing="+repr(sorted(required-found))+
            " extra="+repr(sorted(found-required-MEMORY_HELPERS)))
    return len(found)

def import_selftest():
    # Actual Rev58 demangled import inventory that the old loop rejected.
    rows=["         U "+x for x in sorted(SESSION_IMPORTS)]+["         U memcpy"]
    require(audit_extra_imports(rows,SESSION_IMPORTS)==7,"session replay")
    require(audit_extra_imports([" U heap_caps_get_info"," U esp_timer_get_time"],HEAP_IMPORTS)==2,"heap positive")
    negatives=[
        rows[:-2]+rows[-1:], # required import missing
        rows+[" U esp_wifi_start"],
        rows+[" U thm::ResourcePhaseTracker::fail() const"],
        rows+[" U fake_memcpy"],
        rows+[" W memset"],
        rows+[rows[0]],
        rows+[" U"],
    ]
    for fixture in negatives:
        try: audit_extra_imports(fixture,SESSION_IMPORTS)
        except ValueError: continue
        raise ValueError("import negative accepted")
    return len(negatives)

def main(work):
    audit_negatives=import_selftest()
    require(not work.exists() and work.parent==pathlib.Path("/work"),"not fresh diagnostic root")
    sdk=ROOT.parent/"sdk_wifi_probe"
    src=sdk/"sdk_task_sample.cpp"
    correlation=sdk/"sdk_resource_correlation.cpp"
    capture=sdk/"sdk_resource_capture.cpp"
    session=sdk/"sdk_resource_session.cpp"
    heap=sdk/"sdk_resource_sample.cpp"
    wifi_diagnostic=sdk/"sdk_wifi_diagnostic_source.cpp"
    wifi_include=ROOT/"components/thm_wifi/include"
    probe=work/"components/task_probe/abi.cpp"
    write(work/"CMakeLists.txt",'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nidf_build_set_property(MINIMAL_BUILD ON)\nproject(thm_task_probe)\n')
    settings={"CONFIG_LIBC_PICOLIBC":"y","CONFIG_COMPILER_OPTIMIZATION_SIZE":"y",
              "CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS":"y","CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64":"y",
              "CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER":"y"}
    write(work/"sdkconfig.defaults","".join(f"{k}={v}\n" for k,v in settings.items()))
    write(work/"main/main.cpp",'extern "C" void app_main() {}\n')
    write(work/"main/CMakeLists.txt",'idf_component_register(SRCS "main.cpp" PRIV_REQUIRES task_probe)\n')
    write(probe,'#include "sdk_resource_session.hpp"\n#include "sdk_wifi_diagnostic_source.hpp"\n#include "freertos/FreeRTOS.h"\n#include "freertos/task.h"\nextern "C" { unsigned char thm_task_snapshot_abi[sizeof(thm::TaskSnapshot)]{}; unsigned char thm_task_delta_abi[sizeof(thm::TaskDelta)]{}; unsigned char thm_task_sdk_row_abi[sizeof(TaskStatus_t)]{}; unsigned char thm_task_workspace_abi[sizeof(thm::SdkTaskSampler)]{}; unsigned char thm_task_capture_abi[sizeof(thm::ResourceCapture)]{}; unsigned char thm_task_interval_abi[sizeof(thm::ResourceInterval)]{}; unsigned char thm_task_phase_tracker_abi[sizeof(thm::ResourcePhaseTracker)]{}; unsigned char thm_task_coordinator_abi[sizeof(thm::ResourceCaptureCoordinator)]{}; unsigned char thm_task_session_abi[sizeof(thm::SdkResourceCaptureSession)]{}; unsigned char thm_task_wifi_diagnostic_abi[sizeof(thm::SdkWifiDiagnosticSource)]{}; }\n')
    write(work/"components/task_probe/CMakeLists.txt",
          "idf_component_register(SRCS "+quote(src)+" "+quote(correlation)+" "+quote(capture)+" "+quote(session)+" "+quote(heap)+" "+quote(wifi_diagnostic)+' "abi.cpp" INCLUDE_DIRS '+quote(sdk)+" "+quote(wifi_include)+
          " PRIV_REQUIRES freertos esp_timer heap esp_wifi esp_event esp_netif lwip)\ntarget_compile_options(${COMPONENT_LIB} PRIVATE "+FLAGS+")\n")
    run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure",cwd=work)
    build=work/"build"
    raw=(work/"sdkconfig").read_text();config=parse(raw)
    for k,v in {**settings,"CONFIG_IDF_TARGET":'"esp32c3"',"CONFIG_FREERTOS_USE_TRACE_FACILITY":"y"}.items():
        require(config.get(k)==v,"diagnostic config mismatch: "+k)
    before=image_inventory(build)
    require(all(is_configure_probe(x) for x in before),"unexpected configure image")
    records={}
    for row in json.loads((build/"compile_commands.json").read_text()):
        cwd=pathlib.Path(row["directory"]).resolve();path=(cwd/row["file"]).resolve()
        if path not in {src,correlation,capture,session,heap,wifi_diagnostic,probe}:continue
        require(path not in records,"duplicate command")
        args,meta=compile_args(row.get("arguments") or shlex.split(row["command"]),cwd,build)
        require([a for a in args if a.startswith("-std=")][-1]=="-std=gnu++23" and
                [a for a in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",a)][-1]=="-Os" and
                "-Werror" in args and "-fstack-usage" in args,"flags")
        require(any("riscv32-esp-elf-g++" in pathlib.Path(a).name for a in args[:3]),"compiler")
        require(sum((cwd/a).resolve()==path for a in args[1:] if not a.startswith("-"))==1,"source")
        obj=(cwd/args[args.index("-o")+1]).resolve()
        require(obj.is_relative_to(build) and not obj.exists(),"object path")
        obj.parent.mkdir(parents=True,exist_ok=True)
        require("warning:" not in run(*args,cwd=cwd).lower(),"warning")
        validate_elf(run("riscv32-esp-elf-readelf","-h",str(obj)))
        records[path]=(obj,meta)
    require(set(records)=={src,correlation,capture,session,heap,wifi_diagnostic,probe} and image_inventory(build)==before,"object inventory")
    obj,meta=records[src];t,d,b,total=map(int,run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()[:4])
    require(t+d+b==total,"size arithmetic")
    imports=run("riscv32-esp-elf-nm","-P","-u",str(obj)).splitlines()
    names={x.split()[0] for x in imports}
    require({"uxTaskGetSystemState","esp_timer_get_time"}<=names and
            names<={"uxTaskGetSystemState","esp_timer_get_time","memset","memcpy","memmove"},
            "unexpected imports: "+str(names))
    rows=parse_stack(obj.with_suffix(".su").read_text().replace(str(sdk)+"/",""))
    require(all(x["qualifier"]!="dynamic" for x in rows),"unbounded stack")
    symbols=run("riscv32-esp-elf-nm","-P","-S",str(records[probe][0])).splitlines()
    sizes={}
    for key in ("snapshot","delta","sdk_row","workspace","capture","interval","phase_tracker","coordinator","session","wifi_diagnostic"):
        matches=[x.split() for x in symbols if x.startswith("thm_task_"+key+"_abi ")]
        require(len(matches)==1 and len(matches[0])==4 and matches[0][1] in {"B","D"},"ABI symbol")
        sizes[key]=int(matches[0][3],16)
    require(sizes["workspace"]==16*sizes["sdk_row"],"workspace ABI not exact scratch capacity")
    co,cm=records[correlation]
    ct,cd,cb,cs=map(int,run("riscv32-esp-elf-size","-B",str(co)).splitlines()[-1].split()[:4])
    require(ct+cd+cb==cs,"correlation size arithmetic")
    ci=run("riscv32-esp-elf-nm","-P","-u",str(co)).splitlines()
    cn={x.split()[0] for x in ci}
    demangled=run("riscv32-esp-elf-nm","-C","-u",str(co)).splitlines()
    require(sum("thm::compare_task_counters(" in x for x in demangled)==1 and
            all("thm::compare_task_counters(" in x or x.split()[-1] in {"memset","memcpy","memmove"} for x in demangled),
            "unexpected correlation imports: "+str(cn))
    cr=parse_stack(co.with_suffix(".su").read_text().replace(str(sdk)+"/",""))
    require(all(x["qualifier"]!="dynamic" for x in cr),"unbounded correlation stack")
    xo,xm=records[capture]
    xt,xd,xb,xs=map(int,run("riscv32-esp-elf-size","-B",str(xo)).splitlines()[-1].split()[:4])
    require(xt+xd+xb==xs,"capture size arithmetic")
    xi=run("riscv32-esp-elf-nm","-P","-u",str(xo)).splitlines()
    xn={x.split()[0] for x in xi}
    demangled=run("riscv32-esp-elf-nm","-C","-u",str(xo)).splitlines()
    require(sum("thm::validate_resource_capture(" in x for x in demangled)==1 and
            all("thm::validate_resource_capture(" in x or x.split()[-1] in {"memset","memcpy","memmove"} for x in demangled),
            "unexpected capture imports: "+str(xn))
    xr=parse_stack(xo.with_suffix(".su").read_text().replace(str(sdk)+"/",""))
    require(all(x["qualifier"]!="dynamic" for x in xr),"unbounded capture stack")
    def measure_extra(path,required):
        obj,meta=records[path]
        text,data,bss,total=map(int,run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()[:4])
        require(text+data+bss==total,"extra size arithmetic")
        imports=run("riscv32-esp-elf-nm","-P","-u",str(obj)).splitlines()
        demangled=run("riscv32-esp-elf-nm","-C","-u",str(obj)).splitlines()
        audit_extra_imports(demangled,required)
        rows=parse_stack(obj.with_suffix(".su").read_text().replace(str(sdk)+"/",""))
        require(all(x["qualifier"]!="dynamic" for x in rows),"unbounded extra stack")
        return {"text":text,"data":data,"bss":bss,"source_sha256":sha(path.read_bytes()),"metadata":meta,
                "undefined_symbols":imports,"stack_rows":len(rows),"max_frame":max(rows,key=lambda x:x["bytes"]),
                "unbounded_dynamic_rows":0}
    so=measure_extra(session,SESSION_IMPORTS)
    ho=measure_extra(heap,HEAP_IMPORTS)
    wo=measure_extra(wifi_diagnostic,WIFI_DIAGNOSTIC_IMPORTS)
    print("THERMION_SDK_TASK_OBJECT "+json.dumps({"scope":"ISOLATED_DEBUG_STATS_OBJECTS_ONLY",
          "compiler":run("riscv32-esp-elf-g++","--version").splitlines()[0],
          "config":{k:config[k] for k in settings},"sdkconfig_sha256":sha(raw.encode()),
          "source_sha256":sha(src.read_bytes()),"metadata":meta,"direct_compile_commands":7,
          "wifi_diagnostic_owner":wo,
          "session_owner":so,"heap_owner":ho,"extra_import_audit_negatives":audit_negatives,
          "capture_owner":{"text":xt,"data":xd,"bss":xb,"source_sha256":sha(capture.read_bytes()),"metadata":xm,"undefined_symbols":xi,"stack_rows":len(xr),"max_frame":max(xr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":0},
          "correlation":{"text":ct,"data":cd,"bss":cb,"source_sha256":sha(correlation.read_bytes()),"metadata":cm,"undefined_symbols":ci,"stack_rows":len(cr),"max_frame":max(cr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":0},
          "text":t,"data":d,"bss":b,"abi":sizes,"stack_rows":len(rows),
          "max_frame":max(rows,key=lambda x:x["bytes"]),"undefined_symbols":imports,
          "linked_image":False,"runtime_measured":False},sort_keys=True),flush=True)

if __name__=="__main__":
    if sys.argv[1:]==["--selftest"]:
        print("THERMION_SDK_TASK_IMPORT_SELFTEST "+json.dumps({"negative_cases_rejected":import_selftest(),"rev58_inventory_replay":True},sort_keys=True))
    else:
        main(pathlib.Path(sys.argv[1]).resolve())
