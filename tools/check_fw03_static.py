"""Offline FW-03 static byte checks for matched unsigned ESP32-C3 build artifacts.

Never establishes board geometry, bootability, provenance, release or write authority.
Only identical configuration and partition table; no signed or encrypted image support.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "firmware" / d) for d in ("update_mock", "target_mock")]
from inspect_esp_image import inspect_image
from inspect_partition_table import inspect_table
from measure_elf import summarize

MAX_FILE = 128 * 1024 * 1024
MAX_TOTAL = 512 * 1024 * 1024
MAX_MANIFEST = 1024 * 1024
ROLES = ("elf", "bin", "sdkconfig", "partition_table")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def config_geometry(raw):
    fields = {}
    for line in raw.decode("utf-8").splitlines():
        if line.startswith("CONFIG_"):
            key, sep, value = line.partition("=")
            require(sep and key not in fields, "configuration key")
            fields[key] = value
    require(fields.get("CONFIG_IDF_TARGET") == '"esp32c3"' and
            fields.get("CONFIG_LIBC_PICOLIBC") == "y", "target/libc context")
    flash = re.fullmatch(r'"(2|4|8|16|32|64|128)MB"', fields.get("CONFIG_ESPTOOLPY_FLASHSIZE", ""))
    offset = fields.get("CONFIG_PARTITION_TABLE_OFFSET", "")
    require(flash is not None and re.fullmatch(r"0x[0-9a-fA-F]+", offset), "declared geometry")
    return int(flash[1]) * 1024 * 1024, int(offset, 16)


def observe(pair, label):
    require(set(pair) == {"baseline", "candidate"}, "pair roles")
    require(type(label) is str and re.fullmatch(r"[!-~]{1,16}", label), "explicit application label")
    require(sum(len(v) for side in pair.values() for v in side.values()) <= MAX_TOTAL,
            "pair byte limit")
    for side in pair.values():
        require(set(side) == set(ROLES) and all(type(v) is bytes and 0 < len(v) <= MAX_FILE
                for v in side.values()), "artifact byte roles")
    base, cand = pair["baseline"], pair["candidate"]
    require(base["sdkconfig"] == cand["sdkconfig"], "configuration differs")
    require(base["partition_table"] == cand["partition_table"], "partition table differs")
    flash, table_offset = config_geometry(base["sdkconfig"])
    table = inspect_table(base["partition_table"], flash_size=flash, table_offset=table_offset)
    require(table.status == "table_matches", "partition structure: " + table.status)
    slots = [p for p in table.partitions if p.label == label and p.kind == 0 and p.flags == 0
             and (p.subtype == 0 or 0x10 <= p.subtype <= 0x1f)]
    require(len(slots) == 1, "unsupported explicit application partition")
    slot = slots[0]
    require(sum(p.kind == 0 and p.subtype == slot.subtype for p in table.partitions) == 1,
            "ambiguous application subtype")
    observed = {}
    for name, side in pair.items():
        elf, image = side["elf"], side["bin"]
        resources = summarize(elf)
        structure = inspect_image(image)
        require(structure.status == "structure_matches" and structure.appended_hash,
                name + " image structure: " + structure.status)
        # The pinned SDK image layout puts the app descriptor in segment one.
        # Reject other layouts, even if bytes at a fixed offset happen to match.
        first_length = struct.unpack_from("<I", image, 28)[0]
        require(first_length >= 0xd0 - 32 and 32 + first_length <= len(image) and
                image[32:36] == bytes.fromhex("3254cdab"), name + " application descriptor")
        require(image[0xb0:0xd0].hex() == digest(elf), name + " embedded ELF digest")
        require(len(image) <= slot.size, name + " image exceeds declared capacity")
        observed[name] = {"elf_sha256": digest(elf), "image_sha256": digest(image),
                          "image_bytes": len(image),
                          "allocated_file_backed_bytes": resources["allocated_file_backed_section_bytes"],
                          "allocated_nobits_bytes": resources["allocated_nobits_section_bytes"],
                          "remaining_declared_capacity_bytes": slot.size - len(image)}
    metrics = ("image_bytes", "allocated_file_backed_bytes", "allocated_nobits_bytes")
    return {"scope": "FW03_OFFLINE_UNSIGNED_MATCHED_BYTES_ONLY", "observed": observed,
            "candidate_minus_baseline": {k: observed["candidate"][k] - observed["baseline"][k] for k in metrics},
            "sdkconfig_sha256": digest(base["sdkconfig"]),
            "partition_table_sha256": digest(base["partition_table"]),
            "application_capacity_bytes": slot.size, "embedded_elf_digest_matches": True,
            "declared_partition_fit": True, "device_geometry_verified": False,
            "effective_toolchain_verified": False, "feature_equivalence_verified": False,
            "map_provider_verified": False, "authenticated": False, "product_acceptance": False,
            "checkpoint_closed": False, "physical_operation_authorized": False}


def artifact_fields(metadata):
    require(type(metadata) is dict and set(metadata) == {"file", "sha256", "bytes"},
            "artifact metadata fields")
    name, size, expected = metadata["file"], metadata["bytes"], metadata["sha256"]
    require(type(name) is str and re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,127}", name)
            and type(size) is int and 0 < size <= MAX_FILE
            and type(expected) is str and re.fullmatch(r"[a-f0-9]{64}", expected),
            "artifact metadata")
    return name, size, expected


def read_exact(root, metadata):
    name, size, expected = artifact_fields(metadata)
    file = root / name
    fd = os.open(file, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as stream:
        before = os.fstat(stream.fileno())
        require(stat.S_ISREG(before.st_mode) and before.st_size == size, "artifact file type/size")
        raw = stream.read(size + 1)
        after = os.fstat(stream.fileno())
        require(len(raw) == size and (before.st_size, before.st_mtime_ns, before.st_ctime_ns) ==
                (after.st_size, after.st_mtime_ns, after.st_ctime_ns) and digest(raw) == expected,
                "artifact identity mismatch")
    return raw


def unique_object(items):
    result = {}
    for key, value in items:
        require(key not in result, "duplicate manifest key")
        result[key] = value
    return result


def read_manifest(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as stream:
        before = os.fstat(stream.fileno())
        require(stat.S_ISREG(before.st_mode) and 0 < before.st_size <= MAX_MANIFEST,
                "manifest size/type")
        data = stream.read(MAX_MANIFEST + 1)
        after = os.fstat(stream.fileno())
        require(len(data) == before.st_size and
                (before.st_size, before.st_mtime_ns, before.st_ctime_ns) ==
                (after.st_size, after.st_mtime_ns, after.st_ctime_ns),
                "manifest changed")
    return json.loads(data, object_pairs_hook=unique_object)


def load_pair(root, manifest):
    require(type(manifest["schema_version"]) is int and manifest["schema_version"] == 1
            and manifest["scope"] == "UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY"
            and manifest["checkpoint"] == "FW-03", "FW03 intake scope")
    names = set()
    total = 0
    for side in ("baseline", "candidate"):
        for role in ROLES:
            name, size, _ = artifact_fields(manifest[side]["artifacts"][role])
            require(name.lower() not in names, "reused static artifact name")
            names.add(name.lower())
            total += size
            require(total <= MAX_TOTAL, "pair byte limit")
    return {name: {role: read_exact(root, manifest[name]["artifacts"][role])
                   for role in ROLES} for name in ("baseline", "candidate")}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("artifact_directory", type=Path)
    parser.add_argument("--application-label", required=True)
    args = parser.parse_args()
    # Trusted offline directory, same manifest contract as the byte-intake tool.
    # This command rechecks only the four static roles; run the envelope checker separately.
    manifest = read_manifest(args.manifest)
    root = args.artifact_directory.resolve(strict=True)
    require(root.is_dir(), "artifact directory")
    print(json.dumps(observe(load_pair(root, manifest), args.application_label), sort_keys=True))


if __name__ == "__main__":
    main()
