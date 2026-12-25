"""Read-only host artifact size/SHA-256 check; never an update admission."""
import argparse
import hashlib
import hmac
import json
import os
import re
import stat
from dataclasses import dataclass
from pathlib import Path

CHUNK_BYTES = 65536
MAX_SIZE = (1 << 64) - 1
SCOPE = "OFFLINE_ARTIFACT_BYTES_ONLY"


@dataclass(frozen=True)
class Result:
    status: str
    bytes_hashed: int = 0


def _regular(s):
    return stat.S_ISREG(s.st_mode) and not (
        getattr(s, "st_file_attributes", 0)
        & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0)
    )


def _identity(s):
    return (s.st_dev, s.st_ino, s.st_mode, s.st_size,
            s.st_mtime_ns, s.st_ctime_ns)


def verify_artifact(path, expected_size, expected_sha256):
    """Use a trusted offline workspace and independently obtained expectations.

    No signature, format, board, security state or firmware compatibility check.
    Metadata checks detect ordinary changes, not an adversarially mutable file.
    A result does not grant permission or certify subsequent reads.
    """
    if (type(expected_size) is not int or not 0 < expected_size <= MAX_SIZE
            or type(expected_sha256) is not str
            or re.fullmatch(r"[0-9a-f]{64}", expected_sha256) is None):
        return Result("invalid_expectation")
    fd = None
    total = 0
    try:
        try:
            # Reject nonregular files and final-component links before opening.
            # NOFOLLOW/NONBLOCK add protection where supported; no hostile-directory claim.
            before = os.lstat(path)
            if not _regular(before):
                return Result("not_regular")
            if before.st_size != expected_size:
                return Result("size_mismatch")
            flags = (os.O_RDONLY | getattr(os, "O_BINARY", 0)
                     | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_NONBLOCK", 0))
            fd = os.open(path, flags)
            opened = os.fstat(fd)
            if not _regular(opened) or _identity(opened) != _identity(before):
                return Result("file_changed")
            digest = hashlib.sha256()
            while total < expected_size:
                chunk = os.read(fd, min(CHUNK_BYTES, expected_size - total))
                if not chunk:
                    return Result("file_changed", total)
                digest.update(chunk)
                total += len(chunk)
            # Read no more than one additional byte to detect growth.
            if os.read(fd, 1):
                return Result("file_changed", total)
            after = os.fstat(fd)
            current = os.lstat(path)
            if (not _regular(after) or not _regular(current)
                    or _identity(after) != _identity(opened)
                    or _identity(current) != _identity(opened)):
                return Result("file_changed", total)
            if not hmac.compare_digest(digest.hexdigest(), expected_sha256):
                return Result("digest_mismatch", total)
            return Result("bytes_match", total)
        finally:
            if fd is not None:
                # A failed close invalidates even a matching digest. Do not
                # retry close: descriptor ownership may already be released.
                os.close(fd)
    except (OSError, ValueError, OverflowError, TypeError):
        return Result("io_unavailable", total)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path)
    parser.add_argument("--size", type=int, required=True)
    parser.add_argument("--sha256", required=True)
    args = parser.parse_args()
    result = verify_artifact(args.path, args.size, args.sha256)
    print(json.dumps({"scope": SCOPE, "status": result.status,
                      "bytes_hashed": result.bytes_hashed,
                      "authenticated": False, "write_authorized": False},
                     sort_keys=True))
    return 0 if result.status == "bytes_match" else 1


if __name__ == "__main__":
    raise SystemExit(main())
