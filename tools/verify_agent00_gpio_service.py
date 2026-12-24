#!/usr/bin/env python3
"""Static GPIO driver anchor verifier; never executes vendor firmware."""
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
    e=json.loads((ROOT/"research/gpio-driver-service-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"]
    assert row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def read(site,n=4):
        a=int(site,16) if isinstance(site,str) else site
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def cli(site,rd):
        h=read(site,2)
        assert h&3==1 and h>>13==2 and (h>>7&31)==rd
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    def c_mem(site,kind,off):
        h=read(site,2)
        return h&3==0 and h>>13==kind and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==off
    def sw(site,off):
        w=read(site)
        return w&127==0x23 and (w>>12&7)==2 and sx((w>>25<<5)|(w>>7&31),12)==off
    edges={}
    for base,code in segs:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):
            continue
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
    c,l,g,s,r,d=[e[k] for k in ("context","level","config","service","registration","dispatch")]
    checks={
      "context_pointer":read(c["address"])==int(c["hal_pointer"],16) and read(c["hal_pointer"])==int(c["peripheral_base"],16),
      "level_registers":c_mem(l["nonzero_store"],6,l["nonzero_offset"]) and c_mem(l["zero_store"],6,l["zero_offset"]),
      "level_incoming":sorted(k for k,v in edges.items() if v==l["entry"])==sorted(l["direct_transfers"]),
      "config_output":cli(g["pin_count_literal"],24)==g["pin_count"] and edges[g["output_enable_call"]]==g["output_enable_target"] and edges[g["output_disable_call"]]==g["output_disable_target"] and c_mem(g["output_enable_store"],6,g["output_enable_register_offset"]),
      "table_allocation":cli(s["count_literal"],10)==s["count"] and cli(s["size_literal"],11)==s["record_size"] and s["count"]*s["record_size"]==s["requested_bytes"] and edges[s["alloc_call"]]==s["alloc_target"],
      "table_publish_cleanup":sw(s["table_store"],16) and sw(s["uninstall_table_clear"],16) and sw(s["uninstall_handle_clear"],20) and edges[s["rollback_call"]]==s["rollback_target"] and edges[s["race_free_call"]]==s["free_target"] and edges[s["uninstall_table_free"]]==s["free_target"],
      "dispatch_pointer":hex(((read(s["dispatch_lui"])&0xfffff000)+sx(read(s["dispatch_addi"])>>20,12))&0xffffffff)==s["dispatch"] and edges[s["register_call"]]==s["register_target"],
      "registration_record":edges[r["disable_call"]]==r["disable_target"] and sw(r["callback_store"],0) and sw(r["argument_store"],4) and edges[r["enable_call"]]==r["enable_target"],
      "pending_dispatch":c_mem(d["pending_load"],2,d["pending_offset"]) and edges[d["ffs_call"]]==d["ffs_target"] and c_mem(d["callback_read"],2,0) and c_mem(d["argument_read"],2,4) and read(d["indirect_call"],2)==0x9702,
      "status_clear":c_mem(d["entry_clear_store"],6,d["clear_register_offset"]) and c_mem(d["exit_clear_store"],6,d["clear_register_offset"]),
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} GPIO driver service anchors")
if __name__=="__main__":
    main()
