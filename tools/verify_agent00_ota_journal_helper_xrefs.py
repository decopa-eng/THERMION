#!/usr/bin/env python3
"""Bounded read-only xref and key-literal verification for pinned public OTA image."""
import argparse,hashlib,json,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def segments(data):
    if len(data)<24 or data[0]!=0xe9: raise ValueError("invalid ESP image")
    pos=24
    for _ in range(data[1]):
        base,size=struct.unpack_from("<II",data,pos);pos+=8
        if pos+size>len(data): raise ValueError("truncated segment")
        yield base,data[pos:pos+size];pos+=size
def signed(v,bits): return v-(1<<bits) if v&(1<<(bits-1)) else v
def main():
    ap=argparse.ArgumentParser();ap.add_argument("official_root",type=Path);a=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    ev=json.loads((ROOT/"research/ota-journal-helper-xref-evidence.json").read_text())
    assert manifest["source_commit"]==ev["source_commit"]
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    data=(a.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"]==ev["sha256"]
    segs=list(segments(data))
    def raw(addr,n):
        base,blob=next((b,c) for b,c in segs if b<=addr and addr+n<=b+len(c))
        return blob[addr-base:addr-base+n]
    def u16(addr): return int.from_bytes(raw(addr,2),"little")
    def u32(addr): return int.from_bytes(raw(addr,4),"little")
    def jal_target(addr):
        w=u32(addr);assert w&127==0x6f
        imm=((w>>31)<<20)|(((w>>12)&255)<<12)|(((w>>20)&1)<<11)|(((w>>21)&1023)<<1)
        return (addr+signed(imm,21))&0xffffffff
    refs=[]
    for base,code in segs:
        if base!=0x42000020: continue
        i=0
        while i+2<=len(code):
            h=int.from_bytes(code[i:i+2],"little");width=4 if h&3==3 else 2
            if i+width>len(code): break
            if width==4:
                w=int.from_bytes(code[i:i+4],"little")
                if w&127==0x6f:
                    imm=((w>>31)<<20)|(((w>>12)&255)<<12)|(((w>>20)&1)<<11)|(((w>>21)&1023)<<1)
                    if ((base+i+signed(imm,21))&0xffffffff)==0x4200a1f4: refs.append(base+i)
            i+=width
    assert len(refs)==25,len(refs)
    assert 0x4200fed8 in refs and 0x4200ff60 in refs
    def key_addr(lui_at,addi_at,reg=10):
        lui=u32(lui_at);addi=u32(addi_at)
        assert lui&127==0x37 and (lui>>7&31)==reg
        assert addi&127==0x13 and (addi>>7&31)==reg and (addi>>15&31)==reg
        return ((lui&0xfffff000)+signed(addi>>20,12))&0xffffffff
    for label,la,aa,expected in (
        ("ota_journal_v2",0x4200fec8,0x4200fed4,0x3c0f48ec),
        ("ota_status_seq",0x4200ff54,0x4200ff5c,0x3c0f48fc)):
        address=key_addr(la,aa);assert address==expected,(label,hex(address))
        assert raw(address,len(label)+1)==label.encode()+b"\0"
    assert jal_target(0x4200fed8)==0x4200a1f4 and jal_target(0x4200ff60)==0x4200a1f4
    # Both read and write wrappers open the same app_nvs namespace.
    assert key_addr(0x42011b2a,0x42011b32)==0x3c0f402c
    assert raw(0x3c0f402c,8)==bytes((97,112,112,95,110,118,115,0))
    assert jal_target(0x42011b36)==0x4204bdfa
    # Legacy journal lookup precedes the versioned v2 journal read.
    assert key_addr(0x42011b3e,0x42011b42,11)==0x3c0f4f30
    assert raw(0x3c0f4f30,12)==bytes((111,116,97,95,106,111,117,114,110,97,108,0))
    assert jal_target(0x42011b46)==0x4204be0c
    # Both versioned OTA keys use the same read helper.
    assert jal_target(0x42011b6e)==0x4200fe34
    assert jal_target(0x42011c20)==0x4200fe34
    assert jal_target(0x4200fe52)==0x4204bdfa
    assert jal_target(0x4200fe64)==0x4204c0ee
    assert jal_target(0x4200fe6c)==0x4204c118
    assert u16(0x4200a1f4)==0x7139
    print("PASS 25/25 direct helper xrefs")
    print("PASS 2/2 OTA key literal relocations and helper calls")
    print("PASS helper entry and pinned image SHA-256")
if __name__=="__main__": main()
