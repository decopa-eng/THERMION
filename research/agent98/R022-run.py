#!/usr/bin/env python3
"""Original compile-only layout measurements. No target execution."""
import hashlib,json,pathlib,struct,subprocess
P=pathlib.Path
src=P('R022-layout.cpp'); out=P('objects');out.mkdir(exist_ok=True)
def call(args):return subprocess.check_output(args,text=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
rows=[]
for label,compiler,target in [('host_gcc','g++',[]),('host_clang','clang++',[]),('rv32_clang','clang++',['--target=riscv32-unknown-elf','-march=rv32imc','-mabi=ilp32'])]:
 for mode,extra in [('default',[]),('short_enum',['-fshort-enums']),('packed',['-fpack-struct=1'])]:
  o=out/f'{label}-{mode}.o';cmd=[compiler,*target,'-std=gnu++23','-Os','-ffreestanding','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections',*extra,'-c',str(src),'-o',str(o)]
  subprocess.run(cmd,check=True)
  h=call(['readelf','-h',str(o)]); assert 'REL (Relocatable file)' in h and 'Number of program headers:         0' in h
  assert ('RISC-V' in h)==bool(target)
  chunks={}
  for key in ['layout','native','fixed','reordered']:
   b=o.with_suffix('.'+key+'.bin');subprocess.run(['llvm-objcopy','--dump-section',f'.research.{key}={b}',str(o),str(o.with_suffix('.copy.o'))],check=True)
   chunks[key]=b.read_bytes()
  a=struct.unpack('<28I',chunks['layout']); names=['size','align','tag','count','mode','valid','stamp','code']; ds={k:dict(zip(names,a[4+8*i:12+8*i])) for i,k in enumerate(['native','fixed','reordered'])}
  assert all(len(chunks[k])==ds[k]['size'] for k in ds)
  for k,d in ds.items():
   widths=[1,a[1] if k=='native' else 4,a[2] if k=='native' else 1,a[3] if k=='native' else 1,8,2];expected=[0x12,0x3456789a,2,1,0x0123456789abcdef,0x2468]
   for field,width,value in zip(names[2:],widths,expected):assert int.from_bytes(chunks[k][d[field]:d[field]+width],'little')==value,(label,mode,k,field)
  # Equal length does not identify the schema: decode only two selected byte fields as raw bytes.
  f,r=ds['fixed'],ds['reordered'];assert f['size']==r['size'];assert chunks['fixed'][r['mode']]==1 and chunks['fixed'][r['valid']]==2
  rows.append(dict(profile=label+'_'+mode,compiler=call([compiler,'--version']).splitlines()[0],command=cmd,sha256=sha(o),file_bytes=o.stat().st_size,widths=dict(pointer=a[0],long=a[1],enum=a[2],boolean=a[3]),layouts=ds,bytes={k:v.hex() for k,v in chunks.items() if k!='layout'},wrong_equal_length_raw_fields={'mode':chunks['fixed'][r['mode']],'valid':chunks['fixed'][r['valid']]},disassembly=call(['llvm-objdump','-dr',str(o)])))
print(json.dumps({'source_sha256':sha(src),'profiles':rows,'checks':{'objects':len(rows),'member_values':len(rows)*18,'equal_length_witnesses':len(rows)}},indent=2))
