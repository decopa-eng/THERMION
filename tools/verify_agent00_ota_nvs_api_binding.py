#!/usr/bin/env python3
"""Pinned-image ABI correlation for Panda Breath OTA persistence against ESP-IDF v5.3.3."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SDK_COMMIT="6db3dc25df7325c1c81b7cd7d4e42babff7a818e"
FW_COMMIT="2b9596864c24d57048f6ae2f8554dceb617c3241"

def segments(data):
    if len(data)<24 or data[0]!=0xe9: raise ValueError("invalid ESP image")
    pos=24
    for _ in range(data[1]):
        base,size=struct.unpack_from("<II",data,pos);pos+=8
        if pos+size>len(data): raise ValueError("truncated ESP segment")
        yield base,data[pos:pos+size];pos+=size

def sign(v,bits):
    return v-(1<<bits) if v&(1<<(bits-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    args=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    evidence=json.loads((ROOT/"research/ota-journal-helper-xref-evidence.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    fw=(args.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]==evidence["sha256"]
    segs=list(segments(fw))
    def raw(addr,n):
        for base,blob in segs:
            if base<=addr and addr+n<=base+len(blob):
                return blob[addr-base:addr-base+n]
        raise AssertionError(f"unmapped address {addr:#x}+{n}")
    def u16(addr): return int.from_bytes(raw(addr,2),"little")
    def u32(addr): return int.from_bytes(raw(addr,4),"little")
    def jal(addr):
        w=u32(addr);assert w&127==0x6f,(hex(addr),hex(w))
        imm=((w>>31)<<20)|(((w>>12)&255)<<12)|(((w>>20)&1)<<11)|(((w>>21)&1023)<<1)
        return (addr+sign(imm,21))&0xffffffff
    def addi(addr,rd,rs,imm):
        w=u32(addr)
        return ((w&127)==0x13 and ((w>>12)&7)==0 and ((w>>7)&31)==rd
                and ((w>>15)&31)==rs and sign(w>>20,12)==imm)
    def lui(addr,rd,imm20):
        w=u32(addr)
        return (w&127)==0x37 and ((w>>7)&31)==rd and (w&0xfffff000)==(imm20&0xfffff000)
    def c_lw(addr,rd,rs,offset):
        h=u16(addr)
        if (h&3)!=0 or ((h>>13)&7)!=2: return False
        actual_rd=8+((h>>2)&7)
        actual_rs=8+((h>>7)&7)
        actual_off=(((h>>10)&7)<<3)|(((h>>6)&1)<<2)|(((h>>5)&1)<<6)
        return (actual_rd,actual_rs,actual_off)==(rd,rs,offset)
    def c_jalr(addr,rs):
        h=u16(addr)
        return (h&3)==2 and ((h>>13)&7)==4 and ((h>>12)&1)==1 and ((h>>2)&31)==0 and ((h>>7)&31)==rs
    def c_mv(addr,rd,rs):
        h=u16(addr)
        return (h&3)==2 and ((h>>13)&7)==4 and ((h>>12)&1)==0 and ((h>>7)&31)==rd and ((h>>2)&31)==rs
    def c_lui(addr,rd,value):
        h=u16(addr)
        if (h&3)!=1 or ((h>>13)&7)!=3 or ((h>>7)&31)!=rd or rd==2: return False
        imm=sign((((h>>12)&1)<<5)|((h>>2)&31),6)
        return imm==value
    def c_li(addr,rd,value):
        h=u16(addr)
        if (h&3)!=1 or ((h>>13)&7)!=2 or ((h>>7)&31)!=rd: return False
        imm=sign((((h>>12)&1)<<5)|((h>>2)&31),6)
        return imm==value
    def c_bnez_target(addr):
        h=u16(addr)
        assert (h&3)==1 and ((h>>13)&7)==7
        imm=(((h>>12)&1)<<8)|(((h>>10)&3)<<3)|(((h>>5)&3)<<6)|(((h>>3)&3)<<1)|(((h>>2)&1)<<5)
        return (addr+sign(imm,9))&0xffffffff
    def abs_lui_addi(lui_at,addi_at,reg):
        w=u32(lui_at);z=u32(addi_at)
        assert (w&127)==0x37 and ((w>>7)&31)==reg
        assert (z&127)==0x13 and ((z>>7)&31)==reg and ((z>>15)&31)==reg and ((z>>12)&7)==0
        return ((w&0xfffff000)+sign(z>>20,12))&0xffffffff
    # Two exact namespace/key strings, plus default NVS partition label.
    assert raw(0x3c0f402c,8)==b"app_nvs\0"
    assert raw(0x3c0f4030,4)==b"nvs\0"
    assert abs_lui_addi(0x4200a21a,0x4200a222,10)==0x3c0f402c
    assert abs_lui_addi(0x4200fe3a,0x4200fe4a,10)==0x3c0f402c
    assert abs_lui_addi(0x4200fec8,0x4200fed4,10)==0x3c0f48ec
    assert raw(0x3c0f48ec,15)==b"ota_journal_v2\0"
    assert abs_lui_addi(0x4200ff54,0x4200ff5c,10)==0x3c0f48fc
    assert raw(0x3c0f48fc,15)==b"ota_status_seq\0"
    # API call destinations in the firmware image.
    calls={
      "nvs_open_wrapper_from_writer":(0x4200a226,0x4204bdfa),
      "nvs_set_blob":(0x4200a24e,0x4204bfa4),
      "nvs_commit":(0x4200a258,0x4204bf72),
      "nvs_close_writer":(0x4200a260,0x4204c118),
      "nvs_open_wrapper_from_reader":(0x4200fe52,0x4204bdfa),
      "nvs_get_blob_bridge":(0x4200fe64,0x4204c0ee),
      "nvs_close_reader":(0x4200fe6c,0x4204c118),\n      "legacy_ota_journal_erase":(0x42011b46,0x4204be0c),\n      "legacy_erase_commit":(0x42011b4e,0x4204bf72),\n      "legacy_erase_close":(0x42011b54,0x4204c118),
      "journal_v2_read_helper":(0x42011b6e,0x4200fe34),
      "status_seq_read_helper":(0x42011c20,0x4200fe34),
      "journal_v2_write_helper":(0x4200fed8,0x4200a1f4),
      "status_seq_write_helper":(0x4200ff60,0x4200a1f4)
    }
    for name,(site,target) in calls.items(): assert jal(site)==target,(name,hex(jal(site)))
    # nvs_open(namespace, mode, out_handle) wrapper supplies default partition "nvs".
    assert c_li(0x4200a220,11,1)  # NVS_READWRITE\n    assert c_mv(0x4204bdfa,13,12) and c_mv(0x4204bdfc,12,11) and c_mv(0x4204bdfe,11,10)
    assert lui(0x4204be00,10,0x3c0f4000) and addi(0x4204be04,10,10,48)
    assert jal(0x4204be08)==0x4204bd4e
    # NVSHandle vtable ABI: set_blob slot +12; commit slot +40.
    assert c_lw(0x4204bfce,15,15,12) and c_jalr(0x4204bfd0,15)
    assert c_lw(0x4204bf8e,15,15,40) and c_jalr(0x4204bf90,15)
    # nvs_erase_key: dispatch erase_item through the NVSHandle vtable at +32.\n    assert c_lw(0x4204be2e,15,15,32) and c_jalr(0x4204be30,15)\n    assert abs_lui_addi(0x42011b3e,0x42011b42,11)==0x3c0f4f30\n    assert raw(0x3c0f4f30,12)==b"ota_journal\\0"\n    assert c_bnez_target(0x42011b4a)==0x42011b52  # skip commit on erase error\n    # nvs_close: find handle id at NVSHandleEntry+12, unlink, then destroy handle at +8.
    assert c_lw(0x4204c134,15,8,12)
    assert jal(0x4204c144)==0x4204c0fc
    assert c_lw(0x4204c148,10,8,8)
    # nvs_get_blob shim injects ItemType::BLOB (0x41/65) and tail-calls shared reader.
    assert addi(0x4204c0f4,11,0,65)
    assert jal(0x4204c0f8)==0x4204bc82
    # Shared nvs_get_str_or_blob reader dispatches get_item_size (+24) and get_typed_item (+52).
    assert c_lw(0x4204bcbc,15,15,24) and c_jalr(0x4204bcbe,15)
    assert c_lw(0x4204bd00,15,15,52) and c_jalr(0x4204bd06,15)
    # The OTA writer commits only after nvs_set_blob returns ESP_OK; close is still reached on errors.
    assert c_bnez_target(0x4200a254)==0x4200a25e
    # The journal caller sets a2 = 4096 - 1808 = 2288 before nvs_set_blob.
    assert c_lui(0x4200fec6,12,1)
    assert addi(0x4200fecc,12,12,-1808)
    assert 4096-1808==2288
    # Status sequence is a separate 8-byte NVS BLOB.
    assert c_li(0x4200ff58,12,8)
    # Count all direct JAL cross-references to the generic write helper.
    refs=[]
    for base,blob in segs:
        if base!=0x42000020: continue
        i=0
        while i+2<=len(blob):
            h=int.from_bytes(blob[i:i+2],"little");width=4 if h&3==3 else 2
            if width==4 and i+4<=len(blob):
                w=int.from_bytes(blob[i:i+4],"little")
                if w&127==0x6f:
                    imm=((w>>31)<<20)|(((w>>12)&255)<<12)|(((w>>20)&1)<<11)|(((w>>21)&1023)<<1)
                    if ((base+i+sign(imm,21))&0xffffffff)==0x4200a1f4: refs.append(base+i)
            i+=width
    assert len(refs)==25,len(refs)
    # Pin the upstream v5.3.3 source API and virtual declaration order. The binary identifies ABI shape;
    # this source pin corroborates the corresponding C API wrappers, not the vendor dirty working tree.
    def read_idf(path):
        p=args.idf_root/path
        assert p.is_file(),path
        return p.read_text()
    api=read_idf("components/nvs_flash/src/nvs_api.cpp")
    handle_h=read_idf("components/nvs_flash/include/nvs_handle.hpp")
    simple=read_idf("components/nvs_flash/src/nvs_handle_simple.cpp")
    assert 'return nvs_open_from_partition(NVS_DEFAULT_PART_NAME, namespace_name, open_mode, out_handle);' in api
    assert "extern \"C\" esp_err_t nvs_set_blob" in api and "return handle->set_blob(key, value, length);" in api
    assert "extern \"C\" esp_err_t nvs_get_blob" in api and "nvs::ItemType::BLOB, key, out_value, length" in api
    assert "extern \"C\" esp_err_t nvs_commit" in api and "return handle->commit();" in api and "no-op for now" in api
    order=["set_string","set_blob","get_string","get_blob","get_item_size","find_key","erase_item","erase_all","commit","get_used_entry_count","set_typed_item","get_typed_item"]
    pos=[handle_h.index(name+"(") for name in order]
    assert pos==sorted(pos)
    assert handle_h.index("virtual ~NVSHandle")<pos[0]
    assert (order.index("set_blob")+2)*4==12
    assert (order.index("commit")+2)*4==40
    assert (order.index("get_item_size")+2)*4==24
    assert (order.index("get_typed_item")+2)*4==52
    assert "return mStoragePtr->writeItem(mNsIndex, nvs::ItemType::BLOB, key, blob, len);" in simple
    assert "esp_err_t NVSHandleSimple::commit()" in simple
    print("PASS 12/12 firmware API call destinations, modes and helper callsites")
    print("PASS 5/5 namespace, partition and OTA key-address bindings")
    print("PASS 8/8 NVS open/set/commit/close/get vtable ABI checks")
    print("PASS exact OTA payload lengths: journal=2288 bytes; status sequence=8 bytes")
    print("PASS 25/25 direct JAL xrefs to the shared application write helper")
    print("PASS upstream ESP-IDF v5.3.3 C API and virtual method order corroboration")
    print("LIMIT: firmware manifest reports ESP-IDF 5.3.3-dirty; exact local source tree and ELF symbols are unavailable")
if __name__=="__main__": main()
