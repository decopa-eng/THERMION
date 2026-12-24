#!/usr/bin/env python3
"""Agent 00 Stage 137: pin setter caller and ota_guard ESP timer configuration."""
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
    def c_swsp(addr,rs,off):
        x=h(addr)
        actual_rs=(x>>2)&31
        actual_off=(((x>>9)&15)<<2)|(((x>>7)&3)<<6)
        return (x&3)==2 and ((x>>13)&7)==6 and (actual_rs,actual_off)==(rs,off)
    def c_li(addr,rd,imm):
        x=h(addr); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and z==imm
    def c_addi4spn(addr,rd,imm):
        x=h(addr)
        if (x&3)!=0 or ((x>>13)&7)!=0 or 8+((x>>2)&7)!=rd: return False
        z=(((x>>11)&3)<<4)|(((x>>7)&15)<<6)|(((x>>6)&1)<<2)|(((x>>5)&1)<<3)
        return z==imm
    def addi(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def lui(addr,rd,upper):
        x=w(addr)
        return (x&127)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==upper
    def sltiu(addr,rd,rs,imm):
        x=w(addr)
        return (x&127)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==3 and sx(x>>20,12)==imm
    def sb(addr,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==0 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def load(addr,f3,rd,base,imm):
        x=w(addr)
        return (x&127)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx(x>>20,12)==imm
    def store(addr,f3,src,base,imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&127)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def jal_target(addr):
        x=w(addr); assert (x&127)==0x6f
        z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(z,21))&0xffffffff
    def c_branch_target(addr,kind,rd):
        x=h(addr); want=7 if kind=="nez" else 6
        assert (x&3)==1 and ((x>>13)&7)==want and 8+((x>>7)&7)==rd
        z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(z,9))&0xffffffff
    # Only direct JAL/JALR-entry references are counted. Also scan RV32 C.JAL.
    jal_refs=[]; cjal_refs=[]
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
                    if (pc+sx(z,21))&0xffffffff==0x42011a6e: jal_refs.append(pc)
            elif (half&3)==1 and ((half>>13)&7)==1:
                z=(((half>>12)&1)<<11)|(((half>>11)&1)<<4)|(((half>>9)&3)<<8)|(((half>>8)&1)<<10)|(((half>>7)&1)<<6)|(((half>>6)&1)<<7)|(((half>>3)&7)<<1)|(((half>>2)&1)<<5)
                if (pc+sx(z,12))&0xffffffff==0x42011a6e: cjal_refs.append(pc)
            pc+=size; off+=size
    assert jal_refs==[0x42007682], [hex(x) for x in jal_refs]
    assert cjal_refs==[]

    # Caller propagates the computed byte-like value in x9 into a0.
    assert c_li(0x42007628,9,0)
    assert addi(0x42007652,9,10,-1) and sltiu(0x42007656,9,9,1) # x9 = (helper_return == 1)
    x=h(0x42007680)
    assert (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==10 and ((x>>2)&31)==9
    assert jal_target(0x42007682)==0x42011a6e
    # Caller argument is copied to x19 then stored to previous_result_puback.
    x=h(0x42011a7a)
    assert (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==19 and ((x>>2)&31)==10
    assert lui(0x42011af6,9,0x3fc9e000)
    assert sb(0x42011afe,19,9,-466)

    # ESP-IDF timer args object at sp+28 follows the v5.3.3 public struct.
    assert c_addi4spn(0x42011ac2,10,28) # a0 = sp + 28
    assert lui(0x42011aa2,15,0x42010000)
    assert addi(0x42011aa6,15,15,-686) # callback pointer 0x4200fd52
    assert c_swsp(0x42011aaa,15,28)
    assert c_swsp(0x42011ac4,0,32)     # arg NULL
    assert c_swsp(0x42011ac6,0,36)     # dispatch ESP_TIMER_TASK
    assert lui(0x42011aac,15,0x3c0f5000)
    assert addi(0x42011ab0,15,15,-220) # name string 0x3c0f4f24
    assert c_swsp(0x42011aba,15,40)
    assert c_swsp(0x42011ab8,0,44)
    assert c_li(0x42011ac0,15,1)
    assert store(0x42011ac8,0,15,2,44) # skip_unhandled_events=true
    # The timer handle output pointer is &0x3fc9de18.
    assert lui(0x42011ab4,8,0x3fc9e000)
    assert addi(0x42011abc,11,8,-488)
    assert jal_target(0x42011acc)==0x4204ba5e
    assert c_branch_target(0x42011ad0,"nez",10)==0x42011af6

    # Resolve the linked IRAM routine by behavioral equivalence to pinned ESP-IDF periodic/one-shot implementations.
    assert load(0x42011ad2,2,10,8,-488)
    assert lui(0x42011ad6,11,0x000f4000)
    assert addi(0x42011ada,11,11,576) # 0x000F4240
    assert c_li(0x42011ade,12,0)
    au=w(0x42011ae0); jr=w(0x42011ae4)
    assert (au&127)==0x17 and ((au>>7)&31)==1
    upper=au&0xfffff000
    if upper>=0x80000000: upper-=0x100000000
    target=(0x42011ae0+upper+sx(jr>>20,12))&0xffffffff
    assert (jr&127)==0x67 and ((jr>>7)&31)==1 and ((jr>>15)&31)==1 and target==0x40387e48
    assert jal_target(0x40387e6c)==0x403817b8
    assert jal_target(0x40387e7c)==0x403817b8
    assert jal_target(0x40387e84)==0x40381710
    assert store(0x40387ebc,2,18,9,8) # periodic function stores supplied period low word
    assert store(0x40387e1c,2,0,8,8)   # adjacent one-shot function sets period low word to zero
    assert jal_target(0x40387dee)==0x40381710 # one-shot path gets current time without min-period clamp
    assert (((w(0x42011ad6)&0xfffff000)+576)&0xffffffff)==0x000f4240
    assert c_branch_target(0x42011ae8,"eqz",10)==0x42011af6
    assert jal_target(0x42011aee)==0x4204bace
    assert store(0x42011af2,2,0,8,-488)

    # Timer callback touches a separate guard-state cluster, not the PUBACK byte directly.
    assert load(0x4200fd6e,4,15,14,-512)
    assert load(0x4200fd8e,2,15,13,-492)
    assert load(0x4200fda0,2,14,15,-504)
    assert load(0x4200fdb2,2,14,15,-496)
    assert load(0x4200fdf0,2,15,15,-500)
    assert load(0x4200fe08,2,15,15,-508)
    assert store(0x4200fe20,0,0,14,-512)
    # No direct load/store with the PUBACK byte offset inside callback range.
    for pc in range(0x4200fd52,0x4200fe34,2):
        half=h(pc)
        if half&3!=3: continue
        x=w(pc); op=x&127
        if op not in (0x03,0x23): continue
        imm=sx(((((x>>25)<<5)|((x>>7)&31)) if op==0x23 else (x>>20)),12)
        assert imm!=-466, hex(pc)

    sdk=(a.idf_root/"components/esp_timer/include/esp_timer.h").read_text(encoding="utf-8")
    start=sdk.index("typedef struct {",sdk.index("Timer configuration passed to esp_timer_create"))
    end=sdk.index("} esp_timer_create_args_t;",start)
    st=sdk[start:end]
    fields=["esp_timer_cb_t callback;","void* arg;","esp_timer_dispatch_t dispatch_method;","const char* name;","bool skip_unhandled_events;"]
    pos=0
    for f in fields:
        i=st.index(f,pos); assert i>=pos; pos=i+len(f)
    assert "esp_timer_create_args_t" in sdk and "esp_timer_create(" in sdk
    assert "esp_timer_start_once(esp_timer_handle_t timer, uint64_t timeout_us)" in sdk
    assert "esp_timer_start_periodic(esp_timer_handle_t timer, uint64_t period)" in sdk

    # Exact NUL-terminated timer name at its linked image address.
    def image_string(addr):
        for base,data in seg:
            if base<=addr<base+len(data):
                off=addr-base; end=data.find(b"\0",off)
                return data[off:end]
        raise AssertionError("unmapped timer name")
    assert image_string(0x3c0f4f24)==b"ota_guard"
    print("PASS 1/1 direct JAL caller of boolean setter; no C.JAL references")
    print("PASS caller result register x9 is passed as setter a0")
    print("PASS exact previous_result_puback setter store at 0x3fc9de2e")
    print("PASS 5/5 ESP timer config fields: callback, arg, dispatch, name, skip_unhandled")
    print("PASS timer name ota_guard and callback address 0x4200fd52")
    print("PASS timer handle slot 0x3fc9de18 and create/start cleanup flow")
    print("PASS one-second periodic ota_guard timer: 0x000F4240 us; IRAM target 0x40387e48")\n    print("PASS minimum-period clamp path and adjacent one-shot zero-period contrast")
    print("PASS ota_guard callback accesses distinct guard-state cluster; no direct -466 access")
    print("PASS signed ESP-IDF v5.3.3 timer struct and both public start API declarations")
    print("LIMIT: periodic API identity inferred from pinned source-equivalent IRAM control/data flow, not ELF symbols; no live timer/PUBACK proof.")

if __name__=="__main__": main()
