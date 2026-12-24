#!/usr/bin/env python3
"""Verify selected restart and output admission anchors without executing firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("restart-output-admission-evidence.json");m=load("manifest.json");g=load("gpio-request-mirror-evidence.json");n=load("nvs-schema-deferred-write-evidence.json")
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"]==g["source_commit"]==n["source_commit"] and e["blob"]==r["git_blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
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
    def mem(z,store,f,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b:return False
        if store:return w&127==0x23 and (w>>12&7)==f and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>12&7)==f and (w>>7&31)==r and sx(w>>20,12)==o
    def lui(z,r,v):
        w=rd(z);return w&127==0x37 and (w>>7&31)==r and w&0xfffff000==v
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def br(z,f,r,s,t):
        w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
    edges={}
    for base,c in ss:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):continue
        i=0;prev=None
        while i+2<=len(c):
            ip=base+i;h=int.from_bytes(c[i:i+2],"little");n0=4 if h&3==3 else 2
            if i+n0>len(c):break
            w=int.from_bytes(c[i:i+n0],"little");t=None
            if n0==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1);t=ip+sx(j,21)
            elif n0==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n0==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5);t=ip+sx(j,12)
            if t is not None:edges[hex(ip)]=hex(t&0xffffffff)
            prev=(ip,w,n0);i+=n0
    x=e["restart"];u=e["app"];s=e["status"]
    checks={
    "restart_provenance":x["setter"]==n["setter"]["entry"] and x["store"]==n["setter"]["busy_byte_store"] and lui("0x4200a2a0",15,0x3fc9e000) and mem(x["read"],False,4,10,15,-704) and imm(x["setter"],7,15,10,x["mask"]) and cb(x["mask_branch"],6,15,"0x4200a3e6") and li(x["literal"],14,1) and mem(x["store"],True,0,14,15,-704),
    "restart_inventory":sorted(k for k,v in edges.items() if v==x["getter"])==x["callers"],
    "output_guard":edges[u["bridge"]]=="0x4201528e" and all(mem(z,False,4,15,b,o) for z,b,o in zip(u["guard_reads"],[20,21,15],[-768,-766,-767])) and all(cb(z,7,15,u["zero"]) for z in u["guard_branches"]) and edges[u["enable_call"]]=="0x42008c1c" and cb(u["enable_branch"],6,10,u["zero"]) and li(u["zero"],11,0),
    "output_intent":li(u["pin"],10,21) and mem(u["intent_store"],True,2,11,23,-816) and edges[u["level_call"]]==u["level_wrapper"] and edges[u["level_wrapper"]]==u["driver"] and mem(u["post_read"],False,2,15,23,-816) and br(u["compare"],0,27,15,"0x420091fc") and li(u["change_literal"],15,1) and mem(u["change_store"],True,0,15,22,-795),
    "progress_order":edges[u["time_call"]]=="0x40381710" and edges[u["divide_call"]]=="0x400008ac" and imm("0x42009204",0,12,0,1000) and mem(u["time_store"],True,2,10,15,-784) and int(u["intent_store"],16)<int(u["level_call"],16)<int(u["time_store"],16) and -816 not in g["new04"]["idle"]["offsets"],
    "app_gates":edges[u["restart_gate"]]==edges[u["latch_gate"]]==x["getter"] and cb(u["restart_branch"],7,10,"0x420092a6") and br(u["latch_branch"],1,10,0,"0x4200902a") and edges[u["ready_call"]]=="0x42008ade" and cb(u["ready_branch"],6,10,"0x420092a6") and mem(u["ack_store"],True,0,14,15,-767),
    "status_gates":mem(s["available_read"],False,4,15,8,-466) and cb(s["available_branch"],6,15,"0x4201020e") and edges[s["restart_call"]]==edges[s["restart_recall"]]==x["getter"] and cb(s["restart_branch"],7,10,"0x42010218") and mem(s["available_reread"],False,4,15,8,-466) and cb(s["available_recheck"],6,15,"0x420101f8") and cb(s["restart_recheck"],7,10,"0x420101f8") and edges[s["ack_call"]]=="0x42008acc" and cb(s["ack_branch"],6,10,"0x420101f8") and edges[s["ready_call"]]=="0x42008ade" and cb(s["ready_branch"],7,10,"0x42010174"),
    "status_labels":all(lui(z["upper"],15,0x3c0f5000) and imm(z["lower"],0,15,15,z["offset"]) and get(z["address"],len(z["name"])+1)==z["name"].encode()+b"\0" for z in s["labels"])
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    assert len(checks)==8
    print("PASS 8/8 restart and output admission groups")
if __name__=="__main__":main()
