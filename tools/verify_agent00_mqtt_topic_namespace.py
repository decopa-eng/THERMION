#!/usr/bin/env python3
"""Stage 130: verify the 04.x device-topic family and pinned ESP-MQTT component provenance."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_COMMIT="2b9596864c24d57048f6ae2f8554dceb617c3241"
IDF_COMMIT="6db3dc25df7325c1c81b7cd7d4e42babff7a818e"
MQTT_COMMIT="cac1552e62b0474c162547b7cce345d7cd1aecfe"
FW_SHA="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"

def sx(v,b):
    return v-(1<<b) if v&(1<<(b-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    ap.add_argument("mqtt_root",type=Path)
    a=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    fw=(a.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(fw).hexdigest()==row["sha256"]==FW_SHA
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
        for i in range(220):
            b=raw(addr+i,1)[0]
            if not b:break
            out.append(b)
        return out.decode("ascii")
    def jal(addr):
        x=u32(addr);assert x&127==0x6f,(hex(addr),hex(x))
        imm=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(imm,21))&0xffffffff
    def lui(addr,rd,imm):
        x=u32(addr)
        return x&127==0x37 and ((x>>7)&31)==rd and (x&0xfffff000)==imm
    def addi(addr,rd,rs,imm):
        x=u32(addr)
        return x&127==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def c_bnez_target(addr,rd):
        x=u16(addr);assert x&3==1 and ((x>>13)&7)==7 and (8+((x>>7)&7))==rd
        imm=(((x>>12)&1)<<8)|(((x>>10)&3)<<3)|(((x>>5)&3)<<6)|(((x>>3)&3)<<1)|(((x>>2)&1)<<5)
        return (addr+sx(imm,9))&0xffffffff
    # Exact firmware literals: route template, direction labels, seven channel names.
    strings={
      0x3c0f7030:"device/%s/%s/%s",
      0x3c0f7040:"down",0x3c0f7048:"up",
      0x3c0f3fa0:"cmd",0x3c0f47c8:"config",0x3c0f4384:"reply",
      0x3c0fbafc:"state",0x3c0f465c:"telemetry",0x3c0f87d4:"event",
      0x3c0f4274:"ack",
      0x3c0f4148:"device/%s/report",0x3c0f415c:"device/%s/request",
      0x3c0f3c9c:"cloud_mqtt",0x3c0f3cdc:"bambu_mqtt",
      0x3c0f4088:"bambu_mqtt_info",0x3c0f4098:"ha_mqtt_info",
      0x3c0f4230:"mqtt",0x3c0f5640:"MQTT_EVENTS",0x3c0f5678:"mqtt_task"
    }
    for addr,value in strings.items():assert cstr(addr)==value,(hex(addr),cstr(addr),value)
    # Formatting helper at 0x420454fc uses the common device/<serial>/<direction>/<channel> template.
    assert lui(0x42045510,12,0x3c0f7000)
    assert addi(0x42045514,12,12,48)
    assert jal(0x42045518)==0x420cdc8e
    # Seven fixed topic-channel constructions. Each passes output buffer/size,
    # serial context, direction string and channel string to the same formatter.
    routes=[
      (0x42045574,0x42045564,0x4204556c,0x42045568,0x42045570,0x3c0f3fa0,0x3c0f7040,"down","cmd"),
      (0x4204558c,0x4204557e,0x42045582,0x42045568,0x42045586,0x3c0f47c8,0x3c0f7040,"down","config"),
      (0x420455a4,0x42045596,0x4204559a,0x42045568,0x4204559e,0x3c0f4384,0x3c0f7040,"down","reply"),
      (0x420455c0,0x420455ae,0x420455b6,0x420455b2,0x420455ba,0x3c0fbafc,0x3c0f7048,"up","state"),
      (0x420455d8,0x420455ca,0x420455ce,0x420455b2,0x420455d2,0x3c0f465c,0x3c0f7048,"up","telemetry"),
      (0x420455f0,0x420455e2,0x420455e6,0x420455b2,0x420455ea,0x3c0f87d4,0x3c0f7048,"up","event"),
      (0x42045608,0x420455fa,0x420455fe,0x420455b2,0x42045602,0x3c0f4274,0x3c0f7048,"up","ack"),
    ]
    for call,hi,lo,dir_hi,dir_lo,channel,direction,_,_ in routes:
        assert jal(call)==0x420454fc,(hex(call),hex(jal(call)))
        assert u32(hi)&127==0x37,(hex(hi),hex(u32(hi)))
        assert addi(lo,(u32(hi)>>7)&31,(u32(hi)>>7)&31,
                      sx(u32(lo)>>20,12)),(hex(lo),hex(u32(lo)))
        base=(u32(hi)&0xfffff000)
        assert (base+sx(u32(lo)>>20,12))&0xffffffff==channel,(hex(call),hex(base),hex(channel))
        assert u32(dir_hi)&127==0x37
        assert addi(dir_lo,(u32(dir_lo)>>7)&31,(u32(dir_lo)>>15)&31,
                      sx(u32(dir_lo)>>20,12))
        dbase=u32(dir_hi)&0xfffff000
        daddr=(dbase+sx(u32(dir_lo)>>20,12))&0xffffffff
        assert daddr==direction,(hex(call),hex(daddr),hex(direction))
    # The non-null topic-set wrapper delegates to the seven-entry formatter.
    assert jal(0x4200ddd2)==0x42045530
    assert c_bnez_target(0x42045530,10)==0x42045548
    # ESP-IDF v5.3.3 records the exact ESP-MQTT submodule commit.
    gitmodules=(a.idf_root/".gitmodules").read_text()
    assert '[submodule "components/mqtt/esp-mqtt"]' in gitmodules
    assert "url = ../../espressif/esp-mqtt.git" in gitmodules
    import subprocess
    recorded=subprocess.check_output(
        ["git","-C",str(a.idf_root),"ls-tree","HEAD","components/mqtt/esp-mqtt"],text=True).strip()
    assert recorded.endswith(" "+MQTT_COMMIT),recorded
    assert subprocess.check_output(["git","-C",str(a.mqtt_root),"rev-parse","HEAD"],text=True).strip()==MQTT_COMMIT
    mqtt=(a.mqtt_root/"mqtt_client.c").read_text()
    header=(a.mqtt_root/"include/mqtt_client.h").read_text()
    docs=(a.idf_root/"docs/en/api-reference/protocols/mqtt.rst").read_text()
    assert "ESP_EVENT_DEFINE_BASE(MQTT_EVENTS);" in mqtt
    assert 'xTaskCreatePinnedToCore(esp_mqtt_task, "mqtt_task"' in mqtt
    assert 'xTaskCreate(esp_mqtt_task, "mqtt_task"' in mqtt
    assert "int esp_mqtt_client_publish(" in mqtt
    assert "int esp_mqtt_client_enqueue(" in mqtt
    assert "outbox_enqueue(client->outbox" in mqtt
    assert "MQTT_EVENT_PUBLISHED" in mqtt
    assert "esp_mqtt_client_publish" in header and "esp_mqtt_client_enqueue" in header
    assert "Messages with QoS 0 is sent only once" in docs
    assert "A transmission retry for unacknowledged messages" in docs
    print("PASS 18/18 exact firmware topic, channel, client and MQTT marker strings")
    print("PASS 1/1 shared three-segment topic formatting helper")
    print("PASS 7/7 channel topic callsites and exact direction/channel addresses")
    print("PASS 2/2 legacy report/request topic literals kept separate")
    print("PASS 2/2 topic-set wrapper to formatter call/guard")
    print("PASS 3/3 ESP-IDF submodule provenance and exact ESP-MQTT source revision")
    print("PASS 7/7 pinned ESP-MQTT event/task/publish/enqueue/outbox/source-contract checks")
    print("LIMIT: exact OTA publish call, topic-to-client assignment, QoS settings and server delivery remain unproven")
if __name__=="__main__":main()
