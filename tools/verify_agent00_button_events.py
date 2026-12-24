#!/usr/bin/env python3
"""Read-only selected button event lifetime anchor checks."""
import argparse
import hashlib
import json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):
    return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/button-event-lifetime-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"] and row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def read(site,n=4):
        a=int(site,16) if isinstance(site,str) else site
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def edge(site):
        a=int(site,16); h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13 in (1,5)
            j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
            return hex((a+sx(j,12))&0xffffffff)
        w=read(a)
        if w&127==0x6f:
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        u=read(a-4)
        assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
        return hex((a-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
    def address(l,a):
        u,w=read(l),read(a)
        assert u&127==0x37 and w&127==0x13 and (u>>7&31)==(w>>15&31)
        return hex(((u&0xfffff000)+sx(w>>20,12))&0xffffffff)
    def imm(site):
        w=read(site)
        assert w&127==0x13 and (w>>12&7)==0
        return sx(w>>20,12)
    def cli(site):
        h=read(site,2)
        assert h&3==1 and h>>13==2
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    def upper(site):
        h=read(site,2)
        if h&3!=3:
            assert h&3==1 and h>>13==3 and (h>>7&31)!=2
            return sx((h>>2&31)|((h>>12&1)<<5),6)<<12
        w=read(site)
        assert w&127==0x37
        return w&0xfffff000
    def store(site,off,kind):
        w=read(site)
        return w&127==0x23 and (w>>12&7)==kind and sx((w>>25<<5)|(w>>7&31),12)==off
    def load(site,off,kind):
        w=read(site)
        return w&127==3 and (w>>12&7)==kind and sx(w>>20,12)==off
    t,b,v,d=[e[k] for k in ("timer","timebase","events","dispatch")]
    prev=json.loads((ROOT/"research/update-admission-lifetime-evidence.json").read_text())
    checks={
      "timer_create_start":edge(t["create_call"])==t["create_target"] and edge(t["start_call"])==t["start_target"] and imm(t["period_literal"])==t["period_us"],
      "callback_chain":address(t["callback_lui"],t["callback_addi"])==t["callback"] and address(t["update_lui"],t["update_addi"])==t["update"] and edge(t["list_transfer"])==t["list_target"] and read(t["list_indirect_call"],2)==0x9482,
      "list_and_cleanup":edge(t["list_append_call"])==t["list_append_target"] and edge(t["delete_call"])==t["delete_target"] and cli("0x4201553c")==t["node_bytes"] and store(t["node_value_store"],0,2) and store(t["node_next_zero"],4,2),
      "millisecond_timebase":edge(b["time_call"])==b["time_target"] and edge(b["division_call"])==b["division_target"] and imm(b["divisor_literal"])==b["divisor"] and edge(b["sample_call"])==b["entry"],
      "sample_window":cli(b["window_literal"])==b["window_ms"] and edge(b["gpio_read"])==b["gpio_target"] and store(b["accumulator_clear"],8,2) and store(b["majority_result_store"],12,0),
      "event_fields":store(v["pending_store"],v["pending_offset"],1) and store(v["publish_store"],v["published_offset"],1) and load(v["read"],v["published_offset"],5) and store(v["clear"],v["published_offset"],1),
      "pending_literals":all(imm(x["site"])==x["value"] for x in v["events"][:3]) and upper("0x42014ef8")+imm(v["events"][3]["site"])==v["events"][3]["value"],
      "repeat_release_literals":upper("0x42014ee6")+imm("0x42014ee8")==v["hold_ms"] and [imm(a) for a in v["release_compare_literals"]]==v["release_candidate_ms"] and imm("0x42014f30")+imm("0x42014f34")==v["repeat_min_ms"],
      "generation_and_busy":edge(d["generation_read"])==d["generation_target"]==prev["busy"]["getter"] and edge(d["busy_predicate"])==d["busy_target"]==prev["busy"]["predicate"],
      "suppression_and_admission":all(edge(a)==b["gpio_target"] for a in d["raw_pin_reads"]) and edge(d["release_tick_read"])==edge(d["elapsed_tick_read"])==d["tick_target"] and imm(d["threshold_literal"])==d["threshold_ticks"] and edge(d["admit_call"])==prev["admission"]["other_entry"] and edge(d["release_call"])==prev["admission"]["release_entry"],
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} button event lifetime anchors")
if __name__=="__main__":
    main()
