#!/usr/bin/env python3
"""Explicit one-member archive ET_REL attribution; no executable or firmware build."""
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

def call(*cmd, input=None):
    return subprocess.check_output([str(x) for x in cmd],cwd=cwd,text=True,input=input)
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def inspect(p):
    header=call("riscv32-esp-elf-readelf","-h",p)
    for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
        assert re.search(pat,header),header
    sections=[]
    for line in call("riscv32-esp-elf-readelf","-SW",p).splitlines():
        m=re.match(r"^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+(\S+)\s+\d+\s+\d+\s+(\d+)\s*$",line)
        if m:
            name,typ,size,flags,align=m.groups()
            if "A" in flags and int(size,16):
                sections.append(dict(name=name,type=typ,size=int(size,16),flags=flags,alignment=int(align)))
    undef=call("riscv32-esp-elf-nm","-u",p)
    return dict(sha256=sha(p),sections=sections,executable_bytes=sum(x["size"] for x in sections if "X" in x["flags"]),tls_bytes=sum(x["size"] for x in sections if "T" in x["flags"]),undefined=undef,defined=call("riscv32-esp-elf-nm","-g","--defined-only",p),relocations=call("riscv32-esp-elf-readelf","-Wr",p))

# Rebuild only the one necessary root; all other Stage 99 profiles are unchanged.
root=out/"dynamic_tls.o"
cmd=args[:]
cmd[cmd.index("-o")+1]=str(root)
cmd += ["-DPROFILE=4","-fstack-usage"]
subprocess.run(cmd,cwd=cwd,check=True)
root_ev=inspect(root)
assert root_ev["executable_bytes"]==118 and root_ev["tls_bytes"]==5
assert re.search(r"\bU __cxa_thread_atexit$",root_ev["undefined"],re.M)
driver=args[0]
rsp=next(x for x in args if x.startswith("@") and "cxxflags" in x)
multi=call(driver,rsp,"-print-multi-directory").strip()
compiler_root=P(driver).resolve().parent.parent
# Some toolchains expose driver by PATH rather than absolute location.
if not P(driver).is_absolute():
    import shutil
    compiler_root=P(shutil.which(driver)).resolve().parent.parent
pico=compiler_root/"picolibc/riscv32-esp-elf/lib"/multi/"libc.a"
assert pico.is_file(),pico
candidates=[("libstdc++",P(call(driver,rsp,"-print-file-name=libstdc++.a").strip()).resolve()),
            ("libsupc++",P(call(driver,rsp,"-print-file-name=libsupc++.a").strip()).resolve()),
            ("explicit_picolibc",pico.resolve())]
# Only inspect the selected configuration macros; do not infer a final provider.
macros=call(driver,rsp,"-std=gnu++23","-dM","-E","-x","c++","-",input="#include <bits/c++config.h>\n#include <bits/gthr.h>\n")
macro_rows=[x for x in macros.splitlines() if re.match(r"#define (?:_GLIBCXX_(?:HAVE___CXA_THREAD_ATEXIT(?:_IMPL)?|MAY_HAVE___CXA_THREAD_ATEXIT_IMPL|HAS_GTHREADS)|__GTHREADS|__GTHREADS_CXX0X|__GXX_WEAK__|__cplusplus)\b",x)]
assert "#define __cplusplus 202302L" in macro_rows
archive_rows=[]
for label,path in candidates:
    if not path.is_file():
        archive_rows.append(dict(label=label,path=str(path),available=False))
        continue
    nm=call("riscv32-esp-elf-nm","-A","-g","--defined-only",path)
    hits=[line for line in nm.splitlines() if re.search(r"\s[TW]\s+__cxa_thread_atexit$",line)]
    impl=[line for line in nm.splitlines() if re.search(r"\s[TW]\s+__cxa_thread_atexit_impl$",line)]
    archive_rows.append(dict(label=label,path=str(path),available=True,sha256=sha(path),definitions=hits,implementation_definitions=impl))
# Explicitly choose the normal C++ archive candidate first if it exports the symbol.
# This is an attribution experiment, not final SDK link-order proof.
selected=next((x for x in archive_rows if x.get("definitions")),None)
assert selected is not None,archive_rows
assert len(selected["definitions"])==1,selected
line=selected["definitions"][0]
match=re.search(r":([^:]+):\s*[0-9a-fA-F]+\s+[TW]\s+__cxa_thread_atexit$",line)
assert match,line
member=match.group(1)
archive=P(selected["path"])
assert call("riscv32-esp-elf-ar","t",archive).splitlines().count(member)==1
provider=out/"provider.o"
provider.write_bytes(subprocess.check_output(["riscv32-esp-elf-ar","p",str(archive),member],cwd=cwd))
provider_ev=inspect(provider)
assert re.search(r"\b[TW] __cxa_thread_atexit$",provider_ev["defined"],re.M)
partial=out/"partial.o"
mapfile=out/"partial.map"
subprocess.run(["riscv32-esp-elf-ld","-r","-Map="+str(mapfile),"-o",str(partial),str(root),str(provider)],cwd=cwd,check=True)
partial_ev=inspect(partial)
assert not re.search(r"\bU __cxa_thread_atexit$",partial_ev["undefined"],re.M)
assert re.search(r"\b[TW] __cxa_thread_atexit$",partial_ev["defined"],re.M)
assert not P("build/thm_a00_tls.elf").exists() and not P("build/thm_a00_tls.bin").exists()
print("BEGIN_AGENT00_PROVIDER_JSON")
print(json.dumps(dict(multilib=multi,macros=macro_rows,archives=archive_rows,selected_archive=selected["label"],selected_member=member,root=root_ev,provider=provider_ev,partial=partial_ev,map_sha256=sha(mapfile)),separators=(",",":")))
print("END_AGENT00_PROVIDER_JSON")
print("AGENT00_STAGE102_PROVIDER_PASS")
