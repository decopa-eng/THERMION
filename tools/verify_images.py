#!/usr/bin/env python3
"""Offline verification of official ESP application images; no flashing or downloading."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

def inspect(data):
    if len(data) < 24 or data[0] != 0xe9:
        raise ValueError("invalid image header")
    pos, checksum, sizes = 24, 0xef, []
    for _ in range(data[1]):
        if pos + 8 > len(data):
            raise ValueError("truncated segment header")
        _, size = struct.unpack_from("<II", data, pos)
        pos += 8
        if pos + size > len(data):
            raise ValueError("truncated segment")
        for byte in data[pos:pos + size]:
            checksum ^= byte
        sizes.append(size)
        pos += size
    end = (pos | 15) + 1
    if end > len(data):
        raise ValueError("missing checksum")
    return {
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "git_blob": hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest(),
        "segment_sizes": sizes,
        "xor_checksum_verified": checksum == data[end - 1],
        "embedded_sha256_verified": data[23] == 1 and len(data) == end + 32
            and hashlib.sha256(data[:end]).digest() == data[end:],
        "entry": hex(struct.unpack_from("<I", data, 4)[0]),
    }

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("official_root", type=Path, help="local checkout of pinned official repository")
    args = parser.parse_args()
    manifest = json.loads((Path(__file__).resolve().parents[1] / "research/manifest.json").read_text())
    failed = False
    total = 0
    for image in manifest["images"]:
        try:
            data = (args.official_root / image["path"]).read_bytes()
            got = inspect(data)
            total += len(data)
            mismatches = [key for key, val in got.items() if image[key] != val]
            if not got["xor_checksum_verified"] or not got["embedded_sha256_verified"]:
                mismatches.append("image integrity")
            print(image["version"], "FAIL " + ", ".join(mismatches) if mismatches else "PASS")
            failed |= bool(mismatches)
        except (OSError, ValueError) as exc:
            print(image["version"], "FAIL", exc)
            failed = True
    if total != manifest["total_bytes"]:
        print("FAIL total bytes", total)
        failed = True
    raise SystemExit(int(failed))

if __name__ == "__main__":
    main()
