"""Shared read-only static byte observation for offline evidence, never product admission."""
import hashlib
import re
import struct

from inspect_esp_image import inspect_image
from inspect_partition_table import inspect_table
from measure_elf import summarize

MAX_FILE = 128 * 1024 * 1024
MAX_TOTAL = 512 * 1024 * 1024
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


def executable_section_observation(elf, image):
    """Compare exact allocated executable section bytes at declared VMAs.

    Padding, data, transformations, bootability and provenance are outside
    this scope. No raw payload or address is returned.
    """
    resources = summarize(elf)
    structure = inspect_image(image)
    require(structure.status == "structure_matches", "executable image structure")
    shoff = struct.unpack_from("<I", elf, 32)[0]
    segments = []
    pos = 24
    for _ in range(structure.segments):
        address, length = struct.unpack_from("<II", image, pos)
        pos += 8
        require(address + length <= 2**32, "image segment address wrap")
        if length:
            segments.append((address, address + length, pos))
        pos += length
    records = []
    ranges = []
    entry = struct.unpack_from("<I", elf, 24)[0]
    image_entry = struct.unpack_from("<I", image, 4)[0]
    for index, section in enumerate(resources["sections"], 1):
        if not (section["allocated"] and section["executable"] and
                not section["nobits"] and section["bytes"]):
            continue
        address = int(section["address"], 16)
        size = section["bytes"]
        offset = struct.unpack_from("<I", elf, shoff + index * 40 + 16)[0]
        overlapping = [(lo, hi, start) for lo, hi, start in segments
                       if address < hi and lo < address + size]
        if not overlapping:
            status = "NOT_MAPPED"
        elif len(overlapping) != 1:
            status = "AMBIGUOUS_OR_SPLIT"
        else:
            lo, hi, start = overlapping[0]
            if not (lo <= address and address + size <= hi):
                status = "PARTIAL_MAPPING"
            else:
                payload = start + address - lo
                status = ("EXACT_BYTES_MATCH" if
                          memoryview(elf)[offset:offset + size] ==
                          memoryview(image)[payload:payload + size]
                          else "BYTE_MISMATCH")
        records.append({"section": section["name"], "bytes": size, "status": status})
        ranges.append((address, address + size, status))
    count = sum(r["status"] == "EXACT_BYTES_MATCH" for r in records)
    ordered = sorted(ranges)
    high = 0
    disjoint = True
    for lo, hi, _ in ordered:
        if lo < high:
            disjoint = False
        high = max(high, hi)
    entry_sections = [status for lo, hi, status in ranges if lo <= entry < hi]
    entry_match = (entry == image_entry and entry_sections == ["EXACT_BYTES_MATCH"])
    # Section-level matches alone can double-count overlapping ELF ranges or
    # miss an entry value outside the observed executable bytes.
    complete = bool(records) and count == len(records)
    return {"scope": "ALLOCATED_EXECUTABLE_SECTION_VMA_BYTES_ONLY",
            "entry_value_matches": entry == image_entry,
            "entry_in_unique_matched_executable_section": entry_match,
            "executable_section_ranges_nonoverlapping": disjoint,
            "unambiguous_executable_section_and_entry_match": complete and disjoint and entry_match,
            "eligible_sections": len(records), "exact_matched_sections": count,
            "eligible_bytes": sum(r["bytes"] for r in records),
            "exact_matched_bytes": sum(r["bytes"] for r in records
                                       if r["status"] == "EXACT_BYTES_MATCH"),
            "records": records, "complete_executable_section_match": complete,
            "elf_payload_equivalence_verified": False, "bootability_verified": False,
            "physical_operation_authorized": False}


def observe(pair, label):
    require(type(pair) is dict and set(pair) == {"baseline", "candidate"}, "pair roles")
    require(type(label) is str and re.fullmatch(r"[!-~]{1,16}", label), "explicit application label")
    for side in pair.values():
        require(type(side) is dict and set(side) == set(ROLES) and
                all(type(v) is bytes and 0 < len(v) <= MAX_FILE
                    for v in side.values()), "artifact byte roles")
    require(sum(len(v) for side in pair.values() for v in side.values()) <= MAX_TOTAL,
            "pair byte limit")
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
                          "remaining_declared_capacity_bytes": slot.size - len(image),
                          "executable_section_observation": executable_section_observation(elf, image)}
    metrics = ("image_bytes", "allocated_file_backed_bytes", "allocated_nobits_bytes")
    return {"scope": "FW03_OFFLINE_UNSIGNED_MATCHED_BYTES_ONLY", "observed": observed,
            "candidate_minus_baseline": {k: observed["candidate"][k] - observed["baseline"][k] for k in metrics},
            "sdkconfig_sha256": digest(base["sdkconfig"]),
            "partition_table_sha256": digest(base["partition_table"]),
            "application_capacity_bytes": slot.size, "embedded_elf_digest_matches": True,
            "declared_partition_fit": True, "device_geometry_verified": False,
            "effective_toolchain_verified": False, "feature_equivalence_verified": False,
            "map_provider_verified": False, "elf_payload_equivalence_verified": False,
            "authenticated": False, "product_acceptance": False,
            "checkpoint_closed": False, "physical_operation_authorized": False}


