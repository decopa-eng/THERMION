"""Offline FW-03 static byte checks for matched unsigned ESP32-C3 build artifacts.

Never establishes board geometry, bootability, provenance, release or write authority.
Only identical configuration and partition table; no signed or encrypted image support.
"""
import argparse
import json
import os
from pathlib import Path
import re
import stat
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "firmware" / d) for d in ("update_mock", "target_mock")]
from static_artifact_observation import (MAX_FILE, MAX_TOTAL, ROLES, require,
                                         digest, config_geometry, observe)

MAX_MANIFEST = 1024 * 1024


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
