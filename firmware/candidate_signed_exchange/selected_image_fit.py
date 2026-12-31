"""Selected build app capacity only; never device geometry or write admission."""
from dataclasses import asdict
import hashlib
import re
import struct
from inspect_partition_table import inspect_table, TABLE_BYTES, ENTRY_BYTES, MD5_PREFIX


def recompute_partition_fit(capacity, address, records, image_bytes):
    """Check an ordered metadata witness against the canonical table format.

    Reconstruct only bounded, transient bytes for the existing read-only
    parser and digest. Never return, store, install or authorize a table.
    Matching a supplied observation is not provenance or device geometry.
    """
    if (not isinstance(records, list)
            or not 1 <= len(records) <= TABLE_BYTES // ENTRY_BYTES - 2):
        raise ValueError("invalid partition record count")
    encoded = bytearray()
    numeric = {"kind": 255, "subtype": 255, "offset": 0xffffffff,
               "size": 0xffffffff, "flags": 0xffffffff}
    for record in records:
        if (not isinstance(record, dict) or set(record) != {"label", *numeric}
                or any(type(record[k]) is not int or not 0 <= record[k] <= limit
                       for k, limit in numeric.items())
                or not isinstance(record["label"], str)
                or not 1 <= len(record["label"]) <= 16
                or any(not 0x21 <= ord(ch) <= 0x7e for ch in record["label"])):
            raise ValueError("malformed partition record")
        encoded.extend(struct.pack("<HBBII16sI", 0x50aa, record["kind"], record["subtype"],
                                   record["offset"], record["size"], record["label"].encode("ascii"),
                                   record["flags"]))
    body = bytes(encoded)
    table = (body + MD5_PREFIX + hashlib.md5(body, usedforsecurity=False).digest()).ljust(TABLE_BYTES, b"\xff")
    parsed = inspect_table(table, flash_size=capacity, table_offset=address)
    if parsed.status != "table_matches" or parsed.authenticated or parsed.write_authorized:
        raise ValueError("partition table refused: " + parsed.status)
    # Preserve encoded order, not an address sort or a set of labels.
    ordered = [asdict(part) for part in parsed.partitions]
    if ordered != records:
        raise ValueError("noncanonical partition record metadata")
    apps = [p for p in parsed.partitions if p.kind == 0]
    # This profile has exactly one ordinary unflagged factory app slot.
    if len(apps) != 1 or apps[0].subtype != 0 or apps[0].flags:
        raise ValueError("unsupported selected app layout")
    app = apps[0]
    if type(image_bytes) is not int or not 0 < image_bytes <= app.size:
        raise ValueError("selected image does not fit app slot")
    return {
        "scope": "GENERATED_BUILD_TABLE_CAPACITY_ONLY",
        "configured_flash_bytes": capacity, "configured_table_offset": address,
        "table_sha256": hashlib.sha256(table).hexdigest(), "table_bytes": len(table),
        "partition_records": ordered,
        "app_slot": asdict(app), "image_bytes": image_bytes,
        "remaining_app_bytes": app.size - image_bytes,
        "partition_count": len(ordered),
        "device_geometry_verified": False, "authenticated": False,
        "write_authorized": False, "ota_admitted": False,
    }


def audit_image_fit(config, table, image_bytes):
    # Parse exact generated sdkconfig rather than presume Panda Breath
    # capacity, factory table, OTA layout or a particular flash offset.
    flash = re.findall(r'^CONFIG_ESPTOOLPY_FLASHSIZE="([1-9][0-9]*)MB"$', config, re.M)
    offset = re.findall(r"^CONFIG_PARTITION_TABLE_OFFSET=(0x[0-9a-fA-F]+)$", config, re.M)
    if len(flash) != 1 or len(offset) != 1:
        raise ValueError("missing or ambiguous configured flash geometry")
    capacity = int(flash[0]) * 1024 * 1024
    address = int(offset[0], 16)
    parsed = inspect_table(table, flash_size=capacity, table_offset=address)
    if parsed.status != "table_matches" or parsed.authenticated or parsed.write_authorized:
        raise ValueError("partition table refused: " + parsed.status)
    report = recompute_partition_fit(capacity, address, [asdict(p) for p in parsed.partitions], image_bytes)
    if report["table_sha256"] != hashlib.sha256(table).hexdigest():
        raise ValueError("generated partition metadata does not reproduce exact table identity")
    return report


# ESP app header (pinned C3 image format): the first four bytes contain
# magic, segment count, SPI mode and size/frequency nibbles. These are
# declarations, not a measurement of the attached flash or bootloader.
_FLASH_MODES = {0: "qio", 1: "qout", 2: "dio", 3: "dout"}
_FLASH_FREQS = {0: "40m", 1: "26m", 2: "20m", 15: "80m"}
_FLASH_SIZES = {i: f"{1 << i}MB" for i in range(1, 8)}
_FLASH_CONFIG_KEYS = {"mode": "CONFIG_ESPTOOLPY_FLASHMODE",
                      "frequency": "CONFIG_ESPTOOLPY_FLASHFREQ",
                      "size": "CONFIG_ESPTOOLPY_FLASHSIZE"}


def recompute_flash_parameters(app, config_observation, fit):
    """Cross-bind declarations to an already integrity-checked app and table.

    The archive omits sdkconfig and the table binary. Only the mode, frequency
    and capacity have independent app-header corroboration; neither a supplied
    sdkconfig digest nor table offset is independently proven by that header.
    """
    if type(app) is not bytes or len(app) < 24 or app[0] != 0xe9:
        raise ValueError("invalid selected app flash header")
    mode, size, freq = app[2], app[3] >> 4, app[3] & 15
    if mode not in _FLASH_MODES or size not in _FLASH_SIZES or freq not in _FLASH_FREQS:
        raise ValueError("unsupported selected app flash declaration")
    observed = {"mode": _FLASH_MODES[mode], "frequency": _FLASH_FREQS[freq],
                "size": _FLASH_SIZES[size]}
    if not isinstance(config_observation, dict) or config_observation != observed:
        raise ValueError("selected app flash declaration differs from sdkconfig observation")
    capacity = (1 << size) * 1024 * 1024
    if (type(fit.get("configured_flash_bytes")) is not int
            or fit["configured_flash_bytes"] != capacity):
        raise ValueError("selected app flash declaration differs from partition capacity")
    return {
        "scope": "APP_HEADER_DECLARATIONS_CROSS_BOUND_TO_BUILD_OBSERVATIONS_ONLY",
        "header_codes": {"mode": mode, "frequency": freq, "size": size},
        "sdkconfig_observation": observed, "declared_capacity_bytes": capacity,
        "table_offset_corroborated_by_header": False,
        "sdkconfig_contents_in_archive": False,
        "bootloader_compatibility_verified": False,
        "device_geometry_verified": False, "write_authorized": False,
    }


def audit_flash_parameters(config, app, fit):
    observation = {}
    for name, key in _FLASH_CONFIG_KEYS.items():
        # Include malformed duplicate assignments in the count; do not match
        # only the one well-formed value and silently ignore another.
        rows = [line for line in config.splitlines() if line.startswith(key + "=")]
        if len(rows) != 1:
            raise ValueError("missing or ambiguous sdkconfig flash declaration: " + key)
        match = re.fullmatch(re.escape(key) + r'="([a-zA-Z0-9]+)"', rows[0])
        if not match:
            raise ValueError("malformed sdkconfig flash declaration: " + key)
        observation[name] = match[1]
    return recompute_flash_parameters(app, observation, fit)
