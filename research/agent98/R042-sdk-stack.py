#!/usr/bin/env python3
"""R042: unchanged R041 FIFO target fixture, official compiler stack reports; ET_REL only."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
entry,=[e for e in json.loads(P("build/compile_commands.json").read_text()) if e["file"].endswith("/main/probe.cpp")]
args=shlex.split(entry["command"]);cwd=entry["directory"]
assert [a for a in args if a.startswith("-std=")][-1]=="-std=gnu++23"
out=P("research-output").resolve();out.mkdir(exist_ok=True)
def call(*a):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
print("GENERATED_COMMAND="+entry["command"],flush=True)
print("COMPILER="+call(args[0],"--version").splitlines()[0],flush=True)
rows=[]
for mode,extra in [("base",[]),("O2",["-O2"])]:
    dest=out/(mode+".o")
    cmd=args[:];cmd[cmd.index("-o")+1]=str(dest);cmd+=extra+["-fstack-usage"]
    subprocess.run(cmd,cwd=cwd,check=True)
    su=dest.with_suffix(".su");assert su.exists(),list(out.iterdir())
    h=call("riscv32-esp-elf-readelf","-h",dest)
    for pat in [r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"]:assert re.search(pat,h),h
    syms=call("riscv32-esp-elf-readelf","-Ws",dest)
    selected=[]
    for m in re.finditer(r"^\s*\d+:\s+\w+\s+(\d+)\s+(FUNC|OBJECT)\s+(GLOBAL|WEAK|LOCAL)\s+DEFAULT\s+(\d+)\s+(\S+)$",syms,re.M):
        size,typ,bind,ndx,name=m.groups()
        if typ=="FUNC" or name.endswith("_queue"):selected.append(dict(name=name,bytes=int(size),type=typ,bind=bind,section=int(ndx)))
    assert {x["name"]:x["bytes"] for x in selected if x["type"]=="OBJECT"}=={"fixed_queue":1036,"arena1024_queue":1042,"arena384_queue":402}
    assert all(any(x["name"]==f"{p}_{op}" for x in selected) for p in ("fixed","arena1024","arena384") for op in ("push","pop"))
    stack=[]
    for line in su.read_text().splitlines():
        name,size,kind=line.rsplit("\t",2)
        stack.append(dict(name=name,bytes=int(size),kind=kind))
    assert stack and all(x["kind"]=="static" for x in stack),stack
    rows.append(dict(mode=mode,sha256=sha(dest),stack_sha256=sha(su),header=h,sections=call("riscv32-esp-elf-readelf","-SW",dest),symbols=selected,stack=stack,undefined=call("riscv32-esp-elf-nm","-u",dest),disassembly=call("riscv32-esp-elf-objdump","-dr",dest)))
    print("PROFILE_COMPLETE="+mode,flush=True)
assert not P("build/thm_r042_research.elf").exists() and not P("build/thm_r042_research.bin").exists()
print("BEGIN_R042_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R042_JSON")
print("R042_COMPILE_ONLY_PASS")
