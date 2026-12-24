#!/usr/bin/env python3
"""Replay selected GPIO request mirror anchors; never execute firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("gpio-request-mirror-evidence.json");m=load("manifest.json");prior=load("thermal-control-evidence.json");driver=load("gpio-driver-service-evidence.json")
    assert m["source_commit"]==e["source_commit"]==prior["upstream"]==driver["source_commit"]
    count=0
    for x in e["legacy"]+[e["new04"]]:
        v=x["version"];r=next(y for y in m["images"] if y["version"]==v);q=next(y for y in prior["images"] if y["version"]==v)
        data=(a.official_root/r["path"]).read_bytes();assert hashlib.sha256(data).hexdigest()==r["sha256"]
        ss=list(segments(data))
        def rd(z,n=4):
            z=int(z,16) if isinstance(z,str) else z
            c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
            return int.from_bytes(c[o:o+n],"little")
        def edge(z):
            z=int(z,16) if isinstance(z,str) else z;h=rd(z,2)
            if h&3!=3:
                assert h&3==1 and h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((z+sx(j,12))&0xffffffff)
            w=rd(z)
            if w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                return hex((z+sx(j,21))&0xffffffff)
            u=rd(z-4);assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
            return hex((z-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
        def mem(z,store,r,b,o):
            w=rd(z)
            if (w>>15&31)!=b:return False
            if store:return w&127==0x23 and (w>>12&7)==0 and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
            return w&127==3 and (w>>12&7)==4 and (w>>7&31)==r and sx(w>>20,12)==o
        def lui(z,r):
            w=rd(z);return w&127==0x37 and (w>>7&31)==r and w&0xfffff000==int(x["page"],16)
        def br(z,f,r,s,t):
            w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
        def cb(z,f,r,t):
            h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
        def li(z,r,val):
            h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==val
        targets=[]
        for z in x["paths"]:
            rr=next(y for y in q["requests"] if y["gpio"]==z["gpio"])
            assert int(x["page"],16)+z["request_offset"]==int(rr["ram"],16) and z["request_read"]==rr["irq_read"]
            if v!="04.00.00.02":
                assert lui(int(z["cache_read"],16)-4,15) and mem(z["cache_read"],False,15,15,z["cache_offset"])
                assert lui(int(z["request_read"],16)-4,14) and mem(z["request_read"],False,10,14,z["request_offset"])
                assert br(z["branch"],1,15,10,hex(int(z["call"],16)-4)) and edge(z["call"])==z["wrapper"]
                assert lui(int(z["reload"],16)-4,15) and mem(z["reload"],False,14,15,z["request_offset"])
                assert lui(int(z["cache_store"],16)-4,15) and mem(z["cache_store"],True,14,15,z["cache_offset"]) and edge(z["rejoin"])==z["rejoin_target"]
                assert rd(int(z["wrapper"],16)+4,2)==0x85aa and li(z["wrapper_pin"],10,z["gpio"])
                targets.append(edge(z["wrapper_level_call"]))
            else:
                assert mem(z["request_read"],False,11,9,z["request_offset"]) and mem(z["cache_read"],False,15,8,z["private_cache_offset"])
                assert br(z["compare"],0,15,11,z["skip"]) and li(z["pin_literal"],10,z["gpio"]) and edge(z["call"])==x["driver"]==driver["level"]["entry"]
                assert int(z["reload"],16)==int(z["call"],16)+4 and mem(z["reload"],False,15,9,z["request_offset"])
                assert lui(int(z["public_store"],16)-4,14) and mem(z["public_store"],True,15,14,z["public_mirror_offset"]) and mem(z["cache_store"],True,15,8,z["private_cache_offset"])
            count+=1
            print("PASS",v,"GPIO",z["gpio"],"request mirror")
        if targets:assert len(set(targets))==1
        if v=="04.00.00.02":
            k=x["idle"]
            assert all(lui(int(z,16)-4,15) and mem(z,False,r,15,o) for z,r,o in zip(k["reads"],[15,15,15,10],k["offsets"]))
            assert li(k["zero_literal"],10,0) and all(cb(z,7,15,k["mask"]) for z in k["nonzero_branches"])
            w=rd(k["invert"]);assert w&127==0x13 and (w>>12&7)==4 and (w>>7&31)==(w>>15&31)==10 and sx(w>>20,12)==1 and rd(k["mask"],2)==0x8905 and rd(k["return"],2)==0x8082
            count+=1
            k=x["init"];assert all(edge(z)==x["driver"] for z in k["calls"]) and all(cb(z,7,10,"0x42015202") for z in k["branches"])
            assert all(lui(int(z,16)-4,15) and mem(z,True,0,15,o) for z,o in zip(k["public_clears"],[-383,-382]))
            count+=1
    assert count==14
    print("PASS 14/14 GPIO request mirror and idle groups")
if __name__=="__main__":main()
