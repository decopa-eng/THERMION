#!/usr/bin/env python3
"""Original non-executable ET_REL attribution harness. Run only inside pinned research SDK."""
import hashlib, json, pathlib, re, shlex, subprocess
from reloc import inventory

P = pathlib.Path
def call(args):
    return subprocess.check_output([str(a) for a in args], text=True, stderr=subprocess.STDOUT)

def sha(path):
    return hashlib.sha256(P(path).read_bytes()).hexdigest()

def metrics(path):
    row=call(["riscv32-esp-elf-size",path]).splitlines()[-1].split()
    assert len(row)>=6
    return dict(text=int(row[0]),data=int(row[1]),bss=int(row[2]),file_bytes=P(path).stat().st_size,sha256=sha(path))

def symbols(path, defined):
    out=call(["riscv32-esp-elf-nm", "--defined-only" if defined else "-u",path])
    return sorted({line.split()[-1] for line in out.splitlines() if line.strip()})

def check_rel(path):
    h=call(["riscv32-esp-elf-readelf","-h",path])
    for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
        assert re.search(pat,h),h

helpers={1:{"__udivdi3"},2:{"__atomic_fetch_add_4"},4:{"__atomic_fetch_add_8"},8:{"__cxa_guard_acquire","__cxa_guard_release","seed"}}
known=set().union(*helpers.values())
cxx="riscv32-esp-elf-g++"
entries=json.loads(P("build/compile_commands.json").read_text())
entry,=[x for x in entries if x["file"].endswith("/main/probe.cpp")]
args=shlex.split(entry["command"])
assert [a for a in args if a.startswith("-std=")][-1]=="-std=gnu++23"
print("EFFECTIVE_COMMAND="+entry["command"],flush=True)
flags=[cxx,"@build/toolchain/cxxflags"]
multi=call(flags+["-print-multi-directory"]).strip()
root=P(call(["which",cxx]).strip()).resolve().parent.parent
archives=[P("build/esp-idf/cxx/libcxx.a"),P("build/esp-idf/esp_libc/libesp_libc.a"),
          P(call(flags+["-print-libgcc-file-name"]).strip()),root/"picolibc/riscv32-esp-elf/lib"/multi/"libc.a"]
for a in archives: assert a.is_file(),a
archive_info=[dict(path=str(a),sha256=sha(a)) for a in archives]
out=P("research-output");out.mkdir(exist_ok=True)
rows=[]
for mask in (0,1,2,4,6,8,15):
    inp=out/f"probe-{mask:02}.o"
    cmd=args[:]; cmd[cmd.index("-o")+1]=str(inp.resolve())
    cmd.insert(cmd.index("-c"),f"-DRESEARCH_MASK={mask}")
    subprocess.run(cmd,cwd=entry["directory"],check=True)
    check_rel(inp)
    expected=set().union(*(h for bit,h in helpers.items() if mask&bit))
    original=set(symbols(inp,False))
    assert original==expected,(mask,original,expected)
    profile=dict(mask=mask,features=[bit for bit in helpers if mask&bit],input=metrics(inp),input_undefined=sorted(original),links={})
    for mode in ("extract","root_gc"):
        dest=out/f"{mode}-{mask:02}.o"; mp=dest.with_suffix(".map")
        link=["riscv32-esp-elf-ld","-r","-Map="+str(mp),"-o",dest]
        if mode=="root_gc": link+=["--gc-sections","-u","research_root"]
        call(link+[inp,"--start-group",*archives,"--end-group"])
        check_rel(dest)
        defs=set(symbols(dest,True)); und=set(symbols(dest,False))
        assert "research_root" in defs
        assert expected-{"seed"} <= defs,(mask,mode,defs)
        assert ("seed" in und)==bool(mask&8)
        assert not (expected-{"seed"})&und
        ri=inventory(dest)
        assert ri["undefined"]==sorted(und),(mask,mode,ri["undefined"],sorted(und))
        assert sorted(ri["alloc_referenced"]+ri["nonalloc_only"]+ri["no_nonmarker_reference"])==sorted(und)
        text=mp.read_text()
        extracted=re.findall(r"^(\S+\.a)\(([^)]+)\)\s*$",text.split("Memory Configuration")[0],re.M)
        profile["links"][mode]=dict(metrics=metrics(dest),retained_helpers=sorted((known-{"seed"})&defs),undefined=sorted(und),archive_members=[dict(archive=a,member=m) for a,m in extracted],map_sha256=sha(mp),relocation_inventory=ri)
    rows.append(profile)
    print("PROFILE_COMPLETE="+str(mask),flush=True)
assert len(rows)==7
assert not any(rows[0]["links"][m]["retained_helpers"] or rows[0]["links"][m]["undefined"] for m in ("extract","root_gc"))
assert not P("build/thm_r016_research.elf").exists()
assert not P("build/thm_r016_research.bin").exists()
print("BEGIN_R016_JSON")
print(json.dumps(dict(multilib=multi,archives=archive_info,profiles=rows,scope="ET_REL only; no final SDK link, ROM or physical placement, no execution"),separators=(",",":")))
print("END_R016_JSON")
print("R016_RELOCATION_PASS")
