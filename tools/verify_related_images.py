#!/usr/bin/env python3
"""Offline verification of explicitly inventoried auxiliary ESP images. No download or flash."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

def inspect(data):
    if len(data) < 24 or data[0] != 0xe9:
        raise ValueError("invalid ESP image header")
    pos, checksum = 24, 0xef
    for _ in range(data[1]):
        if pos + 8 > len(data):
            raise ValueError("truncated segment header")
        _, size = struct.unpack_from("<II", data, pos)
        pos += 8
        if size > len(data) - pos:
            raise ValueError("truncated segment")
        for byte in data[pos:pos+size]:
            checksum ^= byte
        pos += size
    end = (pos | 15) + 1
    if end > len(data):
        raise ValueError("missing checksum")
    digest = data[23] == 1 and len(data) >= end + 32 and hashlib.sha256(data[:end]).digest() == data[end:end+32]
    return {
        "size": len(data),
        "git_blob": hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest(),
        "sha256": hashlib.sha256(data).hexdigest(),
        "xor_pass": checksum == data[end-1],
        "embedded_digest_matches": digest,
        "strict_end_pass": digest and len(data) == end + 32,
        "bytes_after_digest": len(data)-end-32 if data[23] == 1 and len(data) >= end+32 else None,
    }

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("root", type=Path, help="directory containing official repository checkouts named PandaTouch, PandaKnomi, etc.")
    args = p.parse_args()
    manifest = json.loads((Path(__file__).resolve().parents[1] / "research/related-integrity/manifest.json").read_text())
    failed = False
    for item in manifest["images"]:
        try:
            data = (args.root / item["repository"].split("/")[-1] / item["path"]).read_bytes()
            actual = inspect(data)
            mismatches = [k for k, v in actual.items() if item[k] != v]
            failed |= bool(mismatches) or not actual["xor_pass"] or not actual["embedded_digest_matches"]
            label = "FAIL " + ", ".join(mismatches) if mismatches else ("MATCH (trailer unresolved)" if not actual["strict_end_pass"] else "PASS")
            if not actual["xor_pass"] or not actual["embedded_digest_matches"]:
                label = "FAIL integrity"
            print(item["repository"], item["path"], label)
        except (OSError, ValueError) as exc:
            print(item["repository"], item["path"], "FAIL", exc)
            failed = True
    raise SystemExit(int(failed))

if __name__ == "__main__":
    main()
