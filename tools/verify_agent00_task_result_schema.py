#!/usr/bin/env python3
"""Stage 128: verify the unnamed OTA task-result branch and conditional field rules."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]

def sx(v,b):
    return v-(1<<b) if v&(1<<(b-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    args=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    fw=(args.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]=="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
    pos=24; segs=[]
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
        out=bytearray()
        for i in range(200):
            b=raw(addr+i,1)[0]
            if not b:break
            out.append(b)
        return out.decode("ascii")
    def jal(addr):
        x=u32(addr);assert x&127==0x6f,(hex(addr),hex(x))
        imm=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(imm,21))&0xffffffff
    def auipc_jalr(addr,nxt):
        hi=u32(addr);lo=u32(nxt)
        assert hi&127==0x17 and ((hi>>7)&31)==1
        assert lo&127==0x67 and ((lo>>7)&31)==1 and ((lo>>15)&31)==1
        return (addr+sx(hi&0xfffff000,32)+sx(lo>>20,12))&0xffffffff
    def branch(addr):
        x=u32(addr);assert x&127==0x63,(hex(addr),hex(x))
        imm=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        return (addr+sx(imm,13))&0xffffffff,(x>>12)&7,(x>>15)&31,(x>>20)&31
    def c_bnez(addr):
        x=u16(addr);assert x&3==1 and (x>>13)&7==7
        imm=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(imm,9))&0xffffffff
    def c_beqz(addr):
        x=u16(addr);assert x&3==1 and (x>>13)&7==6
        imm=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(imm,9))&0xffffffff
    def lui(addr,rd,imm):
        x=u32(addr)
        return x&127==0x37 and (x>>7)&31==rd and (x&0xfffff000)==imm
    def addi(addr,rd,rs,imm):
        x=u32(addr)
        return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and (x>>12)&7==0 and sx(x>>20,12)==imm
    def c_addi(addr,rd,imm):
        x=u16(addr)
        return x&3==1 and (x>>13)&7==0 and (x>>7)&31==rd and sx((((x>>12)&1)<<5)|((x>>2)&31),6)==imm
    def load_byte_12(addr):
        x=u32(addr)
        return x&127==3 and (x>>12)&7==4 and (x>>7)&31==10 and (x>>15)&31==10 and sx(x>>20,12)==12
    def sltiu_one(addr):
        x=u32(addr)
        return x&127==0x13 and (x>>12)&7==3 and (x>>7)&31==10 and (x>>15)&31==10 and sx(x>>20,12)==1
    strings={
      0x3c0f42c0:"stage",0x3c0f42c8:"task_id",0x3c0f42d0:"progress",
      0x3c0f42dc:"error_code",0x3c0f5314:"cmd_id",0x3c0fb7f0:"message",
      0x3c0f42e8:"component_code",0x3c0f42f8:"component_sn",
      0x3c0f0e3c:"FAILED",0x3c0f4310:"CONFIRMED",0x3c0f4308:"hw0003",
      0x3c0f4278:"ota_upgrade",0x3c0f429c:"ota_device_status"
    }
    for addr,value in strings.items():assert cstr(addr)==value,(hex(addr),cstr(addr),value)
    # Third validator branch is reached after the two known event-name comparisons.
    assert auipc_jalr(0x4200cb70,0x4200cb74)==0x4000036c
    assert auipc_jalr(0x4200cbd8,0x4200cbdc)==0x4000036c
    assert auipc_jalr(0x4200cc68,0x4200cc6c)==0x4000036c
    newlib=(args.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld").read_text()
    assert "strcmp = 0x4000036c;" in newlib
    # Required core fields: task_id:Number, cmd_id:String, stage:String, progress:Number.
    assert jal(0x4200cb14)==0x42046fd6 and jal(0x4200cb18)==0x42047214
    assert jal(0x4200cb28)==0x42046fd6 and jal(0x4200cb2c)==0x42047226
    assert jal(0x4200cb36)==0x42047226
    assert jal(0x4200cb48)==0x42046fd6 and jal(0x4200cb4c)==0x42047214
    # The type helpers explicitly inspect the one-byte node tag at offset +12.
    assert load_byte_12(0x42047216) and c_addi(0x4204721a,10,-8) and sltiu_one(0x4204721c)
    assert load_byte_12(0x42047228) and c_addi(0x4204722c,10,-16) and sltiu_one(0x4204722e)
    # stage == FAILED selects error_code:String and the 22-entry allow-list check.
    assert lui(0x4200cb68,11,0x3c0f1000) and addi(0x4200cb6c,11,11,-452)
    assert auipc_jalr(0x4200cb70,0x4200cb74)==0x4000036c
    assert branch(0x4200cb78)==(0x4200cc74,1,10,0)
    assert jal(0x4200cb7e)==0x42047226
    assert branch(0x4200cb82)==(0x4200ca5e,0,10,0)
    assert jal(0x4200cb8a)==0x4201324c
    assert branch(0x4200cb8e)==(0x4200ca5e,0,10,0)
    # The allow-list is a pointer table of exactly 22 fixed error strings.
    table=0x3c100d20
    codes=[cstr(int.from_bytes(raw(table+i*4,4),"little")) for i in range(22)]
    expected=[
      "TASK_START_FAILED","DOWNLOAD_TIMEOUT","DOWNLOAD_FAILED","MANIFEST_INVALID",
      "PACKAGE_INVALID","PACKAGE_SIGNATURE_INVALID","PACKAGE_AUTH_FAILED",
      "PACKAGE_HASH_MISMATCH","PACKAGE_TARGET_MISMATCH","INSUFFICIENT_MEMORY",
      "IMAGE_TOO_LARGE","NO_APPLICABLE_TARGET","DEVICE_NOT_READY","HOST_WRITE_FAILED",
      "HOST_ACTIVATE_FAILED","HOST_BOOT_CHECK_FAILED","NODE_INSTALL_FAILED",
      "NODE_TRANSFER_TIMEOUT","NODE_APP_CHECK_TIMEOUT","NODE_APP_MISMATCH",
      "RESULT_UNCONFIRMED","INTERNAL_ERROR"
    ]
    assert codes==expected,(codes,expected)
    # FAILED branch: message is optional, but a present message must be String.
    assert jal(0x4200cb9c)==0x42046fd6
    assert branch(0x4200cbb2)==(0x4200cc32,1,24,0)
    assert jal(0x4200cc34)==0x42047226
    # component_code is optional; when present it is String and must equal hw0003.
    assert jal(0x4200cbac)==0x42046fd6
    assert branch(0x4200cbb6)==(0x4200cc52,1,22,0)
    assert jal(0x4200cc54)==0x42047226
    assert lui(0x4200cc60,11,0x3c0f4000) and addi(0x4200cc64,11,11,776)
    assert auipc_jalr(0x4200cc68,0x4200cc6c)==0x4000036c
    assert c_beqz(0x4200cc70)==0x4200cbba
    # Presence of component_sn is explicitly rejected by the observed branch.
    assert jal(0x4200cbc4)==0x42046fd6
    assert branch(0x4200cbc8)==(0x4200ca5e,1,10,0)
    # stage == CONFIRMED reuses the release_version + components.hw0003 checks.
    assert lui(0x4200cbd0,11,0x3c0f4000) and addi(0x4200cbd4,11,11,784)
    assert branch(0x4200cbe0)==(0x4200cace,0,10,0)
    print("PASS 13/13 exact field, discriminator and status strings")
    print("PASS 3/3 stage/error/component strcmp calls mapped to ESP32-C3 ROM")
    print("PASS 4/4 required core field lookup/type callsites")
    print("PASS 6/6 FAILED-gated error_code String and allow-list control-flow cut-points")
    print("PASS 22/22 immutable OTA failure-code table entries")
    print("PASS 4/4 optional message/component_code and component_sn presence guards")
    print("PASS 2/2 CONFIRMED stage reuse of release-version/components validation")
    print("LIMIT: third branch event name and server acceptance remain unresolved; static-only")
if __name__=="__main__":main()
