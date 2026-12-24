#!/usr/bin/env python3
"""Reproduce host comparisons and generic RV32 compile-only evidence."""
import hashlib,json,pathlib,re,subprocess
p=pathlib.Path(__file__).resolve().parent
out=p/'out';out.mkdir(exist_ok=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def call(args):return subprocess.check_output([str(x) for x in args],text=True,cwd=p)
def run(args):subprocess.run([str(x) for x in args],check=True,cwd=p)
host=[];target=[]
for compiler in ['g++','clang++']:
 for mode,extra in [('Os',['-Os']),('ubsan',['-O1','-fsanitize=undefined','-fno-sanitize-recover=all'])]:
  flags=['-std=c++23','-Wall','-Wextra','-Werror',*extra];exe=out/f'{compiler}-{mode}'
  run([compiler,*flags,'R036-compare.cpp','R036-host.cpp','-o',exe])
  r=subprocess.run([exe],capture_output=True,text=True,check=True,cwd=p);assert not r.stderr
  host.append(dict(compiler=call([compiler,'--version']).splitlines()[0],mode=mode,flags=flags,sha256=sha(exe),exit=r.returncode,stdout=r.stdout.splitlines(),stderr=r.stderr))
assert all(x['stdout']==host[0]['stdout'] for x in host)
for opt in ['-Os','-O2']:
 flags=['--target=riscv32-unknown-elf','-march=rv32imc','-mabi=ilp32','-std=gnu++23',opt,'-ffreestanding','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections'];obj=out/f'rv-{opt[1:]}.o'
 run(['clang++',*flags,'-c','R036-compare.cpp','-o',obj])
 h=call(['readelf','-h',obj]);assert all(re.search(x,h) for x in [r'Class:\s+ELF32',r'Type:\s+REL\b',r'Machine:\s+RISC-V',r'Entry point address:\s+0x0\b',r'Number of program headers:\s+0\b'])
 sym=call(['readelf','-Ws',obj]);sizes={n:int(s) for s,n in re.findall(r'^\s*\d+:\s+\w+\s+(\d+)\s+FUNC\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$',sym,re.M)}
 assert set(sizes)=={'mixed_lt','cast_lt','math_lt','wide_lt','nonnegative_lt','small_lt'}
 asm=call(['llvm-objdump','-dr',obj]);undef=call(['nm','-u',obj]);assert not undef.strip()
 target.append(dict(compiler=call(['clang++','--version']).splitlines()[0],flags=flags,sha256=sha(obj),header=h,function_sizes=sizes,undefined=undef,disassembly=asm,relocations=call(['readelf','-Wr',obj])))
print(json.dumps(dict(sources={x.name:{'sha256':sha(x),'blob':call(['git','hash-object',x]).strip()} for x in sorted(p.glob('R036-*'))},host=host,target=target),indent=2))
