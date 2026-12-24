#!/usr/bin/env python3
"""Agent 00 Stage 138: prove OTA journal validation -> previous_result_puback clear paths."""
import argparse, hashlib, struct
from pathlib import Path

FW_SHA="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"

def sx(v,n):
    v &= (1<<n)-1
    return v-(1<<n) if v&(1<<(n-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    a=ap.parse_args()
    blob=(a.firmware_root/"Firmware/04.00.00.02/panda_breath_04.00.00.02.bin").read_bytes()
    assert hashlib.sha256(blob).hexdigest()==FW_SHA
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
    def lui(addr,rd,imm):
        x=w(addr)
        return (x&127)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==imm
    def load(addr,f3,rd,base,imm):
        x=w(addr)
        return (x&127)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx(x>>20,12)==imm
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_lui(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==3 and ((x>>7)&31)==rd and z==imm
    def c_addi(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==0 and ((x>>7)&31)==rd and z==imm
    def c_mv(addr,rd,rs):
        x=h(addr)
        return (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs
    def c_beqz_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==6 and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    def c_j_target(addr):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==5
        z=(((x>>12)&1)<<11)|(((x>>11)&1)<<4)|(((x>>9)&3)<<8)|(((x>>8)&1)<<10)|(((x>>7)&1)<<6)|(((x>>6)&1)<<7)|(((x>>3)&7)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,12))&0xffffffff
    def c_bnez_target(addr,rd):
        x=h(addr)
        assert (x&3)==1 and ((x>>13)&7)==7 and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    def branch(addr,f3,r1,r2):
        x=w(addr); assert (x&127)==0x63
        z=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(z,13))&0xffffffff
    def jal_target(addr):
        x=w(addr); assert (x&127)==0x6f
        z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(z,21))&0xffffffff
    def add_r(addr,rd,r1,r2):
        x=w(addr)
        return (x&127)==0x33 and ((x>>7)&31)==rd and ((x>>12)&7)==0 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2 and ((x>>25)&127)==0

    # Boolean setter input gates the journal bootstrap and a four-record/568-byte scan.
    assert branch(0x42011b26,0,19,0)==0x42011c96
    assert lui(0x42011b58,18,0x3fc99000)
    assert addi(0x42011b78,8,18,-1440)
    assert c_lui(0x42011b94,15,1) and addi(0x42011b96,15,15,-1824)
    assert add_r(0x42011b9a,21,8,15) # end = base + 2272
    assert c_li(0x42011b9e,20,0) and c_li(0x42011ba0,22,0)
    assert c_li(0x42011ba2,23,7) and c_li(0x42011ba4,25,1)
    assert addi(0x42011ba6,24,0,100)
    assert load(0x42011baa,4,26,8,564) # record state
    assert branch(0x42011bae,0,26,0)==0x42011bd0
    assert branch(0x42011bb2,7,23,26)==0x42011e98 # valid state <=7
    assert store(0x42011bba,0,0,9,-466) # state>7 falls through and clears
    assert load(0x42011bc2,4,15,8,564)
    assert c_mv(0x42011bc6,22,19) # remember setter's incoming boolean on invalid record
    assert c_addi(0x42011bc8,15,-6)
    assert branch(0x42011bca,7,25,15)==0x42011bd0
    assert c_addi(0x42011bce,20,1)
    assert addi(0x42011bd0,8,8,568)
    assert branch(0x42011bd4,1,8,21)==0x42011baa # four records
    assert c_li(0x42011bd8,15,1)
    assert branch(0x42011bda,7,15,20)==0x42011bea
    assert store(0x42011be2,0,0,9,-466) # >1 invalid state records
    assert load(0x42011bee,4,15,9,-466)
    assert c_bnez_target(0x42011bf6,15)==0x42011c0c

    # Valid-state path: bounded byte, four NUL spans, identity and special-state checks.
    assert load(0x42011e98,4,15,8,565)
    assert branch(0x42011e9c,6,24,15)==0x42011bb6 # byte > 100 => invalid
    assert addi(0x42011ea0,12,0,129) and addi(0x42011ea6,10,8,8)
    assert c_li(0x42011ea4,11,0)
    assert c_beqz_target(0x42011eb2,10)==0x42011bb6
    assert addi(0x42011eb6,22,8,137) and c_li(0x42011eba,12,12)
    assert c_li(0x42011ebc,11,0) and c_mv(0x42011ebe,10,22)
    assert c_beqz_target(0x42011ec8,10)==0x42011bb6
    assert addi(0x42011ecc,27,8,149) and addi(0x42011ed0,12,0,64)
    assert c_li(0x42011ed4,11,0) and c_mv(0x42011ed6,10,27)
    assert c_beqz_target(0x42011ee0,10)==0x42011bb6
    assert addi(0x42011ee4,12,0,256) and c_li(0x42011ee8,11,0)
    assert addi(0x42011eea,10,8,229)
    assert c_beqz_target(0x42011ef6,10)==0x42011bb6
    # Exact product identity and special-state-7 validator.
    assert branch(0x42011efa,0,26,23)==0x42011f5c
    assert lui(0x42011efe,11,0x3c0f5000)
    assert addi(0x42011f04,11,11,-196)
    assert addi(0x42011f08,10,8,213)
    assert addi(0x42011f02,12,0,13)
    assert branch(0x42011f14,1,10,0)==0x42011bb6
    assert jal_target(0x42011f5e)==0x4201324c
    assert c_bnez_target(0x42011f62,10)==0x42011efe
    assert c_j_target(0x42011f64)==0x42011bb6
    def image_string(addr):
        for base,data in seg:
            if base<=addr<base+len(data):
                off=addr-base; end=data.find(b"\0",off)
                return data[off:end]
        raise AssertionError("unmapped string")
    assert image_string(0x3c0f4f3c)==b"PANDA-BREATH"
    # NVS status-sequence read: special-case ESP_ERR_NVS_NOT_FOUND only with no invalid-record marker.
    assert lui(0x42011c0c,10,0x3c0f5000)
    assert addi(0x42011c18,10,10,-1796)
    assert jal_target(0x42011c20)==0x4200fe34
    assert c_beqz_target(0x42011c24,10)==0x42011c40
    assert c_lui(0x42011c26,15,1) and addi(0x42011c28,15,15,258)
    assert branch(0x42011c2c,1,10,15)==0x42011c34 # not NVS_NOT_FOUND
    assert branch(0x42011c30,0,22,0)==0x42011c40 # missing key, no invalid journal marker
    assert store(0x42011c38,0,0,9,-466) # other error or invalid marker -> clear
    # Sequence 2^53 limit is rechecked before publishing both mirrors.
    assert lui(0x42011c4e,15,0x00200000)
    assert branch(0x42011c52,7,14,15)==0x42011c62
    assert c_addi(0x42011c56,15,-1)
    assert branch(0x42011c58,1,14,15)==0x42011c6e
    assert c_li(0x42011c5c,15,-2)
    assert branch(0x42011c5e,7,15,13)==0x42011c6e
    assert store(0x42011c66,0,0,9,-466)
    assert store(0x42011c76,2,14,13,-560)
    assert store(0x42011c7a,2,15,13,-556)
    assert store(0x42011c82,2,14,13,-552)
    assert store(0x42011c86,2,15,13,-548)

    nvs=(a.idf_root/"components/nvs_flash/include/nvs.h").read_text(encoding="utf-8")
    assert "#define ESP_ERR_NVS_BASE                    0x1100" in nvs
    assert "#define ESP_ERR_NVS_NOT_FOUND" in nvs and "ESP_ERR_NVS_BASE + 0x02" in nvs

    assert image_string(0x3c0f48fc)==b"ota_status_seq"

    print("PASS Boolean-true setter path enters OTA journal recovery; false path skips it")
    print("PASS four-record table: 4 x 568-byte stride, state at offset 564")
    print("PASS state > 7 and aggregate >1-state path clear previous_result_puback")
    print("PASS state<=7 bounded byte, NUL-span, identity and special-state validator failure edges")
    print("PASS four bounded string spans (129/12/64/256 bytes) all gate invalid-record clear")
    print("PASS ota_status_seq 8-byte NVS read and 0x1102 (NVS_NOT_FOUND) exception")
    print("PASS read error/missing-key+invalid-record combination clears previous_result_puback")
    print("PASS stored 2^53 sequence ceiling check and four mirror publication stores")
    print("LIMIT: static only; no live broker/device or flash durability witness.")

if __name__=="__main__": main()
