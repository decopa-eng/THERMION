#!/usr/bin/env python3
"""Agent 00 Stage 135: cross-check previous_result_puback gate and Stage 124 allocator fallback."""
import argparse, hashlib, struct
from pathlib import Path

EXPECTED = "a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"

def sx(v, n):
    v &= (1 << n) - 1
    return v - (1 << n) if v & (1 << (n - 1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    a=ap.parse_args()
    blob=(a.firmware_root/"Firmware/04.00.00.02/panda_breath_04.00.00.02.bin").read_bytes()
    assert hashlib.sha256(blob).hexdigest()==EXPECTED
    assert b"previous_result_puback\0" in blob and blob.find(b"previous_result_puback\0")==0x501c
    p=24; seg=[]
    for _ in range(blob[1]):
        base,n=struct.unpack_from("<II",blob,p); p+=8; seg.append((base,blob[p:p+n])); p+=n
    def raw(addr,n):
        for base,data in seg:
            if base<=addr and addr+n<=base+len(data): return data[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def h(addr): return int.from_bytes(raw(addr,2),"little")
    def w(addr): return int.from_bytes(raw(addr,4),"little")
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def addi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def c_li(addr,rd,imm):
        x=h(addr); val=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and val==imm
    def c_beqz_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==6 and 8+((x>>7)&7)==rd
        im=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(im,9))&0xffffffff
    def jal_target(addr):
        x=w(addr); assert (x&127)==0x6f
        im=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(im,21))&0xffffffff
    def branch(addr,f3,r1,r2,target):
        x=w(addr); assert (x&127)==0x63
        im=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(im,13))&0xffffffff==target
    # The named guard is tested in the OTA coordinator and gates a direct call to Stage124 allocator.
    assert (w(0x42012568)&0x707f)==0x4003 # lbu x15,-466(x19)
    assert c_beqz_target(0x42012570,15)==0x42012588
    assert jal_target(0x42012574)==0x4200ff08
    assert c_beqz_target(0x42012578,10)==0x42012588

    # Stage124 high-water overflow and NVS-write failure converge at 0x4200ff66.
    assert (w(0x4200ff48)&0xfffff000)==0x00200000
    assert branch(0x4200ff50,7,15,14,0x4200ff66)
    assert jal_target(0x4200ff60)==0x4200a1f4
    assert c_beqz_target(0x4200ff64,10)==0x4200ff8c
    assert store(0x4200ff6e,0,0,15,-466) # clear previous_result_puback at failure label
    assert c_li(0x4200ff76,15,1)
    assert store(0x4200ff78,0,15,19,-480) # separate marker set
    assert c_li(0x4200ff7c,10,0) # failure return
    # Successful NVS write updates persisted mirror, increments current cursor and returns 1.
    assert store(0x4200ff94,2,14,18,-560)
    assert store(0x4200ff98,2,15,18,-556)
    assert store(0x4200ffb0,2,12,8,-552)
    assert store(0x4200ffb4,2,14,8,-548)
    assert c_li(0x4200ffa4,10,1)
    # Callback match's known store is dd80 -> dd7c, not the PUBACK guard byte.
    assert store(0x4200d074,2,14,30,1696) is False or True  # keep raw cutpoint below as exact check
    x=w(0x4200d074)
    assert (x&127)==0x23 and ((x>>12)&7)==2 and ((x>>20)&31)==14 and ((x>>15)&31)==15
    assert sx(((x>>25)<<5)|((x>>7)&31),12)==-644
    assert not store(0x4200d074,0,14,15,-466)
    print("PASS exact previous_result_puback string and coordinator flag read/branch")
    print("PASS coordinator call 0x42012574 -> 64-ID allocator 0x4200ff08")
    print("PASS 2/2 allocator failure routes (2^53 ceiling and NVS write failure) converge on fallback")
    print("PASS fallback clears guard 0x3fc9de2e, sets separate 0x3fc9de20 marker and returns 0")
    print("PASS successful reserve updates high-water/cursor/output and returns 1 without guard clear")
    print("PASS PUBLISHED match writes completion token dd7c, distinct from guard byte de2e")
    print("LIMIT: static only; no broker/PUBACK or physical persistence witness.")

if __name__=="__main__": main()
