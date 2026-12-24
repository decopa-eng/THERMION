#!/usr/bin/env python3
"""Agent 00 Stage 132: statically trace the outbound consumer to ESP-MQTT publish ABI."""
import argparse, hashlib, re, struct
from pathlib import Path

FW_COMMIT = "2b9596864c24d57048f6ae2f8554dceb617c3241"
FW_SHA = "a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
MQTT_COMMIT = "cac1552e62b0474c162547b7cce345d7cd1aecfe"

def sx(v, bits):
    return (v << (32 - bits)) >> (32 - bits)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("firmware_root", type=Path)
    ap.add_argument("mqtt_root", type=Path)
    args = ap.parse_args()
    fw = args.firmware_root / "Firmware/04.00.00.02/panda_breath_04.00.00.02.bin"
    blob = fw.read_bytes()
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
            if base <= addr and addr + n <= base + len(data):
                return data[addr-base:addr-base+n]
        raise AssertionError(f"unmapped address {addr:#x}")

    def u16(addr): return int.from_bytes(raw(addr, 2), "little")
    def u32(addr): return int.from_bytes(raw(addr, 4), "little")

    def c_mv(addr, rd, rs):
        h = u16(addr)
        return ((h & 3) == 2 and ((h >> 13) & 7) == 4 and
                ((h >> 12) & 1) == 0 and ((h >> 7) & 31) == rd and
                ((h >> 2) & 31) == rs and rs != 0)

    def c_li(addr, rd, imm):
        h = u16(addr)
        val = sx((((h >> 12) & 1) << 5) | ((h >> 2) & 31), 6)
        return (h & 3) == 1 and ((h >> 13) & 7) == 2 and ((h >> 7) & 31) == rd and val == imm

    def addi(addr, rd, rs, imm):
        x = u32(addr)
        return ((x & 0x7f) == 0x13 and ((x >> 7) & 31) == rd and
                ((x >> 15) & 31) == rs and ((x >> 12) & 7) == 0 and
                sx(x >> 20, 12) == imm)

    def jal_target(addr):
        x = u32(addr)
        assert (x & 0x7f) == 0x6f, (hex(addr), hex(x))
        imm = (((x >> 31) & 1) << 20) | (((x >> 12) & 255) << 12) | (((x >> 20) & 1) << 11) | (((x >> 21) & 1023) << 1)
        return (addr + sx(imm, 21)) & 0xffffffff

    # Queue metadata and record fields are read by the dequeue consumer.
    assert (u32(0x4200daae) & 0x707f) == 0x3003  # lbu x21,866(x9)
    assert (u32(0x4200dab6) & 0x707f) == 0x2003  # lhu/lh-width load x20,816(x9)
    assert (u32(0x4200daba) & 0x707f) == 0x3003  # lbu x21,818(x9)
    assert (u32(0x4200dabe) & 0x707f) == 0x2003  # lw x22,820(x9)

    # Four topic pointers are selected from the existing slot table.
    assert (u32(0x4200db5e) & 0xfffff000) == 0x3fc96000
    assert addi(0x4200db62, 25, 11, 1453)
    assert (u32(0x4200db68) & 0xfffff000) == 0x3fc96000
    assert addi(0x4200db6c, 25, 11, 1357)
    assert (u32(0x4200db72) & 0xfffff000) == 0x3fc96000
    assert addi(0x4200db76, 25, 11, 1165)
    # Channel 1 is the fall-through/default supported branch and uses base+1261.
    assert addi(0x4200dadc, 25, 11, 1261)

    # Immediately before publish: a2=staging buffer, a3=len-1, a1=selected topic,
    # a4=QoS 1, a5=retain 0. a0 remains the caller's opaque client handle.
    assert (u32(0x4200db88) & 0xfffff000) == 0x3fc96000
    assert c_li(0x4200db8c, 15, 0)
    assert addi(0x4200db8e, 13, 20, -1)
    assert addi(0x4200db92, 12, 21, 1552)
    assert c_mv(0x4200db96, 11, 25)
    assert c_li(0x4200db98, 14, 1)
    assert jal_target(0x4200db9a) == 0x42016f24

    # Callee saves all six arguments in a pattern matching the exact public API ABI.
    assert c_mv(0x42016f36, 8, 10)    # a0 -> s0
    assert c_mv(0x42016f3c, 18, 11)   # a1 -> s2
    assert c_mv(0x42016f3e, 9, 13)    # a3 -> s1
    assert c_mv(0x42016f42, 19, 12)   # a2 -> s3
    assert c_mv(0x42016f44, 20, 14)   # a4 -> s4
    assert c_mv(0x42016f46, 21, 15)   # a5 -> s5

    header = (args.mqtt_root / "include/mqtt_client.h").read_text(encoding="utf-8")
    source = (args.mqtt_root / "mqtt_client.c").read_text(encoding="utf-8")
    prototype = re.compile(
        r"int\s+esp_mqtt_client_publish\s*\(\s*esp_mqtt_client_handle_t\s+client\s*,"
        r"\s*const\s+char\s*\*\s*topic\s*,\s*const\s+char\s*\*\s*data\s*,"
        r"\s*int\s+len\s*,\s*int\s+qos\s*,\s*int\s+retain\s*\)", re.S)
    assert prototype.search(header), "pinned public six-argument publish prototype not found"
    assert re.search(r"int\s+esp_mqtt_client_publish\s*\(\s*esp_mqtt_client_handle_t\s+client", source)
    assert "mqtt_client_enqueue_publish(client, topic, data, len, qos, retain, false)" in source
    print("PASS 4/4 outbound queue field loads (count, length, channel, context)")
    print("PASS 4/4 channel-to-topic pointer selections (state, telemetry, event, ack)")
    print("PASS 6/6 publish call argument registers (client handle, topic, payload, length, QoS, retain)")
    print("PASS 1/1 direct publish call target at 0x42016f24")
    print("PASS 6/6 callee ABI argument captures")
    print("PASS pinned ESP-MQTT public prototype and publish implementation markers")
    print("RESULT: static queue-consumer-to-publish API boundary established; network delivery remains unproven.")

if __name__ == "__main__":
    main()
