"""Bounded read-only ESP32-C3 partition-table inspection, not write admission.

Original implementation from public format facts, pinned ESP-IDF commit
051e4c4eb20346e043cdd47bc388fde75ff8af63:
components/partition_table/gen_esp32part.py (blob 53790846d5c8f41917c9472ec18143af90f55462)
components/bootloader_support/include/esp_flash_partitions.h
(blob d50fd48f246d5cfbae88c4e041e565fb711b4738).
Only the ordinary MD5-bearing 0xC00-byte app/data table subset is supported.
No bootloader/partition-table pseudo entries, custom types, signed extensions,
device access, inferred geometry, OTA selection, authenticity or permission.
"""
from dataclasses import dataclass
import hashlib
import hmac
import struct

TABLE_BYTES = 0xC00
SECTOR_BYTES = 0x1000
APP_ALIGNMENT = 0x10000
ENTRY_BYTES = 32
ADDRESS_SPACE = 1 << 32
MD5_PREFIX = bytes.fromhex("ebeb" + "ff" * 14)
ERASED = b"\xff" * ENTRY_BYTES


@dataclass(frozen=True)
class Partition:
    label: str
    kind: int
    subtype: int
    offset: int
    size: int
    flags: int


@dataclass(frozen=True)
class TableResult:
    status: str
    partitions: tuple[Partition, ...] = ()
    authenticated: bool = False
    write_authorized: bool = False


def inspect_table(data, *, flash_size, table_offset):
    """Check one immutable table against externally supplied geometry.

    Strict subset: nonempty unique printable ASCII labels, zero label padding,
    standard app/data types, known flag bits, sector-aligned sizes and data
    offsets, 64 KiB app offsets, no overlap with preceding reserved region
    or another partition. MD5 detects accidental corruption, not provenance.
    Unsupported variants are not a claim that the device format is invalid.
    """
    if (type(data) is not bytes or len(data) != TABLE_BYTES):
        return TableResult("unsupported_table_size_or_input")
    if (type(flash_size) is not int or type(table_offset) is not int
            or not 0 < flash_size <= ADDRESS_SPACE
            or flash_size % SECTOR_BYTES
            or table_offset < SECTOR_BYTES or table_offset % SECTOR_BYTES
            or table_offset + SECTOR_BYTES > flash_size):
        return TableResult("invalid_geometry")
    end_reserved = table_offset + SECTOR_BYTES
    parts = []
    labels = set()
    for pos in range(0, TABLE_BYTES, ENTRY_BYTES):
        row = data[pos:pos + ENTRY_BYTES]
        if row[:2] == b"\xeb\xeb":
            if not parts or row[:16] != MD5_PREFIX:
                return TableResult("invalid_md5_record")
            if pos + ENTRY_BYTES == TABLE_BYTES or any(
                    b != 0xff for b in data[pos + ENTRY_BYTES:]):
                return TableResult("invalid_termination")
            # MD5 is used solely for the specified accidental-corruption check.
            try:
                digest = hashlib.md5(data[:pos], usedforsecurity=False).digest()
            except (ValueError, TypeError):
                return TableResult("checksum_unavailable")
            if not hmac.compare_digest(digest, row[16:]):
                return TableResult("checksum_mismatch")
            return TableResult("table_matches", tuple(parts))
        if row == ERASED:
            return TableResult("missing_md5")
        if row[:2] != b"\xaa\x50":
            return TableResult("invalid_entry_magic")
        kind, subtype, offset, size, label_raw, flags = struct.unpack_from(
            "<BBII16sI", row, 2)
        if kind not in (0, 1) or flags & ~3:
            return TableResult("unsupported_entry")
        name, separator, suffix = label_raw.partition(b"\x00")
        if (not name or (separator and any(suffix))
                or any(not 0x21 <= b <= 0x7e for b in name)):
            return TableResult("unsupported_label")
        label = name.decode("ascii")
        if label in labels:
            return TableResult("duplicate_label")
        if (not size or size % SECTOR_BYTES
                or offset % (APP_ALIGNMENT if kind == 0 else SECTOR_BYTES)
                or offset < end_reserved or offset + size > flash_size):
            return TableResult("partition_outside_geometry")
        if any(offset < p.offset + p.size and p.offset < offset + size for p in parts):
            return TableResult("partition_overlap")
        labels.add(label)
        parts.append(Partition(label, kind, subtype, offset, size, flags))
    return TableResult("missing_md5")
