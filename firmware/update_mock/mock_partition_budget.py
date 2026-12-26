"""Read-only SDK-generated mock partition capacity, never device geometry."""
from dataclasses import asdict
import hashlib
import re

from inspect_partition_table import inspect_table

SDK_BLOBS = {
    "components/partition_table/CMakeLists.txt": "e4697b27e89183030544bd39ffb3918132b7788c",
    "components/partition_table/gen_esp32part.py": "53790846d5c8f41917c9472ec18143af90f55462",
}
CSV_BLOBS = {
    "partitions_singleapp.csv": "5156e827b4342ae4ca7bf3ee9e8a7e101e9ec45f",
    "partitions_singleapp_coredump.csv": "bbb55e2b475b37b482ae4464500e833039184946",
}


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def geometry(config):
    fields = {}
    for line in config.splitlines():
        if not line.startswith("CONFIG_"):
            continue
        key, sep, value = line.partition("=")
        require(sep and key not in fields, "invalid or duplicate sdkconfig key")
        fields[key] = value
    require(fields.get("CONFIG_PARTITION_TABLE_SINGLE_APP") == "y" and
            fields.get("CONFIG_PARTITION_TABLE_MD5") == "y",
            "unsupported mock partition configuration")
    filename = fields.get("CONFIG_PARTITION_TABLE_FILENAME", "")
    require(filename in tuple('"' + name + '"' for name in CSV_BLOBS),
            "unsupported mock partition CSV")
    flash = re.fullmatch(r'"(2|4|8|16|32|64|128)MB"', fields.get("CONFIG_ESPTOOLPY_FLASHSIZE", ""))
    offset = fields.get("CONFIG_PARTITION_TABLE_OFFSET", "")
    require(flash is not None and re.fullmatch(r"0x[0-9a-fA-F]+", offset) is not None,
            "invalid mock flash configuration")
    return {"filename": filename[1:-1], "flash_size_bytes": int(flash[1])*1024*1024,
            "table_offset": int(offset, 16), "sdkconfig_sha256": digest(config.encode())}


def table_evidence(raw, config):
    g = geometry(config)
    result = inspect_table(raw, flash_size=g["flash_size_bytes"], table_offset=g["table_offset"])
    require(result.status == "table_matches" and not result.authenticated and
            not result.write_authorized, "mock partition table rejected: " + result.status)
    expected = [("nvs", 1, 2, 0x6000), ("phy_init", 1, 1, 0x1000),
                ("factory", 0, 0, 0x100000)]
    if g["filename"] == "partitions_singleapp_coredump.csv":
        expected.append(("coredump", 1, 3, 0x10000))
    require([(p.label, p.kind, p.subtype, p.size) for p in result.partitions] == expected and
            all(p.flags == 0 for p in result.partitions), "mock partition inventory")
    return {**g, "table_bytes": len(raw), "table_sha256": digest(raw),
            "partitions": [asdict(p) for p in result.partitions],
            "authenticated": False, "write_authorized": False}


def compare_partition_capacity(base, full, pair):
    require(base == full, "matched partition table or configuration drift")
    require(base["authenticated"] is False and base["write_authorized"] is False,
            "partition authority drift")
    apps = [p for p in base["partitions"] if p["kind"] == 0]
    require(len(apps) == 1 and apps[0]["label"] == "factory" and apps[0]["subtype"] == 0,
            "mock factory partition inventory")
    capacity = apps[0]["size"]
    require(type(capacity) is int and capacity > 0, "invalid mock partition capacity")
    sizes = [pair[k]["image_bytes"] for k in ("baseline", "full")]
    require(all(type(n) is int and 0 < n <= capacity for n in sizes),
            "mock app exceeds partition capacity")
    return {"scope": "SDK_GENERATED_MOCK_SINGLE_APP_PARTITION_ONLY",
            "table": base, "app_capacity_bytes": capacity,
            "baseline_image_bytes": sizes[0], "full_image_bytes": sizes[1],
            "baseline_remaining_bytes": capacity-sizes[0],
            "full_remaining_bytes": capacity-sizes[1],
            "mock_partition_capacity_verified": True, "device_geometry_verified": False,
            "product_image_measured": False, "bootloader_image_measured": False,
            "runtime_measured": False, "authenticated": False,
            "write_authorized": False, "physical_operation_authorized": False,
            "artifacts_retained": False}


def capture(mock, sdk, link, run, *, observe_bytes=None):
    # Build-only SDK target. Never invoke flash, app-flash or a serial tool.
    require(str(mock) in ("/work/target_mock", "/work-alt/target_mock"),
            "not a disposable mock directory")
    config_path = mock / "sdkconfig"
    config = config_path.read_text()
    g = geometry(config)
    require(g["sdkconfig_sha256"] == link["sdkconfig_sha256"], "partition sdkconfig drift")
    pins = {**SDK_BLOBS, "components/partition_table/" + g["filename"]: CSV_BLOBS[g["filename"]]}
    for path, blob in pins.items():
        require(run("git", "-C", str(sdk), "hash-object", str(sdk/path)).strip() == blob,
                "partition SDK source drift: " + path)
    target = mock / "build/partition_table/partition-table.bin"
    require(not target.is_symlink() and (not target.exists() or target.is_file()),
            "unexpected partition output")
    target.unlink(missing_ok=True)
    try:
        print(run("ninja", "-C", "build", "partition_table_bin"), flush=True)
        require(target.is_file() and not target.is_symlink() and target.stat().st_size == 0xC00,
                "missing or unsupported partition output")
        require(config_path.read_text() == config, "partition generation changed configuration")
        raw = target.read_bytes()
        result = table_evidence(raw, config)
        require(digest((mock/"build/thm_target_mock.elf").read_bytes()) == link["elf_sha256"],
                "partition generation changed ELF")
        if observe_bytes is not None:
            observe_bytes(raw)
        return result
    finally:
        target.unlink(missing_ok=True)
