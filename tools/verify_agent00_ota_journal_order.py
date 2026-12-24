#!/usr/bin/env python3
"""Recheck selected OTA journal write/sequence ordering in pinned public BIN data."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=json.loads((ROOT/"research/ota-journal-order-evidence.json").read_text())
    m=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in m["images"] if x["version"]=="04.00.00.02")
    d=(a.official_root/row["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"]=="2b9596864c24d57048f6ae2f8554dceb617c3241"
    assert row["git_blob"]==e["blob"] and hashlib.sha256(d).hexdigest()==row["sha256"]
    ss=list(segments(d))
    def rd(p,n=4):
        if isinstance(p,str):p=int(p,16)
        c,o=next((c,p-b) for b,c in ss if b<=p and p+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def pair(p):
        x,y=rd(p),rd(p+4)
        assert x&127==23 and y&127==103 and (x>>7&31)==(y>>15&31)
        return (p+(x&0xfffff000)+sx(y>>20,12))&0xffffffff
    def imm(p,f,rdst,rs,im):
        x=rd(p);return x&127==0x13 and (x>>12&7)==f and (x>>7&31)==rdst and (x>>15&31)==rs and sx(x>>20,12)==im
    def lui(p,r,v):
        x=rd(p);return x&127==0x37 and (x>>7&31)==r and x&0xfffff000==v
    def li(p,r,v):
        x=rd(p,2);return x&3==1 and x>>13==2 and (x>>7&31)==r and sx((x>>2&31)|((x>>12&1)<<5),6)==v
    def cstore(p,r,b,o):
        x=rd(p,2)
        off=((x>>10&7)<<3)|((x>>6&1)<<2)|((x>>5&1)<<6)
        return x&3==0 and x>>13==6 and 8+(x>>2&7)==r and 8+(x>>7&7)==b and off==o
    def store(p,f,r,b,o):
        x=rd(p);return x&127==0x23 and (x>>12&7)==f and (x>>20&31)==r and (x>>15&31)==b and sx((x>>25<<5)|(x>>7&31),12)==o
    def jal(p,target):
        x=rd(p);j=((x>>31)<<20)|((x>>12&255)<<12)|((x>>20&1)<<11)|((x>>21&1023)<<1)
        return x&127==0x6f and p+sx(j,21)==target
    checks={
      "journal_magic_build":lui(0x4200fe90,15,0x4f544000) and imm(0x4200fea0,0,15,15,305) and cstore(0x4200fea6,15,8,0),
      "version_field":li(0x4200feac,15,2) and cstore(0x4200feb4,15,8,4),
      "crc_extent_and_provider":pair(0x4200feb6)==0x40000628 and imm(0x4200fec8,0,10,0,0) is False and store(0x4200fec2,2,10,8,-1816),
      "serialized_blob_call":jal(0x4200fed8,0x4200a1f4),
      "sequence_low_high_and_store":imm(0x42012220,0,13,14,1) and cstore(0x4201222c,13,15,32) and cstore(0x4201222e,14,15,36),
      "sequence_then_journal":jal(0x4201224e,0x4200fe8c) and jal(0x42012230,0x4200fc00),
      "read_crc_check":pair(0x42011e8e)==0x40000628 and jal(0x42011e8e,0x40000628) and jal(0x42011e50,0x40000354),
      "read_invalidation_extent":imm(0x42011e4c,0,11,0,2288) and jal(0x42011e50,0x40000354)
    }
    for k,v in checks.items():assert v,k
    print(f"PASS {len(checks)}/{len(checks)} OTA journal order groups")
if __name__=="__main__":main()
