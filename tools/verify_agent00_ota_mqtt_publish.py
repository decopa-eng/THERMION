#!/usr/bin/env python3
"""Stage 132: static proof of OTA -> up/ack -> ESP-MQTT publish ABI."""
import argparse, hashlib, json, struct, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_SHA="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
MQTT_SHA="cac1552e62b0474c162547b7cce345d7cd1aecfe"
def sx(x,n): return x-(1<<n) if x&(1<<(n-1)) else x
def main():
 ap=argparse.ArgumentParser(); ap.add_argument("fw",type=Path); ap.add_argument("idf",type=Path); ap.add_argument("mqtt",type=Path); a=ap.parse_args()
 m=json.loads((ROOT/"research/manifest.json").read_text()); row=next(x for x in m["images"] if x["version"]=="04.00.00.02")
 blob=(a.fw/row["path"]).read_bytes(); assert hashlib.sha256(blob).hexdigest()==row["sha256"]==FW_SHA
 p=24; seg=[]
 for _ in range(blob[1]):
  base,n=struct.unpack_from("<II",blob,p); p+=8; seg.append((base,blob[p:p+n])); p+=n
 def raw(addr,n):
  for b,d in seg:
   if b<=addr and addr+n<=b+len(d): return d[addr-b:addr-b+n]
  raise AssertionError(hex(addr))
 def h16(p): return int.from_bytes(raw(p,2),"little")
 def w(p): return int.from_bytes(raw(p,4),"little")
 def jal(p):
  x=w(p); assert x&127==0x6f
  z=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
  return (p+sx(z,21))&0xffffffff
 def addi(p,rd,rs,imm):
  x=w(p); return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and (x>>12)&7==0 and sx(x>>20,12)==imm
 def lui_addi(p,q,rd,rs,target):
  x=w(p); assert x&127==0x37 and (x>>7)&31==rs
  assert addi(q,rd,rs,sx(w(q)>>20,12))
  assert ((x&0xfffff000)+sx(w(q)>>20,12))&0xffffffff==target
 def c_mv(p,rd,rs):
  x=h16(p); return x&3==2 and (x>>13)&7==4 and (x>>12)&1==0 and (x>>7)&31==rd and (x>>2)&31==rs
 def c_li(p,rd,imm):
  x=h16(p); z=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
  return x&3==1 and (x>>13)&7==2 and (x>>7)&31==rd and z==imm
 def c_lw(p,rd,rs,off):
  x=h16(p)
  if x&3!=0 or (x>>13)&7!=2: return False
  d=8+((x>>2)&7); b=8+((x>>7)&7); z=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
  return (d,b,z)==(rd,rs,off)
 def load(p,f3,rd,rs,imm):
  x=w(p); return x&127==3 and (x>>12)&7==f3 and (x>>7)&31==rd and (x>>15)&31==rs and sx(x>>20,12)==imm
 def branch(p,f3,r1,r2,target):
  x=w(p); assert x&127==0x63
  z=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
  return (x>>12)&7==f3 and (x>>15)&31==r1 and (x>>20)&31==r2 and (p+sx(z,13))&0xffffffff==target
 def auipc_jalr(p,q):
  x=w(p); y=w(q); assert x&127==0x17 and y&127==0x67
  return (p+sx(x&0xfffff000,32)+sx(y>>20,12))&0xffffffff
 # Worker context and staged record layout.
 assert (w(0x4200d76a)&0xfffff000)==0x3fc96000 and addi(0x4200d864,8,8,736)
 assert c_lw(0x4200db86,10,8,0)             # worker context[0] is the client handle
 assert load(0x4200dab6,5,20,9,816)        # uint16 payload length, includes NUL
 assert load(0x4200daba,4,21,9,818)        # uint8 channel
 assert load(0x4200dabe,2,22,9,820)        # uint32 auxiliary metadata
 # Channel 3 selects output topic slot 7 (Stage 130: device/<serial>/up/ack).
 assert c_li(0x4200db58,14,3)
 assert branch(0x4200db5a,1,21,14,0x4200db16)
 assert lui_addi(0x4200db5e,0x4200db62,25,11,0x3fc96000+1453)
 # Register arguments at the exact callsite 0x4200db9a.
 assert c_li(0x4200db8c,15,0)             # a5 retain=false
 assert addi(0x4200db8e,13,20,-1)        # a3 length excludes stored trailing NUL
 assert lui_addi(0x4200db88,0x4200db92,12,21,0x3fc96000+1552) # a2 payload buffer
 assert c_mv(0x4200db96,11,25)           # a1 up/ack topic
 assert c_li(0x4200db98,14,1)             # a4 QoS 1
 assert jal(0x4200db9a)==0x42016f24      # a0 client, a1 topic, a2 data, a3 len, a4 QoS, a5 retain
 # Callee preserves all six public publish arguments.
 for pc,rd,rs in [(0x42016f36,8,10),(0x42016f3c,18,11),(0x42016f42,19,12),(0x42016f3e,9,13),(0x42016f44,20,14),(0x42016f46,21,15)]:
  assert c_mv(pc,rd,rs),(hex(pc),hex(h16(pc)))
 assert auipc_jalr(0x42016f56,0x42016f5a)==0x40000374
 assert jal(0x42016fc2)==0x420156c6
 # Publish helper passes store=false (A6=0), matching publish vs enqueue split.
 assert c_li(0x42016fb6,16,0)
 assert c_mv(0x42016fbe,12,19) and c_mv(0x42016fc0,10,8)
 # Queue compaction after publish: move remaining bytes to base of staging buffer.
 assert auipc_jalr(0x4200dc16,0x4200dc1a)==0x4000035c
 rom=(a.idf/"components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld").read_text()
 assert "strlen = 0x40000374;" in rom and "memmove = 0x4000035c;" in rom
 # Exact pinned upstream ESP-MQTT source contract for this six-argument function.
 gitmodules=(a.idf/".gitmodules").read_text()
 assert '[submodule "components/mqtt/esp-mqtt"]' in gitmodules and "url = ../../espressif/esp-mqtt.git" in gitmodules
 assert subprocess.check_output(["git","-C",str(a.idf),"ls-tree","HEAD","components/mqtt/esp-mqtt"],text=True).split()[2]==MQTT_SHA
 assert subprocess.check_output(["git","-C",str(a.mqtt),"rev-parse","HEAD"],text=True).strip()==MQTT_SHA
 src=(a.mqtt/"mqtt_client.c").read_text()
 assert "int esp_mqtt_client_publish(esp_mqtt_client_handle_t client, const char *topic, const char *data, int len, int qos, int retain)" in src
 assert "if (len <= 0 && data != NULL)" in src
 assert "mqtt_client_enqueue_publish(client, topic, data, len, qos, retain, false)" in src
 assert "if (esp_mqtt_write(client) != ESP_OK)" in src
 assert "outbox_set_tick(client->outbox, pending_msg_id, platform_tick_get_ms());" in src
 assert "outbox_set_pending(client->outbox, pending_msg_id, TRANSMITTED);" in src
 assert "MQTT_EVENT_PUBLISHED" in src
 print("PASS 3/3 outbound record metadata loads (length/channel/aux)")
 print("PASS 4/4 worker context/client handle and up/ack route selection")
 print("PASS 6/6 callsite ABI: client/topic/payload/len/QoS1/retain0")
 print("PASS 6/6 callee argument preservation plus strlen/publish-helper path")
 print("PASS 3/3 publish-vs-enqueue store flag and internal packet helper")
 print("PASS 2/2 ESP32-C3 ROM strlen/memmove bindings")
 print("PASS 7/7 pinned ESP-MQTT publish/outbox/write/PUBACK source contracts")
 print("LIMIT: broker acceptance, PUBACK arrival, server processing and physical network delivery remain unproven")
if __name__=="__main__": main()
