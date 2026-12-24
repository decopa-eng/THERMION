#!/usr/bin/env python3
"""Independent abstract acceptance oracle; not production control or vendor implementation."""
import itertools
import json
from pathlib import Path
data=json.loads((Path(__file__).resolve().parents[1]/"research/auto-observation-acceptance-evidence.json").read_text())
# Reconcile a declarative conjunction with all possible predicate assignments.
rows=[]
for mask in range(256):
    missing=[i for i in range(8) if not mask & (1<<i)]
    rows.append(dict(mask=mask,admitted=not missing))
assert rows==data["gate_cases"]
assert sum(r["admitted"] for r in rows)==1
print("PASS 256/256 abstract observation gate combinations")
# Synthetic modular time, only when external clock/elapsed-window validity is assured.
for t in data["time_cases"]:
    fresh=lambda x:x is not None and x[0]==t["epoch"] and (t["now"]-x[1])%16<=4
    assert (t["clock"] and fresh(t["actual"]) and fresh(t["target"]))==t["expected"],t["name"]
print("PASS 10/10 abstract field age and epoch cases")
rows=[]
for complete,valid,epoch,identity,fields in itertools.product(
    (False,True),(False,True),("current","retired"),("matched","other"),range(4)):
    changed=set()
    if complete and valid and epoch=="current" and identity=="matched":
        changed={name for i,name in enumerate(("actual","target")) if fields & (1<<i)}
    rows.append(dict(complete=complete,valid=valid,epoch=epoch,identity=identity,fields=fields,
                     actual_changed="actual" in changed,target_changed="target" in changed))
assert rows==data["transaction_cases"]
assert sum(r["actual_changed"] or r["target_changed"] for r in rows)==3
print("PASS 64/64 abstract publication combinations")
