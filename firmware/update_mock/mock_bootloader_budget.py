"""Offline SDK bootloader footprint for the bounded mock; never device geometry."""
import re
import json
import os
from bootloader_commands import inspect_commands, inspect_generated_exception
from inspect_esp_image import inspect_image
from mock_partition_budget import digest, geometry, table_evidence, require

PINS = {
    "components/bootloader/CMakeLists.txt": "7fe8d380f6c0758a71716703215ec6827ef5eb15",
    "components/bootloader/project_include.cmake": "121f6514f945df3c4e51aebe2788c0a8ead173b5",
    "components/bootloader/subproject/CMakeLists.txt": "68200320c084aed05b2fe926f0fc780eb87a03c2",
    "components/esptool_py/project_include.cmake": "f1037953c617f4e3be4011450e2ed88937ac44d1",
}


def boot_offset(config):
    rows = [line.split("=", 1)[1] for line in config.splitlines()
            if line.startswith("CONFIG_BOOTLOADER_OFFSET_IN_FLASH=")]
    require(len(rows) == 1 and re.fullmatch(r"0x[0-9a-fA-F]+", rows[0]) is not None,
            "mock bootloader offset")
    fields = set(config.splitlines())
    require("CONFIG_APP_BUILD_BOOTLOADER=y" in fields and
            "CONFIG_APP_BUILD_GENERATE_BINARIES=y" in fields and
            not any(k in fields for k in ("CONFIG_SECURE_BOOT=y",
                "CONFIG_SECURE_SIGNED_APPS=y", "CONFIG_SECURE_BOOT_BUILD_SIGNED_BINARIES=y",
                "CONFIG_SECURE_FLASH_ENC_ENABLED=y")), "unsupported mock bootloader security configuration")
    return int(rows[0], 16)


def assess(raw, config, table, pair):
    g = geometry(config)
    require(all(table[k] == v for k, v in g.items()), "bootloader configuration/table mismatch")
    require(table["authenticated"] is False and table["write_authorized"] is False,
            "mock table authority")
    offset, end = boot_offset(config), table["table_offset"]
    require(0 <= offset < end <= g["flash_size_bytes"] and offset % 4096 == 0 and
            end % 4096 == 0, "mock bootloader range")
    require(type(raw) is bytes and 0 < len(raw) <= end-offset,
            "mock bootloader exceeds reserved range")
    require(len(raw) <= 20624, "mock bootloader retained size ceiling")
    image = inspect_image(raw)
    require(image.status == "structure_matches" and image.appended_hash,
            "mock bootloader structure: " + image.status)
    require(table["table_bytes"] == 3072 and end+4096 <= g["flash_size_bytes"],
            "mock table reservation")
    require(all(p["offset"] >= end+4096 for p in table["partitions"]),
            "mock table partition overlap")
    apps = [p for p in table["partitions"] if p["kind"] == 0]
    require(len(apps) == 1 and apps[0]["label"] == "factory" and apps[0]["subtype"] == 0,
            "mock factory inventory")
    sizes = [pair[k]["image_bytes"] for k in ("baseline", "full")]
    require(all(type(n) is int and 0 < n <= apps[0]["size"] for n in sizes),
            "mock app range")
    return {"scope": "SDK_GENERATED_BOUNDED_MOCK_BOOTLOADER_AND_APP_FOOTPRINT_ONLY",
            "bootloader_bytes": len(raw), "bootloader_sha256": digest(raw),
            "bootloader_segments": image.segments, "appended_hash_verified": True,
            "bootloader_reserved_bytes": end-offset, "bootloader_remaining_bytes": end-offset-len(raw),
            "table_bytes": table["table_bytes"], "table_sha256": table["table_sha256"],
            "baseline_app_bytes": sizes[0], "full_app_bytes": sizes[1],
            "baseline_component_sum_bytes": len(raw)+table["table_bytes"]+sizes[0],
            "full_component_sum_bytes": len(raw)+table["table_bytes"]+sizes[1],
            "bootloader_measured_once_after_full_link": True,
            "bootloader_reproducibility_verified": False, "merged_image_measured": False,
            "device_geometry_verified": False, "product_image_measured": False,
            "authenticated": False, "write_authorized": False,
            "physical_operation_authorized": False, "artifacts_published": False}


def capture(mock, sdk, link, table, pair, run):
    require(str(mock) in ("/work/target_mock", "/work-alt/target_mock"),
            "not disposable bootloader mock scope")
    config_path = mock/"sdkconfig"
    config = config_path.read_text()
    require(geometry(config)["sdkconfig_sha256"] == link["sdkconfig_sha256"],
            "bootloader sdkconfig drift")
    boot_offset(config)
    for path, blob in PINS.items():
        require(run("git", "-C", str(sdk), "hash-object", str(sdk/path)).strip() == blob,
                "bootloader SDK source drift")
    build = mock/"build"
    app, mapping = build/"thm_target_mock.elf", build/"thm_target_mock.map"
    def unchanged():
        require(config_path.read_text() == config and digest(app.read_bytes()) == link["elf_sha256"] and
                digest(mapping.read_bytes()) == link["map_sha256"], "bootloader changed application identity")
    unchanged()
    directory = build/"bootloader"
    image, elf, mapfile = (directory/name for name in ("bootloader.bin", "bootloader.elf", "bootloader.map"))
    part = build/"partition_table/partition-table.bin"
    outputs = (image, elf, mapfile, part)
    require(not directory.is_symlink() and not part.parent.is_symlink() and
            all(not p.is_symlink() and not p.exists() for p in outputs),
            "stale or unsafe bootloader output")
    try:
        # Build only; never call a serial or flash target.
        print(run("ninja", "-C", "build", "bootloader"), flush=True)
        require(all(p.is_file() and not p.is_symlink() for p in outputs),
                "missing SDK bootloader outputs")
        unchanged()
        require(table_evidence(part.read_bytes(), config) == table,
                "bootloader partition table drift")
        require(0 < image.stat().st_size <= table["table_offset"]-boot_offset(config),
                "bootloader output size")
        result = assess(image.read_bytes(), config, table, pair)
        result["bootloader_elf_sha256"] = digest(elf.read_bytes())
        result["bootloader_map_sha256"] = digest(mapfile.read_bytes())
        result["application_elf_sha256"] = link["elf_sha256"]
        result["application_map_sha256"] = link["map_sha256"]
        result["sdkconfig_sha256"] = link["sdkconfig_sha256"]
        if os.environ.get("EXTRA_CPPFLAGS", "").startswith("-fdebug-prefix-map="):
            commands = directory/"compile_commands.json"
            require(commands.is_file() and not commands.is_symlink(), "bootloader compile database missing")
            result["command_observation"] = inspect_commands(json.loads(commands.read_text()), str(mock.parent))
            result["generated_exception"] = inspect_generated_exception(directory, result["command_observation"])
        return result
    finally:
        for p in outputs:
            p.unlink(missing_ok=True)
