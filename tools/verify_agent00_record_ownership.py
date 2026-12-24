#!/usr/bin/env python3
"""Selected record ownership anchors; no firmware execution."""
import argparse, hashlib, json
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
    e=json.loads((ROOT/"research/local-action-record-ownership-evidence.json").read_text())
    r=e["record"]
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
    segs=list(segments(data))
    def read(a,n=4):
        a=int(a,16) if isinstance(a,str) else a
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def literal(a,rd):
        h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        w=read(a)
        assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
        return sx(w>>20,12)
    def branch(a,fn,rs,rt):
        w=read(a)
        return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==rs and (w>>20&31)==rt
    def mem(a,store,off,rs,reg):
        w=read(a)
        if store:
            return w&127==0x23 and (w>>12&7)==2 and (w>>15&31)==rs and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
        return w&127==3 and (w>>12&7)==2 and (w>>15&31)==rs and (w>>7&31)==reg and sx(w>>20,12)==off
    edges={}; bases=[]
    for base,code in segs:
        if not(base==0x42000020 or 0x40380000<=base<0x40400000): continue
        i=0; prev=None
        while i+2<=len(code):
            ip=base+i; h=int.from_bytes(code[i:i+2],"little"); n=4 if h&3==3 else 2
            if i+n>len(code): break
            w=int.from_bytes(code[i:i+n],"little"); t=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                t=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                t=ip+sx(j,12)
            if t is not None: edges[hex(ip)]=hex(t&0xffffffff)
            if n==4 and w&127==0x13 and (w>>12&7)==0 and prev and prev[2]==4 and prev[1]&127==0x37 and (prev[1]>>7&31)==(w>>15&31) and (((prev[1]&0xfffff000)+sx(w>>20,12))&0xffffffff)==int(r["base"],16):
                bases.append(hex(ip))
            prev=(ip,w,n); i+=n
    a=e["adjacent"]
    startup=json.loads((ROOT/"research/startup-request-initialization-evidence.json").read_text())
    s=next(x for x in startup["images"] if x["version"]==e["version"])
    lo,hi=int(s["bss_start"],16),int(s["bss_end_exclusive"],16)
    checks={
        "producer_inventory":sorted(k for k,v in edges.items() if v==r["entry"])==r["direct_callers"],
        "type_bounds":literal(r["type_max_literal"],15)==10 and literal(r["excluded_literal"],15)==9 and branch(r["type_branch"],6,15,10) and branch(r["excluded_branch"],0,10,15),
        "payload_bound":literal(r["payload_copy_bound"],12)==64 and edges[r["payload_copy"]]==r["payload_copy_target"] and literal(r["payload_result_bound"],15)==63 and branch(r["payload_result_branch"],7,15,10),
        "depth_bound":mem(r["depth_load"],False,-876,9,8) and literal(r["full_literal"],15)==8 and branch(r["full_branch"],1,8,15),
        "sequence_head":mem(r["sequence_load"],False,-880,14,15) and mem(r["sequence_store"],True,-880,14,15) and mem(r["head_candidate_load"],False,-872,15,15),
        "index_arithmetic":read(r["index_add"],2)==0x97a2 and read(r["index_mask"],2)==0x8b9d and read(r["index_multiply"])==0x02e787b3 and read(r["depth_increment"],2)==0x0405,
        "copy_and_publish":edges[r["copy"]]==r["copy_target"] and mem(r["depth_store"],True,-876,9,8) and int(r["copy"],16)<int(r["depth_store"],16),
        "critical_transfers":edges[r["critical_enter"]]==r["critical_enter_target"] and edges[r["critical_exit"]]==r["critical_exit_target"],
        "bss_containment":lo==int(r["bss_start"],16) and hi==int(r["bss_end_exclusive"],16) and lo<=int(r["base"],16)<int(r["end_exclusive"],16)<=hi and int(r["end_exclusive"],16)-int(r["base"],16)==r["capacity"]*r["record_bytes"]==r["span_bytes"] and all(lo<=int(r[k],16) and int(r[k],16)+4<=hi for k in ("sequence","depth","head_candidate","notification","adjacent_word")),
        "adjacent_state":sorted(k for k,v in edges.items() if v==a["entry"])==a["direct_callers"] and mem(a["store"],True,-864,15,10) and mem(a["source_store"],True,-900,15,10) and edges[a["post_call"]]==a["post_target"],
        "address_screen":bases==e["screen"]["adjacent_lui_addi_base_materializations"] and all(not any(int(x,16).to_bytes(4,"little") in code for _,code in segs) for x in e["screen"]["literal_targets"]),
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    print("PASS 11/11 local action record ownership anchors")
if __name__=="__main__":
    main()
