#!/usr/bin/env python3
"""Reproduce primary BIN fingerprints and IROM exact overlap offline.
No download, write to device, or executable vendor bytes in output.
"""
import argparse
import hashlib
import itertools
import json
import struct
from collections import defaultdict
from pathlib import Path

def inspect(data):
    if len(data) < 24 or data[0] != 0xe9:
        raise ValueError("invalid image header")
    pos, xor, segments, irom = 24, 0xef, [], None
    for _ in range(data[1]):
        if pos + 8 > len(data):
            raise ValueError("truncated segment header")
        addr, size = struct.unpack_from("<II", data, pos)
        pos += 8
        if pos + size > len(data):
            raise ValueError("truncated segment")
        payload = data[pos:pos + size]
        for value in payload:
            xor ^= value
        kind = ("DROM" if 0x3c000000 <= addr < 0x3e000000 else
                "DRAM" if 0x3fc80000 <= addr < 0x40000000 else
                "IRAM" if 0x40380000 <= addr < 0x40400000 else
                "IROM" if 0x42000000 <= addr < 0x43000000 else "other")
        segments.append(dict(address=hex(addr), offset=pos, bytes=size,
                             type=kind, sha256=hashlib.sha256(payload).hexdigest(),
                             page_offset_equal=(addr % 65536 == pos % 65536)
                             if kind in ("IROM", "DROM") else None))
        if kind == "IROM":
            if irom is not None:
                raise ValueError("multiple IROM segments")
            irom = payload
        pos += size
    end = (pos | 15) + 1
    if irom is None or end > len(data):
        raise ValueError("missing IROM or checksum")
    digest = hashlib.sha256(data[:end]).hexdigest()
    return dict(bytes=len(data), sha256=hashlib.sha256(data).hexdigest(),
                embedded_sha256=digest, embedded_match=data[23] == 1 and
                len(data) == end + 32 and digest == data[end:].hex(),
                xor_match=xor == data[end - 1], header=data[:24].hex(),
                segments=segments), irom

def compare(a, b):
    index = defaultdict(list)
    blocks = len(a) // 64
    for i in range(0, blocks * 64, 64):
        index[a[i:i+4]].append(i)
    found = set()
    for j in range(0, len(b)-63, 2):
        for i in index.get(b[j:j+4], ()):
            if i not in found and a[i:i+64] == b[j:j+64]:
                found.add(i)
    return dict(blocks=blocks, matched=len(found))

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("official_root", type=Path)
    args = ap.parse_args()
    root = Path(__file__).resolve().parents[1]
    manifest = json.loads((root / "research/manifest.json").read_text())
    evidence = json.loads((root / "research/primary-fingerprints-evidence.json").read_text())
    expected = {x["version"]: x for x in evidence["images"]}
    if len(expected) != len(manifest["images"]):
        raise SystemExit("FAIL evidence count")
    codes = {}
    for row in manifest["images"]:
        version = row["version"]
        got, codes[version] = inspect((args.official_root / row["path"]).read_bytes())
        if not got["embedded_match"] or not got["xor_match"] or got["sha256"] != row["sha256"]:
            raise SystemExit("FAIL integrity " + version)
        if any(expected[version][key] != value for key, value in got.items()):
            raise SystemExit("FAIL fingerprint " + version)
        print("PASS", version)
    expected_pairs = {(x["from"], x["to"]): x for x in evidence["pairs"]}
    if len(expected_pairs) != len(codes) * (len(codes)-1) // 2:
        raise SystemExit("FAIL pair count")
    for a, b in itertools.combinations(codes, 2):
        for direction, result in (("forward", compare(codes[a], codes[b])),
                                  ("reverse", compare(codes[b], codes[a]))):
            if any(expected_pairs[a,b][direction][k] != v for k,v in result.items()):
                raise SystemExit("FAIL overlap " + a + " " + b + " " + direction)
        print("PASS overlap", a, b)
    print("PASS all fingerprints and directed overlap counts")

if __name__ == "__main__":
    main()
