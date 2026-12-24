#!/usr/bin/env python3
"""Agent 00 Stage 140: verify NVS worker launch result feeds previous_result_puback."""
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
    def sltiu(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==3 and sx(x>>20,12)==imm
    def lui(addr,rd,upper):
        x=w(addr)
        return (x&127)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==upper
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_mv(addr,rd,rs):
        x=h(addr)
        return (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs
    def jal_target(addr):
        x=w(addr); assert (x&127)==0x6f
        z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(z,21))&0xffffffff
    def string_at(addr):
        for base,data in seg:
            if base<=addr<base+len(data):
                off=addr-base; end=data.find(b"\\0",off)
                return data[off:end]
        raise AssertionError(f"unmapped string {addr:#x}")
    def find_abs_pair(target,callsite,window=72):
        hits=[]
        # Decode instruction boundaries from the beginning of the containing executable segment.
        s=next((x for x in seg if x[0]<=callsite<x[0]+len(x[1])),None)
        assert s
        base,data=s
        start=max(base,callsite-window)
        pc=base; off=0
        ins=[]
        while off+2<=len(data):
            half=int.from_bytes(data[off:off+2],"little")
            size=4 if half&3==3 else 2
            if size==4 and off+4<=len(data):
                x=int.from_bytes(data[off:off+4],"little")
                ins.append((pc,x))
            pc+=size; off+=size
        for i,(p1,x) in enumerate(ins):
            if p1<start or p1>=callsite or (x&127)!=0x37: continue
            rd=(x>>7)&31; upper=x&0xfffff000
            for p2,y in ins[i+1:]:
                if p2>=callsite: break
                if (y&0x707f)!=0x13 or ((y>>7)&31)!=rd or ((y>>15)&31)!=rd or ((y>>12)&7)!=0: continue
                if (upper+sx(y>>20,12))&0xffffffff==target: hits.append((p1,p2,rd))
        return hits
    # Parent calls generic worker launcher with the "nvs" worker callback/name.
    assert jal_target(0x4200764e)==0x420e7cc0
    cb=find_abs_pair(0x4200a64a,0x4200764e)
    name=find_abs_pair(0x3c0f4030,0x4200764e)
    assert cb and name,(cb,name)
    assert string_at(0x3c0f4030)==b"nvs"
    # Exact helper return normalization and transfer to Boolean setter.
    assert addi(0x42007652,9,10,-1)
    assert sltiu(0x42007656,9,9,1)
    assert c_mv(0x42007680,10,9)
    assert jal_target(0x42007682)==0x42011a6e
    assert lui(0x42011af6,9,0x3fc9e000)
    x=w(0x42011afe); z=sx(((x>>25)<<5)|((x>>7)&31),12)
    assert (x&127)==0x23 and ((x>>12)&7)==0 and ((x>>20)&31)==19 and ((x>>15)&31)==9 and z==-466

    # The callback uses the common NVS writer and a periodic delay helper.
    calls=[]
    for base,data in seg:
        if not 0x42000000<=base<0x43000000: continue
        off=0; pc=base
        while off+4<=len(data):
            half=int.from_bytes(data[off:off+2],"little")
            size=4 if half&3==3 else 2
            if size==4:
                x=int.from_bytes(data[off:off+4],"little")
                if (x&127)==0x6f:
                    z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
                    dest=(pc+sx(z,21))&0xffffffff
                    if 0x4200a64a<=pc<0x4200a820 and dest==0x4200a1f4: calls.append(pc)
            pc+=size; off+=size
    assert len(calls)>=5, [hex(x) for x in calls]
    # Callback name and NVS key strings establish what this worker persists.
    keys={
      0x3c0f4054:b"wifi_info",
      0x3c0f4060:b"hotspot_ip",
      0x3c0f406c:b"device_auth",
      0x3c0f4070:b"ce_auth",
      0x3c0f4078:b"sign",
      0x3c0f4080:b"ntc_bit",
      0x3c0f4088:b"bambu_mqtt_info",
      0x3c0f4098:b"ha_mqtt_info",
      0x3c0f40a8:b"ui_info",
      0x3c0f40b0:b"moonraker_info"
    }
    for addr,value in keys.items(): assert string_at(addr)==value,(hex(addr),string_at(addr))
    # No direct load/store of previous_result_puback in this NVS worker range.
    for pc in range(0x4200a64a,0x4200a820,2):
        half=h(pc)
        if half&3!=3: continue
        x=w(pc); op=x&127
        if op not in (0x03,0x23): continue
        imm=sx(((((x>>25)<<5)|((x>>7)&31)) if op==0x23 else (x>>20)),12)
        assert imm!=-466,hex(pc)
    print("PASS NVS callback entry 0x4200a64a and exact worker name string 'nvs'")
    print("PASS parent launch helper 0x420e7cc0 receives callback/name pointers")
    print("PASS helper return is normalized exactly as (return == 1)")
    print("PASS Boolean is passed to setter 0x42011a6e and stored to previous_result_puback")
    print(f"PASS NVS worker calls common NVS blob writer at {len(calls)} direct callsites")
    print("PASS 10 exact NVS key strings: wifi/hotspot/auth/sign/ntc/Bambu/HA/UI/Moonraker")
    print("PASS NVS worker has no direct access to previous_result_puback byte")
    print("LIMIT: generic launcher is not assigned a public xTaskCreate symbol; no live PUBACK/device/flash witness.")

if __name__=="__main__": main()
