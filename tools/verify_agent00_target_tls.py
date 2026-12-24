#!/usr/bin/env python3
"""Original static target experiment: inspect TLS ownership, never link or execute."""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess

P=pathlib.Path
entries=json.loads(P("build/compile_commands.json").read_text())
entry,=[x for x in entries if x["file"].endswith("/main/probe.cpp")]
args=shlex.split(entry["command"])
assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
cwd=entry["directory"]
out=P("research-output").resolve()
out.mkdir(exist_ok=True)
def call(*cmd):
    return subprocess.check_output([str(x) for x in cmd],cwd=cwd,text=True)
rows=[]
for i,name in enumerate(("global","zero_tls","constinit_tls","both_tls","dynamic_tls")):
    obj=out/(name+".o")
    cmd=args[:]
    cmd[cmd.index("-o")+1]=str(obj)
    cmd += [f"-DPROFILE={i}","-fstack-usage"]
    subprocess.run(cmd,cwd=cwd,check=True)
    header=call("riscv32-esp-elf-readelf","-h",obj)
    for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
        assert re.search(pat,header),header
    sections=call("riscv32-esp-elf-readelf","-SW",obj)
    # [index] name type address offset size ES flags link info align
    section_rows=[]
    for line in sections.splitlines():
        m=re.match(r"^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+(\S+)\s+\d+\s+\d+\s+(\d+)\s*$",line)
        if m:
            sec,typ,size,flags,align=m.groups()
            if "A" in flags:
                section_rows.append(dict(name=sec,type=typ,size=int(size,16),flags=flags,alignment=int(align)))
    tls=[s for s in section_rows if "T" in s["flags"]]
    initialized=sum(s["size"] for s in tls if s["type"]!="NOBITS")
    zero=sum(s["size"] for s in tls if s["type"]=="NOBITS")
    expected=[(0,0),(0,4),(4,0),(4,4)]
    if i<4:
        assert (initialized,zero)==expected[i],(name,tls)
    else:
        assert initialized+zero>=4,(name,tls)
    syms=call("riscv32-esp-elf-readelf","-Ws",obj)
    undefined=call("riscv32-esp-elf-nm","-u",obj)
    reloc=call("riscv32-esp-elf-readelf","-Wr",obj)
    su=obj.with_suffix(".su")
    rows.append(dict(profile=name,sha256=hashlib.sha256(obj.read_bytes()).hexdigest(),sections=section_rows,tls_initialized=initialized,tls_zero=zero,undefined=undefined,relocations=reloc,symbols=syms,stack_usage=su.read_text() if su.exists() else None))
    print("PROFILE_COMPLETE="+name,flush=True)
assert not P("build/thm_a00_tls.elf").exists()
assert not P("build/thm_a00_tls.bin").exists()
print("BEGIN_AGENT00_TLS_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_AGENT00_TLS_JSON")
print("AGENT00_STAGE99_ET_REL_PASS")
