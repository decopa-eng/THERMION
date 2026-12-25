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

def main(work):
    require(not work.exists() and work.parent==pathlib.Path("/work"),"not fresh diagnostic root")
    sdk=ROOT.parent/"sdk_wifi_probe"
    src=sdk/"sdk_task_sample.cpp"
    correlation=sdk/"sdk_resource_correlation.cpp"
    capture=sdk/"sdk_resource_capture.cpp"
    session=sdk/"sdk_resource_session.cpp"
    heap=sdk/"sdk_resource_sample.cpp"
    probe=work/"components/task_probe/abi.cpp"
    write(work/"CMakeLists.txt",'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nidf_build_set_property(MINIMAL_BUILD ON)\nproject(thm_task_probe)\n')
    settings={"CONFIG_LIBC_PICOLIBC":"y","CONFIG_COMPILER_OPTIMIZATION_SIZE":"y",
              "CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS":"y","CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64":"y",
              "CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER":"y"}
    write(work/"sdkconfig.defaults","".join(f"{k}={v}\n" for k,v in settings.items()))
    write(work/"main/main.cpp",'extern "C" void app_main() {}\n')
    write(work/"main/CMakeLists.txt",'idf_component_register(SRCS "main.cpp" PRIV_REQUIRES task_probe)\n')
    write(probe,'#include "sdk_resource_session.hpp"\n#include "freertos/FreeRTOS.h"\n#include "freertos/task.h"\nextern "C" { unsigned char thm_task_snapshot_abi[sizeof(thm::TaskSnapshot)]{}; unsigned char thm_task_delta_abi[sizeof(thm::TaskDelta)]{}; unsigned char thm_task_sdk_row_abi[sizeof(TaskStatus_t)]{}; unsigned char thm_task_workspace_abi[sizeof(thm::SdkTaskSampler)]{}; unsigned char thm_task_capture_abi[sizeof(thm::ResourceCapture)]{}; unsigned char thm_task_interval_abi[sizeof(thm::ResourceInterval)]{}; unsigned char thm_task_phase_tracker_abi[sizeof(thm::ResourcePhaseTracker)]{}; unsigned char thm_task_coordinator_abi[sizeof(thm::ResourceCaptureCoordinator)]{}; unsigned char thm_task_session_abi[sizeof(thm::SdkResourceCaptureSession)]{}; }\n')
    write(work/"components/task_probe/CMakeLists.txt",
          "idf_component_register(SRCS "+quote(src)+" "+quote(correlation)+" "+quote(capture)+" "+quote(session)+" "+quote(heap)+' "abi.cpp" INCLUDE_DIRS '+quote(sdk)+
          " PRIV_REQUIRES freertos esp_timer heap)\ntarget_compile_options(${COMPONENT_LIB} PRIVATE "+FLAGS+")\n")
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
        if path not in {src,correlation,capture,session,heap,probe}:continue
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
    require(set(records)=={src,correlation,capture,session,heap,probe} and image_inventory(build)==before,"object inventory")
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
    for key in ("snapshot","delta","sdk_row","workspace","capture","interval","phase_tracker","coordinator","session"):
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
    def measure_extra(path,required,allowed):
        obj,meta=records[path]
        text,data,bss,total=map(int,run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()[:4])
        require(text+data+bss==total,"extra size arithmetic")
        imports=run("riscv32-esp-elf-nm","-P","-u",str(obj)).splitlines()
        demangled=run("riscv32-esp-elf-nm","-C","-u",str(obj)).splitlines()
        require(all(any(key in x for x in allowed) or x.split()[-1] in {"memcpy","memset","memmove"} for x in demangled)
                and all(any(key in x for x in demangled) for key in required),"unexpected imports: "+str(demangled))
        rows=parse_stack(obj.with_suffix(".su").read_text().replace(str(sdk)+"/",""))
        require(all(x["qualifier"]!="dynamic" for x in rows),"unbounded extra stack")
        return {"text":text,"data":data,"bss":bss,"source_sha256":sha(path.read_bytes()),"metadata":meta,
                "undefined_symbols":imports,"stack_rows":len(rows),"max_frame":max(rows,key=lambda x:x["bytes"]),
                "unbounded_dynamic_rows":0}
    session_imports=("esp_timer_get_time","thm::ResourcePhaseTracker::fail()","thm::ResourcePhaseTracker::stamp(",
                     "thm::ResourceCaptureCoordinator::capture(","thm::SdkTaskSampler::sample_since(",
                     "thm::sample_internal_heap_pair_since(")
    so=measure_extra(session,session_imports,session_imports)
    ho=measure_extra(heap,("esp_timer_get_time","heap_caps_get_info"),("esp_timer_get_time","heap_caps_get_info"))
    print("THERMION_SDK_TASK_OBJECT "+json.dumps({"scope":"ISOLATED_DEBUG_STATS_OBJECTS_ONLY",
          "compiler":run("riscv32-esp-elf-g++","--version").splitlines()[0],
          "config":{k:config[k] for k in settings},"sdkconfig_sha256":sha(raw.encode()),
          "source_sha256":sha(src.read_bytes()),"metadata":meta,"direct_compile_commands":6,
          "session_owner":so,"heap_owner":ho,
          "capture_owner":{"text":xt,"data":xd,"bss":xb,"source_sha256":sha(capture.read_bytes()),"metadata":xm,"undefined_symbols":xi,"stack_rows":len(xr),"max_frame":max(xr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":0},
          "correlation":{"text":ct,"data":cd,"bss":cb,"source_sha256":sha(correlation.read_bytes()),"metadata":cm,"undefined_symbols":ci,"stack_rows":len(cr),"max_frame":max(cr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":0},
          "text":t,"data":d,"bss":b,"abi":sizes,"stack_rows":len(rows),
          "max_frame":max(rows,key=lambda x:x["bytes"]),"undefined_symbols":imports,
          "linked_image":False,"runtime_measured":False},sort_keys=True),flush=True)

if __name__=="__main__":
    main(pathlib.Path(sys.argv[1]).resolve())
