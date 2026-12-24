#!/usr/bin/env python3
"""Read-only notification producer inventory and static anchors."""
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
    e=json.loads((ROOT/"research/notification-producer-inventory-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"]
    assert row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def read(site,n):
        a=int(site,16) if isinstance(site,str) else site
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    edges={}
    for base,code in segs:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):
            continue
        prev=None
        i=0
        while i+2<=len(code):
            ip=base+i
            h=int.from_bytes(code[i:i+2],"little")
            n=4 if h&3==3 else 2
            if i+n>len(code):
                break
            w=int.from_bytes(code[i:i+n],"little")
            target=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                target=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                target=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                target=ip+sx(j,12)
            if target is not None:
                edges[hex(ip)]=hex(target&0xffffffff)
            prev=(ip,w,n)
            i+=n
    def incoming(target):
        return sorted(k for k,v in edges.items() if v==target)
    def cli(site):
        h=read(site,2)
        assert h&3==1 and h>>13==2 and (h>>7&31)==10
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    no,at,sc=e["notification"],e["atomic"],e["screen"]
    address=int(no["address"],16)
    pointer=address.to_bytes(4,"little")
    literal_hits=[]
    for base,code in segs:
        i=code.find(pointer)
        while i!=-1:
            literal_hits.append(hex(base+i))
            i=code.find(pointer,i+1)
    lui=read(no["address_lui"],4); addi=read(no["address_addi"],4)
    g0=read(sc["gp_auipc"],4); g1=read(sc["gp_addi"],4)
    gp=(int(sc["gp_auipc"],16)+(g0&0xfffff000)+sx(g1>>20,12))&0xffffffff
    r=read(at["or"],4)
    s=read(at["store"],2)
    masks=[cli(x["entry"]) for x in no["producers"][:4]]
    masks += [sx(read(x["entry"],4)>>20,12) for x in no["producers"][4:6]]
    h=read(no["producers"][6]["entry"],2)
    masks.append((sx((h>>2&31)|((h>>12&1)<<5),6)<<12)+sx(read("0x42007ec0",4)>>20,12))
    checks={
      "producer_inventory":all(incoming(x["entry"])==sorted(x["callers"]) for x in no["producers"]) and sum(len(x["callers"]) for x in no["producers"])==no["producer_direct_transfer_count"],
      "wrapper_tails":incoming(no["wrapper"])==sorted(x["tail"] for x in no["producers"]),
      "mask_literals":masks==[x["mask"] for x in no["producers"]],
      "address":lui&127==0x37 and addi&127==0x13 and (lui&0xfffff000)+sx(addi>>20,12)==address,
      "atomic_transfer":incoming(at["entry"])==at["direct_transfers"] and edges[no["atomic_tail"]]==at["entry"],
      "atomic_critical_and_or":edges[at["critical_enter"]]==at["critical_enter_target"] and edges[at["critical_exit"]]==at["critical_exit_target"] and r&127==0x33 and (r>>12&7)==6 and s&3==0 and s>>13==6,
      "global_pointer":g0&127==0x17 and g1&127==0x13 and gp==int(sc["gp"],16) and address-gp==sc["target_minus_gp"] and not -2048<=address-gp<=2047,
      "bytewise_literal_screen":literal_hits==sc["bytewise_literal_hits"],
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} notification producer inventory anchors")
if __name__=="__main__":
    main()
