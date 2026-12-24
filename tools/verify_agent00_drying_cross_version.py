#!/usr/bin/env python3
"""Verify selected cross-version drying anchors; no firmware execution."""
import argparse,hashlib,json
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
    e=json.loads((ROOT/"research/drying-cross-version-evidence.json").read_text())
    assert e["source_commit"]==m["source_commit"]
    def load(version):
        row=next(x for x in m["images"] if x["version"]==version)
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"]
        return list(segments(data))
    def read(a,n=4):
        a=int(a,16) if isinstance(a,str) else a
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def edge(a):
        a=int(a,16); h=read(a,2)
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
    def material(l,a):
        h=read(l,2); w=read(a)
        if h&3==3:
            u=read(l); assert u&127==0x37
            upper=u&0xfffff000; rd=u>>7&31
        else:
            assert h&3==1 and h>>13==3
            upper=sx((h>>2&31)|((h>>12&1)<<5),6)<<12; rd=h>>7&31
        assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==rd and (w>>7&31)==rd
        return (upper+sx(w>>20,12))&0xffffffff
    def mem(a,store,off,fn,reg):
        w=read(a)
        if store: return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
        return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
    def op(a,fn,funct,rd,rs,rt):
        w=read(a); return w&127==0x33 and (w>>12&7)==fn and w>>25==funct and (w>>7&31)==rd and (w>>15&31)==rs and (w>>20&31)==rt
    def branch(a,fn,rs,rt):
        w=read(a); return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==rs and (w>>20&31)==rt
    def literal(a,rd):
        h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
        return sx(w>>20,12)
    count=0
    for x in e["images"]:
        segs=load(x["version"]); o=x["offset"]
        checks={
          "hours_and_baseline":material(x["hours_entry"],x["hours_low"])==3600 and op(x["hours_multiply"],0,1,10,10,15) and mem(x["hours_store"],True,o+12,2,10) and mem(x["remaining_getter_load"],False,o+12,2,10) and all(mem(a,True,off,2,r) for a,off,r in zip(x["baseline_setter_stores"],[o,o+4],[10,11])),
          "elapsed_gate":edge(x["timer_call"])==x["timer_target"] and all(mem(a,False,off,2,r) for a,off,r in zip(x["baseline_reads"],[o,o+4],[18,8])) and all(op(a,*r) for a,r in zip(x["elapsed_subtractions"],[(0,32,18,10,18),(3,0,15,10,18),(0,32,8,11,8)])) and material(x["threshold_upper"],x["threshold_lower"])==999999 and branch(x["threshold_branch"],7,15,18) and material(x["division_upper"],x["division_lower"])==1000000 and edge(x["division_call"])==e["division_target"],
          "decrement_rebase":mem(x["remaining_load"],False,o+12,2,15) and op(x["remaining_sub"],0,32,10,15,10) and mem(x["remaining_store"],True,o+12,2,10) and all(mem(a,True,off,2,r) for a,off,r in zip(x["rebase_stores"],[o,o+4],[9,19])),
          "terminal_disabled":branch(x["positive_branch"],4,0,10) and mem(x["clamp"],True,o+12,2,0) and mem(x["clear_active"],True,o+16,0,0) and literal(x["level_zero_literal"],11)==0 and edge(x["level_call"])==x["level_target"] and mem(x["clear_enable"],True,o+8,0,0) and edge(x["dirty_call"])==x["dirty_target"] and mem(x["disabled_reload"],True,o+12,2,15) and mem(x["disabled_clear_active"],True,o+16,0,0)
        }
        for k,v in checks.items():
            assert v,(x["version"],k)
            count+=1
        print("PASS",x["version"],"four drying groups")
    assert count==20
    q=e["profiles"]["legacy104"];segs=load(q["version"])
    assert literal(q["temperature_literal"],14)==q["temperature"] and literal(q["hours_literal"],14)==q["hours"] and edge(q["hours_call"])==q["hours_target"]
    q=e["profiles"]["new04"];segs=load(q["version"])
    assert [literal(a,15) for a in q["temperature_literals"]]==q["temperatures"] and literal(q["hours_literal"],10)==q["hours"] and edge(q["hours_transfer"])==q["hours_target"]
    print("PASS 20/20 legacy drying anchor groups")
    print("PASS 2/2 selected drying profile groups")
if __name__=="__main__":
    main()
