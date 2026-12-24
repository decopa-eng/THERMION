#!/usr/bin/env python3
"""Abstract multi-region heap_caps metric reconciliation, not a heap runtime."""
import itertools,json
from pathlib import Path
e=json.loads((Path(__file__).resolve().parents[1]/"research/heap-aggregate-evidence.json").read_text())
rows=[]
for owner in (0,4):
    for n in range(1,6):
        for k in range(3**n):\n            x=k\n            values=[]\n            for _ in range(n):\n                values.append((8,16,32)[x%3])\n                x//=3\n            values=tuple(values)
            current=0
            for value in values:
                current=max(current,value)
                if current: current-=owner
            expected=max(max(0,x-owner) for x in values)
            rows.append(dict(owner=owner,regions=list(values),source=current,expected=expected,delta=expected-current))
assert rows==e["cases"]
assert all(x["delta"]==0 for x in rows if x["owner"]==0)
assert any(x["delta"]>0 for x in rows if x["owner"]==4)
print(f"PASS {len(rows)}/{len(rows)} synthetic largest-free aggregation cases")
for x in e["sum_cases"]:
    assert x["raw_sum"]-x["source_subtotal"]==x["delta"]==x["regions"]*4
print(f"PASS {len(e['sum_cases'])}/{len(e['sum_cases'])} summed-metric accounting cases")
