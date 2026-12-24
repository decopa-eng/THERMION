#!/usr/bin/env python3
"""Stage 129: verify the versioned OTA JSON envelope builder and field ABI."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sx(v,b): return v-(1<<b) if v&(1<<(b-1)) else v
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    a=ap.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in m["images"] if x["version"]=="04.00.00.02")
    fw=(a.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]=="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
    pos=24;segs=[]
    for _ in range(fw[1]):
        base,n=struct.unpack_from("<II",fw,pos);pos+=8
        segs.append((base,fw[pos:pos+n]));pos+=n
    def raw(addr,n):
        for base,b in segs:
            if base<=addr and addr+n<=base+len(b):return b[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def u16(addr):return int.from_bytes(raw(addr,2),"little")
    def u32(addr):return int.from_bytes(raw(addr,4),"little")
    def cstr(addr):
        b=bytearray()
        for i in range(160):
            z=raw(addr+i,1)[0]
            if not z:break
            b.append(z)
        return b.decode("ascii")
    def jal(addr):
        x=u32(addr);assert x&127==0x6f,(hex(addr),hex(x))
        imm=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(imm,21))&0xffffffff
    def auipc_jalr(addr,nxt):
        hi=u32(addr);lo=u32(nxt)
        assert hi&127==0x17 and ((hi>>7)&31)==1
        assert lo&127==0x67 and ((lo>>7)&31)==1 and ((lo>>15)&31)==1
        return (addr+sx(hi&0xfffff000,32)+sx(lo>>20,12))&0xffffffff
    def c_mv(addr,rd,rs):
        x=u16(addr)
        return x&3==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs
    def lui(addr,rd,imm):
        x=u32(addr)
        return x&127==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==imm
    def c_addi4spn(addr,rd,imm):
        x=u16(addr)
        if x&3!=0 or ((x>>13)&7)!=0 or (8+((x>>2)&7))!=rd:return False
        val=(((x>>11)&3)<<4)|(((x>>7)&15)<<6)|(((x>>6)&1)<<2)|(((x>>5)&1)<<3)
        return val==imm
    def c_li(addr,rd,imm):
        x=u16(addr)
        return x&3==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and sx((((x>>12)&1)<<5)|((x>>2)&31),6)==imm
    def c_lw(addr,rd,base,off):
        x=u16(addr)
        if x&3!=0 or ((x>>13)&7)!=2:return False
        actual_rd=8+((x>>2)&7);actual_base=8+((x>>7)&7)
        actual_off=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
        return (actual_rd,actual_base,actual_off)==(rd,base,off)
    def c_sw(addr,rs,base,off):
        x=u16(addr)
        if x&3!=0 or ((x>>13)&7)!=6:return False
        actual_rs=8+((x>>2)&7);actual_base=8+((x>>7)&7)
        actual_off=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
        return (actual_rs,actual_base,actual_off)==(rs,base,off)
    def c_addi(addr,rd,imm):
        x=u16(addr)
        return x&3==1 and ((x>>13)&7)==0 and ((x>>7)&31)==rd and sx((((x>>12)&1)<<5)|((x>>2)&31),6)==imm
    def branch(addr):
        x=u32(addr);assert x&127==0x63
        imm=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        return (addr+sx(imm,13))&0xffffffff,(x>>12)&7,(x>>15)&31,(x>>20)&31
    def object_type_store(addr):
        x=u32(addr)
        return x&127==0x23 and ((x>>12)&7)==2 and ((x>>20)&31)==31 and ((x>>15)&31)==10 and sx(((x>>25)<<5)|((x>>7)&31),12)==12
    # Exact envelope keys/constants embedded in the firmware data image.
    strings={
      0x3c0f4238:"1.0",0x3c0f423c:"ver",0x3c0f4240:"msg_id",
      0x3c0f4248:"reply_to",0x3c0f4254:"payload",0x3c0f4274:"ack",
      0x3c0f4324:"ts",0x3c0f4378:"sub_type",0x3c0f437c:"type",
      0x3c0f4600:"sn",0x3c0f429c:"ota_device_status"
    }
    for addr,value in strings.items():assert cstr(addr)==value,(hex(addr),cstr(addr),value)
    # The OTA status producer calls the envelope builder with serial-context, type,
    # sub_type/event name, optional reply_to and payload-presence arguments.
    assert cstr(0x3c0f4274)=="ack"
    assert jal(0x4200cc0c)==0x4200c36a
    assert c_mv(0x4200cc02,14,8)   # a4 <- s0, payload-context
    assert c_mv(0x4200cc04,13,23)  # a3 <- s7, reply_to
    assert c_mv(0x4200cc06,12,9)   # a2 <- s1, event name -> sub_type
    assert u32(0x4200cc08)&127==0x13 and sx(u32(0x4200cc08)>>20,12)==813
    # Function prologue preserves argument identity: a0=sn, a1=type, a2=sub_type,
    # a3=reply_to, a4=payload-context.
    assert c_mv(0x4200c378,19,12)
    assert c_mv(0x4200c37a,9,14)
    assert c_mv(0x4200c384,21,10)
    assert c_mv(0x4200c386,20,11)
    assert c_mv(0x4200c388,18,13)
    # An empty Object node is allocated for the envelope root and tagged Object=64.
    assert jal(0x4200c420)==0x420471c6
    assert c_sw(0x420471d8,15,10,12)  # c.sw a5,12(a0): JSON Object tag 64
    # ver="1.0" and msg_id=<stack-local string object>.
    assert jal(0x4200c460)==0x42047176
    assert cstr(0x3c0f4238)=="1.0"
    assert c_addi4spn(0x4200c46a,12,20)
    assert jal(0x4200c472)==0x42047176
    # ts: parse an integer, divide by 1000, convert signed int64 to double,
    # then insert using the JSON Number setter. The source unit is not inferred.
    assert jal(0x4200c478)==0x42045d4e
    assert u32(0x4200c47c)&127==0x13 and ((u32(0x4200c47c)>>7)&31)==12 and sx(u32(0x4200c47c)>>20,12)==1000
    assert c_li(0x4200c480,13,0)
    assert auipc_jalr(0x4200c482,0x4200c486)==0x400007b4
    assert auipc_jalr(0x4200c48a,0x4200c48e)==0x400007f4
    libgcc=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld").read_text()
    assert "__divdi3 = 0x400007b4;" in libgcc and "__floatdidf = 0x400007f4;" in libgcc
    assert jal(0x4200c4a0)==0x42047102
    # sn uses the original a0 context and a string setter.
    assert jal(0x4200c4b2)==0x42047176
    assert c_mv(0x4200c4aa,12,21)
    # type=a1 ("ack"); sub_type=a2 (the selected event name).
    assert jal(0x4200c4c4)==0x42047176 and c_mv(0x4200c4bc,12,20)
    assert jal(0x4200c4d6)==0x42047176 and c_mv(0x4200c4ce,12,19)
    # payload is conditionally wrapped as an Object and inserted as a generic JSON node.
    assert jal(0x4200c4e2)==0x420471c6
    assert jal(0x4200c4f6)==0x42046fe0
    # reply_to is conditionally inserted as a String when the a3 input points to a value.
    assert branch(0x4200c4dc)==(0x4200c516,1,18,0)
    assert jal(0x4200c528)==0x42047176
    assert c_mv(0x4200c520,12,18)
    # msg_id is prepared by local helper/loop; only the ten-iteration loop and
    # String insertion are asserted. The runtime alphabet contents are not assumed.
    assert c_li(0x4200c3c4,23,10)
    assert c_addi(0x4200c3dc,8,1)
    assert branch(0x4200c3e4)==(0x4200c3d0,1,8,23)
    assert c_addi4spn(0x4200c3d0,14,8)
    # msg_id generator calls a helper that reads the ESP32-C3 SYSCON hardware RNG.
    assert auipc_jalr(0x4200c3c6,0x4200c3ca)==0x40387c2c
    assert lui(0x40387c48,15,0x60026000)
    assert u32(0x40387c4e)&127==0x13 and ((u32(0x40387c4e)>>7)&31)==15 and ((u32(0x40387c4e)>>15)&31)==15 and sx(u32(0x40387c4e)>>20,12)==176
    assert c_lw(0x40387c58,11,15,0) and c_lw(0x40387c68,10,15,0)
    assert auipc_jalr(0x40380d8a,0x40380d8e)==0x40000584
    assert auipc_jalr(0x40380db2,0x40380db6)==0x40000584
    rom=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.ld").read_text()
    assert "ets_get_cpu_frequency = 0x40000584;" in rom
    reg_base=(a.idf_root/"components/soc/esp32c3/include/soc/reg_base.h").read_text()
    syscon=(a.idf_root/"components/soc/esp32c3/include/soc/syscon_reg.h").read_text()
    assert any(line.split()[:2]==["#define","DR_REG_SYSCON_BASE"] and line.split()[-1]=="0x60026000" for line in reg_base.splitlines())
    assert any(line.split()[:2]==["#define","SYSCON_RND_DATA_REG"] and "+ 0x0B0)" in line for line in syscon.splitlines())
    assert (u32(0x4200c3d8)&127)==0x23 and ((u32(0x4200c3d8)>>12)&7)==0
    print("PASS 11/11 exact envelope key and constant strings")
    print("PASS 5/5 OTA envelope caller argument and prologue mappings")
    print("PASS 8/8 JSON envelope property setter and payload/reply_to branches")
    print("PASS 4/4 ts integer-divide and double conversion ROM/source bindings")
    print("PASS 4/4 msg_id local-buffer loop and String insertion checks")
    print("PASS 7/7 hardware RNG register, reads and CPU-frequency ROM map bindings")
    print("LIMIT: downstream transport, timestamp units, msg_id alphabet, and exact vendor dirty SDK remain unresolved")
if __name__=="__main__":main()
