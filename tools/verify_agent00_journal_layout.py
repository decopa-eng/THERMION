#!/usr/bin/env python3
"""Stage 123: verify ESP32-C3 ROM fingerprint and OTA journal integrity/layout control flow."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_COMMIT="2b9596864c24d57048f6ae2f8554dceb617c3241"
IDF_COMMIT="6db3dc25df7325c1c81b7cd7d4e42babff7a818e"
def sx(v,b):
    return v-(1<<b) if v&(1<<(b-1)) else v
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    a=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    fw=(a.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]=="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
    pos=24; seg=[]
    for _ in range(fw[1]):
        base,n=struct.unpack_from("<II",fw,pos);pos+=8
        seg.append((base,fw[pos:pos+n]));pos+=n
    def raw(addr,n):
        for base,b in seg:
            if base<=addr and addr+n<=base+len(b): return b[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def u16(addr): return int.from_bytes(raw(addr,2),"little")
    def u32(addr): return int.from_bytes(raw(addr,4),"little")
    def branch(addr):
        w=u32(addr);assert w&127==0x63
        imm=((w>>31)<<12)|(((w>>7)&1)<<11)|(((w>>25)&63)<<5)|(((w>>8)&15)<<1)
        return (addr+sx(imm,13))&0xffffffff, (w>>12)&7, (w>>15)&31, (w>>20)&31
    def addi(addr,rd,rs,imm):
        w=u32(addr)
        return (w&127)==0x13 and ((w>>7)&31)==rd and ((w>>15)&31)==rs and sx(w>>20,12)==imm and ((w>>12)&7)==0
    def lui(addr,rd,imm):
        w=u32(addr);return (w&127)==0x37 and ((w>>7)&31)==rd and (w&0xfffff000)==imm
    def c_lui(addr,rd,imm):
        h=u16(addr)
        if h&3!=1 or (h>>13)&7!=3 or (h>>7)&31!=rd or rd==2:return False
        return sx((((h>>12)&1)<<5)|((h>>2)&31),6)==imm
    def c_li(addr,rd,imm):
        h=u16(addr)
        if h&3!=1 or (h>>13)&7!=2 or (h>>7)&31!=rd:return False
        return sx((((h>>12)&1)<<5)|((h>>2)&31),6)==imm
    def c_lw(addr,rd,rs,off):
        h=u16(addr)
        if h&3!=0 or (h>>13)&7!=2:return False
        r=8+((h>>2)&7);base=8+((h>>7)&7)
        z=(((h>>10)&7)<<3)|(((h>>6)&1)<<2)|(((h>>5)&1)<<6)
        return (r,base,z)==(rd,rs,off)
    def c_addi(addr,rd,imm):
        h=u16(addr)
        if h&3!=1 or ((h>>13)&7)!=0 or ((h>>7)&31)!=rd:return False
        return sx((((h>>12)&1)<<5)|((h>>2)&31),6)==imm
    def lbu(addr,rd,rs,off):
        w=u32(addr)
        return (w&127)==3 and ((w>>12)&7)==4 and ((w>>7)&31)==rd and ((w>>15)&31)==rs and sx(w>>20,12)==off
    def c_add(addr,rd,rs):
        h=u16(addr)
        return (h&3)==2 and ((h>>13)&7)==4 and ((h>>12)&1)==1 and ((h>>7)&31)==rd and ((h>>2)&31)==rs
    def c_beqz_target(addr):
        h=u16(addr)
        assert (h&3)==1 and ((h>>13)&7)==6
        imm=(((h>>12)&1)<<8)|(((h>>10)&3)<<3)|(((h>>5)&3)<<6)|(((h>>3)&3)<<1)|(((h>>2)&1)<<5)
        return (addr+sx(imm,9))&0xffffffff
    def auipc_jalr(addr,at2):
        hi=u32(addr);lo=u32(at2)
        assert (hi&127)==0x17 and ((hi>>7)&31)==1
        assert (lo&127)==0x67 and ((lo>>7)&31)==1 and ((lo>>15)&31)==1
        return (addr+sx(hi&0xfffff000,32)+sx(lo>>20,12))&0xffffffff
    # ROM fingerprint: exact function call signatures + signed ESP-IDF C3 ROM maps.
    newlib=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld").read_text()
    rom=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.ld").read_text()
    crc_h=(a.idf_root/"components/esp_rom/include/esp32c3/rom/crc.h").read_text()
    assert "memset = 0x40000354;" in newlib
    assert "crc32_le = 0x40000628;" in rom
    assert "uint32_t crc32_le(uint32_t crc, uint8_t const *buf, uint32_t len);" in crc_h
    assert auipc_jalr(0x42011b8c,0x42011b90)==0x40000354
    assert auipc_jalr(0x42011e8a,0x42011e8e)==0x40000628
    assert auipc_jalr(0x42011e4c,0x42011e50)==0x40000354
    # Missing ota_journal_v2: compare return against ESP_ERR_NVS_NOT_FOUND (0x1102), then clear 2288 bytes.
    assert c_lui(0x42011b72,14,1) and addi(0x42011b74,14,14,258)
    target,fun,rs1,rs2=branch(0x42011b7c)
    assert (target,fun,rs1,rs2)==(0x42011e3e,1,10,14)
    assert c_lui(0x42011b80,12,1) and addi(0x42011b82,12,12,-1808)
    assert c_li(0x42011b86,11,0)
    # Successful reads validate magic, version and checksum; non-OK errors get a zeroed fallback.
    assert c_beqz_target(0x42011e3e)==0x42011e62
    assert c_lui(0x42011e40,12,1) and addi(0x42011e42,12,12,-1808)
    assert c_li(0x42011e46,11,0)
    # Magic 0x4f544131 at offset 0; schema version 2 at offset 4.
    assert c_lw(0x42011e62,14,8,0)
    assert lui(0x42011e64,15,0x4f544000) and addi(0x42011e68,15,15,305)
    t,f,rs1,rs2=branch(0x42011e6c);assert (t,f,rs1,rs2)==(0x42011e40,1,14,15)
    assert c_lw(0x42011e70,14,8,4) and c_li(0x42011e72,15,2)
    t,f,rs1,rs2=branch(0x42011e74);assert (t,f,rs1,rs2)==(0x42011e40,1,14,15)
    # CRC32 LE over the first 2,280 bytes, expected value stored at offset 2,280.
    assert c_lui(0x42011e78,15,1) and c_add(0x42011e7a,15,8)
    assert (u32(0x42011e7c)&127)==3 and ((u32(0x42011e7c)>>7)&31)==20
    assert sx(u32(0x42011e7c)>>20,12)==-1816
    assert c_lui(0x42011e80,12,1) and addi(0x42011e82,12,12,-1816)
    t,f,rs1,rs2=branch(0x42011e92);assert (t,f,rs1,rs2)==(0x42011e40,1,20,10)
    assert (u16(0x42011e96)&0xe003)==0xa001  # compressed unconditional jump
    # Four 568-byte fixed slots, state/status field at byte offset 564.
    assert c_lui(0x42011b94,15,1) and addi(0x42011b96,15,15,-1824)
    assert (u32(0x42011b9a)&127)==0x33 and ((u32(0x42011b9a)>>7)&31)==21
    assert c_lui(0x42011b94,15,1)
    w=u32(0x42011baa);assert (w&127)==3 and ((w>>7)&31)==26 and ((w>>15)&31)==8 and sx(w>>20,12)==564
    assert addi(0x42011bd0,8,8,568)
    assert 4*568==2272 and 2288-2272==16
    # Per-slot byte fields: status at +564, progress at +565; status 0 is skipped,
    # accepted status range is <=7, and progress is bounded by 100.
    assert lbu(0x42011baa,26,8,564)
    assert lbu(0x42011e98,15,8,565)
    t,f,rs1,rs2=branch(0x42011bb2);assert (t,f,rs1,rs2)==(0x42011e98,7,23,26)
    t,f,rs1,rs2=branch(0x42011e9c);assert (t,f,rs1,rs2)==(0x42011bb6,6,24,15)
    assert addi(0x42011ba6,24,0,100)
    # States 1..5 increment a per-journal count; states 6 and 7 take the other path.
    assert c_addi(0x42011bc8,15,-6)
    t,f,rs1,rs2=branch(0x42011bca);assert (t,f,rs1,rs2)==(0x42011bd0,7,25,15)
    assert c_addi(0x42011bce,20,1)
    t,f,rs1,rs2=branch(0x42011bda);assert (t,f,rs1,rs2)==(0x42011bea,7,15,20)
    # OTA status-sequence load asks for exactly 8 bytes and initializes local 64-bit default {1,0}.
    assert c_li(0x42011c14,12,8)
    assert c_li(0x42011c10,14,1) and c_li(0x42011c12,15,0)
    # Verify NVS NOT_FOUND literal definition in ESP-IDF v5.3.3.
    nvs_h=(a.idf_root/"components/nvs_flash/include/nvs.h").read_text()
    assert "ESP_ERR_NVS_NOT_FOUND" in nvs_h and "(ESP_ERR_NVS_BASE + 0x02)" in nvs_h
    print("PASS 3/3 ESP32-C3 ROM function call/address fingerprints")
    print("PASS 5/5 missing-key, read-error and CRC control-flow cut points")
    print("PASS 6/6 magic, version, CRC range and slot-layout assertions")
    print("PASS 3/3 fixed-slot journal and status-sequence structure checks")\n    print("PASS 8/8 per-slot status, progress and active-state counting checks")
    print("LIMIT: final 4 bytes of the 2,288-byte blob and vendor 5.3.3-dirty source differences remain unresolved")
if __name__=="__main__": main()
