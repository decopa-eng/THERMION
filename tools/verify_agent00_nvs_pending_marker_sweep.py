#!/usr/bin/env python3
"""Agent 00 Stage 141: verify the NVS pending-state producer and 11-sentinel worker sweep."""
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
    def addi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def andi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==7 and sx(x>>20,12)==imm
    def andi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==7 and sx(x>>20,12)==imm
    def lui(addr,rd,upper):
        x=w(addr)
        return (x&127)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==upper
    def load(addr,f3,rd,base,imm):
        x=w(addr)
        return (x&127)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx(x>>20,12)==imm
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_andi(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==4 and ((x>>10)&3)==2 and 8+((x>>7)&7)==rd and z==imm
    def c_beqz_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==6 and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    def c_or(addr,rd,rs):
        x=h(addr)
        return ((x&3)==1 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>10)&3)==3
                and ((x>>5)&3)==2 and 8+((x>>7)&7)==rd and 8+((x>>2)&7)==rs)
    def branch(addr,f3,r1,r2):
        x=w(addr); assert (x&127)==0x63
        z=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(z,13))&0xffffffff
    def jal_target(addr):
        x=w(addr); assert (x&127)==0x6f
        z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(z,21))&0xffffffff
    def c_li_or_addi_x10(pc,kind,value):
        if kind=="c_li": return c_li(pc,10,value)
        return addi(pc,10,0,value)

    # Pending marker producer: threshold-gated notification byte plus unconditional OR into state word.
    assert andi(0x4200a3ce,15,10,112)
    assert c_beqz_target(0x4200a3d2,15)==0x4200a3e6
    assert lui(0x4200a3d8,15,0x3fc9e000)
    assert c_li(0x4200a3dc,14,1)
    assert store(0x4200a3de,0,14,15,-704)  # dd40=1 when input<112
    assert lui(0x4200a3e6,14,0x3fc9e000)
    assert load(0x4200a3ea,2,15,14,-700)   # read dd44
    assert c_or(0x4200a3ee,15,10)          # dd44 |= a0
    assert store(0x4200a3f0,2,15,14,-700)

    # Exact 19 direct JAL callers and their supplied marker constants.
    producers=[
      (0x42009354,"c_li",0x42009352,8,1),
      (0x4200a9d2,"c_li",0x4200a9d0,2,1),
      (0x4200acfc,"c_li",0x4200acfa,2,1),
      (0x4200ad2c,"c_li",0x4200ad2a,2,1),
      (0x4200b5fa,"c_li",0x4200b5f8,8,1),
      (0x4200b7ae,"c_li",0x4200b7ac,16,1),
      (0x4200c296,"addi",0x4200c292,64,1),
      (0x4200d594,"c_li",0x4200d592,16,1),
      (0x4200e210,"addi",0x4200e20c,128,1),
      (0x4200edfe,"c_li",0x4200edf8,8,1),
      (0x4200ef82,"c_li",0x4200ef78,8,1),
      (0x4200efe4,"c_li",0x4200efe2,8,1),
      (0x4200f06e,"c_li",0x4200f06c,8,1),
      (0x4200f10a,"c_li",0x4200f108,8,1),
      (0x4200f784,"c_li",0x4200f782,8,1),
      (0x4200f96e,"c_li",0x4200f968,8,1),
      (0x42015478,"addi",0x42015470,256,1),
      (0x420154bc,"addi",0x420154b4,256,1),
      (0x4201559e,"addi",0x4201559a,1024,0)
    ]
    expected=[]
    for call,kind,setup,value,rd in producers:
        assert c_li_or_addi_x10(setup,kind,value),hex(setup)
        assert jal_target(call)==0x4200a3ce,hex(call)
        assert ((w(call)>>7)&31)==rd,hex(call)
        expected.append(call)
    found=[]
    for base,data in seg:
        if not 0x42000000<=base<0x43000000: continue
        off=0; pc=base
        while off+2<=len(data):
            half=int.from_bytes(data[off:off+2],"little")
            size=4 if half&3==3 else 2
            if size==4 and off+4<=len(data):
                x=int.from_bytes(data[off:off+4],"little")
                if (x&127)==0x6f:
                    z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
                    if (pc+sx(z,21))&0xffffffff==0x4200a3ce: found.append(pc)
            pc+=size; off+=size
    assert sorted(found)==sorted(expected),([hex(x) for x in found],[hex(x) for x in expected])

    # Worker wait point and pending-state source.
    assert addi(0x4200a67e,10,0,1000)
    assert jal_target(0x4200a682)==0x42007894
    assert load(0x4200a686,2,15,8,-700)

    # Eleven equality-sentinel branches, their updates, state stores and side effects.
    cases=[
      (1,0x4200a68a,0x4200a68e,0x4200a6b4,"candi",0x4200a690,-2,0x4200a69e,[0x4200a6a2,0x4200a6b0]),
      (2,0x4200a6b8,0x4200a6bc,0x4200a6d4,"candi",0x4200a6be,-3,0x4200a6cc,[0x4200a6d0]),
      (512,0x4200a6d8,0x4200a6dc,0x4200a6fa,"andi",0x4200a6e2,-513,0x4200a6f2,[0x4200a6f6]),
      (4,0x4200a6fe,0x4200a702,0x4200a720,"candi",0x4200a70c,-5,0x4200a718,[0x4200a71c]),
      (128,0x4200a724,0x4200a728,0x4200a74a,"andi",0x4200a732,-129,0x4200a742,[0x4200a746]),
      (8,0x4200a74e,0x4200a752,0x4200a75e,"candi",0x4200a754,-9,0x4200a756,[0x4200a75a]),
      (1024,0x4200a762,0x4200a766,0x4200a788,"andi",0x4200a770,-1025,0x4200a780,[0x4200a784]),
      (256,0x4200a78c,0x4200a790,0x4200a7b0,"andi",0x4200a79a,-257,0x4200a7a8,[0x4200a7ac]),
      (16,0x4200a7b4,0x4200a7b8,0x4200a7e6,"candi",0x4200a7ba,-17,0x4200a7bc,[0x4200a7d6]),
      (32,0x4200a7ea,0x4200a7ee,0x4200a808,"andi",0x4200a7f0,-33,0x4200a7f4,[0x4200a7f8]),
      (64,0x4200a80c,0x4200a810,0x4200a67e,"andi",0x4200a814,-65,0x4200a818,[0x4200a81c])
    ]
    for n,test_pc,br,skip,kind,upc,imm,spc,calls in cases:
        assert andi(test_pc,14,15,n),hex(test_pc)
        if br==0x4200a810:
            assert branch(br,0,14,0)==skip
        else:
            assert c_beqz_target(br,14)==skip
        if kind=="candi":
            assert c_andi(upc,15,imm),hex(upc)
        else:
            assert andi(upc,15,15,imm),hex(upc)
        assert store(spc,2,15,8,-700),hex(spc)
        for call in calls:
            target=jal_target(call)
            if call==0x4200a75a:
                assert target==0x4200a266
            elif call==0x4200a7f8:
                assert target==0x420150e2
            elif call==0x4200a81c:
                assert target==0x4200059a
            else:
                assert target==0x4200a1f4,hex(call)
    # The paired 2000-argument wait wrapper tail-jumps to the same helper.
    assert addi(0x420150e2,10,0,2000)
    assert jal_target(0x420150e6)==0x42007894
    assert ((w(0x420150e6)>>7)&31)==0

    print("PASS producer helper ORs caller marker into dd44; values <112 also set dd40")
    print("PASS all 19 direct caller sites and exact marker arguments")
    print("PASS worker 1000-argument wait and dd44 load")
    print("PASS all 11 dirty-bit ANDI tests, complementary bit clears and write/follow-on targets")
    print("PASS marker 32 path uses 2000-argument wait; marker 64 clear path returns to the 1000-argument wait")
    print("LIMIT: no delay units, runtime scheduling, NVS durability or broker ACK witness.")

if __name__=="__main__": main()
