"""GCC per-function stack frame evidence; not a call-chain or runtime bound."""
from pathlib import Path
import re


def object_path(command, args, build):
    directory = Path(command["directory"]).resolve()
    outputs = [args[i+1] for i, arg in enumerate(args[:-1]) if arg == "-o"]
    if len(outputs) != 1:
        raise ValueError("expected one compiler output")
    obj = (directory / outputs[0]).resolve()
    if not obj.is_relative_to(build) or not obj.is_file():
        raise ValueError(f"invalid compiler output: {obj}")
    return obj


def parse_stack_usage(content):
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
    return {"functions": len(frames),
            "dynamic_unbounded": sum(f["kind"] == "dynamic" for f in frames),
            "dynamic_bounded": sum(f["kind"] == "dynamic,bounded" for f in frames),
            "largest_frames": frames[:5]}


def stack_for_command(command, args, build):
    if "-fstack-usage" not in args:
        raise ValueError("missing stack compiler instrumentation")
    obj = object_path(command, args, build)
    report = obj.with_suffix(".su")
    if not report.is_file():
        raise ValueError(f"missing stack evidence: {report}")
    return parse_stack_usage(report.read_text(encoding="utf-8"))
