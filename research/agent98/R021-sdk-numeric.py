#!/usr/bin/env python3
"""Original compile-only SDK numeric predicate receipt. No link or execution."""
import hashlib, json, pathlib, re, shlex, subprocess
P=pathlib.Path
entry,=[x for x in json.loads(P("build/compile_commands.json").read_text()) if x["file"].endswith("/main/probe.cpp")]
args=shlex.split(entry["command"])
assert [a for a in args if a.startswith("-std=")][-1]=="-std=gnu++23"
print("EFFECTIVE_COMMAND="+entry["command"],flush=True)
print(subprocess.check_output([args[0],"--version"],text=True))
out=P("research-output").resolve();out.mkdir(exist_ok=True)
profiles={"sdk_base":[], "strict_O2":["-O2","-fno-fast-math"],
          "finite_only":["-O2","-fno-fast-math","-ffinite-math-only"],
          "fast_math":["-O2","-ffast-math"],
          "fast_no_finite":["-O2","-ffast-math","-fno-finite-math-only"]}
rows=[]
def call(a):
    return subprocess.check_output([str(x) for x in a],cwd=entry["directory"],text=True)
for name, flags in profiles.items():
    dest=out/(name+".o")
    cmd=args[:];cmd[cmd.index("-o")+1]=str(dest);cmd.extend(flags)
    subprocess.run(cmd,cwd=entry["directory"],check=True)
    header=call(["riscv32-esp-elf-readelf","-h",dest])
    for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
        assert re.search(pat,header),header
    # CMake command contains exactly one output and one compile-only flag.
    pre=cmd[:]; idx=pre.index("-o");del pre[idx:idx+2];pre.remove("-c")
    pre.extend(["-E","-dM"])
    macros=call(pre)
    relevant={k:v for k,v in re.findall(r"^#define (\w+) (.*)$",macros,re.M) if k in ("__cplusplus","__FINITE_MATH_ONLY__","__FAST_MATH__","__FLT_MANT_DIG__","__FLT_RADIX__","__FLT_MAX_EXP__","__riscv_float_abi_soft")}
    assert relevant["__cplusplus"]=="202302L"
    if name!="sdk_base":
        assert relevant["__FINITE_MATH_ONLY__"]==("1" if name in ("finite_only","fast_math") else "0")
    sym=call(["riscv32-esp-elf-readelf","-Ws",dest])
    rel=call(["riscv32-esp-elf-readelf","-Wr",dest])
    dis=call(["riscv32-esp-elf-objdump","-dr",dest])
    functions={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",sym,re.M)}
    assert set(functions)=={"finite_check","outside_negated","ordered_interval","combined_check","raw_finite","raw_interval","bitcast_finite","widened_i32"},functions
    undef=call(["riscv32-esp-elf-nm","-u",dest]).splitlines()
    rows.append(dict(profile=name,flags=flags,macros=relevant,functions=functions,undefined=undef,file_bytes=dest.stat().st_size,sha256=hashlib.sha256(dest.read_bytes()).hexdigest(),relocations=rel,disassembly=dis))
    print("PROFILE_COMPLETE="+name,flush=True)
assert not P("build/thm_r021_research.elf").exists()
assert not P("build/thm_r021_research.bin").exists()
print("BEGIN_R021_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R021_JSON")
print("R021_COMPILE_ONLY_PASS")
