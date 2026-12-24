#!/usr/bin/env python3
"""R037 bounded close-out: compile-only SDK objects and relocatable links; no firmware."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
entry,=[x for x in json.loads(P("build/compile_commands.json").read_text()) if x["file"].endswith("/main/R036-compare.cpp")]
args=shlex.split(entry["command"]);cwd=entry["directory"]
assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
out=P("research-output").resolve();out.mkdir(exist_ok=True)
src=P("main").resolve()
def call(a):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def run(a):subprocess.run([str(x) for x in a],cwd=cwd,check=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def header(obj):
 h=call(["riscv32-esp-elf-readelf","-h",obj])
 for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
  assert re.search(pat,h),h
 return h
def compile_as(file,name,extra):
 dest=out/(name+".o");cmd=args[:];cmd[cmd.index("-o")+1]=str(dest)
 i=[i for i,x in enumerate(cmd) if x.endswith("/main/R036-compare.cpp")]
 assert len(i)==1,cmd;cmd[i[0]]=str(src/file)
 # Remove depfile outputs if the generated outer command contains them.
 for opt in ("-MF","-MT","-MQ"):
  while opt in cmd:
   z=cmd.index(opt);del cmd[z:z+2]
 cmd=[x for x in cmd if x not in ("-MD","-MMD","-MP")]
 run(cmd+extra);header(dest);return dest
def measure(o):
 sym=call(["riscv32-esp-elf-readelf","-Ws",o])
 sizes={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",sym,re.M)}
 return dict(sha256=sha(o),bytes=o.stat().st_size,functions=sizes,undefined=call(["riscv32-esp-elf-nm","-u",o]),sections=call(["riscv32-esp-elf-readelf","-SW",o]),disassembly=call(["riscv32-esp-elf-objdump","-dr",o]))
print("GENERATED_COMMAND="+entry["command"],flush=True)
print("COMPILER="+call([args[0],"--version"]).splitlines()[0],flush=True)
print("LINKER="+call(["riscv32-esp-elf-ld","--version"]).splitlines()[0],flush=True)
numeric=[];startup=[];links=[]
for stage,file,expected in [
 ("R032","R032-range.cpp",{"narrow8","promoted8","wrapped32","subtract32","wide32","builtin32"}),
 ("R036","R036-compare.cpp",{"mixed_lt","cast_lt","math_lt","wide_lt","nonnegative_lt","small_lt"})]:
 for mode,extra in [("base",[]),("O2",["-O2"])]:
  o=compile_as(file,stage+"-"+mode,extra);r=measure(o)
  assert set(r["functions"])==expected and not r["undefined"].strip()
  numeric.append(dict(stage=stage,mode=mode,**r))
  print("PROFILE_COMPLETE="+stage+"_"+mode,flush=True)
for mode,extra in [("dynamic",[]),("constant",["-DCONSTANT_PROVIDER"])]:
 for unit in ("producer","consumer"):
  o=compile_as("R030-"+unit+".cpp","R030-"+mode+"-"+unit,extra)
  r=measure(o);has=bool(re.search(r"\.init_array(?:\.\S+)?\s+INIT_ARRAY\b",r["sections"]))
  assert has==(mode=="dynamic" or unit=="consumer"),r["sections"]
  startup.append(dict(mode=mode,unit=unit,has_init_array=has,**r))
print("PROFILE_COMPLETE=R030",flush=True)
root=compile_as("R031-root.cpp","root",[])
members={x:compile_as("R031-member.cpp",x,["-DTAG="+x,"-DPRIORITY="+str(p)]) for x,p in [("a",300),("b",200)]}
for order in ("ab","ba"):
 archive=out/("lib"+order+".a")
 run(["riscv32-esp-elf-ar","rcs",archive,*[members[x] for x in order]])
 for mode,gc,sorted_table in [("ordinary",False,False),("anchor",True,False),("whole",True,False),("whole",True,True)]:
  o=out/(order+"-"+mode+("-sorted" if sorted_table else "")+".o")
  opts=["--gc-sections","-u","research_root"] if gc else []
  if sorted_table:opts+=["-T",src/"R031-order.ld"]
  libargs={"ordinary":[archive],"anchor":["-u","anchor_a",archive],"whole":["--whole-archive",archive,"--no-whole-archive"]}[mode]
  run(["riscv32-esp-elf-ld","-r",*opts,root,*libargs,"-o",o])
  header(o);r=measure(o);sym=call(["riscv32-esp-elf-nm",o])
  names={s.split()[-1] for s in sym.splitlines() if s.split()}
  expected={"ordinary":set(),"anchor":{"a"},"whole":{"a","b"}}[mode]
  assert {x for x in "ab" if "init_"+x in names}==expected
  if gc:assert not any("unused_"+x in names for x in "ab")
  rel=call(["riscv32-esp-elf-readelf","-Wr",o])
  # Sorted offsets are a table layout witness, not executable addresses.
  if sorted_table:
   section=rel.split("Relocation section '.rela.research_init'")[1].split("Relocation section '")[0]
   targets=sorted((int(m[1],16),m[2]) for m in re.finditer(r"^([0-9a-f]+)\s+\w+\s+R_RISCV_32\s+\w+\s+(init_[ab])\s+\+",section,re.M))
   assert targets==[(0,"init_b"),(4,"init_a")],section
  else:targets=[]
  links.append(dict(order=order,mode=mode,gc=gc,sorted=sorted_table,targets=targets,retained=sorted(x for x in names if re.fullmatch(r"(init|anchor|unused)_[ab]",x)),archive_sha256=sha(archive),**r))
print("PROFILE_COMPLETE=R031",flush=True)
assert not P("build/thm_r037_research.elf").exists()
assert not P("build/thm_r037_research.bin").exists()
print("BEGIN_R037_JSON")
print(json.dumps(dict(numeric=numeric,startup=startup,links=links),separators=(",",":")))
print("END_R037_JSON")
print("R037_COMPILE_ONLY_PASS")
