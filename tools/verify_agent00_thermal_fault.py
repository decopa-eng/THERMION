#!/usr/bin/env python3
"""Host-only selected fault-routing anchor checks; no vendor execution."""
import argparse
import hashlib
import json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT = Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/thermal-fault-routing-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"]
    assert row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def read(site,n):
        a=int(site,16) if isinstance(site,str) else site
        code,off=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(code[off:off+n],"little")
    def sx(v,n):
        return v-(1<<n) if v&(1<<(n-1)) else v
    def edge(site):
        a=int(site,16); h=read(a,2)
        if h&3!=3:
            assert h&3==1
            if h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((a+sx(j,12))&0xffffffff)
            assert h>>13 in (6,7)
            j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return hex(a+sx(j,9))
        w=read(a,4)
        if w&127==0x6f:
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        if w&127==0x63:
            j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return hex(a+sx(j,13))
        prev=read(a-4,4)
        assert w&127==0x67 and prev&127==0x17 and (prev>>7&31)==(w>>15&31)
        return hex((a-4+(prev&0xfffff000)+sx(w>>20,12))&0xfffffffe)
    def sb(site,offset,zero=False):
        w=read(site,4)
        return w&127==0x23 and (w>>12&7)==0 and sx((w>>25<<5)|(w>>7&31),12)==offset and (not zero or (w>>20&31)==0)
    def lb(site,offset):
        w=read(site,4)
        return w&127==3 and (w>>12&7)==4 and sx(w>>20,12)==offset
    f,mo,no,s=e["fault"],e["mode"],e["notification"],e["supervision"]
    checks={
      "sensor_status":all(lb(a,o) for a,o in zip(f["status_reads"],(3,2))),
      "sensor_fault_branches":edge(f["first_branch"])==f["first_branch_target"] and edge(f["second_branch"])==f["second_branch_target"],
      "sensor_fault_calls":edge(f["disable_call"])==mo["disable_entry"] and all(edge(a)==b for a,b in zip(f["notification_calls"],f["notification_targets"])),
      "selected_request_clear":sb(f["direct_clear_nonzero_selector"][0],-381) and sb(f["direct_clear_nonzero_selector"][1],-380,True) and edge(f["zero_selector_transfer"])==f["zero_selector_target"],
      "mode_enable_gate":edge(mo["enable_read_call"])==mo["enable_read_target"] and edge(mo["enabled_gate"])==mo["enabled_gate_target"] and edge(mo["setter_tail"])==mo["setter"],
      "mode_admission_reads":all(lb(a,o) for a,o in zip(mo["inhibit_reads"],(-768,-766,-767))),
      "mode_event":edge(mo["event_wake"])==mo["event_wake_target"] and edge(mo["event_set_tail"])==mo["event_set_target"],
      "notification_edges":all(edge(x["tail"])==no["wrapper"] for x in no["paths"]) and edge(no["or_tail"])==no["or_helper"],
      "notification_or":(read(0x4038ec42,4)&127)==0x33 and (read(0x4038ec42,4)>>12&7)==6,
      "supervision_clear":all(sb(a,o,True) for a,o in zip(s["clear_pair"],(-381,-380))) and edge(s["disable_call"])==mo["disable_entry"],
      "observation_clear":all(sb(a,o,True) for a,o in zip(s["bridge_observation_clear_pair"],(-380,-381))) and edge(s["bridge_disable_call"])==mo["disable_entry"],
      "supervision_notifications":all(edge(a)==b for a,b in zip(s["notification_calls"],s["notification_targets"])) and all(edge(a)==b for a,b in zip(s["bridge_notification_calls"],s["notification_targets"])),
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} static fault-routing anchors")
if __name__=="__main__":
    main()
