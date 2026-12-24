#!/usr/bin/env python3
"""Compile-only mixed language ABI witness, using exact SDK generated commands."""
import hashlib,json,pathlib,re,shlex,struct,subprocess
P=pathlib.Path
entries=json.loads(P("build/compile_commands.json").read_text())
out=P("research-output").resolve();out.mkdir(exist_ok=True)
rows=[]
def call(args,cwd):
    return subprocess.check_output([str(x) for x in args],cwd=cwd,text=True)
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
for lang, suffix in (("c","probe.c"),("cpp","probe.cpp")):
    entry,=[x for x in entries if x["file"].endswith("/main/"+suffix)]
    args=shlex.split(entry["command"]); cwd=entry["directory"]
    assert [x for x in args if x.startswith("-std=")][-1]==("-std=gnu23" if lang=="c" else "-std=gnu++23")
    print("COMMAND_"+lang+"="+entry["command"],flush=True)
    for mode,extra in (("base",[]),("short_enum",["-fshort-enums"]),("packed",["-fpack-struct=1"])):
        dest=out/f"{lang}-{mode}.o"
        cmd=args[:];cmd[cmd.index("-o")+1]=str(dest);cmd.extend(extra)
        subprocess.run(cmd,cwd=cwd,check=True)
        h=call(["riscv32-esp-elf-readelf","-h",dest],cwd)
        for pattern in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
            assert re.search(pattern,h),h
        raw={}
        for key in ("layout","sample"):
            b=dest.with_suffix("."+key+".bin")
            subprocess.run(["riscv32-esp-elf-objcopy","--dump-section",f".research.{key}={b}",str(dest),str(dest.with_suffix(".copy.o"))],cwd=cwd,check=True)
            raw[key]=b.read_bytes()
        desc=dict(zip(("size","align","enum","bool","tag","mode","valid","stamp","count"),struct.unpack("<9I",raw["layout"])))
        assert len(raw["sample"])==desc["size"]
        for key,width,val in zip(("tag","mode","valid","stamp","count"),(1,desc["enum"],desc["bool"],8,4),(0x12,2,1,0x0123456789abcdef,0x3456789a)):
            pos=desc[key];assert int.from_bytes(raw["sample"][pos:pos+width],"little")==val
        sym=call(["riscv32-esp-elf-readelf","-Ws",dest],cwd)
        sizes={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",sym,re.M)}
        assert set(sizes)=={"read_stamp","read_valid"}
        rows.append(dict(language=lang,mode=mode,flags=extra,layout=desc,sample=raw["sample"].hex(),sha256=sha(dest),file_bytes=dest.stat().st_size,function_sizes=sizes,disassembly=call(["riscv32-esp-elf-objdump","-dr",dest],cwd),undefined=call(["riscv32-esp-elf-nm","-u",dest],cwd)))
        print("PROFILE_COMPLETE="+lang+"_"+mode,flush=True)
assert not P("build/thm_r023_research.elf").exists()
assert not P("build/thm_r023_research.bin").exists()
print("BEGIN_R023_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R023_JSON")
print("R023_COMPILE_ONLY_PASS")
