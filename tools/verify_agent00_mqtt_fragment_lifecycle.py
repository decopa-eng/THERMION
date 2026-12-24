#!/usr/bin/env python3
"""Verify selected primary fragment lifecycle anchors; no firmware execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("mqtt-fragment-lifecycle-evidence.json");m=load("manifest.json");prior=load("mqtt-event-projection-evidence.json")
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"]==prior["source_commit"] and r["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
    ss=list(segments(data))
    def get(z,n):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return c[o:o+n]
    def rd(z,n=4):return int.from_bytes(get(z,n),"little")
    def imm(z,f,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==f and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    def li(z,r,v):
        h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def lui(z,r,v):
        w=rd(z);return w&127==0x37 and (w>>7&31)==r and w&0xfffff000==v
    def mem(z,store,f,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b:return False
        if store:return w&127==0x23 and (w>>12&7)==f and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>12&7)==f and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def br(z,f,r,s,t):
        w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
    def ca(z,r,v):
        h=rd(z,2);return h&3==1 and h>>13==0 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def edge(z):
        z=int(z,16);h=rd(z,2)
        if h&3!=3:
            assert h&3==1 and h>>13 in (1,5)
            j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
            return hex((z+sx(j,12))&0xffffffff)
        w=rd(z);assert w&127==0x6f
        j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
        return hex((z+sx(j,21))&0xffffffff)
    checks={
        "reset_and_reject_tail":edge("0x4202234c")=="0x42022318" and edge("0x42022358")=="0x42022318" and edge("0x42022372")=="0x42021842" and (rd("0x42022372")>>7&31)==0,
        "direct_rejection":li("0x4202237a",10,2) and br("0x4202239c",1,10,20,"0x4202237a") and cb("0x420223ae",7,10,"0x4202237a") and cb("0x420223e0",6,15,"0x4202237a"),
        "active_and_total":mem("0x420223b2",True,0,15,8,420) and mem("0x420223b6",True,2,18,8,412) and mem("0x420223e2",False,2,15,10,412),
        "bounds_rejection":br("0x420223be",1,15,9,"0x42022356") and br("0x420223c2",6,18,9,"0x42022356") and br("0x420223ca",6,15,19,"0x42022356") and br("0x420223d2",1,19,0,"0x42022356"),
        "feed_result":edge("0x420223f6")=="0x42021ada" and li("0x420223fa",15,3) and br("0x420223fc",0,10,15,"0x42022356"),
        "completion":mem("0x42022402",True,2,9,8,416) and li("0x42022406",10,0) and br("0x42022408",1,9,18,"0x4202237c") and mem("0x4202240c",True,0,0,8,420) and edge("0x42022426")=="0x42022296" and (rd("0x42022426")>>7&31)==0
    }
    for k,v in checks.items():assert v,k
    print(f"PASS {len(checks)}/{len(checks)} MQTT fragment lifecycle groups")
    def pair(z):
        p=int(z,16);x=rd(z);y=rd(hex(p+4))
        assert x&127==23 and y&127==103 and (x>>7&31)==(y>>15&31)
        return hex((p+(x&0xfffff000)+sx(y>>20,12))&0xffffffff)
    def ret(z):return rd(z,2)==0x8082
    final={
        "reject_result":li("0x42021846",15,1) and mem("0x42021848",True,0,15,10,406) and imm("0x4202184c",0,12,0,64) and li("0x42021850",11,0) and pair("0x42021852")=="0x40000354" and li("0x4202185c",10,3) and ret("0x42021860"),
        "prior_reject":mem("0x42022296",False,4,15,10,406) and cb("0x4202229a",6,15,"0x420222aa") and li("0x4202229c",10,3) and ret("0x4202229e"),
        "conditional_finish":mem("0x420222b0",False,4,14,10,389) and li("0x420222b4",15,2) and br("0x420222b8",1,14,15,"0x420222de") and mem("0x420222bc",False,4,10,10,396) and edge("0x420222c0")=="0x42021ac4" and cb("0x420222c4",6,10,"0x420222de") and edge("0x420222ca")=="0x420218a6" and mem("0x420222ce",False,4,15,8,406) and cb("0x420222d2",7,15,"0x420222a0") and edge("0x420222d6")=="0x42021826" and mem("0x420222da",True,0,0,8,389),
        "structure_gate":mem("0x420222de",False,5,15,8,388) and cb("0x420222e2",7,15,"0x420222ea") and mem("0x420222e4",False,4,15,8,405) and cb("0x420222e8",7,15,"0x420222f6") and edge("0x420222f2")=="0x42021842",
        "final_publication":li("0x420222f6",15,1) and mem("0x420222f8",True,0,15,8,407) and mem("0x420222fc",False,4,15,8,408) and li("0x42022300",10,1) and cb("0x42022302",7,15,"0x420222a2"),
        "nonpublication":imm("0x42022304",0,12,0,64) and li("0x42022308",11,0) and pair("0x4202230c")=="0x40000354" and li("0x42022314",10,2)
    }
    for k,v in final.items():assert v,k
    print(f"PASS {len(final)}/{len(final)} MQTT finalization lifecycle groups")
if __name__=="__main__":
    main()
