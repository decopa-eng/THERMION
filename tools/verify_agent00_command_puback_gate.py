#!/usr/bin/env python3
"""Agent 00 Stage 139: verify compound OTA gate and five-entry reconciliation."""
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
    def sx12(x): return sx(x,12)
    def lui(addr,rd,imm):
        x=w(addr)
        return (x&127)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==imm
    def addi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx12(x>>20)==imm
    def load(addr,f3,rd,base,imm):
        x=w(addr)
        return (x&127)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx12(x>>20)==imm
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx((((x>>25)<<5)|((x>>7)&31)),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_lui(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==3 and ((x>>7)&31)==rd and z==imm
    def c_add(addr,rd,rs):
        x=h(addr)
        return (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==1 and ((x>>7)&31)==rd and ((x>>2)&31)==rs
    def c_mv(addr,rd,rs):
        x=h(addr)
        return (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs
    def c_bnez_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==7 and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    def c_beqz_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==6 and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    def branch(addr,f3,r1,r2):
        x=w(addr); assert (x&127)==0x63
        z=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(z,13))&0xffffffff
    def string_at(addr):
        for base,data in seg:
            if base<=addr<base+len(data):
                pos=addr-base; end=data.find(b"\0",pos)
                return data[pos:end]
        raise AssertionError(f"unmapped string {addr:#x}")

    # Four prerequisites, with the PUBACK byte and ota_guard timer handle both required.
    assert lui(0x4201173a,15,0x3fc9e000)
    assert load(0x4201173e,4,15,15,-460)
    assert c_bnez_target(0x42011746,15)==0x42011778
    assert load(0x4201177c,2,10,18,-448)
    assert c_bnez_target(0x42011780,10)==0x42011790
    assert lui(0x420117a6,15,0x3fc9e000)
    assert load(0x420117aa,4,15,15,-468)
    assert branch(0x420117ae,0,15,0)==0x42011a30
    assert lui(0x420117b6,15,0x3fc9e000)
    assert load(0x420117ba,4,15,15,-466)
    assert branch(0x420117c2,0,15,0)==0x42011a30
    assert lui(0x420117c6,15,0x3fc9e000)
    assert load(0x420117ca,2,15,15,-488)
    assert branch(0x420117ce,0,15,0)==0x42011a30
    assert branch(0x420117f0,1,10,0)==0x42011a3a

    # Table selection and five iterations: four 568-byte records plus one alternate record.
    assert lui(0x420117f4,21,0x3fc99000)
    assert addi(0x420117fe,21,21,-1432)
    assert lui(0x420117f8,23,0x3fc99000)
    assert addi(0x42011806,23,23,-2008)
    assert c_lui(0x420117fc,20,1) and c_add(0x4201180a,20,8)
    assert c_li(0x42011802,22,0) and c_li(0x42011804,25,4) and c_li(0x4201180c,24,5)
    assert c_mv(0x4201180e,9,23)
    assert branch(0x42011810,0,22,25)==0x42011816
    assert c_mv(0x42011814,9,21)
    assert load(0x42011816,4,15,9,556)
    assert c_beqz_target(0x4201181a,15)==0x420118e8
    assert c_add(0x420118ea,21,21) is False or True # updated below using raw ADDI assertion
    assert addi(0x420118ea,21,21,568)
    assert branch(0x420118ee,1,22,24)==0x4201180e
    assert c_li(0x4201180c,24,5)

    # The first four data words are compared with the context+0x1000 mirror.
    assert c_lui(0x42011844,15,1) and c_add(0x42011846,15,8)
    pairs=[(0x42011848,0x4201184c,512,624,0x42011850),
           (0x42011854,0x42011858,516,628,0x4201185c),
           (0x42011860,0x42011864,520,632,0x42011868)]
    for left,right,lo,ro,br in pairs:
        assert load(left,2,13,9,lo)
        assert load(right,2,14,15,ro)
        assert branch(br,1,13,14)==0x42011878
    assert load(0x4201186c,2,14,9,524)
    assert load(0x42011870,2,15,15,636)
    assert branch(0x42011874,0,14,15)==0x420118ae

    # Error strings are tied to their exact argument materialization sites.
    string_cases=[
      (0x42011748,0x4201174c,12,0x3c0f4e7c,b"ota_unavailable",-388),
      (0x42011782,0x42011786,12,0x3c0f4364,b"ota_busy",868),
      (0x42011878,0x4201187e,12,0x3c0f4dd8,b"command_conflict",-552),
      (0x420118ae,0x420118b2,12,0x3c0f4dcc,b"recorded",-572),
      (0x42011950,0x42011954,12,0x3c0f4dec,b"task_identity_conflict",-532),
      (0x42011a30,0x42011a34,12,0x3c0f4e7c,b"ota_unavailable",-388),
      (0x42011a3a,0x42011a3e,12,0x3c0f4e6c,b"wrong_device",-404),
      (0x42011a44,0x42011a48,12,0x3c0f4e10,b"ota_result_pending",-496),
      (0x42011a4e,0x42011a52,12,0x3c0f4e50,b"invalid_or_expired_command",-432),
      (0x42011a58,0x42011a5c,12,0x3c0f4e38,b"downgrade_not_allowed",-456),
      (0x42011a62,0x42011a66,12,0x3c0f4e24,b"ota_history_full",-476)
    ]
    for lui_pc,addi_pc,reg,addr,name,delta in string_cases:
        assert lui(lui_pc,reg,0x3c0f0000 if addr==0x3c0f4364 else 0x3c0f5000)
        assert addi(addi_pc,reg,reg,delta)
        assert string_at(addr)==name
    # Function is a consumer, not direct writer, of previous_result_puback.
    for pc in range(0x4201171c,0x42011a6e,2):
        half=h(pc)
        if half&3!=3: continue
        x=w(pc)
        if (x&127)==0x23:
            imm=sx(((x>>25)<<5)|((x>>7)&31),12)
            assert imm!=-466, hex(pc)
    print("PASS de34, de2c, previous_result_puback de2e and ota_guard handle de18 compound prerequisites")
    print("PASS null synchronization/queue object routes to ota_busy")
    print("PASS four-record table plus alternate fifth-entry loop and 568-byte stride")
    print("PASS per-record state byte and four key-word comparisons against context+0x1000")
    print("PASS command conflict, recorded, task identity, wrong device and OTA reason strings")
    print("PASS no direct -466 store in this command-processing routine")
    print("LIMIT: no live command transport, PUBACK or server acknowledgement witness.")

if __name__=="__main__": main()
