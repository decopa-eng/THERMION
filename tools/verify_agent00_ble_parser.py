#!/usr/bin/env python3
"""Replay selected BLE parser and rejection ownership anchors without executing firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("ble-parser-admission-evidence.json");m=load("manifest.json");prior=load("ble-app-auto-evidence.json")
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
    def ca(z,r,v):
        h=rd(z,2);return h&3==1 and h>>13==0 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def mem(z,f,r,b,o):
        w=rd(z);return w&127==3 and (w>>12&7)==f and (w>>7&31)==r and (w>>15&31)==b and sx(w>>20,12)==o
    def cw(z,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==2 and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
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
    g=e["admission"];x=e["parse"];y=e["lookup"];z=e["cleanup"];old=prior["ble"]["parser"]
    checks={
      "repeated_admission":g["entry"]==prior["ble"]["registration"]["parser_entry"] and g["first_call"]==old["early_state_call"] and edges[g["first_call"]]==edges[g["second_call"]]==g["gate"] and cb(g["first_branch"],7,10,g["exit"]) and cb(g["second_branch"],6,10,"0x42009698") and sorted(k for k,v in edges.items() if v==g["gate"])==g["direct_callers"],
      "state_read_boundary":all(rd(q)==0x0ff0000f for q in g["gate_fences"]) and mem(g["gate_reads"][0],2,15,15,-720) and mem(g["gate_reads"][1],2,13,14,-724) and li(g["return_default"],10,0) and rd(g["return"],2)==0x8082,
      "parse_wrapper":x["call"]==old["parse_candidate_call"] and edges[x["call"]]==x["entry"] and li(x["opts_args"][0],12,0) and li(x["opts_args"][1],11,0) and edges[x["opts_tail"]]==x["opts_target"] and imm(x["length_increment"],0,11,10,1) and edges[x["length_tail"]]==x["length_target"],
      "object_type":x["object_call"]==old["object_check_candidate"] and edges[x["object_call"]]==x["object_target"] and cb(x["object_branch"],7,10,"0x42009676") and cb(x["object_null"],6,10,x["object_null_result"]) and mem(x["object_type_load"],4,10,10,12) and imm(x["object_type_sub"],0,10,10,-64) and imm(x["object_bool"],3,10,10,1) and li(x["object_null_result"],10,0),
      "typed_lookup":y["call"]==old["command_lookup"] and edges[y["call"]]==y["entry"] and cb(y["null_branch"],6,10,"0x42009630") and edges[y["get_call"]]==y["get_target"] and li(y["case_literal"],12,1) and edges[y["get_tail"]]==y["get_inner"] and edges[y["string_call"]]==y["string_target"] and cb(y["string_branch"],6,10,y["no_value"]) and cw(y["value_read"],10,8,16) and li(y["no_value"],10,0) and cb(y["string_null"],6,10,y["string_null_result"]) and mem(y["string_type_load"],4,10,10,12) and ca(y["string_type_sub"],10,-16) and imm(y["string_bool"],3,10,10,1) and li(y["string_null_result"],10,0),
      "rejection_cleanup":edges[z["invalid_object_delete"]]==edges[g["second_reject_delete"]]==z["delete_target"] and edges[g["second_reject_exit"]]==g["exit"] and edges[z["invalid_reply_call"]]==z["reply_target"] and cw(z["delete_type_load"],15,8,12) and imm(z["delete_reference_mask"],7,15,15,256) and imm(z["delete_string_constant_mask"],7,15,15,512)
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    assert len(checks)==6
    print("PASS 6/6 BLE parser admission groups")
if __name__=="__main__":main()
