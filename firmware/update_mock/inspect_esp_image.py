"""Conservative ESP32-C3 single-image structure inspection, offline only."""
from dataclasses import dataclass
import hashlib
import hmac
import struct

# Host analysis limit, NOT physical flash geometry or a partition limit.
MAX_INSPECTION_BYTES = 16 * 1024 * 1024
MAX_SEGMENTS = 16
CHIP_ID = 5
HEADER_BYTES = 24


@dataclass(frozen=True)
class ImageStructure:
    status: str
    segments: int = 0
    appended_hash: bool = False


def inspect_image(data):
    """Inspect one immutable byte snapshot; no I/O or device access.

    A match is NOT proof of application type, executable address validity,
    security policy, trusted origin, silicon revision, partition fit or bootability.
    Extra bytes (including signed image extensions) are unsupported, not invalid
    signatures. An image without an appended hash can only match its XOR checksum.
    """
    if type(data) is not bytes:
        return ImageStructure("invalid_input")
    size = len(data)
    if size > MAX_INSPECTION_BYTES:
        return ImageStructure("inspection_limit")
    if size < HEADER_BYTES:
        return ImageStructure("truncated_header")
    if data[0] != 0xE9:
        return ImageStructure("wrong_magic")
    count = data[1]
    if not 1 <= count <= MAX_SEGMENTS:
        return ImageStructure("segment_count")
    if int.from_bytes(data[12:14], "little") != CHIP_ID:
        return ImageStructure("wrong_chip")
    if data[23] not in (0, 1):
        return ImageStructure("unknown_hash_flag")
    appended = bool(data[23])
    view = memoryview(data)
    pos = HEADER_BYTES
    checksum = 0xEF
    for _ in range(count):
        if size - pos < 8:
            return ImageStructure("truncated_segment_header")
        _, length = struct.unpack_from("<II", view, pos)
        pos += 8
        if length > size - pos:
            return ImageStructure("truncated_segment")
        for byte in view[pos:pos+length]:
            checksum ^= byte
        pos += length
    # Padding ends immediately before a checksum at offset 15 mod 16.
    end = ((pos + 16) // 16) * 16
    if end > size:
        return ImageStructure("truncated_footer")
    if any(view[pos:end-1]):
        return ImageStructure("nonzero_padding")
    if data[end-1] != checksum:
        return ImageStructure("checksum_mismatch")
    expected = end + (32 if appended else 0)
    if size < expected:
        return ImageStructure("truncated_hash")
    if appended and not hmac.compare_digest(hashlib.sha256(view[:end]).digest(), data[end:expected]):
        return ImageStructure("appended_hash_mismatch")
    if size != expected:
        return ImageStructure("unsupported_trailing_data")
    return ImageStructure("structure_matches", count, appended)
