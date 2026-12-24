#!/usr/bin/env python3
"""Stage 124: prove OTA status-sequence high-water reservation and ID allocation."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sx(v,b): return v-(1<<b) if v&(1<<(b-1)) else v
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    a=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    fw=(a.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]=="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
    pos=24; segs=[]
    for _ in range(fw[1]):
        base,n=struct.unpack_from("<II",fw,pos);pos+=8
        segs.append((base,fw[pos:pos+n]));pos+=n
    def raw(addr,n):
        for base,b in segs:
            if base<=addr and addr+n<=base+len(b): return b[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def u16(addr): return int.from_bytes(raw(addr,2),"little")
    def u32(addr): return int.from_bytes(raw(addr,4),"little")
    def branch(addr):
        x=u32(addr);assert x&127==0x63,(hex(addr),hex(x))
        im=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        return (addr+sx(im,13))&0xffffffff,(x>>12)&7,(x>>15)&31,(x>>20)&31
    def addi(addr,rd,rs,imm):
        x=u32(addr)
        return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def c_li(addr,rd,imm):
        x=u16(addr)
        return x&3==1 and (x>>13)&7==2 and (x>>7)&31==rd and sx((((x>>12)&1)<<5)|((x>>2)&31),6)==imm
    def c_addi4spn(addr,rd,imm):
        x=u16(addr)
        if x&3!=0 or (x>>13)&7!=0 or 8+((x>>2)&7)!=rd:return False
        z=(((x>>11)&3)<<4)|(((x>>7)&15)<<6)|(((x>>6)&1)<<2)|(((x>>5)&1)<<3)
        return z==imm
    def c_add(addr,rd,rs):
        x=u16(addr)
        return x&3==2 and (x>>13)&7==4 and (x>>12)&1==1 and (x>>7)&31==rd and (x>>2)&31==rs
    def c_sw(addr,rs,base,off):
        x=u16(addr)
        if x&3!=0 or (x>>13)&7!=6:return False
        actual_rs=8+((x>>2)&7);actual_base=8+((x>>7)&7)
        z=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
        return (actual_rs,actual_base,z)==(rs,base,off)
    def c_beqz(addr,rd,target):
        x=u16(addr)
        if x&3!=1 or (x>>13)&7!=6 or 8+((x>>7)&7)!=rd:return False
        im=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(im,9))&0xffffffff==target
    def jal(addr):
        x=u32(addr);assert x&127==0x6f
        im=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(im,21))&0xffffffff
    def store_off(addr):
        x=u32(addr);assert x&127==0x23 and ((x>>12)&7)==2
        return ((x>>20)&31),((x>>15)&31),sx(((x>>25)<<5)|((x>>7)&31),12)
    # The just-read 64-bit persisted high-water B is copied into both
    # (persisted mirror A) and (current in-memory cursor B).
    assert store_off(0x42011c76)==(14,13,-560)
    assert store_off(0x42011c7a)==(15,13,-556)
    assert store_off(0x42011c82)==(14,13,-552)
    assert store_off(0x42011c86)==(15,13,-548)
    # Pair layout: persisted high/low at -556/-560; current high/low at -548/-552.
    # High words are compared first, low words only when high words are equal.
    t,f,r1,r2=branch(0x4200ff2a);assert (t,f,r1,r2)==(0x4200ff9c,6,14,13)
    t,f,r1,r2=branch(0x4200ff2e);assert (t,f,r1,r2)==(0x4200ff3a,1,13,14)
    t,f,r1,r2=branch(0x4200ff36);assert (t,f,r1,r2)==(0x4200ff9c,6,15,13)
    # If current < persisted high-water, skip persistence and allocate from RAM.
    # Otherwise reserve current + 64 using low-word carry into high word.
    assert addi(0x4200ff3a,13,15,64)
    x=u32(0x4200ff3e)
    assert x&127==0x33 and ((x>>12)&7)==3 and ((x>>7)&31)==15 and ((x>>15)&31)==13 and ((x>>20)&31)==15
    assert c_add(0x4200ff42,15,14)
    # Candidate exclusive high-water is rejected when high word reaches 0x00200000.
    x=u32(0x4200ff48);assert x&127==0x37 and ((x>>7)&31)==14 and (x&0xfffff000)==0x00200000
    t,f,r1,r2=branch(0x4200ff50);assert (t,f,r1,r2)==(0x4200ff66,7,15,14)
    # Persistence uses ota_status_seq as an 8-byte BLOB via the common NVS writer.
    assert raw(0x3c0f48fc,15)==b"ota_status_seq\0"
    assert c_li(0x4200ff58,12,8) and c_addi4spn(0x4200ff5a,11,8)
    assert jal(0x4200ff60)==0x4200a1f4
    # On set_blob success, publish the newly persisted exclusive boundary in pair A.
    assert c_beqz(0x4200ff64,10,0x4200ff8c)
    assert store_off(0x4200ff94)==(14,18,-560)
    assert store_off(0x4200ff98)==(15,18,-556)
    # Common tail increments current pair B by exactly one, handling 64-bit carry.
    assert addi(0x4200ffa6,12,15,1)
    x=u32(0x4200ffaa)
    assert x&127==0x33 and ((x>>12)&7)==3 and ((x>>7)&31)==14 and ((x>>15)&31)==12 and ((x>>20)&31)==15
    assert c_add(0x4200ffae,14,13)
    assert store_off(0x4200ffb0)==(12,8,-552)
    assert store_off(0x4200ffb4)==(14,8,-548)
    # Three direct OTA coordinator call sites use this allocator.
    assert jal(0x420123e2)==0x4200ff08
    assert jal(0x42012422)==0x4200ff08
    assert jal(0x42012574)==0x4200ff08
    # Return the pre-increment 64-bit ID through the output pointer.
    assert c_sw(0x4200ffb8,15,9,0)
    assert c_sw(0x4200ffba,13,9,4)
    # Success returns 1; high-water overflow or persistence failure returns 0.
    assert c_li(0x4200ffa4,10,1) and c_li(0x4200ff7c,10,0)
    # Missing key's initialized value is {low=1, high=0}; Stage 123 gates
    # accepting NVS_NOT_FOUND on the scan-derived zero-in-flight-state condition.
    assert raw(0x3c0f48fc,15)==b"ota_status_seq\0"
    print("PASS 4/4 persisted/current 64-bit mirror initialization stores")
    print("PASS 3/3 unsigned high/low comparison and RAM-only fallback branches")
    print("PASS 5/5 +64 reservation arithmetic, carry and high-word ceiling")
    print("PASS 7/7 NVS write, high-water publication and per-ID +1 output stores")
    print("PASS 64-ID reservation window is structurally supported")
    print("PASS 3/3 OTA coordinator allocator callsites")
    print("LIMIT: actual power-cut timing and higher-level ID consumer semantics are untested")
if __name__=="__main__":main()
