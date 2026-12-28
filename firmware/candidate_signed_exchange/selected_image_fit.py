"""Selected build app capacity only; never device geometry or write admission."""
from dataclasses import asdict
import hashlib
import re
from inspect_partition_table import inspect_table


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
    apps = [p for p in parsed.partitions if p.kind == 0]
    # This profile has exactly one ordinary unflagged factory app slot.
    # Future OTA/custom profiles require their own explicit slot policy.
    if len(apps) != 1 or apps[0].subtype != 0 or apps[0].flags:
        raise ValueError("unsupported selected app layout")
    app = apps[0]
    if type(image_bytes) is not int or not 0 < image_bytes <= app.size:
        raise ValueError("selected image does not fit app slot")
    return {
        "scope": "GENERATED_BUILD_TABLE_CAPACITY_ONLY",
        "configured_flash_bytes": capacity, "configured_table_offset": address,
        "table_sha256": hashlib.sha256(table).hexdigest(), "table_bytes": len(table),
        "app_slot": asdict(app), "image_bytes": image_bytes,
        "remaining_app_bytes": app.size - image_bytes,
        "partition_count": len(parsed.partitions),
        "device_geometry_verified": False, "authenticated": False,
        "write_authorized": False, "ota_admitted": False,
    }
