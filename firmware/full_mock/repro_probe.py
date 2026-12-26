"""Two clean bounded mock builds: evidence only, never deployment."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import shlex

PREFIX = "THERMION_FULL_REPRO_ATTEMPT "
SCOPE = "SAME_PATH_TWO_CLEAN_BOUNDED_MOCK_APP_BUILDS_NOT_PRODUCT"
CROSS_SCOPE = "DISTINCT_PATH_TWO_CLEAN_BOUNDED_MOCK_APP_BUILDS_NOT_PRODUCT"
SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
IMAGE = "espressif/idf@sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91"
CONFIG = "a58283f5ede4864b1163db996a4165de0bdf5af04a023b3ce46890e8864863c5"
# Fixed experimental input, not the product version or actual build date.
FIXED_EPOCH = "1798156800"
CONTEXT = ("source_commit", "initial_sources_sha256", "prepared_sources_sha256",
           "sdk_commit", "sdk_image", "config_sha256", "compile_commands_sha256",
           "compiler_sha256", "work_path", "timezone", "locale", "source_date_epoch",
           "compile_time_enabled", "reproducible_config_enabled")
DIGESTS = ("elf_sha256", "map_sha256", "image_sha256", "appdesc_sha256")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def inventory_digest(rows):
    return digest(json.dumps(rows, sort_keys=True, separators=(",", ":")).encode())


def is_digest(value):
    return type(value) is str and re.fullmatch(r"[0-9a-f]{64}", value) is not None


def elf_payload_evidence(data, parse):
    """Hash original section and PT_LOAD bytes; do not rewrite the ELF."""
    rows, loads = parse(data)
    shoff = struct.unpack_from("<I", data, 32)[0]
    sections = {}
    for index, row in enumerate(rows, 1):
        # parse() has already validated the section table and byte bounds.
        offset = struct.unpack_from("<I", data, shoff + index * 40 + 16)[0]
        size = row["bytes"]
        sections[row["name"]] = {
            "allocated": row["allocated"], "nobits": row["nobits"],
            "address": row["address"], "bytes": size,
            "sha256": None if row["nobits"] else digest(data[offset:offset+size])}
    segments = [dict(row, sha256=digest(data[row["offset"]:row["offset"]+row["file_bytes"]]))
                for row in loads]
    return {"sections": sections, "load_segments": segments}


def validate_payload(payload, file_backed_bytes):
    sections = payload["sections"]
    loads = payload["load_segments"]
    require(type(sections) is dict and bool(sections) and type(loads) is list and bool(loads),
            "ELF payload inventory")
    for name, row in sections.items():
        require(type(name) is str and bool(name) and
                type(row["allocated"]) is bool and type(row["nobits"]) is bool and
                type(row["bytes"]) is int and row["bytes"] >= 0 and
                ((row["sha256"] is None) if row["nobits"] else is_digest(row["sha256"])),
                "ELF section receipt")
    require(sum(row["bytes"] for row in sections.values() if row["allocated"] and
                not row["nobits"]) == file_backed_bytes, "ELF payload size mismatch")
    for row in loads:
        require(is_digest(row["sha256"]) and
                all(type(row[k]) is int and row[k] >= 0
                    for k in ("offset", "file_bytes", "memory_bytes", "flags")) and
                row["file_bytes"] <= row["memory_bytes"], "ELF load receipt")


def compare_payload(a, b):
    first, second = a["sections"], b["sections"]
    names = sorted(set(first) | set(second))
    changed = [name for name in names if first.get(name) != second.get(name)]
    allocated = [name for name in changed
                 if first.get(name, {}).get("allocated") or second.get(name, {}).get("allocated")]
    debug = [name for name in changed if name not in allocated and
             name.startswith((".debug", ".zdebug"))]
    geometry = lambda rows: [{k: v for k, v in row.items() if k != "sha256"} for row in rows]
    return {"allocated_section_differences": allocated,
            "debug_section_differences": debug,
            "other_section_differences": [name for name in changed
                                          if name not in allocated and name not in debug],
            "load_geometry_equal": geometry(a["load_segments"]) == geometry(b["load_segments"]),
            "load_payload_hashes_equal": [r["sha256"] for r in a["load_segments"]] ==
                                         [r["sha256"] for r in b["load_segments"]]}


def debug_map_flag(root):
    require(root in ("/work", "/work-alt"), "debug mapping root")
    return "-fdebug-prefix-map=" + root + "=/thm-source"


def mapped_executable_cmake(original):
    # IDF creates its dummy executable source outside the component option
    # propagation path. Apply the same existing flag to this target only,
    # in the disposable experiment copy, after project() creates the target.
    anchor = "project(thm_target_mock)\n"
    require(original.count(anchor) == 1 and
            "target_compile_options(thm_target_mock.elf" not in original,
            "dummy executable CMake anchor")
    return original.replace(anchor, anchor +
        'target_compile_options(thm_target_mock.elf PRIVATE "$ENV{EXTRA_CPPFLAGS}")\n', 1)


def audit_dummy_source(build, rows):
    source = build / "project_elf_src_esp32c3.c"
    require(source.is_file() and not source.is_symlink() and source.stat().st_size == 0,
            "generated dummy source is not empty")
    matches = [r for r in rows if (Path(r["directory"]) / r["file"]).resolve() == source.resolve()]
    require(len(matches) == 1, "generated dummy compile inventory")


def debug_mapping_report(rows, root):
    """Diagnose every command without accepting missing or additional maps."""
    expected = debug_map_flag(root)
    require(type(rows) is list and bool(rows), "debug mapping command inventory")
    report = {"expected": expected, "total": len(rows), "matched": 0,
              "missing": 0, "duplicate": 0, "conflicting": 0,
              "by_suffix": {}, "mismatch_examples": []}
    for index, row in enumerate(rows):
        args = row.get("arguments") or shlex.split(row["command"])
        flags = [arg for arg in args if arg.startswith("-fdebug-prefix-map=")]
        source = row.get("file", "")
        suffix = Path(source).suffix or "<unknown>"
        category = ("matched" if flags == [expected] else
                    "missing" if not flags else
                    "duplicate" if len(flags) > 1 and all(f == expected for f in flags)
                    else "conflicting")
        report[category] += 1
        group = report["by_suffix"].setdefault(suffix, {
            "matched": 0, "missing": 0, "duplicate": 0, "conflicting": 0})
        group[category] += 1
        if category != "matched" and len(report["mismatch_examples"]) < 16:
            report["mismatch_examples"].append({
                "index": index, "source": source, "category": category,
                "debug_flags": flags, "other_prefix_flags": [arg for arg in args
                if arg.startswith(("-ffile-prefix-map=", "-fmacro-prefix-map="))]})
    return report


def audit_debug_mapping(rows, root):
    report = debug_mapping_report(rows, root)
    require(report["matched"] == report["total"],
            "debug mapping command mismatch " + json.dumps(report, sort_keys=True))
    return report["total"]


def validate(row, *, cross_path=False, mapped=False):
    require(not mapped or cross_path, "mapping requires cross-path experiment")
    scope = CROSS_SCOPE if cross_path else SCOPE
    require(row["scope"] == scope and type(row["attempt"]) is int and
            row["attempt"] in (1, 2), "attempt identity")
    require(re.fullmatch(r"[0-9a-f]{40}", row["source_commit"]) is not None and
            row["sdk_commit"] == SDK and row["sdk_image"] == IMAGE and
            row["config_sha256"] == CONFIG and
            row["work_path"] == ("/work-alt" if cross_path and row["attempt"] == 2 else "/work") and
            row["timezone"] == "UTC" and row["locale"] == "C.UTF-8" and
            row["source_date_epoch"] in (None, FIXED_EPOCH), "pinned context")
    for key in (*DIGESTS, "initial_sources_sha256", "prepared_sources_sha256",
                "compile_commands_sha256", "compiler_sha256"):
        require(is_digest(row[key]), "digest " + key)
    if cross_path:
        require(row["source_date_epoch"] == FIXED_EPOCH and
                is_digest(row["path_normalized_command_sha256"]), "cross-path context")
        require(row.get("debug_mapping_enabled", False) is mapped, "debug mapping mode mismatch")
        if mapped:
            require(row["debug_mapping_flag"] == debug_map_flag(row["work_path"]) and
                    type(row["debug_mapping_commands"]) is int and row["debug_mapping_commands"] >= 57,
                    "debug mapping receipt")
            require(row["dummy_source_empty_verified"] is True, "dummy source evidence")
    for key in ("compile_time_enabled", "reproducible_config_enabled"):
        require(type(row[key]) is bool, "configuration flag")
    require(row["reproducible_config_enabled"] is False, "baseline profile changed")
    require(type(row["elf_bytes"]) is int and row["elf_bytes"] > 0 and
            type(row["image_bytes"]) is int and 0 < row["image_bytes"] <= 170096 and
            type(row["file_backed_bytes"]) is int and 0 < row["file_backed_bytes"] <= 169178,
            "resource ceiling")
    require(type(row["units"]) is int and row["units"] == 57 and
            type(row["segments"]) is int and 1 <= row["segments"] <= 16,
            "inventory")
    require(row["embedded_elf_sha256_verified"] is True and
            row["appended_hash_verified"] is True and row["artifacts_retained"] is False and
            row["physical_operation_authorized"] is False, "evidence scope")
    if cross_path:
        validate_payload(row["elf_payload"], row["file_backed_bytes"])
    require(type(row["compile_time"]) is str and type(row["compile_date"]) is str,
            "timestamp type")
    if row["compile_time_enabled"]:
        require(re.fullmatch(r"[0-9]{2}:[0-9]{2}:[0-9]{2}", row["compile_time"]) is not None and
                bool(row["compile_date"]), "timestamp absent")
    else:
        require(not row["compile_time"] and not row["compile_date"], "unexpected timestamp")
    if row["source_date_epoch"] == FIXED_EPOCH:
        stamp = datetime.fromtimestamp(int(FIXED_EPOCH), timezone.utc)
        date = stamp.strftime("%b") + f" {stamp.day:2d} {stamp.year:04d}"
        require(row["compile_time_enabled"] and row["compile_time"] == stamp.strftime("%H:%M:%S") and
                row["compile_date"] == date, "fixed epoch not honored")


def compare(a, b, *, cross_path=False, mapped=False):
    validate(a, cross_path=cross_path, mapped=mapped)
    validate(b, cross_path=cross_path, mapped=mapped)
    require((a["attempt"], b["attempt"]) == (1, 2), "attempt order")
    context = CONTEXT
    if cross_path:
        context = tuple(key for key in CONTEXT if key not in ("work_path", "compile_commands_sha256"))
        require(a["compile_commands_sha256"] != b["compile_commands_sha256"],
                "compiler-visible path difference missing")
        require(a["path_normalized_command_sha256"] == b["path_normalized_command_sha256"],
                "path-normalized command mismatch")
        if mapped:
            require(a["debug_mapping_commands"] == b["debug_mapping_commands"], "debug mapping count mismatch")
    require(all(a[key] == b[key] for key in context), "build context mismatch")
    equal = {key: a[key] == b[key] for key in DIGESTS}
    sizes_equal = all(a[key] == b[key] for key in
                      ("elf_bytes", "image_bytes", "file_backed_bytes", "units", "segments"))
    if equal["elf_sha256"]:
        require(equal["appdesc_sha256"] and a["elf_bytes"] == b["elf_bytes"] and
                a["file_backed_bytes"] == b["file_backed_bytes"], "contradictory ELF evidence")
    if equal["image_sha256"]:
        require(equal["elf_sha256"] and a["image_bytes"] == b["image_bytes"] and
                a["segments"] == b["segments"], "contradictory image evidence")
    if equal["appdesc_sha256"]:
        require((a["compile_date"], a["compile_time"]) == (b["compile_date"], b["compile_time"]),
                "contradictory descriptor evidence")
    payload_comparison = None
    if cross_path:
        payload_comparison = compare_payload(a["elf_payload"], b["elf_payload"])
        if equal["elf_sha256"]:
            require(a["elf_payload"] == b["elf_payload"], "contradictory ELF payload evidence")
    # A difference is an observed experiment result, not a reproducibility pass.
    # Descriptor inequality localizes one difference; it is not exclusive causality.
    return {"scope": CROSS_SCOPE if cross_path else SCOPE, "context_matched": True, "attempts": [a, b],
            "cross_path_experiment": cross_path,
            "debug_mapping_experiment": mapped,
            "elf_payload_comparison": payload_comparison,
            "fixed_epoch_experiment": a["source_date_epoch"] == FIXED_EPOCH,
            "digest_equal": equal, "sizes_equal": sizes_equal,
            "timestamp_equal": (a["compile_date"], a["compile_time"]) ==
                               (b["compile_date"], b["compile_time"]),
            "status": "MATCHED_ELF_AND_BIN" if equal["elf_sha256"] and
                      equal["image_sha256"] and sizes_equal else "DIFFERENCES_OBSERVED",
            "product_reproducibility_verified": False, "runtime_measured": False,
            "physical_operation_authorized": False, "artifacts_retained": False}


def require_fixed_match(result, expected_commit):
    # A green acceptance job must not merely have observed differences.
    require(result["scope"] == SCOPE, "same-path acceptance scope")
    require(type(expected_commit) is str and
            re.fullmatch(r"[0-9a-f]{40}", expected_commit) is not None,
            "expected checkout identity")
    require(all(row["source_commit"] == expected_commit for row in result["attempts"]),
            "checkout receipt mismatch")
    require(result["fixed_epoch_experiment"] is True, "fixed epoch required")
    require(result["status"] == "MATCHED_ELF_AND_BIN" and
            result["context_matched"] is True and result["sizes_equal"] is True and
            result["timestamp_equal"] is True and
            all(result["digest_equal"][key] is True for key in DIGESTS),
            "fixed-epoch reproducibility mismatch")


def require_mapped_match(result, expected_commit):
    # This is acceptance for the exact bounded mapped profile, not the
    # canonical product configuration or a claim of independent builds.
    require(type(expected_commit) is str and
            re.fullmatch(r"[0-9a-f]{40}", expected_commit) is not None,
            "expected checkout identity")
    require(result["scope"] == CROSS_SCOPE and result["cross_path_experiment"] is True and
            result["debug_mapping_experiment"] is True and result["fixed_epoch_experiment"] is True,
            "mapped cross-path acceptance scope")
    attempts = result["attempts"]
    require(len(attempts) == 2 and
            [row["work_path"] for row in attempts] == ["/work", "/work-alt"] and
            all(row["source_commit"] == expected_commit for row in attempts),
            "mapped checkout or path mismatch")
    require(all(row["debug_mapping_commands"] == 515 and
                row["dummy_source_empty_verified"] is True for row in attempts),
            "mapped command inventory mismatch")
    require(result["status"] == "MATCHED_ELF_AND_BIN" and
            result["context_matched"] is True and result["sizes_equal"] is True and
            result["timestamp_equal"] is True and
            all(result["digest_equal"][key] is True for key in DIGESTS),
            "mapped reproducibility mismatch")
    payload = result["elf_payload_comparison"]
    require(payload["load_geometry_equal"] is True and payload["load_payload_hashes_equal"] is True and
            all(payload[key] == [] for key in ("allocated_section_differences",
                "debug_section_differences", "other_section_differences")),
            "mapped ELF payload mismatch")


def read_attempt(path):
    rows = [json.loads(line[len(PREFIX):]) for line in Path(path).read_text().splitlines()
            if line.startswith(PREFIX)]
    require(len(rows) == 1, "attempt receipt inventory")
    return rows[0]


def collect(attempt, commit, *, cross_path=False, mapped=False, measure_bootloader=False):
    require(not measure_bootloader or (not cross_path and not mapped and
            os.environ.get("SOURCE_DATE_EPOCH") == FIXED_EPOCH), "bootloader experiment scope")
    import full_link as f
    alternate = cross_path and attempt == 2
    require(f.WORK == Path("/work-alt" if alternate else "/work") and not (f.c.MOCK / "build").exists() and
            not (f.c.MOCK / "sdkconfig").exists(), "not a clean disposable input")
    sdk = Path(os.environ["IDF_PATH"]).resolve()
    for path, blob in {
        "Kconfig": "0ccdeb5cc6ef0aa9b844268467acb4d2de4a9cd3",
        "components/esp_app_format/Kconfig.projbuild": "635a49784ef05ebcaf5989d5df85346980ca813b",
        "components/esp_app_format/esp_app_desc.c": "4b53fdc702aeca279e3b5a905db636bc163309eb",
        "components/esp_app_format/include/esp_app_desc.h": "675ab781169241b4408e004cf139dbd7bd969744",
    }.items():
        require(f.c.run("git", "-C", str(sdk), "hash-object", str(sdk/path)).strip() == blob,
                "SDK description source drift")
    require(not mapped or cross_path, "mapping requires cross-path experiment")
    require(os.environ.get("EXTRA_CPPFLAGS", "") == (debug_map_flag(str(f.WORK)) if mapped else ""),
            "unexpected extra compiler flags")
    initial = inventory_digest(f.inventory())
    if mapped:
        require(f.c.run("git", "-C", str(sdk), "hash-object",
                        str(sdk / "tools/cmake/project.cmake")).strip() ==
                "3be09b24d6edafa5d17808430a34f08037dfe591", "SDK dummy target source drift")
        cmake = f.c.MOCK / "CMakeLists.txt"
        before = f.inventory()
        cmake.write_text(mapped_executable_cmake(cmake.read_text()))
        after = f.inventory()
        require(set(before) == set(after) and
                {k for k in before if before[k] != after[k]} == {"target_mock/CMakeLists.txt"},
                "unexpected dummy target preparation changes")
    full, packed = f.main(alternate_root=alternate, measure_bootloader=measure_bootloader)
    build = f.c.MOCK / "build"
    elf = (build / "thm_target_mock.elf").read_bytes()
    config = (f.c.MOCK / "sdkconfig").read_text().splitlines()
    sections = [x for x in full["resources"]["sections"] if x["name"] == ".flash.appdesc"]
    require(len(sections) == 1 and sections[0]["bytes"] == 256, "app descriptor inventory")
    desc = f.c.retained_bytes(elf, full["resources"]["load_segments"],
                              int(sections[0]["address"], 16), 256)
    require(len(desc) == 256 and desc[:4] == bytes.fromhex("3254cdab"), "app descriptor magic")
    def field(offset):
        return desc[offset:offset+16].split(b"\0", 1)[0].decode("ascii")
    require(digest(elf) == full["elf_sha256"] == packed["elf_sha256"] and
            not (build/"thm_target_mock.bin").exists() and not (build/".bin_timestamp").exists(),
            "packing identity or cleanup")
    row = {"scope": CROSS_SCOPE if cross_path else SCOPE, "attempt": attempt, "source_commit": commit,
           "initial_sources_sha256": initial, "prepared_sources_sha256": inventory_digest(f.inventory()),
           "sdk_commit": SDK, "sdk_image": IMAGE, "config_sha256": full["sdkconfig_sha256"],
           "compile_commands_sha256": full["normalized_command_sha256"],
           "compiler_sha256": digest(f.c.run("riscv32-esp-elf-g++", "--version").encode()),
           "work_path": str(f.WORK), "timezone": os.environ.get("TZ"), "locale": os.environ.get("LC_ALL"),
           "source_date_epoch": os.environ.get("SOURCE_DATE_EPOCH"),
           "compile_time_enabled": "CONFIG_APP_COMPILE_TIME_DATE=y" in config,
           "reproducible_config_enabled": "CONFIG_APP_REPRODUCIBLE_BUILD=y" in config,
           "compile_time": field(80), "compile_date": field(96), "appdesc_sha256": digest(desc),
           "elf_sha256": full["elf_sha256"], "map_sha256": full["map_sha256"],
           "image_sha256": packed["image_sha256"], "elf_bytes": len(elf),
           "image_bytes": packed["image_bytes"],
           "file_backed_bytes": full["resources"]["allocated_file_backed_section_bytes"],
           "units": full["first_party_units"], "segments": packed["segments"],
           "embedded_elf_sha256_verified": packed["embedded_elf_sha256_verified"],
           "appended_hash_verified": packed["appended_hash_verified"],
           "artifacts_retained": False, "physical_operation_authorized": False}
    if cross_path:
        row["path_normalized_command_sha256"] = full["path_normalized_command_sha256"]
        from measure_elf import parse
        row["elf_payload"] = elf_payload_evidence(elf, parse)
        row["debug_mapping_enabled"] = mapped
        if mapped:
            commands = json.loads((build / "compile_commands.json").read_text())
            audit_dummy_source(build, commands)
            row["debug_mapping_flag"] = debug_map_flag(str(f.WORK))
            row["dummy_source_empty_verified"] = True
            row["debug_mapping_commands"] = audit_debug_mapping(commands, str(f.WORK))
            require(row["debug_mapping_commands"] == full["compile_commands"], "debug mapping inventory drift")
    validate(row, cross_path=cross_path, mapped=mapped)
    print(PREFIX + json.dumps(row, sort_keys=True), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="mode", required=True)
    p = sub.add_parser("collect")
    p.add_argument("attempt", type=int, choices=(1, 2))
    p.add_argument("commit")
    p.add_argument("--cross-path", action="store_true")
    p.add_argument("--map-debug-paths", action="store_true")
    p.add_argument("--measure-bootloader", action="store_true")
    p = sub.add_parser("compare")
    p.add_argument("first")
    p.add_argument("second")
    acceptance = p.add_mutually_exclusive_group()
    acceptance.add_argument("--require-fixed-match", metavar="COMMIT")
    acceptance.add_argument("--require-mapped-match", metavar="COMMIT")
    p.add_argument("--expect-commit", metavar="COMMIT")
    p.add_argument("--cross-path", action="store_true")
    p.add_argument("--map-debug-paths", action="store_true")
    args = parser.parse_args()
    if args.mode == "collect":
        collect(args.attempt, args.commit, cross_path=args.cross_path, mapped=args.map_debug_paths,
                measure_bootloader=args.measure_bootloader)
    else:
        require(Path(args.first).resolve() != Path(args.second).resolve(), "same receipt path")
        result = compare(read_attempt(args.first), read_attempt(args.second),
                         cross_path=args.cross_path, mapped=args.map_debug_paths)
        if args.expect_commit is not None:
            require(all(row["source_commit"] == args.expect_commit for row in result["attempts"]),
                    "checkout receipt mismatch")
        print("THERMION_FULL_REPRO_COMPARISON " + json.dumps(result, sort_keys=True), flush=True)
        if args.require_fixed_match is not None:
            require_fixed_match(result, args.require_fixed_match)
            print("THERMION_FULL_REPRO_FIXED_GATE_PASS", flush=True)
        if args.require_mapped_match is not None:
            require_mapped_match(result, args.require_mapped_match)
            print("THERMION_FULL_REPRO_MAPPED_GATE_PASS", flush=True)
