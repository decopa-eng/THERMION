#!/usr/bin/env python3
"""Host-only reproduction; no SDK, target or device operations."""
import hashlib,json,pathlib,subprocess
p=pathlib.Path(__file__).resolve().parent
src=p/'R029-lifetime.cpp'; out=p/'out';out.mkdir(exist_ok=True)
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
rows=[]
for compiler in ['g++','clang++']:
    for exceptions in [False,True]:
        for sanitize in [False,True]:
            name=f'{compiler}-{int(exceptions)}-{int(sanitize)}';exe=out/name
            flags=['-std=c++23','-Wall','-Wextra','-Werror','-O1' if sanitize else '-Os','-fexceptions' if exceptions else '-fno-exceptions']
            if sanitize:flags+=['-fsanitize=undefined','-fno-sanitize-recover=all']
            subprocess.run([compiler,*flags,str(src),'-o',str(exe)],check=True)
            runs={}
            for mode in ['cases','return','exit','_Exit']:
                r=subprocess.run([str(exe)]+([] if mode=='cases' else [mode]),capture_output=True,text=True)
                assert not r.stderr,(name,mode,r.stderr)
                assert r.returncode==(0 if mode=='cases' else 7),(name,mode,r.returncode)
                if mode=='cases':assert len(r.stdout.splitlines())==(12 if exceptions else 6)
                else:
                    expected={'return':['entered','automatic-destructor','atexit-handler'],'exit':['entered','atexit-handler'],'_Exit':['entered']}[mode]
                    assert r.stdout.splitlines()==expected,(name,mode,r.stdout)
                runs[mode]={'exit':r.returncode,'stdout':r.stdout.splitlines(),'stderr':r.stderr}
            rows.append(dict(name=name,compiler=subprocess.check_output([compiler,'--version'],text=True).splitlines()[0],flags=flags,sha256=sha(exe),bytes=exe.stat().st_size,runs=runs))
print(json.dumps(dict(source_sha256=sha(src),profiles=rows,checks=dict(compiles=len(rows),processes=len(rows)*4,cases=sum(len(x['runs']['cases']['stdout']) for x in rows),termination_cases=len(rows)*3)),indent=2))
