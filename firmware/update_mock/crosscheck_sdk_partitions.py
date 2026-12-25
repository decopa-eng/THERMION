"""Cross-check generated tables from the pinned SDK; no image build or I/O to devices."""
from dataclasses import asdict
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from inspect_partition_table import inspect_table, Partition

SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
GENERATOR = "components/partition_table/gen_esp32part.py"
GENERATOR_BLOB = "53790846d5c8f41917c9472ec18143af90f55462"


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def main():
    sdk = Path(os.environ["IDF_PATH"]).resolve()
    require(subprocess.check_output(["git", "-C", str(sdk), "rev-parse", "HEAD"],
                                   text=True).strip() == SDK, "SDK commit drift")
    generator = sdk / GENERATOR
    require(subprocess.check_output(["git", "-C", str(sdk), "hash-object", str(generator)],
                                   text=True).strip() == GENERATOR_BLOB, "SDK generator drift")
    # Explicit non-device fixture geometry. No Panda Breath layout inference.
    fixtures = (
        ("4MB", 0x400000, 0x8000, (
            Partition("nvs", 1, 2, 0x9000, 0x6000, 0),
            Partition("factory", 0, 0, 0x10000, 0x100000, 0),
        ), "nvs,data,nvs,0x9000,0x6000,\nfactory,app,factory,0x10000,0x100000,\n"),
        ("8MB", 0x800000, 0x10000, (
            Partition("otadata", 1, 0, 0x11000, 0x2000, 0),
            Partition("ota_0", 0, 16, 0x20000, 0x200000, 0),
            Partition("ota_1", 0, 17, 0x220000, 0x200000, 0),
        ), "otadata,data,ota,0x11000,0x2000,\nota_0,app,ota_0,0x20000,0x200000,\n"
           "ota_1,app,ota_1,0x220000,0x200000,\n"),
    )
    reports = []
    with tempfile.TemporaryDirectory(prefix="thm-partitions-") as directory:
        root = Path(directory)
        for label, capacity, offset, expected, csv in fixtures:
            src, out = root / (label + ".csv"), root / (label + ".bin")
            src.write_text(csv, encoding="ascii")
            subprocess.run([sys.executable, str(generator), "--flash-size", label,
                            "--offset", hex(offset), str(src), str(out)],
                           check=True, timeout=30)
            raw = out.read_bytes()
            result = inspect_table(raw, flash_size=capacity, table_offset=offset)
            require(result.status == "table_matches" and result.partitions == expected,
                    f"SDK generated inventory mismatch: {result}")
            require(not result.authenticated and not result.write_authorized, "authority leak")
            # Corrupt only the actual generated checksum byte, then truncate and
            # pass a deliberately incorrect geometry. No device read or write.
            digest_pos = 32 * len(expected) + 16
            damaged = bytearray(raw)
            damaged[digest_pos] ^= 1
            outcomes = {
                "digest": inspect_table(bytes(damaged), flash_size=capacity, table_offset=offset).status,
                "truncated": inspect_table(raw[:-1], flash_size=capacity, table_offset=offset).status,
                "geometry": inspect_table(raw, flash_size=capacity, table_offset=expected[0].offset).status,
            }
            require(outcomes == {"digest": "checksum_mismatch",
                                 "truncated": "unsupported_table_size_or_input",
                                 "geometry": "partition_outside_geometry"}, outcomes)
            reports.append({"fixture": label, "table_bytes": len(raw),
                            "table_sha256": hashlib.sha256(raw).hexdigest(),
                            "partitions": [asdict(p) for p in result.partitions],
                            "negative_outcomes": outcomes})
    print("THERMION_WF14_SDK_PARTITIONS " + json.dumps({
        "scope": "SDK_GENERATED_NON_DEVICE_TABLES_ONLY", "sdk_commit": SDK,
        "generator_blob": GENERATOR_BLOB, "fixtures": reports,
        "authenticated": False, "device_geometry_verified": False,
        "write_authorized": False}, sort_keys=True))


if __name__ == "__main__":
    main()
