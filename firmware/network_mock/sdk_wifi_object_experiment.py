"""Compile the actual ESP-IDF callback collector and ABI probe only.

Separate SDK configuration from the neutral owner baseline. No registration,
driver start, link, flash, or runtime. SDK headers are pinned by workflow.
"""
import json
import pathlib
import shlex
import sys
import re
from target_object_experiment import (compile_args, image_inventory, is_configure_probe,
    parse_stack, require, run, sha, validate_elf, write, quote, ROOT, FLAGS)

SDK = ROOT.parent / "sdk_wifi_probe"
WIFI = ROOT / "components/thm_wifi/include"


def main():
    work=pathlib.Path(sys.argv[1]).resolve()
    require(not work.exists() and work.parent==pathlib.Path("/work"),"not fresh root")
    write(work/"CMakeLists.txt", 'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nidf_build_set_property(MINIMAL_BUILD ON)\nproject(thm_sdk_wifi_probe)\n')
    write(work/"sdkconfig.defaults","CONFIG_LIBC_PICOLIBC=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n")
    write(work/"main/main.cpp",'extern "C" void app_main() {}\n')
    write(work/"main/CMakeLists.txt",'idf_component_register(SRCS "main.cpp" PRIV_REQUIRES wifi_probe)\n')
    probe=work/"components/wifi_probe/abi.cpp"
    write(probe,'#include "sdk_wifi_inbox.hpp"\nextern "C" { unsigned char thm_sdk_inbox_abi[sizeof(thm::SdkWifiInbox)]{}; }\n')
    source=SDK/"sdk_wifi_inbox.cpp"
    write(work/"components/wifi_probe/CMakeLists.txt",
          "idf_component_register(SRCS "+quote(source)+" \"abi.cpp\" INCLUDE_DIRS "+quote(SDK)+" "+quote(WIFI)+
          " PRIV_REQUIRES esp_wifi esp_event esp_netif freertos)\n"+
          "target_compile_options(${COMPONENT_LIB} PRIVATE "+FLAGS+")\n")
    run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure",cwd=work)
    build=work/"build"
    config=(work/"sdkconfig").read_text()
    require("CONFIG_LIBC_PICOLIBC=y" in config and 'CONFIG_IDF_TARGET="esp32c3"' in config,"config")
    before=image_inventory(build)
    require(all(is_configure_probe(x) for x in before),"unexpected configure image")
    records={}
    for row in json.loads((build/"compile_commands.json").read_text()):
        cwd=pathlib.Path(row["directory"]).resolve()
        path=(cwd/row["file"]).resolve()
        if path not in {source,probe}:continue
        require(path not in records,"duplicate")
        args,metadata=compile_args(row.get("arguments") or shlex.split(row["command"]),cwd,build)
        std=[a for a in args if a.startswith("-std=")]
        opts=[a for a in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",a)]
        require(std and std[-1]=="-std=gnu++23" and opts and opts[-1]=="-Os" and "-Werror" in args and "-fstack-usage" in args,"flags")
        require(any("riscv32-esp-elf-g++" in pathlib.Path(a).name for a in args[:3]),"compiler")
        require(sum((cwd/a).resolve()==path for a in args[1:] if not a.startswith("-"))==1,"source")
        obj=(cwd/args[args.index("-o")+1]).resolve()
        require(obj.is_relative_to(build) and not obj.exists(),"object path")
        obj.parent.mkdir(parents=True,exist_ok=True)
        output=run(*args,cwd=cwd)
        require("warning:" not in output.lower(),"warning: "+output)
        validate_elf(run("riscv32-esp-elf-readelf","-h",str(obj)))
        records[path]=(obj,metadata)
    require(set(records)=={source,probe},"source inventory")
    require(image_inventory(build)==before,"new linked image")
    obj,meta=records[source]
    fields=run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()
    text,data,bss,total=map(int,fields[:4])
    require(text+data+bss==total,"size arithmetic")
    rows=parse_stack(obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    undefined=run("riscv32-esp-elf-nm","-P","-u",str(obj)).splitlines()
    require(not any(re.search(r"\b(?:esp_wifi_|esp_event_handler_|esp_netif_)",x) for x in undefined),"unexpected SDK lifecycle reference")
    symbols=run("riscv32-esp-elf-nm","-P","-S",str(records[probe][0])).splitlines()
    abi=[x.split() for x in symbols if x.startswith("thm_sdk_inbox_abi ")]
    require(len(abi)==1 and len(abi[0])==4 and abi[0][1] in {"B","D"},"ABI symbol")
    print("THERMION_SDK_WIFI_OBJECT "+json.dumps({"scope":"sdk_callback_collector_compile_only",
          "text":text,"data":data,"bss":bss,"abi_bytes":int(abi[0][3],16),
          "stack_rows":len(rows),"max_frame":max(rows,key=lambda x:x["bytes"]),
          "unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in rows),
          "undefined_symbols":undefined,"compiler":run("riscv32-esp-elf-g++","--version").splitlines()[0],
          "sdkconfig_sha256":sha(config.encode()),"source_sha256":sha(source.read_bytes()),
          "metadata":meta,"configure_probes":before,"direct_compile_commands":2,"linked_image":False},sort_keys=True))


if __name__=="__main__":
    main()
