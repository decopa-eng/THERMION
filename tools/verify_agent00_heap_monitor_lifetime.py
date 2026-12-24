#!/usr/bin/env python3
"""Abstract diagnostic ownership identity model; no heap API execution."""
import itertools,json
from pathlib import Path
e=json.loads((Path(__file__).resolve().parents[1]/"research/heap-monitor-lifetime-evidence.json").read_text())
rows=[]
for n,insert,a,b,current in itertools.product((2,3),(0,1,2),(2,8),(2,8),(4,12)):
    ids=["R"+str(i) for i in range(n)]
    saved=dict(zip(ids,(a if i%2==0 else b for i in range(n))))
    order=["N"+str(i) for i in range(insert)]+ids
    initial={k:0 if k.startswith("N") else current for k in order}
    positional=initial.copy()
    for k,v in zip(order,saved.values()):
        positional[k]=min(positional[k],v)
    identity={k:min(v,saved[k]) if k in saved else v for k,v in initial.items()}
    rows.append(dict(n=n,insert=insert,a=a,b=b,current=current,
                     mismatch=positional!=identity,
                     misassociated=sum(k!=i for k,i in zip(order,ids))))
assert rows==e["cases"]
assert len(rows)==48
assert not any(r["mismatch"] for r in rows if r["insert"]==0)
print("PASS 48/48 abstract heap monitor identity combinations")
