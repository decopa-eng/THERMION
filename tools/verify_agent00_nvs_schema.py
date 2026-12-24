#!/usr/bin/env python3
"""Verify selected NVS metadata and transfer anchors, never stored values."""
import argparse
import hashlib
import json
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
    e=json.loads((ROOT/"research/nvs-schema-deferred-write-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"] and row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def get(site,n):
        a=int(site,16)
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return c[o:o+n]
    def read(site,n=4):
        return int.from_bytes(get(site,n),"little")
    def imm(site,kind=0,rd=None):
        w=read(site)
        assert w&127==0x13 and (w>>12&7)==kind
        if rd is not None: assert (w>>7&31)==rd
        return sx(w>>20,12)
    def literal(site,rd):
        h=read(site,2)
        if h&3==3: return imm(site,0,rd)
        assert h&3==1 and h>>13==2 and (h>>7&31)==rd
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    def sw(site,off):
        w=read(site)
        return w&127==0x23 and (w>>12&7)==2 and sx((w>>25<<5)|(w>>7&31),12)==off
    edges={}
    for base,code in segs:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000): continue
        i=0; prev=None
        while i+2<=len(code):
            ip=base+i
            h=int.from_bytes(code[i:i+2],"little")
            n=4 if h&3==3 else 2
            if i+n>len(code): break
            w=int.from_bytes(code[i:i+n],"little")
            t=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                t=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                t=ip+sx(j,12)
            if t is not None: edges[hex(ip)]=hex(t&0xffffffff)
            prev=(ip,w,n); i+=n
    for k in e["keys"]:
        name=k["key"].encode()+b"\0"
        assert get(k["key_address"],len(name))==name
        for label,wrapper in (("default_write",e["write_wrapper"]),("restore",e["read_wrapper"])):
            x=k[label]
            assert literal(x["length_site"],12)==k["bytes"]
            assert imm(x["key_offset_site"],0,10)==int(k["key_address"],16)-0x3c0f4000
            assert edges[x["site"]]==wrapper
        print("PASS schema",k["key"])
    assert len(e["keys"])==11 and sum(x["bytes"] for x in e["keys"])==e["total_selected_payload_bytes"]==1021
    print("PASS 11/11 selected NVS record groups")
    w,s,f=e["worker"],e["setter"],e["wifi_type"]
    h=read(s["or"],2)
    checks={
      "default_helpers":all(edges[x["site"]]==x["target"] for x in e["default_indirect_helpers"]),
      "worker_delay":literal(w["delay_literal"],10)==w["delay_argument"] and edges[w["delay_call"]]==w["delay_target"],
      "worker_mask_order":all(imm(x["test"],7)==x["mask"] and sw(x["clear"],-700) for x in w["order"]) and [int(x["test"],16) for x in w["order"]]==sorted(int(x["test"],16) for x in w["order"]),
      "worker_write_edges":all(edges[c]==(w["mode_write_target"] if x["mask"]==8 else w["delay2_target"] if x["mask"]==32 else w["restart_target"] if x["mask"]==64 else e["write_wrapper"]) for x in w["order"] for c in x["calls"]),
      "producer_inventory":sorted(k for k,v in edges.items() if v==s["entry"])==sorted(s["direct_transfers"]),
      "producer_rmw":imm(s["restart_mask_test"],7)==s["restart_mask"] and h&3==1 and h>>13==4 and (h>>10&3)==3 and (h>>5&3)==2 and (h>>12&1)==0 and sw(s["store"],-700),
      "wifi_type":literal(f["bound_literal"],15)==literal(f["restore_bound"],15)==f["upper_bound"] and edges[f["write"]]==e["write_wrapper"] and edges[f["restore"]]==e["read_wrapper"] and sw(f["ram_store"],-708) and sw(f["restore_clear"],-708),
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} NVS deferred-write anchors")
if __name__=="__main__":
    main()
