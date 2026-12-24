#!/usr/bin/env python3
"""Verify selected heap telemetry structure and transfer anchors; no execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def load(n):return json.loads((ROOT/"research"/n).read_text())
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("heap-telemetry-largest-fit-evidence.json");m=load("manifest.json");prior=load("heap-tlsf-resource-evidence.json")
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"]==prior["source_commit"] and e["blob"]==r["git_blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
    ss=list(segments(data))
    def rd(z,n=4):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def imm(z,f,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==f and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    def li(z,r,v):
        h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def mem(z,store,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b or (w>>12&7)!=2:return False
        if store:return w&127==0x23 and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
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
            ip=base+i;h=int.from_bytes(c[i:i+2],"little");n=4 if h&3==3 else 2
            if i+n>len(c):break
            w=int.from_bytes(c[i:i+n],"little");t=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1);t=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5);t=ip+sx(j,12)
            if t is not None:edges[hex(ip)]=hex(t&0xffffffff)
            prev=(ip,w,n);i+=n
    x,f,g,u,c=[e[k] for k in ("match","free","aggregate","multi","callback")]
    checks={
      "capability_match":cw(x["handle"],False,15,10,28) and cb(x["null_branch"],6,15,x["null_result"]) and all(cw(z,False,r,10,o) for z,r,o in zip(x["caps_reads"],[14,15,14],[4,0,8])) and rd(x["combine"])==0x00e7e533 and imm(x["result"],3,10,10,1) and li(x["null_result"],10,0),
      "free_aggregation":mem(f["head"],False,8,15,-1164) and li(f["initial"],9,0) and edges[f["match_call"]]==x["entry"] and cb(f["match_branch"],6,10,f["next"]) and cw(f["handle"],False,10,8,28) and edges[f["read_call"]]==f["read_target"] and rd(f["sum"],2)==0x94aa and cw(f["next"],False,8,8,32) and edges[f["loop"]]=="0x420019de" and cb(f["null_branch"],6,10,f["null_result"]) and cw(f["field_read"],False,10,10,4) and li(f["null_result"],10,0),
      "free_caller_inventory":sorted(k for k,v in edges.items() if v==f["entry"])==f["direct_callers"],
      "info_aggregation":li(g["size"],12,28) and li(g["zero"],11,0) and edges[g["clear"]]=="0x40000354" and mem(g["head"],False,9,15,-1164) and edges[g["match_call"]]==x["entry"] and cb(g["match_branch"],6,10,g["next"]) and cw(g["handle"],False,10,9,28) and edges[g["info_call"]]==g["info_target"] and br(g["max_branch"],7,15,14,"0x42001a5c") and cw(g["max_store"],True,15,8,8) and all(cw(z,True,15,8,o) for z,o in zip(g["sum_stores"],g["sum_offsets"])) and cw(g["next"],False,9,9,32) and edges[g["loop"]]=="0x42001a24",
      "largest_wrapper":edges[g["largest_call"]]==g["entry"] and rd(g["largest_read"],2)==0x4532 and sorted(k for k,v in edges.items() if v==g["largest_entry"])==g["largest_direct_callers"],
      "per_region_walk":li(u["size"],12,28) and edges[u["clear"]]=="0x40000354" and cb(u["null_branch"],6,8,"0x420e86a8") and edges[u["lock"]]==prior["multi_heap"]["lock_target"] and edges[u["pool"]]=="0x4038d870" and rd(u["callback_upper"])&0xfffff000==0x420e8000 and imm(u["callback_lower"],0,11,11,1404) and edges[u["walk"]]==u["walk_target"] and edges[u["unlock"]]==prior["multi_heap"]["unlock_target"],
      "callback_counts":cb(c["used_branch"],6,12,c["free_read"]) and cw(c["allocated_read"],False,15,13,16) and cw(c["allocated_store"],True,15,13,16) and cw(c["total_read"],False,15,13,24) and cw(c["total_store"],True,15,13,24) and cw(c["free_read"],False,15,13,20) and cw(c["free_store"],True,15,13,20) and cw(c["largest_read"],False,15,13,8) and br(c["largest_compare"],7,15,11,c["total_read"]) and cw(c["largest_store"],True,11,13,8),
      "per_region_fields":mem(u["allocated_blocks_read"],False,19,9,16) and edges[u["overhead"]]==prior["multi_heap"]["overhead_target"] and mem(u["pool_size_read"],False,18,8,12) and edges[u["allocator_size"]]=="0x4038e7b8" and cw(u["free_read"],False,15,8,4) and cw(u["minimum_read"],False,14,8,8) and cw(u["largest_read"],False,11,9,8) and mem(u["allocated_store"],True,18,9,4) and cw(u["minimum_store"],True,14,9,12) and cw(u["free_store"],True,15,9,0) and edges[u["fit_call"]]==u["fit_target"] and cw(u["largest_store"],True,10,9,8)
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    assert len(checks)==8
    print("PASS 8/8 heap telemetry largest fit groups")
if __name__=="__main__":main()
