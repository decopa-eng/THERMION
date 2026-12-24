#!/usr/bin/env python3
"""Original RV32 compile and relocatable link witness. No executable or target run."""
import hashlib,json,pathlib,re,subprocess
P=pathlib.Path
out=P('out');out.mkdir(exist_ok=True)
def call(args):return subprocess.check_output([str(x) for x in args],text=True)
def run(args):subprocess.run([str(x) for x in args],check=True)
def sha(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
flags=['--target=riscv32-unknown-elf','-march=rv32imc','-mabi=ilp32','-std=gnu++23','-Os','-ffreestanding','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections']
for name,src,extra in [('root','R031-root.cpp',[]),('a','R031-member.cpp',['-DTAG=a','-DPRIORITY=300']),('b','R031-member.cpp',['-DTAG=b','-DPRIORITY=200'])]:
    run(['clang++',*flags,*extra,'-c',src,'-o',out/(name+'.o')])
for order in ['ab','ba']:run(['llvm-ar','rcs',out/('lib'+order+'.a'),*[out/(x+'.o') for x in order]])
rows=[]
def measure(order,mode,gc,sorted_array=False):
    name=f'{order}-{mode}-{gc}'+('-sorted' if sorted_array else '')
    obj=out/(name+'.o');lib=out/('lib'+order+'.a')
    opts=['--gc-sections','-u','research_root'] if gc else []
    libs={'ordinary':[lib],'anchor':['-u','anchor_a',lib],'whole':['--whole-archive',lib,'--no-whole-archive']}[mode]
    if sorted_array:opts+=['-T','R031-order.ld']
    run(['ld.lld','-r',*opts,out/'root.o',*libs,'-o',obj])
    h=call(['readelf','-h',obj]);assert all(re.search(p,h) for p in [r'Class:\s+ELF32',r'Type:\s+REL\b',r'Machine:\s+RISC-V',r'Entry point address:\s+0x0\b',r'Number of program headers:\s+0\b'])
    sec=call(['readelf','-SW',obj]); arrays=[m[0] for m in re.findall(r'\[\s*\d+\]\s+(\S+)\s+INIT_ARRAY\s+(\S+)\s+(\S+)\s+(\S+)',sec)]
    sym=call(['nm',obj]); names={x.split()[-1] for x in sym.splitlines() if x.split()}
    undef=call(['nm','-u',obj]).split(); undef=undef[1::2]
    rel=call(['readelf','-Wr',obj]);targets={}; current=None
    for line in rel.splitlines():
        m=re.match(r"Relocation section '\.rela(\S+)'",line)
        if m:current=m[1]
        m=re.match(r'^([0-9a-f]+)\s+\w+\s+R_RISCV_32\s+\w+\s+(init_[ab])\s+\+',line)
        if m and current in arrays:targets.setdefault(current,[]).append([int(m[1],16),m[2]])
    for a in targets:targets[a].sort()
    expected={'ordinary':set(),'anchor':{'a'},'whole':{'a','b'}}[mode]
    assert {x for x in 'ab' if 'init_'+x in names}==expected
    assert {x for x in 'ab' if 'unused_'+x in names}==(set() if gc else expected)
    assert {x for x in 'ab' if 'anchor_'+x in names}==({'a'} if mode=='anchor' else set() if gc else expected)
    assert undef==(['research_observe'] if expected else [])
    assert sum(len(v) for v in targets.values())==len(expected)
    if sorted_array:assert arrays==['.research_init'] and targets['.research_init']==[[0,'init_b'],[4,'init_a']]
    else:assert arrays==['.init_array.'+('300' if x=='a' else '200') for x in order if x in expected]
    rows.append(dict(order=order,mode=mode,gc=gc,sorted=sorted_array,arrays=arrays,targets=targets,retained=sorted(n for n in names if re.fullmatch(r'(init|anchor|unused)_[ab]',n)),undefined=undef,bytes=obj.stat().st_size,sha256=sha(obj)))
for order in ['ab','ba']:
    for mode in ['ordinary','anchor','whole']:
        for gc in [False,True]:measure(order,mode,gc)
    measure(order,'whole',True,True)
print(json.dumps(dict(compiler=call(['clang++','--version']).splitlines()[0],linker=call(['ld.lld','--version']).strip(),flags=flags,source_sha256={str(p):sha(p) for p in sorted(P('.').glob('R031-*'))},inputs={p.name:sha(p) for p in sorted(out.glob('*')) if p.name in ('root.o','a.o','b.o','libab.a','libba.a')},rows=rows,counts=dict(compiles=3,archives=2,links=len(rows),header_checks=len(rows))),indent=2))
