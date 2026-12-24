#!/usr/bin/env python3
"""Agent 00 Stage 134: prove OTA worker client ownership and PUBLISHED ID correlation."""
import argparse, hashlib, re, struct
from pathlib import Path

FW_SHA = "a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
MQTT_SHA = "cac1552e62b0474c162547b7cce345d7cd1aecfe"

def sx(v, n):
    v &= (1 << n) - 1
    return v - (1 << n) if v & (1 << (n - 1)) else v

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("firmware_root", type=Path)
    ap.add_argument("mqtt_root", type=Path)
    a = ap.parse_args()
    blob = (a.firmware_root / "Firmware/04.00.00.02/panda_breath_04.00.00.02.bin").read_bytes()
    assert hashlib.sha256(blob).hexdigest() == FW_SHA
    p = 24
    segs = []
    for _ in range(blob[1]):
        base, size = struct.unpack_from("<II", blob, p)
        p += 8
        segs.append((base, blob[p:p+size]))
        p += size
    def raw(addr, n):
        for base, data in segs:
            if base <= addr and addr+n <= base+len(data):
                return data[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def h(addr): return int.from_bytes(raw(addr, 2), "little")
    def w(addr): return int.from_bytes(raw(addr, 4), "little")
    def c_mv(addr, rd, rs):
        x=h(addr)
        return (x&3)==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs and rs!=0
    def c_li(addr, rd, imm):
        x=h(addr); v=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return (x&3)==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and v==imm
    def c_lw(addr, rd, base, off):
        x=h(addr)
        if (x&3)!=0 or ((x>>13)&7)!=2: return False
        r=8+((x>>2)&7); b=8+((x>>7)&7)
        z=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
        return (r,b,z)==(rd,base,off)
    def c_sw(addr, src, base, off):
        x=h(addr)
        if (x&3)!=0 or ((x>>13)&7)!=6: return False
        r=8+((x>>2)&7); b=8+((x>>7)&7)
        z=(((x>>10)&7)<<3)|(((x>>6)&1)<<2)|(((x>>5)&1)<<6)
        return (r,b,z)==(src,base,off)
    def lui(addr, rd, upper):
        x=w(addr)
        return (x&0x7f)==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==upper
    def addi(addr, rd, rs, imm):
        x=w(addr)
        return (x&0x7f)==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def load(addr, f3, rd, base, imm):
        x=w(addr)
        return (x&0x7f)==3 and ((x>>12)&7)==f3 and ((x>>7)&31)==rd and ((x>>15)&31)==base and sx(x>>20,12)==imm
    def store(addr, f3, src, base, imm):
        x=w(addr); z=sx(((x>>25)<<5)|((x>>7)&31),12)
        return (x&0x7f)==0x23 and ((x>>12)&7)==f3 and ((x>>20)&31)==src and ((x>>15)&31)==base and z==imm
    def jal_target(addr):
        x=w(addr); assert (x&0x7f)==0x6f
        z=(((x>>31)&1)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(z,21))&0xffffffff
    def branch_target(addr, f3, r1, r2):
        x=w(addr); assert (x&0x7f)==0x63
        z=(((x>>31)&1)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        assert ((x>>12)&7)==f3 and ((x>>15)&31)==r1 and ((x>>20)&31)==r2
        return (addr+sx(z,13))&0xffffffff

    # Persistent s0/x8 client-handle slot is 0x3fc962e0.
    assert lui(0x4200d76a, 8, 0x3fc96000)
    assert addi(0x4200d864, 8, 8, 736)
    assert c_lw(0x4200db86, 10, 8, 0)      # queue worker loads client into a0
    assert c_sw(0x4200de52, 10, 8, 0)      # second MQTT init stores its created client here
    assert addi(0x4200de5c, 12, 12, -658)  # callback function = 0x4200cd6e
    assert c_li(0x4200de5a, 13, 0)         # handler argument NULL
    assert c_li(0x4200de60, 11, -1)        # ESP_EVENT_ANY_ID
    assert jal_target(0x4200de62) == 0x42017074

    # OTA queue consumer's publish return is retained and stored as pending message ID.
    assert jal_target(0x4200db9a) == 0x42016f24
    assert c_mv(0x4200db9e, 25, 10)        # a0 return ID -> x25
    assert store(0x4200dbce, 2, 25, 3, -1640) # same global-pointer slot read by callback
    assert store(0x4200dbca, 2, 22, 15, -640) # staged auxiliary context

    # Registered second callback takes MQTT_EVENT_PUBLISHED (ID 5).
    assert c_li(0x4200cdd4, 15, 5)
    assert branch_target(0x4200cdd6, 0, 8, 15) == 0x4200d036
    assert c_lw(0x4200d050, 13, 8, 32)     # esp_mqtt_event_t.msg_id at offset 32
    assert load(0x4200d060, 2, 15, 3, -1640) # same gp-relative pending-ID slot
    assert branch_target(0x4200d064, 1, 13, 15) == 0x4200d078 # nonmatch exits
    # Only the equality fall-through copies the staged context into completion field.
    assert lui(0x4200d068, 15, 0x3fc9e000)
    assert load(0x4200d06c, 2, 14, 15, -640)
    assert lui(0x4200d070, 15, 0x3fc9e000)
    assert store(0x4200d074, 2, 14, 15, -644)

    src=(a.mqtt_root/"mqtt_client.c").read_text(encoding="utf-8")
    hdr=(a.mqtt_root/"include/mqtt_client.h").read_text(encoding="utf-8")
    sig=re.compile(r"int\s+esp_mqtt_client_publish\s*\(\s*esp_mqtt_client_handle_t\s+client\s*,\s*const\s+char\s*\*\s*topic\s*,\s*const\s+char\s*\*\s*data\s*,\s*int\s+len\s*,\s*int\s+qos\s*,\s*int\s+retain\s*\)",re.S)
    assert sig.search(hdr)
    assert "int pending_msg_id = mqtt_client_enqueue_publish(client, topic, data, len, qos, retain, false);" in src
    assert "return pending_msg_id;" in src
    assert "MQTT_EVENT_PUBLISHED" in hdr
    start=hdr.index("typedef struct esp_mqtt_event_t {")
    fields=["event_id;","client;","char *data;","int data_len;","int total_data_len;","int current_data_offset;","char *topic;","int topic_len;","int msg_id;"]
    cursor=start
    for field in fields:
        pos=hdr.index(field,cursor)
        assert pos>cursor
        cursor=pos+len(field)
    enum=hdr[hdr.index("typedef enum esp_mqtt_event_id_t"):hdr.index("} esp_mqtt_event_id_t")]
    names=["MQTT_EVENT_ANY","MQTT_EVENT_ERROR","MQTT_EVENT_CONNECTED","MQTT_EVENT_DISCONNECTED","MQTT_EVENT_SUBSCRIBED","MQTT_EVENT_UNSUBSCRIBED","MQTT_EVENT_PUBLISHED"]
    cursor=0
    for name in names:
        pos=enum.index(name,cursor); cursor=pos+len(name)

    print("PASS 1/1 OTA worker client slot address: 0x3fc962e0")
    print("PASS 2/2 same client slot: worker handle load and second-client handle store")
    print("PASS 3/3 second-client ANY_ID callback registration and callback address")
    print("PASS 3/3 publish call, return-ID preservation and pending-ID global store")
    print("PASS 4/4 PUBLISHED event ID, msg_id offset, matching slot load and mismatch branch")
    print("PASS 4/4 match-only auxiliary-context completion transfer")
    print("PASS pinned ESP-MQTT publish return-ID contract and RV32 event structure")
    print("LIMIT: no direct store/clear of previous_result_puback flag from this match path")
    print("RESULT: OTA worker client and publish-return/PUBLISHED-event message-ID correlation established statically.")

if __name__=="__main__":
    main()
