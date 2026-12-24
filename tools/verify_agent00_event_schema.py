#!/usr/bin/env python3
"""Stage 126: verify event-specific OTA JSON field/type validation."""
import argparse,hashlib,json,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sx(v,b):return v-(1<<b) if v&(1<<(b-1)) else v
def main():
 ap=argparse.ArgumentParser();ap.add_argument("firmware_root",type=Path);ap.add_argument("idf_root",type=Path);a=ap.parse_args()
 m=json.loads((ROOT/"research/manifest.json").read_text());row=next(x for x in m["images"] if x["version"]=="04.00.00.02")
 fw=(a.firmware_root/row["path"]).read_bytes()
 assert hashlib.sha256(fw).hexdigest()==row["sha256"]=="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
 pos=24;segs=[]
 for _ in range(fw[1]):
  base,n=struct.unpack_from("<II",fw,pos);pos+=8;segs.append((base,fw[pos:pos+n]));pos+=n
 def raw(addr,n):
  for base,b in segs:
   if base<=addr and addr+n<=base+len(b):return b[addr-base:addr-base+n]
  raise AssertionError(f"unmapped {addr:#x}")
 def u16(addr):return int.from_bytes(raw(addr,2),"little")
 def u32(addr):return int.from_bytes(raw(addr,4),"little")
 def cstr(addr):
  b=bytearray()
  for i in range(128):
   x=raw(addr+i,1)[0]
   if not x:break
   b.append(x)
  return b.decode("ascii")
 def jal(addr):
  x=u32(addr);assert x&127==0x6f
  im=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
  return (addr+sx(im,21))&0xffffffff
 def auipc_jalr(addr,next_addr):
  hi=u32(addr);lo=u32(next_addr)
  assert hi&127==0x17 and ((hi>>7)&31)==1
  assert lo&127==0x67 and ((lo>>7)&31)==1 and ((lo>>15)&31)==1
  return (addr+sx(hi&0xfffff000,32)+sx(lo>>20,12))&0xffffffff
 def lui(addr,rd,imm):
  x=u32(addr);return x&127==0x37 and (x>>7)&31==rd and x&0xfffff000==imm
 def addi(addr,rd,rs,imm):
  x=u32(addr);return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and (x>>12)&7==0 and sx(x>>20,12)==imm
 def c_bnez_target(addr):
  x=u16(addr);assert x&3==1 and (x>>13)&7==7
  imm=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
  return (addr+sx(imm,9))&0xffffffff
 def c_addi(addr,rd,imm):
  x=u16(addr);return x&3==1 and (x>>13)&7==0 and (x>>7)&31==rd and sx((((x>>12)&1)<<5)|((x>>2)&31),6)==imm
 def load_byte_12(addr):
  x=u32(addr);return x&127==3 and (x>>12)&7==4 and (x>>7)&31==10 and (x>>15)&31==10 and sx(x>>20,12)==12
 def sltiu_one(addr):
  x=u32(addr);return x&127==0x13 and (x>>12)&7==3 and (x>>7)&31==10 and (x>>15)&31==10 and sx(x>>20,12)==1
 # Exact key/event strings used by OTA event validator.
 strings={0x3c0f4278:"ota_upgrade",0x3c0f429c:"ota_device_status",0x3c0f5314:"cmd_id",0x3c0f5890:"status",0x3c0f4284:"biz_code",0x3c0fb7f0:"message",0x3c0f4290:"sequence",0x3c0f42b0:"release_version",0x3c0f431c:"components",0x3c0f4308:"hw0003"}
 for addr,value in strings.items():assert cstr(addr)==value,(hex(addr),cstr(addr),value)
 # Both event discriminators use the ESP32-C3 ROM strcmp entry.
 newlib=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld").read_text()
 assert "strcmp = 0x4000036c;" in newlib
 assert auipc_jalr(0x4200ca40,0x4200ca44)==0x4000036c
 assert auipc_jalr(0x4200cac4,0x4200cac8)==0x4000036c
 # First discriminator: compare event-name argument against "ota_upgrade".
 assert lui(0x4200ca36,25,0x3c0f4000) and addi(0x4200ca3a,11,25,632)
 assert cstr(0x3c0f4000+632)=="ota_upgrade"
 assert c_bnez_target(0x4200ca48)==0x4200caa6  # not ota_upgrade -> other event branch
 # Second discriminator: compare the same event-name argument against ota_device_status.
 assert lui(0x4200caba,11,0x3c0f4000) and addi(0x4200cabe,11,11,668)
 assert c_bnez_target(0x4200cacc)==0x4200cafa  # other event name -> alternate validation path
 # JSON field lookup wrapper precedes the type-test helpers in the event validator.
 getter=0x42046fd6
 for call in [0x4200ca54,0x4200ca70,0x4200ca84,0x4200ca98,0x4200cab0,0x4200cad8]:
  assert jal(call)==getter,(hex(call),hex(jal(call)))
 # JSON type-check helpers compare the node type at +12 against Number=8, String=16, Object=64.
 assert load_byte_12(0x42047216) and c_addi(0x4204721a,10,-8) and sltiu_one(0x4204721c)
 assert load_word_12(0x42047228) and c_addi(0x4204722c,10,-16) and sltiu_one(0x4204722e)
 assert load_word_12(0x4204723a) and addi(0x4204723e,10,10,-64) and sltiu_one(0x42047242)
 # ota_upgrade branch: cmd_id and status are strings; biz_code is numeric; message is a string.
 assert lui(0x4200ca4a,11,0x3c0f5000) and addi(0x4200ca4e,11,11,788)
 assert jal(0x4200ca58)==0x42047226
 assert lui(0x4200ca66,11,0x3c0f6000) and addi(0x4200ca6a,11,11,-1904)
 assert jal(0x4200ca74)==0x42047226
 assert lui(0x4200ca7a,11,0x3c0f4000) and addi(0x4200ca7e,11,11,644)
 assert jal(0x4200ca88)==0x42047214
 assert lui(0x4200ca8e,11,0x3c0fb000) and addi(0x4200ca92,11,11,2032)
 assert jal(0x4200ca9c)==0x42047226
 # Non-ota_upgrade branch: sequence is a number; ota_device_status branch requires release_version string.
 assert lui(0x4200caa6,11,0x3c0f4000) and addi(0x4200caaa,11,11,656)
 assert jal(0x4200cab4)==0x42047214
 assert lui(0x4200cace,11,0x3c0f4000) and addi(0x4200cad2,11,11,688)
 assert jal(0x4200cadc)==0x42047226
 # ota_device_status nested component map: components["hw0003"] must resolve to a String node.
 assert lui(0x4200cae2,11,0x3c0f4000) and addi(0x4200cae6,11,11,796)
 assert jal(0x4200caec)==getter
 assert lui(0x4200caf0,11,0x3c0f4000) and addi(0x4200caf4,11,11,776)
 # The compressed jump reuses the same object-field lookup and String type guard.
 h=u16(0x4200caf8)
 assert h&3==1 and ((h>>13)&7)==5
 imm=(((h>>12)&1)<<11)|(((h>>11)&1)<<4)|(((h>>9)&3)<<8)|(((h>>8)&1)<<10)|(((h>>7)&1)<<6)|(((h>>6)&1)<<7)|(((h>>3)&7)<<1)|(((h>>2)&1)<<5)
 assert (0x4200caf8+sx(imm,12))&0xffffffff==0x4200ca98
 assert jal(0x4200ca98)==getter and jal(0x4200ca9c)==0x42047226
 print("PASS 8/8 exact event/field string identities")
 print("PASS 2/2 event-name discriminator calls mapped to ESP32-C3 strcmp")
 print("PASS 6/6 JSON field lookups precede explicit type validation")
 print("PASS 3/3 JSON Number/String/Object type-check helper semantics")
 print("PASS 4/4 ota_upgrade field/type bindings")
 print("PASS 2/2 ota_device_status sequence/release_version type bindings")
 print("PASS 4/4 components.hw0003 nested object/string lookup cut-points")
 print("LIMIT: conditional/nested components schema and downstream server contract remain open")
if __name__=="__main__":main()
