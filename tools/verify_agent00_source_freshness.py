#!/usr/bin/env python3
"""Verify selected primary source freshness anchors; no firmware execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("source-field-freshness-evidence.json");m=load("manifest.json");prior=load("mqtt-event-projection-evidence.json")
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
    x=e["marker"];d=e["data"];c=e["connected"];u=e["auto"];s=e["subscriptions"]
    checks={
    "parser_marker":lui(x["upper"],11,0x3c0f6000) and imm(x["lower"],0,11,11,-2000) and get(x["address"],12)==b"push_status\0" and edge(x["compare_call"])==x["compare_target"] and mem(x["store"],True,0,10,8,x["offset"]),
    "finalizer_marker":mem(x["final_read"],False,4,15,8,x["offset"]) and li(x["success_literal"],10,1) and cb(x["branch"],7,15,x["success_epilogue"]) and li(x["other_result"],10,2),
    "message_timestamp":edge(d["ingest"])=="0x42022326" and li(d["result_literal"],15,1) and br(d["result_branch"],1,10,15,"0x4200adfc") and edge(d["clock"])=="0x42007874" and lui(d["timestamp_upper"],15,0x3fc9e000) and mem(d["timestamp_store"],True,2,10,15,-688) and cw(d["mask_load"],False,13,15,48),
    "conditional_temperature":imm(d["actual_mask"],7,12,13,2) and cb(d["actual_branch"],6,12,"0x4200ae90") and mem(d["actual_store"],True,2,12,15,1140) and imm(d["target_mask"],7,12,13,4) and cb(d["target_branch"],6,12,"0x4200aea6") and mem(d["target_store"],True,2,12,15,1144),
    "target_marker":li(d["target_seen_literal"],11,1) and lui(d["target_seen_upper"],12,0x3fc9e000) and mem(d["target_seen_store"],True,0,11,12,-684),
    "mapped_state_marker":imm(d["state_mask_shift"],1,12,13,20) and br(d["state_mask_branch"],5,12,0,"0x4200af36") and li(d["state_range_literal"],13,5) and br(d["state_range_branch"],6,13,12,"0x4200af36") and mem(d["state_store"],True,2,13,15,1204) and li(d["state_seen_literal"],12,1) and lui(d["state_seen_upper"],13,0x3fc9e000) and mem(d["state_seen_store"],True,0,12,13,-683),
    "connected_invalidation":lui(c["target_clear_upper"],15,0x3fc9e000) and mem(c["target_clear"],True,0,0,15,-684) and lui(c["state_clear_upper"],15,0x3fc9e000) and mem(c["state_clear"],True,0,0,15,-683) and edge(c["parser_reset"])==prior["reset"]["wrapper"] and int(prior["reset"]["end_exclusive"],16)<int(prior["reset"]["published_record"],16),
    "auto_predicate":lui(u["upper"],14,0x3fc96000) and imm(u["lower"],0,14,14,-1320) and cw(u["state_load"],False,15,14,4) and mem(u["actual_load"],False,2,28,14,1140) and mem(u["target_load"],False,2,13,14,1144) and ca(u["state_sub"],15,-3) and imm(u["state_bool"],3,15,15,1) and mem(u["enable_load"],False,4,11,8,4) and cb(u["first_enable_gate"],6,11,"0x420090c4") and cb(u["first_state_gate"],6,15,"0x420090c4") and cb(u["second_enable_gate"],6,11,"0x420090d4") and cb(u["second_state_gate"],6,15,"0x420090d4") and br(u["second_target_compare"],5,13,16,"0x42009372") and cw(u["alternate_state_load"],False,15,14,4) and cw(u["alternate_target_load"],False,13,14,36) and ca(u["alternate_state_sub"],15,-3) and imm(u["alternate_state_bool"],3,15,15,1) and edge(u["alternate_join"])=="0x420090ae",
    "subscription_local_gate":cw(s["bambu_state_store"],True,8,15,4) and edge(s["bambu_request_tail"])=="0x4200ad80" and mem(s["cloud_counter_read"],False,4,13,15,882) and mem(s["cloud_threshold_read"],False,4,12,15,883) and mem(s["cloud_counter_store"],True,0,13,15,882) and br(s["cloud_threshold_branch"],6,13,12,"0x4200cdbc") and cw(s["cloud_ready_store"],True,9,14,4)
    }
    stores=[];loads=0;scanned=[]
    for base,b in ss:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):continue
        scanned.append(hex(base));i=0
        while i+2<=len(b):
            h=int.from_bytes(b[i:i+2],"little");n=4 if h&3==3 else 2
            if i+n>len(b):break
            if n==4:
                w=int.from_bytes(b[i:i+4],"little")
                if w&127==3 and sx(w>>20,12) in e["raw_screen"]["offsets"]:loads+=1
                if w&127==0x23 and sx((w>>25<<5)|(w>>7&31),12) in e["raw_screen"]["offsets"]:stores.append(hex(base+i))
            i+=n
    checks["bounded_raw_screen"]=loads==e["raw_screen"]["loads"] and stores==e["raw_screen"]["stores"] and scanned==e["raw_screen"]["segments"]
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    assert len(checks)==10
    print("PASS 10/10 source field freshness groups")
if __name__=="__main__":main()
