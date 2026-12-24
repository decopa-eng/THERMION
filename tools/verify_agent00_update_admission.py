#!/usr/bin/env python3
"""Verify selected static update admission lifetime anchors, no vendor execution."""
import argparse
import hashlib
import json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/update-admission-lifetime-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"]
    assert row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def read(site,n):
        a=int(site,16) if isinstance(site,str) else site
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def sx(v,n):
        return v-(1<<n) if v&(1<<(n-1)) else v
    def load(site,off,kind):
        w=read(site,4)
        return w&127==3 and (w>>12&7)==kind and sx(w>>20,12)==off
    def store(site,off,kind,zero=False):
        w=read(site,4)
        return w&127==0x23 and (w>>12&7)==kind and sx((w>>25<<5)|(w>>7&31),12)==off and (not zero or (w>>20&31)==0)
    def edge(site):
        a=int(site,16); h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13 in (6,7)
            j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return hex(a+sx(j,9))
        w=read(a,4)
        if w&127==0x6f:
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        prev=read(a-4,4)
        assert w&127==0x67 and prev&127==0x17 and (prev>>7&31)==(w>>15&31)
        return hex((a-4+(prev&0xfffff000)+sx(w>>20,12))&0xfffffffe)
    a,b,g=e["admission"],e["busy"],e["guard"]
    checks={
      "admission_guards":all(load(x,o,4) for x,o in zip(a["guard_reads"],a["guard_offsets"])),
      "admission_count":load(a["count_load"],-788,2) and store(a["count_store"],-788,2),
      "other_admission":edge(a["other_busy_call"])==a["other_busy_target"] and store(a["other_store"],-788,2),
      "release":load(a["release_load"],-788,2) and edge(a["release_zero_branch"])==a["release_zero_target"] and store(a["release_store"],-788,2),
      "direct_admission":all(edge(x)==a["entry"] for x in a["direct_callers"]),
      "busy_mask":load(b["word_load"],-772,2) and store(b["word_store"],-772,2),
      "generation":load(b["generation_load"],-776,2) and store(b["generation_store"],-776,2),
      "busy_callers":all(edge(x)==b["entry"] for x in b["direct_callers"]),
      "guard_wake":edge(g["primary_tail"])==g["wake"] and edge(g["secondary_tail"])==g["wake"],
      "guard_clear":store(g["ack_clear"],-767,0,True) and store(g["latched_clear"],-768,0,True),
      "ack_gate":load(g["ack_count_read"],-788,2) and edge(g["readiness_call"])==g["readiness_target"] and store(g["ack_set"],-767,0),
      "mode_clear":store(g["mode_flag_halfword_clear"],4,1,True) and store(g["mode_flag_byte_clear"],6,0,True) and edge(g["dirty_call"])==g["dirty_target"],
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} static update admission anchors")
if __name__=="__main__":
    main()
