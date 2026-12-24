#!/usr/bin/env python3
"""R044: SDK memory/string group inventory; compile individual SDK objects only."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
root=P.cwd()
sources={"src/port/riscv/memcpy.c","src/port/riscv/memmove.c","src/string/memcmp.c","src/port/riscv/strcpy.c","src/string/strncpy.c","src/string/strncmp.c","src/port/riscv/strcmp.S"}
def call(a,cwd):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def run(a,cwd):subprocess.run([str(x) for x in a],cwd=cwd,check=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
profiles=[]
for mode,value in [("optimized","y"),("rom","n")]:
    w=root/mode;(w/"main").mkdir(parents=True)
    (w/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(thm_r044_research)\n")
    (w/"main/CMakeLists.txt").write_text('idf_component_register(SRCS "probe.cpp" INCLUDE_DIRS ".")\n')
    (w/"main/probe.cpp").write_text("// Configuration witness only; no application entry.\n")
    (w/"sdkconfig.defaults").write_text("CONFIG_LIBC_PICOLIBC=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\nCONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS="+value+"\n")
    run(["idf.py","-DIDF_TARGET=esp32c3","reconfigure"],w)
    cfg=(w/"sdkconfig").read_text()
    assert "CONFIG_LIBC_PICOLIBC=y" in cfg
    assert ("CONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS=y" if value=="y" else "# CONFIG_LIBC_OPTIMIZED_MISALIGNED_ACCESS is not set") in cfg
    entries=json.loads((w/"build/compile_commands.json").read_text())
    chosen={e["file"].split("/components/esp_libc/",1)[1]:e for e in entries if "/components/esp_libc/" in e["file"] and e["file"].split("/components/esp_libc/",1)[1] in sources}
    assert set(chosen)==(sources if value=="y" else set()),(mode,chosen.keys())
    ninja=(w/"build/build.ninja").read_text()
    anchors={P(s).stem:"esp_libc_include_"+P(s).stem+"_impl" in ninja for s in sorted(sources)}
    assert all(v==(value=="y") for v in anchors.values()),anchors
    rom="esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld" in ninja
    assert rom==(value=="n")
    rows=[]
    for path,e in sorted(chosen.items()):
        name=P(path).stem;cwd=e["directory"];args=shlex.split(e["command"])
        dest=w/(name+".o");args[args.index("-o")+1]=str(dest)
        if path.endswith(".c"):args.append("-fstack-usage")
        run(args,cwd)
        hdr=call(["riscv32-esp-elf-readelf","-h",dest],cwd)
        for pat in [r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"]:assert re.search(pat,hdr),hdr
        sec=call(["riscv32-esp-elf-readelf","-SW",dest],cwd)
        alloc=[]
        for line in sec.splitlines():
            m=re.match(r"^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+\w+\s+\w+\s+(\w+)\s+\w+\s+([A-Z]+)\s+",line)
            if m and "A" in m[4]:
                alloc.append(dict(name=m[1],type=m[2],bytes=int(m[3],16),flags=m[4]))
        symbols=call(["riscv32-esp-elf-readelf","-Ws",dest],cwd)
        funcs={m[1]:int(m[0]) for m in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+(?:GLOBAL|WEAK)\s+DEFAULT\s+\d+\s+(\S+)$",symbols,re.M)}
        assert name in funcs,(name,funcs)
        su=dest.with_suffix(".su")
        if path.endswith(".c"):assert su.exists()
        rows.append(dict(path=path,source_sha256=sha(P(e["file"])),object_sha256=sha(dest),generated_command=e["command"],header=hdr,alloc=alloc,functions=funcs,undefined=call(["riscv32-esp-elf-nm","-u",dest],cwd),stack=su.read_text() if su.exists() else None,stack_sha256=sha(su) if su.exists() else None))
        print("OBJECT_COMPLETE="+name,flush=True)
    assert not (w/"build/thm_r044_research.elf").exists() and not (w/"build/thm_r044_research.bin").exists()
    profiles.append(dict(mode=mode,config_sha256=sha(w/"sdkconfig"),source_entries=len(chosen),anchors=anchors,rom_script_referenced=rom,objects=rows))
    print("PROFILE_COMPLETE="+mode,flush=True)
print("BEGIN_R044_JSON")
print(json.dumps(profiles,separators=(",",":")))
print("END_R044_JSON")
print("R044_GROUP_INVENTORY_PASS")
