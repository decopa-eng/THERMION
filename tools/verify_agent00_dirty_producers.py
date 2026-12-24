#!/usr/bin/env python3
"""Bounded dirty-producer replay; never execute primary images."""
import argparse,hashlib,json
from collections import Counter
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("legacy-dirty-producer-evidence.json");m=load("manifest.json");f=load("fault-work-gate-acceptance-evidence.json");d=load("drying-cross-version-evidence.json");r=load("legacy-fault-report-durability-evidence.json")
    assert all(z["source_commit"]==e["source_commit"] for z in (m,f,d,r))
    total=mode=groups=0
    for x in e["images"]:
        v=x["version"];row=next(z for z in m["images"] if z["version"]==v);q=next(z for z in f["legacy"] if z["version"]==v);y=next(z for z in d["images"] if z["version"]==v);rr=next(z for z in r["images"] if z["version"]==v)
        data=(a.official_root/row["path"]).read_bytes();assert hashlib.sha256(data).hexdigest()==row["sha256"]
        edges={};args={};words={}
        for base,c in segments(data):
            if not (base==0x42000020 or 0x40380000<=base<0x40400000):continue
            i=0;prev=None
            while i+2<=len(c):
                ip=base+i;h=int.from_bytes(c[i:i+2],"little");n=4 if h&3==3 else 2
                if i+n>len(c):break
                w=int.from_bytes(c[i:i+n],"little");t=None;val=None
                if n==4 and w&127==0x13 and (w>>7&31)==10 and (w>>15&31)==0 and (w>>12&7)==0:val=sx(w>>20,12)
                if n==2 and h&3==1 and h>>13==2 and (h>>7&31)==10:val=sx((h>>2&31)|((h>>12&1)<<5),6)
                if n==4 and w&127==0x6f:
                    j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1);t=ip+sx(j,21)
                elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                    t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
                elif n==2 and h&3==1 and h>>13 in (1,5):
                    j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5);t=ip+sx(j,12)
                if t is not None:edges[hex(ip)]=hex(t&0xffffffff);args[hex(ip)]=prev[3] if prev else None
                words[ip]=(w,n);prev=(ip,w,n,val);i+=n
        hits={k:args[k] for k,t in edges.items() if t==rr["dirty_setter"]}
        assert len(hits)==x["total"] and None not in hits and dict(Counter(str(z) for z in hits.values()))==x["histogram"]
        groups+=1
        assert {k:z for k,z in hits.items() if z&8}=={z["site"]:z["literal"] for z in x["mode_sites"]}
        groups+=1
        assert [edges[z] for z in q["flag_calls"]]==q["flag_helpers"] and all(z!=rr["dirty_setter"] for z in q["flag_helpers"])
        assert edges[y["dirty_call"]]==y["dirty_target"]==q["flag_helpers"][0] and edges[x["expiry_exit"]]==x["expiry_exit_target"] and int(x["expiry_exit"],16)==int(y["dirty_call"],16)+4
        groups+=1
        site=int(next(z["site"] for z in x["mode_sites"] if z["literal"]==8),16)
        u,n=words[site-10];w,n2=words[site-6]
        assert n==n2==4 and u&127==0x37 and (u>>7&31)==15 and (u&0xfffff000)==int(q["page"],16)
        assert w&127==0x23 and (w>>12&7)==0 and (w>>15&31)==15 and (w>>20&31)==10 and sx((w>>25<<5)|(w>>7&31),12)==q["offset"]
        groups+=1
        total+=len(hits);mode+=sum(bool(z&8) for z in hits.values())
        print("PASS",v,"four selected dirty producer groups")
    assert groups==20 and total==e["total_direct"]==158 and mode==e["total_mode_bit"]==65
    print("PASS 20/20 legacy dirty producer and attribution groups")
if __name__=="__main__":main()
