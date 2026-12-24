#!/usr/bin/env python3
"""Stage 125: trace persistent OTA sequence IDs into ota_device_status JSON."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_COMMIT="2b9596864c24d57048f6ae2f8554dceb617c3241"
IDF_COMMIT="6db3dc25df7325c1c81b7cd7d4e42babff7a818e"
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
        out=bytearray()
        for i in range(128):
            x=raw(addr+i,1)[0]
            if not x:break
            out.append(x)
        return out.decode("ascii")
    def jal(addr):
        x=u32(addr);assert x&127==0x6f,(hex(addr),hex(x))
        imm=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(imm,21))&0xffffffff
    def auipc_jalr(addr,at2):
        hi=u32(addr);lo=u32(at2)
        assert hi&127==0x17 and ((hi>>7)&31)==1
        assert lo&127==0x67 and ((lo>>7)&31)==1 and ((lo>>15)&31)==1
        return (addr+sx(hi&0xfffff000,32)+sx(lo>>20,12))&0xffffffff
    def c_addi4spn(addr,rd,imm):
        x=u16(addr)
        if x&3!=0 or (x>>13)&7!=0 or 8+((x>>2)&7)!=rd:return False
        z=(((x>>11)&3)<<4)|(((x>>7)&15)<<6)|(((x>>6)&1)<<2)|(((x>>5)&1)<<3)
        return z==imm
    def c_lwsp(addr,rd,off):
        x=u16(addr)
        if x&3!=2 or (x>>13)&7!=2 or (x>>7)&31!=rd:return False
        z=(((x>>12)&1)<<5)|(((x>>4)&7)<<2)|(((x>>2)&3)<<6)
        return z==off
    def c_mv(addr,rd,rs):
        x=u16(addr)
        return x&3==2 and (x>>13)&7==4 and (x>>12)&1==0 and (x>>7)&31==rd and (x>>2)&31==rs
    def lui(addr,rd,imm):
        x=u32(addr);return x&127==0x37 and (x>>7)&31==rd and (x&0xfffff000)==imm
    def addi(addr,rd,rs,imm):
        x=u32(addr);return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and (x>>12)&7==0 and sx(x>>20,12)==imm
    # The strings are part of the exact firmware image, not inferred from symbol names.
    assert cstr(0x3c0f4290)=="sequence"
    assert cstr(0x3c0f429c)=="ota_device_status"
    assert cstr(0x3c0f4254)=="payload"
    # All three OTA coordinator allocator callsites pass the same 64-bit output slot (sp+24).
    for call,prep in [(0x420123e2,0x420123e0),(0x42012422,0x42012420),(0x42012574,0x42012572)]:
        assert c_addi4spn(prep,10,24),(hex(prep),hex(u16(prep)))
        assert jal(call)==0x4200ff08,(hex(call),hex(jal(call)))
    # Common report path loads the 64-bit result pair and converts uint64 -> double.
    assert c_lwsp(0x420127f4,10,24)
    assert c_lwsp(0x420127f6,11,28)
    assert auipc_jalr(0x420127f8,0x420127fc)==0x40000804
    rom=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld").read_text()
    assert "__floatundidf = 0x40000804;" in rom
    # Pass the double's two ABI words with JSON property name "sequence" to 0x42047102.
    assert c_mv(0x42012800,13,11)
    assert lui(0x42012802,11,0x3c0f4000)
    assert c_mv(0x42012806,12,10)
    assert addi(0x42012808,11,11,656)
    assert c_mv(0x4201280c,10,8)
    assert jal(0x4201280e)==0x42047102
    # The wrapper creates a numeric value from the double, then inserts it into the object by key.
    assert jal(0x42047114)==0x4204707a
    assert c_mv(0x4204711e,11,18)
    assert c_mv(0x42047120,10,9)
    assert jal(0x42047122)==0x42046406
    # The enclosing report helper receives the "ota_device_status" event name and the JSON object.
    assert c_mv(0x42012816,13,10)
    assert lui(0x42012818,10,0x3c0f4000)
    assert c_mv(0x4201281c,14,11)
    assert c_mv(0x42012820,12,8)
    assert addi(0x42012824,10,10,668)
    assert jal(0x42012828)==0x4200c9f2
    # The OTA event builder preserves the named object and uses JSON-value helpers.
    assert c_mv(0x4200ca0a,9,10) and c_mv(0x4200ca0e,8,12)
    assert jal(0x4200ca16)==0x4200c870
    assert jal(0x4200ca30)==0x42047238
    print("PASS 3/3 OTA allocator callsites share the same 64-bit output slot")
    print("PASS 2/2 exact event and JSON property string bindings")
    print("PASS 1/1 uint64-to-double call mapped to ESP32-C3 ROM libgcc")
    print("PASS 7/7 double argument and JSON numeric-property insertion ABI checks")
    print("PASS 5/5 ota_device_status event-builder argument/call-flow checks")
    print("LIMIT: downstream transport and server-side event schema remain outside this static slice")
if __name__=="__main__":main()
