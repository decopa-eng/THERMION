#!/usr/bin/env python3
"""Original host-only translation unit ordering experiment."""
import hashlib, json, pathlib, subprocess
p=pathlib.Path(__file__).resolve().parent
out=p/'out'; out.mkdir(exist_ok=True)
def call(args):return subprocess.check_output(args,text=True,cwd=p)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
rows=[]
for compiler in ('g++','clang++'):
 for optimization in ('-O0','-Os'):
  for constant in (False,True):
   name=f'{compiler}-{optimization[1:]}-{int(constant)}'
   flags=['-std=c++23',optimization,'-Wall','-Wextra','-Werror','-fno-exceptions','-fno-rtti']
   objs={}
   for unit in ('producer','consumer','main'):
    dest=out/f'{name}-{unit}.o'
    cmd=[compiler,*flags,*(['-DCONSTANT_PROVIDER'] if constant else []),'-c',f'R030-{unit}.cpp','-o',str(dest)]
    subprocess.run(cmd,cwd=p,check=True)
    sections=call(['readelf','-SW',str(dest)])
    objs[unit]={'path':dest,'sha256':sha(dest),'init_array':any('.init_array ' in line and 'INIT_ARRAY' in line for line in sections.splitlines())}
   assert objs['producer']['init_array'] != constant
   assert objs['consumer']['init_array']
   for order in [('producer','consumer','main'),('consumer','producer','main')]:
    exe=out/f'{name}-{order[0]}'
    subprocess.run([compiler,*flags,*[str(objs[u]['path']) for u in order],'-o',str(exe)],cwd=p,check=True)
    got=call([str(exe)]).strip()
    expected='37 37' if constant or order[0]=='producer' else '0 37'
    assert got==expected,(name,order,got,expected)
    rows.append({'compiler':call([compiler,'--version']).splitlines()[0],'optimization':optimization,'constant':constant,'order':order,'stdout':got,'expected':expected,'sha256':sha(exe),'bytes':exe.stat().st_size,'objects':{u:{k:v for k,v in o.items() if k!='path'} for u,o in objs.items()}})
print(json.dumps({'source_sha256':{f.name:sha(f) for f in sorted(p.glob('R030-*')) if f.is_file()},'rows':rows,'checks':{'compiles':24,'links':len(rows),'executions':len(rows),'early_zero':sum(r['stdout']=='0 37' for r in rows)}},indent=2))
