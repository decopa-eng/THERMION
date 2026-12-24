#!/usr/bin/env python3
"""Reconcile illustrative positive-region largest-fit arithmetic; no SDK execution."""
import itertools,json
from pathlib import Path
e=json.loads((Path(__file__).resolve().parents[1]/"research/heap-diagnostic-accounting-evidence.json").read_text())
rows=[]
for owner in (0,4):
    for regions in itertools.product((4,8,16,32),repeat=3):
        folded=0
        for current in regions:
            largest=max(folded,current)
            folded=largest-owner if largest else 0
        ref=max(x-owner for x in regions)
        rows.append(dict(owner=owner,regions=list(regions),fold=folded,reference=ref,delta=ref-folded))
assert rows==e["cases"]
for owner in (0,4):
    r=[x for x in rows if x["owner"]==owner]
    assert dict(owner=owner,cases=len(r),mismatches=sum(x["delta"]!=0 for x in r),max_delta=max(x["delta"] for x in r)) in e["stats"]
assert all(x["delta"]>=0 for x in rows)
print("PASS 128/128 abstract heap diagnostic accounting combinations")
