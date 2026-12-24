#!/usr/bin/env python3
"""Abstract ownership witness, not SDK code, allocator or runtime simulation."""
import itertools
import json
from pathlib import Path

def main():
    rows=[]
    for key,node,value in itertools.product(
        ("ready","not_published","allocation_failed"),
        ("allocated","allocation_failed"),
        ("existing","new_success","head_alloc_failed","entry_alloc_failed"),
    ):
        allocated=node=="allocated"
        publication=allocated and key=="ready" and value in ("existing","new_success")
        unowned=int(allocated and not publication)
        rows.append(dict(key=key,node=node,value=value,publication=publication,
                         reported_status=0 if allocated else -1,unowned_node=unowned,
                         checked_model_status=0 if publication else -1,
                         checked_model_released=unowned))
    data=json.loads((Path(__file__).resolve().parents[1]/"research/task-tls-first-use-evidence.json").read_text())
    assert rows==data["cases"]
    assert len(rows)==24
    assert sum(r["publication"] for r in rows)==2
    assert sum(r["unowned_node"] for r in rows)==10
    assert sum(r["unowned_node"]-r["checked_model_released"] for r in rows)==0
    print("PASS 24/24 abstract first-use ownership combinations")
if __name__=="__main__":
    main()
