#!/usr/bin/env python3
"""R035: unchanged R034 constant and runtime divisor witnesses with generated SDK commands; ET_REL only."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
entries=json.loads(P("build/compile_commands.json").read_text())
entry,=[x for x in entries if x["file"].endswith("/main/probe.cpp")]
args=shlex.split(entry["command"]);cwd=entry["directory"]
assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
out=P("research-output").resolve();out.mkdir(exist_ok=True)
def call(args):
    return subprocess.check_output([str(x) for x in args],cwd=cwd,text=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
print("GENERATED_COMMAND="+entry["command"],flush=True)
print("COMPILER="+call([args[0],"--version"]).splitlines()[0],flush=True)
print("OBJDUMP="+call(["riscv32-esp-elf-objdump","--version"]).splitlines()[0],flush=True)
rows=[]
names={"trunc_q","floor_q","nearest_away_q","nearest_even_q"} | {f"{kind}_d{d}" for kind in ("trunc","even") for d in (2,3,8,10,256)}
for mode,extra in (("base",[]),("O2",["-O2"])):
    dest=out/(mode+".o")
    cmd=args[:];cmd[cmd.index("-o")+1]=str(dest);cmd.extend(extra)
    subprocess.run(cmd,cwd=cwd,check=True)
    h=call(["riscv32-esp-elf-readelf","-h",dest])
    for pattern in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
        assert re.search(pattern,h),h
    sym=call(["riscv32-esp-elf-readelf","-Ws",dest])
    sizes={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",sym,re.M)}
    assert set(sizes)==names,sizes
    asm=call(["riscv32-esp-elf-objdump","-dr",dest])
    undefined=call(["riscv32-esp-elf-nm","-u",dest])
    rows.append(dict(mode=mode,extra=extra,sha256=sha(dest),file_bytes=dest.stat().st_size,header=h,function_sizes=sizes,disassembly=asm,undefined=undefined,text_relocations=[line for line in call(["riscv32-esp-elf-readelf","-Wr",dest]).splitlines() if "R_RISCV_CALL" in line]))
    print("PROFILE_COMPLETE="+mode,flush=True)
assert not P("build/thm_r035_research.elf").exists()
assert not P("build/thm_r035_research.bin").exists()
print("BEGIN_R035_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R035_JSON")
print("R035_COMPILE_ONLY_PASS")
