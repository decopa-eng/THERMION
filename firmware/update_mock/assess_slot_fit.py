"""Offline correlation of exact table/image bytes and an explicitly named OTA slot.

This checks only a conservative unflagged OTA application partition subset.
It does not identify the active slot, prove application type, establish trust,
check executable addresses or security policy, select a slot, or admit writes.
Caller expectations are externally supplied; their authenticity is not checked.
"""
from dataclasses import dataclass
import hashlib
import hmac
import re

from inspect_partition_table import inspect_table, TABLE_BYTES
from inspect_esp_image import inspect_image, MAX_INSPECTION_BYTES


@dataclass(frozen=True)
class SlotFit:
    status: str
    capacity: int | None = None
    image_bytes: int | None = None
    authenticated: bool = False
    active_slot_verified: bool = False
    write_authorized: bool = False


def assess_slot_fit(table, image, *, flash_size, table_offset, label,
                    expected_subtype, expected_table_sha256, expected_image_sha256):
    """Check immutable bytes, exact identities and raw size only.

    A positive result is not device compatibility or an update plan.
    No offset is returned; no active/inactive inference or fallback selection.
    Flagged partitions and non-OTA application subtypes are outside scope.
    """
    if (type(table) is not bytes or len(table) != TABLE_BYTES
            or type(image) is not bytes or not 0 < len(image) <= MAX_INSPECTION_BYTES
            or type(label) is not str or not 1 <= len(label) <= 16
            or any(not 0x21 <= ord(c) <= 0x7e for c in label)
            or type(expected_subtype) is not int or not 0x10 <= expected_subtype <= 0x1f
            or any(type(d) is not str or re.fullmatch(r"[0-9a-f]{64}", d) is None
                   for d in (expected_table_sha256, expected_image_sha256))):
        return SlotFit("invalid_input")
    if not hmac.compare_digest(hashlib.sha256(table).hexdigest(), expected_table_sha256):
        return SlotFit("table_identity_mismatch")
    parsed = inspect_table(table, flash_size=flash_size, table_offset=table_offset)
    if parsed.status != "table_matches":
        return SlotFit("table_rejected")
    target = next((p for p in parsed.partitions if p.label == label), None)
    if target is None:
        return SlotFit("slot_missing")
    if target.kind != 0 or target.subtype != expected_subtype or target.flags != 0:
        return SlotFit("unsupported_slot")
    # Duplicate OTA subtype is ambiguous even when labels are unique.
    if sum(p.kind == 0 and p.subtype == expected_subtype for p in parsed.partitions) != 1:
        return SlotFit("ambiguous_slot")
    if len(image) > target.size:
        return SlotFit("exceeds_capacity")
    if not hmac.compare_digest(hashlib.sha256(image).hexdigest(), expected_image_sha256):
        return SlotFit("image_identity_mismatch")
    structure = inspect_image(image)
    if structure.status != "structure_matches" or not structure.appended_hash:
        return SlotFit("image_rejected")
    return SlotFit("raw_bytes_fit", target.size, len(image))
