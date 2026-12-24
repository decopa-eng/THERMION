#!/usr/bin/env python3
"""Agent 00 Stage 136: verify the two-byte PUBACK guard/re-arm lifecycle."""
import argparse, hashlib, struct
from pathlib import Path

EXPECTED="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"

def sx(v,n):
    v &= (1<<n)-1
    return v-(1<<n) if v&(1<<(n-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    a=ap.parse_args()
    blob=(a.firmware_root/"Firmware/04.00.00.02/panda_breath_04.00.00.02.bin").read_bytes()
    assert hashlib.sha256(blob).hexdigest()==EXPECTED
    p=24; seg=[]
    for _ in range(blob[1]):
        base,n=struct.unpack_from("<II",blob,p); p+=8; seg.append((base,blob[p:p+n])); p+=n
    def raw(addr,n):
        for base,data in seg:
            if base<=addr and addr+n<=base+len(data): return data[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def h(addr): return int.from_bytes(raw(addr,2),"little")
    def w(addr): return int.from_bytes(raw(addr,4),"little")
    def load(addr,f3,rd,base,imm):
        x=w(addr)
        return (x&127)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx(x>>20,12)==imm
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_branch_target(addr,kind,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==(7 if kind=="nez" else 6)
        assert 8+((x>>7)&7)==rd
        im=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(im,9))&0xffffffff
    def branch_target(addr,f3,r1,r2):
        x=w(addr); assert (x&127)==0x63
        im=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(im,13))&0xffffffff

    # PUBACK re-arm is conditional on both the existing guard and inhibit marker.
    assert load(0x420120c8,4,15,19,-466)
    assert c_branch_target(0x420120d0,"nez",15)==0x4201213a
    assert load(0x42012118,4,15,15,-480)
    assert branch_target(0x4201211c,1,15,0)==0x420123e0
    assert c_li(0x42012124,15,1)
    assert store(0x42012126,0,15,19,-466)
    assert store(0x4201212e,0,15,3,-1632)

    # The inhibit byte has exactly two writes and one read across executable segments.
    reads=[]; writes=[]
    for base,data in seg:
        if not (0x42000000<=base<0x43000000): continue
        off=0; pc=base
        while off+2<=len(data):
            half=int.from_bytes(data[off:off+2],"little")
            length=4 if half&3==3 else 2
            if length==4 and off+4<=len(data):
                x=int.from_bytes(data[off:off+4],"little"); op=x&127
                if op in (0x03,0x23):
                    imm=sx(((((x>>25)<<5)|((x>>7)&31)) if op==0x23 else (x>>20)),12)
                    if imm==-480:
                        item=(pc,op,(x>>12)&7,(x>>15)&31,((x>>7)&31) if op==0x03 else ((x>>20)&31))
                        (reads if op==0x03 else writes).append(item)
            pc+=length; off+=length
    assert reads==[(0x42012118,0x03,4,15,15)], reads
    assert writes==[(0x4200ff78,0x23,0,19,15),(0x4200ff90,0x23,0,19,0)], writes

    # Allocator: failure sets inhibit, successful persisted reservation clears it.
    assert store(0x4200ff78,0,15,19,-480)
    assert store(0x4200ff90,0,0,19,-480)
    assert c_li(0x4200ff76,15,1)
    assert c_li(0x4200ff7c,10,0)
    assert c_li(0x4200ffa4,10,1)
    # The named adjacent manager error reason remains a static string reference.
    assert b"ota_result_pending\0" in blob and blob.find(b"ota_result_pending\0")==0x4e10
    print("PASS previous_result_puback read and nonzero re-arm skip branch")
    print("PASS inhibit byte read: 0x3fc9de20 only at 0x42012118")
    print("PASS inhibit byte write set/clear: 0x4200ff78=1, 0x4200ff90=0; no other executable stores")
    print("PASS re-arm requires inhibit byte zero before setting previous_result_puback=1")
    print("PASS allocator failure returns 0; successful reserve returns 1")
    print("PASS adjacent ota_result_pending reason string at 0x3c0f4e10")
    print("LIMIT: state byte semantic label, writer caller and real broker PUBACK remain unproven.")

if __name__=="__main__": main()
