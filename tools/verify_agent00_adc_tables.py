#!/usr/bin/env python3
"""Read-only static table metadata verification. Never execute vendor firmware."""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def segments(data):
    if len(data) < 24 or data[0] != 0xe9:
        raise ValueError("invalid image")
    pos = 24
    for _ in range(data[1]):
        addr, size = struct.unpack_from("<II", data, pos)
        pos += 8
        if pos + size > len(data):
            raise ValueError("truncated segment")
        yield addr, data[pos:pos + size]
        pos += size

def refs(segs, address):
    result = []
    for base, code in segs:
        if not (base == 0x42000020 or 0x40380000 <= base < 0x40400000):
            continue
        i = 0
        while i + 2 <= len(code):
            h = struct.unpack_from("<H", code, i)[0]
            width = 4 if h & 3 == 3 else 2
            if i + width > len(code):
                break
            if width == 4:
                w = struct.unpack_from("<I", code, i)[0]
                if w & 127 == 0x37:
                    rd = (w >> 7) & 31
                    for k in range(4, 25, 2):
                        if i + k + 4 > len(code):
                            break
                        q = struct.unpack_from("<I", code, i + k)[0]
                        if q & 127 == 0x13 and (q >> 12) & 7 == 0 and (q >> 15) & 31 == rd:
                            imm = q >> 20
                            if imm & 2048:
                                imm -= 4096
                            if ((w & 0xfffff000) + imm) & 0xffffffff == address:
                                result.append(hex(base + i + k))
                            break
            i += width
    return result

def main():
    p = argparse.ArgumentParser()
    p.add_argument("official_root", type=Path)
    args = p.parse_args()
    manifest = json.loads((ROOT / "research/manifest.json").read_text())
    evidence = json.loads((ROOT / "research/adc-calibration-cross-version-evidence.json").read_text())
    assert manifest["source_commit"] == evidence["source_commit"] == "2b9596864c24d57048f6ae2f8554dceb617c3241"
    assert len(manifest["images"]) == len(evidence["tables"]) == 6
    first = None
    for row, exp in zip(manifest["images"], evidence["tables"]):
        assert row["version"] == exp["version"]
        data = (args.official_root / row["path"]).read_bytes()
        assert len(data) == row["size"]
        assert hashlib.sha256(data).hexdigest() == row["sha256"]
        segs = list(segments(data))
        addr, count = int(exp["address"], 16), exp["entries"]
        payload = next(code[addr-base:addr-base+count*4] for base, code in segs if base <= addr and addr+count*4 <= base+len(code))
        words = struct.unpack("<" + "I"*count, payload)
        floats = struct.unpack("<" + "f"*count, payload)
        if first is None:
            first = words
        assert sum(x == y for x,y in zip(first, words)) == exp["matching_prefix_words"]
        assert all(math.isfinite(x) for x in floats) == exp["finite"]
        assert all(a > b for a,b in zip(floats,floats[1:])) == exp["strictly_descending"]
        assert refs(segs, addr) == exp["refs"], row["version"]
        print("PASS", row["version"], "integrity, table metadata and bounded references")
    print("PASS 6/6 static primary image checks; no vendor execution")

if __name__ == "__main__":
    main()
