#!/usr/bin/env python3
"""R048: measure effective C3 FreeRTOS runtime-stats configuration and ABI; no final link."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
root=P.cwd()
def call(a,cwd):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def run(a,cwd):subprocess.run([str(x) for x in a],cwd=cwd,check=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
rows=[]
for mode,opts in [("off",{}),("u32",{"CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS":"y","CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U32":"y"}),("u64",{"CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS":"y","CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64":"y"})]:
    w=root/mode;(w/"main").mkdir(parents=True)
    (w/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(thm_r048_research)\n")
    (w/"main/CMakeLists.txt").write_text('idf_component_register(SRCS "probe.cpp" INCLUDE_DIRS "." REQUIRES freertos)\ntarget_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23)\n'.replace("\\$","$"))
    (w/"main/probe.cpp").write_text('''#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>
extern "C" {
unsigned char status_size[sizeof(TaskStatus_t)];
unsigned char status_alignment[alignof(TaskStatus_t)];
unsigned char counter_size[sizeof(((TaskStatus_t*)nullptr)->ulRunTimeCounter)];
unsigned char counter_offset_plus_one[offsetof(TaskStatus_t,ulRunTimeCounter)+1];
}
''')
    defaults={"CONFIG_LIBC_PICOLIBC":"y","CONFIG_COMPILER_OPTIMIZATION_SIZE":"y",**opts}
    (w/"sdkconfig.defaults").write_text("".join(f"{k}={v}\n" for k,v in defaults.items()))
    run(["idf.py","-DIDF_TARGET=esp32c3","reconfigure"],w)
    cfg=(w/"sdkconfig").read_text()
    assert all(f"{k}={v}" in cfg.splitlines() for k,v in defaults.items())
    enabled="CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS=y" in cfg.splitlines()
    assert enabled==(mode!="off")
    entries=json.loads((w/"build/compile_commands.json").read_text())
    entry,=[e for e in entries if e["file"].endswith("/main/probe.cpp")]
    def compile_entry(e,name):
        args=shlex.split(e["command"]);cwd=e["directory"];dest=w/(name+".o")
        args[args.index("-o")+1]=str(dest)
        run(args,cwd)
        hdr=call(["riscv32-esp-elf-readelf","-h",dest],cwd)
        for pat in [r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"]:assert re.search(pat,hdr),hdr
        sym=call(["riscv32-esp-elf-readelf","-Ws",dest],cwd)
        sec=call(["riscv32-esp-elf-readelf","-SW",dest],cwd)
        allocated=[]
        for line in sec.splitlines():
            m=re.match(r"^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+\w+\s+\w+\s+(\w+)\s+\w+\s+([A-Z]+)\s+",line)
            if m and "A" in m[4]:allocated.append(dict(name=m[1],type=m[2],bytes=int(m[3],16),flags=m[4]))
        return dict(sha256=sha(dest),command=e["command"],header=hdr,allocated=allocated,symbols=sym,undefined=call(["riscv32-esp-elf-nm","-u",dest],cwd))
    # TaskStatus_t is exposed only when trace facility is enabled. Do not invent an off-profile ABI.
    witness=None
    if enabled:
        assert "CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER=y" in cfg.splitlines()
        witness=compile_entry(entry,"abi")
        fields={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+OBJECT\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",witness["symbols"],re.M)}
        assert set(fields)=={"status_size","status_alignment","counter_size","counter_offset_plus_one"},fields
        assert fields["counter_size"]==(4 if mode=="u32" else 8),fields
        witness["fields"]=fields
    kernel,=[e for e in entries if e["file"].endswith("/FreeRTOS-Kernel/tasks.c")]
    port,=[e for e in entries if e["file"].endswith("/FreeRTOS-Kernel/portable/riscv/port.c")]
    k=compile_entry(kernel,"tasks");p=compile_entry(port,"port")
    assert (" xPortGetRunTimeCounterValue" in p["symbols"])==enabled
    assert not (w/"build/thm_r048_research.elf").exists() and not (w/"build/thm_r048_research.bin").exists()
    # Keep aggregate allocated metadata, not full kernel symbols. Selected names only.
    for obj in (k,p):
        obj["selected_symbols"]=[s for s in obj.pop("symbols").splitlines() if re.search(r"\b(?:uxTaskGetSystemState|vTaskSwitchContext|xPortGetRunTimeCounterValue|ulTaskSwitchedInTime|ulTotalRunTime)\b",s)]
    rows.append(dict(mode=mode,config_sha256=sha(w/"sdkconfig"),selected_config=[s for s in cfg.splitlines() if any(key in s for key in ["CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS","CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE","CONFIG_FREERTOS_RUN_TIME_STATS_USING","CONFIG_FREERTOS_USE_TRACE_FACILITY","CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS","CONFIG_FREERTOS_UNICORE"])],abi=witness,kernel=k,port=p))
    print("PROFILE_COMPLETE="+mode,flush=True)
print("BEGIN_R048_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R048_JSON")
print("R048_COMPILE_ONLY_PASS")
