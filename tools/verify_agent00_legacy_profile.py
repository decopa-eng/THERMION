#!/usr/bin/env python3
"""Selected legacy profile branch anchors and independent arithmetic examples."""
import argparse, hashlib, json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/drying-legacy-profile-evidence.json").read_text())
    assert e["source_commit"]==m["source_commit"]
    count=0
    for x in e["images"]:
        row=next(y for y in m["images"] if y["version"]==x["version"])
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"]
        segs=list(segments(data))
        def get(a,n):
            a=int(a,16) if isinstance(a,str) else a
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return c[o:o+n]
        def read(a,n=4): return int.from_bytes(get(a,n),"little")
        def literal(a,rd):
            h=read(a,2)
            if h&3!=3:
                assert h&3==1 and h>>13==2 and (h>>7&31)==rd
                return sx((h>>2&31)|((h>>12&1)<<5),6)
            w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
            return sx(w>>20,12)
        def branch(a,fn,target):
            w=read(a)
            j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==15 and (w>>20&31)==14 and int(a,16)+sx(j,13)==int(target,16)
        def mem(a,store,off,fn,reg,base):
            w=read(a)
            if (w>>15&31)!=base: return False
            if store: return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
            return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
        def edge(a):
            a=int(a,16) if isinstance(a,str) else a
            h=read(a,2)
            if h&3!=3:
                assert h&3==1 and h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((a+sx(j,12))&0xffffffff)
            w=read(a); assert w&127==0x6f
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        u,w=read(x["key_lui"]),read(x["key_addi"])
        a,b=x["profiles"]; c=x["custom"]
        checks={
          "field_dispatch":u&127==0x37 and (u>>7&31)==11 and w&127==0x13 and (w>>12&7)==0 and (w>>7&31)==(w>>15&31)==11 and ((u&0xfffff000)+sx(w>>20,12))==int(x["key_address"],16) and get(x["key_address"],len(x["key"])+1)==x["key"].encode()+b"\0" and [literal(z,14) for z in x["ordinal_literals"]]==[1,2,3] and all(branch(z,fn,d) for z,fn,d in zip(x["branches"],[0,0,1],[a["entry"],b["entry"],x["join"]])),
          "preset_literals":all(literal(z["entry"],14)==z["temperature_like"] and mem(int(z["entry"],16)+4,True,x["temp_gp_offset"],2,14,3) and literal(int(z["entry"],16)+8,14)==12 and mem(int(z["entry"],16)+10,True,x["hours_gp_offset"],2,14,3) for z in (a,b)) and int(a["entry"],16)+14==int(x["join"],16) and edge(int(b["entry"],16)+14)==x["join"],
          "custom_fields":mem(c["temperature_load"],False,c["record_temp_offset"],4,13,15) and mem(c["hours_load"],False,c["record_hours_offset"],4,14,15) and mem(c["temperature_store"],True,x["temp_gp_offset"],2,13,3) and mem(c["hours_store"],True,x["hours_gp_offset"],2,14,3) and edge(c["join"])==x["join"],
          "duration_ownership":mem(x["join"],False,x["hours_gp_offset"],2,10,3) and all(edge(z)==x["hours_target"] for z in (x["hours_call"],x["duration_edit_call"],x["restore_call"]))
        }
        for k,v in checks.items():
            assert v,(x["version"],k)
            count+=1
        print("PASS",x["version"],"four profile groups")
    assert count==20
    for s in e["schedules"]:
        now=base=credited=0
        for i in range(s["samples"]):
            now+=s["pattern_us"][i%len(s["pattern_us"])]
            elapsed=now-base
            if elapsed>=1000000:
                credited+=elapsed//1000000
                base=now
        ref=now//1000000
        assert (now,credited,ref,ref-credited)==(s["elapsed_us"],s["rebased_seconds"],s["reference_seconds"],s["deficit_seconds"])
        assert 0<=credited<=ref
    print("PASS 20/20 legacy material profile groups")
    print("PASS 5/5 synthetic drying time accounting examples")
if __name__=="__main__":
    main()
