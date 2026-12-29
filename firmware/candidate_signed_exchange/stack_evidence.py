"""GCC per-function stack frame evidence; not a call-chain or runtime bound."""
from pathlib import Path
import re
import struct


def object_path(command, args, build):
    directory = Path(command["directory"]).resolve()
    outputs = [args[i+1] for i, arg in enumerate(args[:-1]) if arg == "-o"]
    if len(outputs) != 1:
        raise ValueError("expected one compiler output")
    obj = (directory / outputs[0]).resolve()
    if not obj.is_relative_to(build) or not obj.is_file():
        raise ValueError(f"invalid compiler output: {obj}")
    return obj


def parse_stack_usage(content, required_functions=(), optional_functions=()):
    frames = []
    for line in content.splitlines():
        if not line.strip():
            continue
        fields = line.rsplit("\t", 2)
        if len(fields) != 3:
            raise ValueError(f"malformed stack record: {line}")
        location, count, kind = fields
        if not location or not re.fullmatch(r"[0-9]+", count):
            raise ValueError(f"invalid stack record: {line}")
        if kind not in {"static", "dynamic", "dynamic,bounded"}:
            raise ValueError(f"unknown stack classification: {kind}")
        frames.append({"function": location, "bytes": int(count), "kind": kind})
    if not frames:
        raise ValueError("empty stack report")
    frames.sort(key=lambda f: (-f["bytes"], f["function"], f["kind"]))
    summary = {"functions": len(frames),
               "dynamic_unbounded": sum(f["kind"] == "dynamic" for f in frames),
               "dynamic_bounded": sum(f["kind"] == "dynamic,bounded" for f in frames),
               "largest_frames": frames[:5]}
    # GCC can emit multiple records for clones/templates/lambdas. Preserve
    # every match, including records outside the top five. Absence of an
    # optional match is not a zero-byte frame or proof of inlining.
    if required_functions or optional_functions:
        names = (*required_functions, *optional_functions)
        if any(not name for name in names) or len(set(names)) != len(names):
            raise ValueError("invalid function selectors")
        matched = {name: [f for f in frames if name in f["function"]]
                   for name in names}
        for name in required_functions:
            if not matched[name]:
                raise ValueError(f"missing required stack record: {name}")
        summary["matched_function_records"] = matched
    return summary


def stack_for_command(command, args, build, required_functions=(), optional_functions=()):
    if "-fstack-usage" not in args:
        raise ValueError("missing stack compiler instrumentation")
    obj = object_path(command, args, build)
    report = obj.with_suffix(".su")
    if not report.is_file():
        raise ValueError(f"missing stack evidence: {report}")
    return parse_stack_usage(report.read_text(encoding="utf-8"), required_functions, optional_functions)


RESOURCE_SECTIONS = (".flash.text", ".flash.rodata", ".dram0.data", ".dram0.bss", ".iram0.text")


def nonnegative_int(value):
    if type(value) is not int or value < 0:
        raise ValueError("invalid resource count")
    return value


def compare_resources(baseline, sections, units, component_tree_sha256):
    """Compare exact compiler evidence; added/removed units are not zero-byte units."""
    if (baseline["schema_version"] != 1
            or baseline["scope"] != "ISOLATED_FIRST_PARTY_COMPILER_EVIDENCE"
            or baseline["component_tree_sha256"] != component_tree_sha256):
        raise ValueError("incompatible resource baseline")
    previous = baseline["units"]
    if not previous or not units:
        raise ValueError("empty resource inventory")
    section_delta = {k: nonnegative_int(sections[k]) -
                     nonnegative_int(baseline["section_bytes"][k])
                     for k in RESOURCE_SECTIONS}
    common = {}
    for name in sorted(previous.keys() & units.keys()):
        before, after = previous[name], units[name]
        old_max = nonnegative_int(before["max_frame_bytes"])
        new_max = nonnegative_int(after["largest_frames"][0]["bytes"])
        common[name] = {
            "before_max_frame_bytes": old_max,
            "after_max_frame_bytes": new_max,
            "delta_max_frame_bytes": new_max-old_max,
            "before_largest_function": before["largest_function"],
            "after_largest_function": after["largest_frames"][0]["function"],
            "delta_dynamic_unbounded": nonnegative_int(after["dynamic_unbounded"]) -
                                       nonnegative_int(before["dynamic_unbounded"]),
            "delta_dynamic_bounded": nonnegative_int(after["dynamic_bounded"]) -
                                     nonnegative_int(before["dynamic_bounded"]),
            "delta_functions": nonnegative_int(after["functions"]) -
                               nonnegative_int(before["functions"]),
        }
    return {"scope": "ISOLATED_ELF_AND_PER_UNIT_GCC_FRAME_COMPARISON",
            "baseline_revision": baseline["revision"],
            "baseline_commit": baseline["commit"],
            "baseline_job_id": baseline["job_id"],
            "section_delta_bytes": section_delta,
            "static_dram_delta_bytes": section_delta[".dram0.data"] + section_delta[".dram0.bss"],
            "flash_text_rodata_delta_bytes": section_delta[".flash.text"] + section_delta[".flash.rodata"],
            "common_units": common,
            "added_units": sorted(units.keys() - previous.keys()),
            "removed_units": sorted(previous.keys() - units.keys()),
            "runtime_executed": False, "call_chain_bound": False}


def verify_resource_environment(baseline, actual):
    """Require the known historical environment fields, not assumed equality."""
    keys = ("sdk_commit", "compiler_version", "toolchain_release",
            "target", "libc", "optimization")
    for key in keys:
        if not baseline.get(key) or baseline[key] != actual.get(key):
            raise ValueError(f"incompatible resource environment: {key}")
    return {key: actual[key] for key in keys}


def parse_layout_evidence(raw):
    """Fixed 11-word little-endian ESP32-C3 object-section ABI, no runtime."""
    if len(raw) != 44:
        raise ValueError("invalid layout evidence length")
    magic, version, client, old_client, ingress, old_ingress, server, compact, old_server, provision, old_provision = struct.unpack("<11I", raw)
    if magic != 0x54484d31 or version != 1:
        raise ValueError("invalid layout evidence header")
    rows = {
        "client": (client, old_client, 8),
        "signed_ingress": (ingress, old_ingress, 256),
        "signed_server": (server, old_server, 256),
        "signed_server_vs_compact": (server, compact, 128),
        "provision_owner": (provision, old_provision, 40),
    }
    for name, (current, previous, minimum) in rows.items():
        if not 0 < current < previous <= 65536 or previous-current < minimum:
            raise ValueError(f"invalid layout savings: {name}")
    return {"scope": "TARGET_COMPILER_SIZEOF_RECONSTRUCTED_PRIOR_LAYOUTS",
            "objects": {name: {"current_bytes": current, "previous_bytes": previous,
                               "saved_bytes": previous-current}
                        for name, (current, previous, _) in rows.items()},
            "runtime_executed": False, "additive": False}


def resource_regression_report(baseline, sections, units, component_tree_sha256, environment):
    """Report growth from the measured recent baseline; reject unbounded frames.

    Growth is evidence for review, not an arbitrary release budget. New
    units remain visible and are subject to the same bounded-frame rule.
    """
    verify_resource_environment(baseline, environment)
    comparison = compare_resources(baseline, sections, units, component_tree_sha256)
    unbounded = {name: nonnegative_int(unit["dynamic_unbounded"])
                 for name, unit in units.items() if unit["dynamic_unbounded"] != 0}
    if unbounded:
        raise ValueError(f"unbounded first-party dynamic stack frames: {unbounded}")
    comparison["growth"] = {
        "sections": {name: value for name, value in comparison["section_delta_bytes"].items()
                     if value > 0},
        "unit_max_frames": {name: row["delta_max_frame_bytes"]
                            for name, row in comparison["common_units"].items()
                            if row["delta_max_frame_bytes"] > 0},
        "bounded_dynamic_frame_count": {
            name: row["delta_dynamic_bounded"]
            for name, row in comparison["common_units"].items()
            if row["delta_dynamic_bounded"] > 0},
    }
    comparison["first_party_dynamic_unbounded"] = 0
    comparison["growth_requires_review"] = bool(
        any(comparison["growth"].values()) or comparison["added_units"] or
        comparison["removed_units"])
    return comparison
