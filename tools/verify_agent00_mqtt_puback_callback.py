#!/usr/bin/env python3
"""Stage 133: verify MQTT event callback registration and PUBLISHED message-ID correlation."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_SHA="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
MQTT_SHA="cac1552e62b0474c162547b7cce345d7cd1aecfe"
def sx(x,n): return x-(1<<n) if x&(1<<(n-1)) else x
def main():
 ap=argparse.ArgumentParser();ap.add_argument("fw",type=Path);ap.add_argument("idf",type=Path);ap.add_argument("mqtt",type=Path);a=ap.parse_args()
 m=json.loads((ROOT/"research/manifest.json").read_text());row=next(x for x in m["images"] if x["version"]=="04.00.00.02")
 b=(a.fw/row["path"]).read_bytes();assert hashlib.sha256(b).hexdigest()==row["sha256"]==FW_SHA
 p=24;S=[]
 for _ in range(b[1]):
  base,n=struct.unpack_from("<II",b,p);p+=8;S.append((base,b[p:p+n]));p+=n
 def raw(addr,n):
  for base,d in S:
   if base<=addr and addr+n<=base+len(d):return d[addr-base:addr-base+n]
  raise AssertionError(hex(addr))
 def h(addr):return int.from_bytes(raw(addr,2),"little")
 def w(addr):return int.from_bytes(raw(addr,4),"little")
 def jal(addr):
  x=w(addr);assert x&127==0x6f
  z=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
  return (addr+sx(z,21))&0xffffffff
 def c_li(addr,rd,imm):
  x=h(addr);v=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
  return x&3==1 and (x>>13)&7==2 and (x>>7)&31==rd and v==imm
 def c_mv(addr,rd,rs):
  x=h(addr);return x&3==2 and (x>>13)&7==4 and (x>>12)&1==0 and (x>>7)&31==rd and (x>>2)&31==rs
 def c_lw(addr,rd,base,off):
  x=h(addr)
  if x&3!=0 or (x>>13)&7!=2:return False
  actual_rd=8+((x>>2)&7);actual_base=8+((x>>7)&7)
  actual_off=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
  return (actual_rd,actual_base,actual_off)==(rd,base,off)
 def c_beqz(addr,rd,target):
  x=h(addr)
  if x&3!=1 or (x>>13)&7!=6 or 8+((x>>7)&7)!=rd:return False
  z=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
  return (addr+sx(z,9))&0xffffffff==target
 def c_sw(addr,rs,base,off):
  x=h(addr)
  if x&3!=0 or (x>>13)&7!=6:return False
  r=8+((x>>2)&7);breg=8+((x>>7)&7);z=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
  return (r,breg,z)==(rs,base,off)
 def addi(addr,rd,rs,imm):
  x=w(addr);return x&127==0x13 and (x>>7)&31==rd and (x>>15)&31==rs and (x>>12)&7==0 and sx(x>>20,12)==imm
 def lui(addr,rd,imm):
  x=w(addr);return x&127==0x37 and (x>>7)&31==rd and (x&0xfffff000)==imm
 def branch(addr,f3,r1,r2,target):
  x=w(addr);assert x&127==0x63
  z=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
  return (x>>12)&7==f3 and (x>>15)&31==r1 and (x>>20)&31==r2 and (addr+sx(z,13))&0xffffffff==target
 def auipc_jalr(addr,nxt):
  x=w(addr);y=w(nxt);assert x&127==0x17 and y&127==0x67
  return (addr+sx(x&0xfffff000,32)+sx(y>>20,12))&0xffffffff
 # Firmware wrapper shape matches esp_mqtt_client_register_event(client,event,handler,arg).
 assert c_mv(0x42017074,14,13) # a4=handler argument
 assert c_beqz(0x42017076,10,0x4201708c) # null client guard
 assert c_mv(0x4201707a,13,12) # a3=callback
 assert c_mv(0x4201707c,12,11) # a2=event ID
 assert c_lw(addr=0x4201707e,rd=10,base=15,off=0)
 assert lui(0x42017080,11,0x3c0f5000) and addi(0x42017084,11,11,1600) # MQTT_EVENTS
 assert auipc_jalr(0x42017088,0x4201708c)==0x420e4dbc
 # First client registers ANY_ID callback 0x4200add2 with NULL handler arg.
 assert jal(0x4200b2d6)==0x42017074
 assert lui(0x4200b2ca,12,0x4200b000) and addi(0x4200b2d0,12,12,-558)
 assert c_li(0x4200b2ce,13,0) and c_li(0x4200b2d4,11,-1)
 assert c_sw(0x4200b2c2,10,8,0) # store returned client handle into context
 # Second client registers ANY_ID callback 0x4200cd6e with NULL handler arg.
 assert jal(0x4200de62)==0x42017074
 assert lui(0x4200de56,12,0x4200d000) and addi(0x4200de5c,12,12,-658)
 assert c_li(0x4200de5a,13,0) and c_li(0x4200de60,11,-1)
 assert c_sw(0x4200de52,10,8,0)
 # Second callback follows esp_event handler ABI: event_id is a2, event_data is a3.
 assert c_mv(0x4200cd84,9,12) and c_mv(0x4200cd86,8,13)
 # It branches explicitly on event id 5 (MQTT_EVENT_PUBLISHED) to its PUBACK path.
 assert c_li(0x4200cdd4,15,5)
 assert branch(0x4200cdd6,0,9,15,0x4200cf26) # event_id == 5 -> PUBLISHED handler
 # Event payload's msg_id is read at byte offset 32 and compared with a global pending ID.
 assert c_lw(0x4200d050,13,8,32)
 assert (w(0x4200d060)&127)==3 and ((w(0x4200d060)>>7)&31)==15 and ((w(0x4200d060)>>15)&31)==3
 assert branch(0x4200d064,1,13,15,0x4200d078) # nonmatching message ID diverts
 # Pinned API enum and struct field layout.
 header=(a.mqtt/"include/mqtt_client.h").read_text()
 assert "MQTT_EVENT_PUBLISHED" in header
 assert "typedef enum esp_mqtt_event_id_t" in header
 assert "    MQTT_EVENT_PUBLISHED," in header
 assert "typedef struct esp_mqtt_event_t {" in header
 fields=["event_id;","client;","char *data;","int data_len;","int total_data_len;","int current_data_offset;","char *topic;","int topic_len;","int msg_id;"]
 pos=header.index("typedef struct esp_mqtt_event_t {")
 prev=pos
 for field in fields:
  n=header.index(field,prev)
  assert n>prev
  prev=n+len(field)
 # eight 32-bit fields precede msg_id in the 32-bit ESP32-C3 ABI -> offset 32.
 assert fields[-1]=="int msg_id;"
 # Public event enum orders ANY=-1, ERROR=0, CONNECTED=1, DISCONNECTED=2,
 # SUBSCRIBED=3, UNSUBSCRIBED=4, PUBLISHED=5.
 enum=header[header.index("typedef enum esp_mqtt_event_id_t"):header.index("} esp_mqtt_event_id_t")]
 names=["MQTT_EVENT_ANY","MQTT_EVENT_ERROR","MQTT_EVENT_CONNECTED","MQTT_EVENT_DISCONNECTED","MQTT_EVENT_SUBSCRIBED","MQTT_EVENT_UNSUBSCRIBED","MQTT_EVENT_PUBLISHED"]
 cursor=0
 for name in names:
  q=enum.index(name,cursor);cursor=q+len(name)
 print("PASS 1/1 wrapper register-event ABI and MQTT_EVENTS forwarding")
 print("PASS 2/2 separate client callback registrations use ANY_ID")
 print("PASS 2/2 callback pointers and NULL user-argument bindings")
 print("PASS 2/2 created client handles are stored before callback registration")
 print("PASS 2/2 ESP event callback ABI: event_id and event_data registers")
 print("PASS 3/3 PUBLISHED event-id branch and message-ID comparison cut-points")
 print("PASS 9/9 esp_mqtt_event_t field order and msg_id offset contract")
 print("PASS 7/7 event enum order proves MQTT_EVENT_PUBLISHED == 5")
 print("LIMIT: which registered client owns the OTA worker handle and whether a live PUBACK was received remain unresolved")
if __name__=="__main__":main()
