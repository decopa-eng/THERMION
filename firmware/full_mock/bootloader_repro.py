"""Compare original bootloader receipts; mapped app mode is observational."""
import argparse
import json
from pathlib import Path, PurePosixPath
from repro_probe import (compare, require_fixed_match, require_mapped_match,
                         read_attempt, require, is_digest)

PREFIX = "THERMION_FULL_MOCK_BOOTLOADER_BUDGET "
SCOPE = "SAME_PATH_FIXED_EPOCH_BOUNDED_MOCK_BOOTLOADER_ONLY"
MAPPED_SCOPE = "DISTINCT_PATH_MAPPED_APP_BOOTLOADER_OBSERVATION_ONLY"
DIGESTS = ("bootloader_sha256", "bootloader_elf_sha256", "bootloader_map_sha256")
METRICS = ("bootloader_bytes", "bootloader_segments", "bootloader_reserved_bytes",
           "bootloader_remaining_bytes", "table_bytes", "baseline_app_bytes",
           "full_app_bytes", "baseline_component_sum_bytes", "full_component_sum_bytes")
DENIED = ("bootloader_reproducibility_verified", "merged_image_measured",
          "device_geometry_verified", "product_image_measured", "authenticated",
          "write_authorized", "physical_operation_authorized", "artifacts_published")


def read_boot(path):
    rows = [json.loads(line[len(PREFIX):]) for line in Path(path).read_text().splitlines()
            if line.startswith(PREFIX)]
    require(len(rows) == 1, "bootloader receipt inventory")
    return rows[0]


def validate_boot(row, app):
    require(row["scope"] == "SDK_GENERATED_BOUNDED_MOCK_BOOTLOADER_AND_APP_FOOTPRINT_ONLY"
            and row["bootloader_measured_once_after_full_link"] is True
            and row["appended_hash_verified"] is True
            and all(row[k] is False for k in DENIED), "bootloader receipt scope")
    require(all(is_digest(row[k]) for k in (*DIGESTS, "table_sha256",
            "application_elf_sha256", "application_map_sha256", "sdkconfig_sha256")),
            "bootloader digest inventory")
    require(row["application_elf_sha256"] == app["elf_sha256"] and
            row["application_map_sha256"] == app["map_sha256"] and
            row["sdkconfig_sha256"] == app["config_sha256"] and
            row["full_app_bytes"] == app["image_bytes"], "bootloader application binding")
    require(all(type(row[k]) is int and row[k] >= 0 for k in METRICS),
            "bootloader metric type")
    size = row["bootloader_bytes"]
    require(0 < size <= 20624 and row["bootloader_reserved_bytes"] == 32768 and
            row["bootloader_remaining_bytes"] == 32768-size and
            1 <= row["bootloader_segments"] <= 16 and row["table_bytes"] == 3072 and
            0 < row["baseline_app_bytes"] <= 156128 and 0 < row["full_app_bytes"] <= 169920,
            "bootloader resource budget")
    for name in ("baseline", "full"):
        require(row[name+"_component_sum_bytes"] == size+row["table_bytes"]+row[name+"_app_bytes"],
                "bootloader component sum")


def compare_boot(a, b, app_a, app_b, commit, *, mapped=False):
    application = compare(app_a, app_b, cross_path=mapped, mapped=mapped)
    if mapped:
        require_mapped_match(application, commit)
    else:
        require_fixed_match(application, commit)
    validate_boot(a, app_a)
    validate_boot(b, app_b)
    equal = {key: a[key] == b[key] for key in (*DIGESTS, "table_sha256")}
    sizes_equal = all(a[key] == b[key] for key in METRICS)
    if equal["bootloader_sha256"]:
        require(a["bootloader_bytes"] == b["bootloader_bytes"] and
                a["bootloader_segments"] == b["bootloader_segments"],
                "contradictory bootloader image evidence")
    matched = all(equal.values()) and sizes_equal
    command_observation = None
    if mapped and ("command_observation" in a or "command_observation" in b):
        first, second = a["command_observation"], b["command_observation"]
        for row, app in ((first, app_a), (second, app_b)):
            require(row["scope"] == "BOOTLOADER_COMPILE_DATABASE_OBSERVATION" and
                    row["root"] == app["work_path"] and row["actual_execution_attested"] is False,
                    "bootloader command observation scope")
            keys = ("matched", "missing", "duplicate", "conflicting", "total")
            require(all(type(row[k]) is int and row[k] >= 0 for k in keys) and
                    row["total"] > 0 and sum(row[k] for k in keys[:-1]) == row["total"] and
                    row["all_commands_mapped"] is (row["matched"] == row["total"]) and
                    all(is_digest(row[k]) for k in ("raw_sha256", "normalized_sha256")),
                    "bootloader command observation inventory")
        has_details = "exceptions" in first or "exceptions" in second
        if has_details:
            require("exceptions" in first and "exceptions" in second,
                    "bootloader exception evidence missing")
            for row in (first, second):
                details = row["exceptions"]
                require(type(details) is list, "bootloader exception inventory")
                observed = dict(missing=0, duplicate=0, conflicting=0)
                seen = set()
                for item in details:
                    require(type(item) is dict and set(item) == {"category", "source", "object"}
                            and all(type(item[k]) is str and bool(item[k]) for k in item)
                            and item["category"] in observed, "bootloader exception identity")
                    obj = PurePosixPath(item["object"])
                    require(not obj.is_absolute() and ".." not in obj.parts
                            and bool(obj.parts) and str(obj) == item["object"]
                            and item["object"] not in seen, "bootloader exception object")
                    seen.add(item["object"])
                    observed[item["category"]] += 1
                require(all(observed[k] == row[k] for k in observed),
                        "bootloader exception counts")
        command_observation = {"exceptions_equal": first["exceptions"] == second["exceptions"] if has_details else None,
                               "counts_equal": all(first[k] == second[k] for k in keys),
                               "all_commands_mapped": first["all_commands_mapped"] and second["all_commands_mapped"],
                               "normalized_commands_equal": first["normalized_sha256"] == second["normalized_sha256"],
                               "raw_commands_differ": first["raw_sha256"] != second["raw_sha256"],
                               "actual_execution_attested": False}
    generated_exception = None
    if mapped and ("generated_exception" in a or "generated_exception" in b):
        require("generated_exception" in a and "generated_exception" in b and
                command_observation is not None and has_details,
                "generated exception pair missing")
        source = "/thm-work/target_mock/build/bootloader/project_elf_src_esp32c3.c"
        obj = "CMakeFiles/bootloader.elf.dir/project_elf_src_esp32c3.c.obj"
        empty_digest = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        for boot in (a, b):
            row = boot["generated_exception"]
            commands = boot["command_observation"]
            require(commands["exceptions"] == [{"category": "missing", "source": source,
                                                "object": obj}] and
                    row["scope"] == "LOCALIZED_GENERATED_SOURCE_OBSERVATION" and
                    row["source"] == source and row["object"] == obj and
                    row["actual_execution_attested"] is False,
                    "generated exception binding")
            require(type(row["source_bytes"]) is int and 0 <= row["source_bytes"] <= 65536 and
                    type(row["object_bytes"]) is int and 0 < row["object_bytes"] <= 1048576 and
                    row["source_empty"] is (row["source_bytes"] == 0) and
                    is_digest(row["source_sha256"]) and is_digest(row["object_sha256"]) and
                    (row["source_sha256"] == empty_digest) is row["source_empty"],
                    "generated exception content evidence")
        first, second = a["generated_exception"], b["generated_exception"]
        generated_exception = {"both_sources_empty": first["source_empty"] and second["source_empty"],
                               "source_hashes_equal": first["source_sha256"] == second["source_sha256"],
                               "object_hashes_equal": first["object_sha256"] == second["object_sha256"],
                               "object_sizes_equal": first["object_bytes"] == second["object_bytes"],
                               "actual_execution_attested": False}
    return {"scope": MAPPED_SCOPE if mapped else SCOPE, "source_commit": commit, "attempts": [a, b],
            "application_gate_passed": True, "digest_equal": equal,
            "sizes_equal": sizes_equal,
            "status": "MATCHED_BOOTLOADER_AND_TABLE" if matched else "DIFFERENCES_OBSERVED",
            "bootloader_reproducibility_verified": matched and not mapped,
            "cross_path_bootloader_measured": mapped,
            "bootloader_debug_mapping_audited": False,
            "command_observation": command_observation,
            "generated_exception": generated_exception,
            "product_reproducibility_verified": False, "merged_image_measured": False,
            "physical_operation_authorized": False, "artifacts_published": False}


def require_match(result):
    require(result["scope"] == SCOPE and result["application_gate_passed"] is True and
            result["status"] == "MATCHED_BOOTLOADER_AND_TABLE" and
            result["bootloader_reproducibility_verified"] is True and
            result["sizes_equal"] is True and
            all(result["digest_equal"][k] is True for k in (*DIGESTS, "table_sha256")),
            "fixed bootloader reproducibility mismatch")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("first")
    parser.add_argument("second")
    parser.add_argument("commit")
    parser.add_argument("--observe-mapped", action="store_true")
    args = parser.parse_args()
    require(Path(args.first).resolve() != Path(args.second).resolve(), "same receipt path")
    result = compare_boot(read_boot(args.first), read_boot(args.second),
                          read_attempt(args.first), read_attempt(args.second), args.commit,
                          mapped=args.observe_mapped)
    print("THERMION_FULL_BOOTLOADER_REPRO_COMPARISON "+json.dumps(result, sort_keys=True), flush=True)
    if args.observe_mapped:
        print("THERMION_FULL_BOOTLOADER_MAPPED_OBSERVATION_COMPLETE", flush=True)
    else:
        require_match(result)
        print("THERMION_FULL_BOOTLOADER_REPRO_FIXED_GATE_PASS", flush=True)
