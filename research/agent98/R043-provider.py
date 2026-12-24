#!/usr/bin/env python3
"""R043: resolve actual C3 SDK memcpy selection at configuration/compile-only level."""
import hashlib,json,pathlib,subprocess,re,shlex,os
P=pathlib.Path
root=P.cwd()
def call(a,cwd):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def run(a,cwd):subprocess.run([str(x) for x in a],cwd=cwd,check=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
rows=[]
for mode,value in [("optimized","y"),("rom","n")]:
    w=root/mode;(w/"main").mkdir(parents=True)
    (w/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(thm_r043_research)\n")
    (w/"main/CMakeLists.txt").write_text('idf_component_register(SRCS "probe.cpp" INCLUDE_DIRS ".")\n')
    (w/"main/probe.cpp").write_text("// Configuration-only witness. No application entry.\n")
    (w/"sdkconfig.defaults").write_text("CONFIG_LIBC_PICOLIBC=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\nCONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS="+value+"\n")
    run(["idf.py","-DIDF_TARGET=esp32c3","reconfigure"],w)
    cfg=(w/"sdkconfig").read_text()
    assert "CONFIG_LIBC_PICOLIBC=y" in cfg
    assert "CONFIG_ESP_ROM_HAS_SUBOPTIMAL_NEWLIB_ON_MISALIGNED_MEMORY=y" in cfg
    assert ("CONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS=y" if value=="y" else "# CONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS is not set") in cfg
    entries=json.loads((w/"build/compile_commands.json").read_text())
    libc=[e for e in entries if "/components/esp_libc/" in e["file"] and e["file"].endswith("/src/port/riscv/memcpy.c")]
    assert len(libc)==(1 if value=="y" else 0)
    ninja=(w/"build/build.ninja").read_text()
    script="esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld"
    assert (script in ninja)==(value=="n"),mode
    rows.append(dict(mode=mode,config_sha256=sha(w/"sdkconfig"),selected_config=[s for s in cfg.splitlines() if any(k in s for k in ["CONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS","CONFIG_LIBC_PICOLIBC=","CONFIG_ESP_ROM_HAS_SUBOPTIMAL_NEWLIB_ON_MISALIGNED_MEMORY"])],memcpy_source_entries=len(libc),rom_script_referenced=script in ninja,forced_include_marker="esp_libc_include_memcpy_impl" in ninja))
    assert rows[-1]["forced_include_marker"]==(value=="y"),mode
    if libc:
        e=libc[0];args=shlex.split(e["command"]);cwd=e["directory"]
        dest=w/"provider.o";args[args.index("-o")+1]=str(dest);args.append("-fstack-usage")
        run(args,cwd)
        header=call(["riscv32-esp-elf-readelf","-h",dest],cwd)
        for pat in [r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"]:assert re.search(pat,header),header
        sym=call(["riscv32-esp-elf-readelf","-Ws",dest],cwd)
        functions={m[1]:int(m[0]) for m in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\S+)$",sym,re.M)}
        assert "memcpy" in functions and "esp_libc_include_memcpy_impl" in functions,functions
        su=dest.with_suffix(".su");assert su.exists()
        rows[-1]["provider"]={"sha256":sha(dest),"source_sha256":sha(P(e["file"])),"generated_command":e["command"],"header":header,"functions":functions,"sections":call(["riscv32-esp-elf-readelf","-SW",dest],cwd),"undefined":call(["riscv32-esp-elf-nm","-u",dest],cwd),"stack":su.read_text(),"stack_sha256":sha(su)}
    assert not (w/"build/thm_r043_research.elf").exists() and not (w/"build/thm_r043_research.bin").exists()
    print("PROFILE_COMPLETE="+mode,flush=True)
print("BEGIN_R043_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R043_JSON")
print("R043_PROVIDER_SELECTION_PASS")
