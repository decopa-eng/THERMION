#!/usr/bin/env python3
"""Original synthetic ordering oracle; no device, vendor protocol or production code."""
import itertools
import json
from pathlib import Path
e=json.loads((Path(__file__).resolve().parents[1]/"research/auto-observation-order-evidence.json").read_text())
events={x["id"]:x for x in e["events"]}
keys=("actual","target")
for group in e["groups"]:
    counts={p:dict(mismatch_schedules=0,regression_schedules=0,first_mismatch=None) for p in ("arrival","global","field")}
    schedules=0
    for ids in itertools.permutations(group["events"]):
        schedules+=1
        order=[events[i] for i in ids]
        cut=next((i for i,x in enumerate(order) if "switch" in x),-1)
        epoch=2 if cut>=0 else 1
        relevant=[x for x in order[cut+1:] if x.get("epoch")==epoch]
        expected={k:max((x["seq"] for x in relevant if k in x["fields"]),default=0) for k in keys}
        for policy,stat in counts.items():
            live=1
            global_mark=0
            fields=dict.fromkeys(keys,0)
            regressed=False
            for x in order:
                if "switch" in x:
                    live=x["switch"]
                    global_mark=0
                    fields=dict.fromkeys(keys,0)
                    continue
                if x["epoch"]!=live:
                    continue
                if policy=="global" and x["seq"]<=global_mark:
                    continue
                for k in x["fields"]:
                    if policy=="field" and x["seq"]<=fields[k]:
                        continue
                    regressed |= x["seq"]<fields[k]
                    fields[k]=x["seq"]
                global_mark=max(global_mark,x["seq"])
            if fields!=expected:
                stat["mismatch_schedules"]+=1
                if stat["first_mismatch"] is None:
                    stat["first_mismatch"]=dict(order=list(ids),actual=fields,expected=expected)
            if regressed:
                stat["regression_schedules"]+=1
    assert schedules==group["schedules"]
    assert counts==group["results"],group["name"]
    assert not counts["field"]["mismatch_schedules"]
    assert not counts["field"]["regression_schedules"]
    print(f"PASS {schedules}/{schedules} {group['name']} abstract schedules (three policy evaluations each)")
