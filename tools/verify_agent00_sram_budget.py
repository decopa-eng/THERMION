#!/usr/bin/env python3
"""Verify six-image static reservation tables and budget arithmetic without execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def load(n):return json.loads((ROOT/"research"/n).read_text())
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("static-sram-budget-cross-version-evidence.json");m=load("manifest.json");s=load("sram-cache-boundary-evidence.json");b=load("startup-request-initialization-evidence.json")
    assert e["source_commit"]==m["source_commit"]==s["source_commit"]==b["source_commit"]
    count=0
    for x in e["images"]:
        v=x["version"];r=next(y for y in m["images"] if y["version"]==v);q=next(y for y in s["images"] if y["version"]==v);z=next(y for y in b["images"] if y["version"]==v)
        data=(a.official_root/r["path"]).read_bytes();assert hashlib.sha256(data).hexdigest()==r["sha256"]
        ss=list(segments(data))
        def rd(addr):
            addr=int(addr,16) if isinstance(addr,str) else addr
            c,o=next((c,addr-base) for base,c in ss if base<=addr and addr+4<=base+len(c))
            return int.from_bytes(c[o:o+4],"little")
        def mat(pair):
            u,w=map(rd,pair);assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31)
            return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
        def edge(addr):
            a=int(addr,16);w=rd(a);u=rd(a-4)
            assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
            return (a-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe
        t=int(x["table"],16);end=int(x["table_end"],16)
        rr=[tuple(int(y,16) for y in p) for p in x["ranges"]]
        assert end-t==32 and [rd(t+4*i) for i in range(8)]==[j for pair in rr for j in pair]
        assert mat(x["count_start"])==mat(x["copy_start"])==t and mat(x["count_end"])==end
        assert edge(x["copy_call"])==0x40000358
        count+=1
        (i0,i1),(d0,d1)=rr[2:];bs,be=int(z["bss_start"],16),int(z["bss_end_exclusive"],16)
        ia,ib=map(lambda y:int(y,16),q["file_iram_alias"]);da,db=map(lambda y:int(y,16),q["file_dram"])
        assert i0<=ia<=ib<=i1==d0<=da<=db<=bs<=be<=d1
        assert x["file_iram"]==ib-ia==q["file_iram_bytes"] and x["file_dram"]==db-da==q["file_dram_bytes"] and x["bss"]==be-bs==z["bytes"]
        assert x["tail_after_bss"]==d1-be and x["static_sram_reserved"]==d1-i0 and x["file_plus_bss"]==x["file_iram"]+x["file_dram"]+x["bss"] and x["extra_reserved"]==x["static_sram_reserved"]-x["file_plus_bss"]
        assert x["sram_remainder_before_rom"]==393216-x["static_sram_reserved"] and x["rtc_remainder_before_runtime"]==8192-sum(j-i for i,j in rr[:2])
        count+=1
        print("PASS",v,"selected reservation and interval groups")
    assert count==12
    print("PASS 12/12 static SRAM reservation groups")
if __name__=="__main__":main()
