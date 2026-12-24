#!/usr/bin/env python3
"""Agent 00 Stage 133: verify previous_result_puback OTA admission gate."""
import argparse, hashlib, struct
from pathlib import Path

EXPECTED = "a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"

def sx(v, n):
    v &= (1 << n) - 1
    return v - (1 << n) if v & (1 << (n - 1)) else v

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("firmware_root", type=Path)
    args = ap.parse_args()
    path = args.firmware_root / "Firmware/04.00.00.02/panda_breath_04.00.00.02.bin"
    blob = path.read_bytes()
    assert hashlib.sha256(blob).hexdigest() == EXPECTED
    assert b"previous_result_puback\0" in blob
    assert blob.find(b"previous_result_puback\0") == 0x501c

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
        raise AssertionError(f"unmapped {addr:#x}")
    def h16(addr): return int.from_bytes(raw(addr, 2), "little")
    def w(addr): return int.from_bytes(raw(addr, 4), "little")

    def load(addr, f3, rd, rs, imm):
        x = w(addr)
        return ((x & 0x7f) == 0x03 and ((x >> 12) & 7) == f3 and
                ((x >> 7) & 31) == rd and ((x >> 15) & 31) == rs and
                sx(x >> 20, 12) == imm)
    def store(addr, f3, rs2, rs1, imm):
        x = w(addr)
        z = sx(((x >> 25) << 5) | ((x >> 7) & 31), 12)
        return ((x & 0x7f) == 0x23 and ((x >> 12) & 7) == f3 and
                ((x >> 20) & 31) == rs2 and ((x >> 15) & 31) == rs1 and z == imm)
    def addi(addr, rd, rs, imm):
        x = w(addr)
        return ((x & 0x7f) == 0x13 and ((x >> 7) & 31) == rd and
                ((x >> 15) & 31) == rs and ((x >> 12) & 7) == 0 and
                sx(x >> 20, 12) == imm)
    def c_li(addr, rd, imm):
        x = h16(addr)
        z = sx((((x >> 12) & 1) << 5) | ((x >> 2) & 31), 6)
        return (x & 3) == 1 and ((x >> 13) & 7) == 2 and ((x >> 7) & 31) == rd and z == imm
    def c_mv(addr, rd, rs):
        x = h16(addr)
        return ((x & 3) == 2 and ((x >> 13) & 7) == 4 and
                ((x >> 12) & 1) == 0 and ((x >> 7) & 31) == rd and
                ((x >> 2) & 31) == rs and rs != 0)
    def c_j_target(addr):
        x = h16(addr)
        assert (x & 3) == 1 and ((x >> 13) & 7) == 5
        imm = (((x >> 12) & 1) << 11) | (((x >> 11) & 1) << 4) | (((x >> 9) & 3) << 8) | (((x >> 8) & 1) << 10) | (((x >> 7) & 1) << 6) | (((x >> 6) & 1) << 7) | (((x >> 3) & 7) << 1) | (((x >> 2) & 1) << 5)
        return (addr + sx(imm, 12)) & 0xffffffff

    def c_bnez_target(addr):
        x = h16(addr)
        assert (x & 3) == 1 and ((x >> 13) & 7) == 7
        assert 8 + ((x >> 7) & 7) == 15
        imm = (((x >> 12) & 1) << 8) | (((x >> 10) & 3) << 3) | (((x >> 5) & 3) << 6) | (((x >> 3) & 3) << 1) | (((x >> 2) & 1) << 5)
        return (addr + sx(imm, 9)) & 0xffffffff

    # Gate: nonzero global state flag routes the named reason into common admission handling.
    assert load(0x42012d92, 4, 15, 19, -466)
    assert c_bnez_target(0x42012d9a) == 0x42012db0
    assert (w(0x42012db0) & 0xfffff000) == 0x3c0f5000
    assert addi(0x42012db4, 10, 10, 28)
    assert c_j_target(0x42012db8) == 0x42012b28
    # Global byte writes: store-byte funct3=0, state offset -466.
    writes = [
        (0x4200fee6, 0, 15, 0),
        (0x4200ff6e, 0, 15, 0),
        (0x42011afe, 0, 9, 19),
        (0x42011bba, 0, 9, 0),
        (0x42011be2, 0, 9, 0),
        (0x42011c38, 0, 9, 0),
        (0x42012126, 0, 19, 15),
    ]
    for pc, f3, base, src in writes:
        assert store(pc, f3, src, base, -466), hex(pc)
    assert c_mv(0x42011a7a, 19, 10)  # incoming a0 boolean/value is preserved in s3
    assert c_li(0x42012124, 15, 1)    # explicit set-to-one precedes final store
    print("PASS exact previous_result_puback string at 0x501c / 0x3c0f501c")
    print("PASS global state byte 0x3fc9de2e load and nonzero admission branch")
    print("PASS reason-string pointer passed on the nonzero branch")
    print("PASS 7/7 observed byte-state write sites (two explicit set paths; five clears)")
    print("PASS caller-provided boolean/value propagation into one setter")
    print("LIMIT: writer not yet tied to MQTT callback/PUBACK message-ID correlation")
    print("RESULT: previous-result PUBACK-related OTA admission gate established statically.")

if __name__ == "__main__":
    main()
