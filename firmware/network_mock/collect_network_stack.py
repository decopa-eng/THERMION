"""Replay actual optimized host owner compile commands for GCC .su evidence.

No changes to canonical or optimized link inputs. Each replay changes only
the object output path and adds -fstack-usage. Frame rows are not call-chain
or task-stack peak measurements; test harnesses are excluded.
"""
import hashlib
import json
import pathlib
import shlex
import subprocess


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def parse(content):
    rows = []
    for line in content.splitlines():
        if not line.strip():
            continue
        fields = line.split("\t")
        require(len(fields) == 3 and fields[0] and fields[1].isdecimal(),
                "invalid stack row: " + line)
        label, size, kind = fields
        require(kind in {"static", "dynamic", "dynamic,bounded"}, "unknown stack qualifier")
        rows.append({"function": label, "bytes": int(size), "qualifier": kind})
    require(rows, "empty stack report")
    return rows


def section_size(path):
    result = subprocess.check_output(["size", "-B", str(path)], text=True).splitlines()
    require(len(result) == 2, "unexpected object size format")
    fields = result[1].split()
    require(len(fields) >= 6 and all(x.isdecimal() for x in fields[:4]), "object size values")
    nums = list(map(int, fields[:4]))
    require(sum(nums[:3]) == nums[3], "object size arithmetic")
    return nums[:3]


def collect(build, root):
    build = pathlib.Path(build).resolve()
    root = pathlib.Path(root).resolve()
    out = build / "stack_replay"
    out.mkdir(exist_ok=False)
    reports = {}
    inventory = {}
    db = json.loads((build / "compile_commands.json").read_text())
    for row in db:
        cwd = pathlib.Path(row["directory"]).resolve()
        require(cwd == build, "unexpected working directory")
        source = (cwd / row["file"]).resolve().relative_to(root)
        if source.parts[0] != "components":
            continue
        require(len(source.parts) == 3 and source.suffix == ".cpp", "owner source shape")
        owner = source.parts[1]
        args = list(row.get("arguments") or shlex.split(row["command"]))
        require(args.count("-o") == 1 and args.count("-c") == 1 and "-fstack-usage" not in args,
                "unexpected replay command")
        require(not any(x in {"-MD", "-MMD", "-MF", "-MT", "-MQ", "-save-temps"} or x.startswith("@")
                        for x in args), "unreviewed side output option")
        i = args.index("-o") + 1
        require(i < len(args), "missing object output")
        original = (cwd / args[i]).resolve()
        require(original.is_relative_to(build) and original.is_file(), "original object missing")
        dest = out / (owner + "_" + source.stem + ".o")
        require(not dest.exists(), "duplicate replay object")
        args[i] = str(dest)
        args.append("-fstack-usage")
        result = subprocess.run(args, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        require(result.returncode == 0 and "warning:" not in result.stdout.lower(),
                "stack replay failed: " + result.stdout)
        require(section_size(original) == section_size(dest), "replayed object section size changed")
        su = dest.with_suffix(".su")
        require(su.is_file(), "missing stack report")
        content = su.read_text()
        # Stable function labels relative to fixture source root where possible.
        rows = parse(content.replace(str(root) + "/", ""))
        key = str(source)
        require(key not in inventory, "duplicate source report")
        inventory[key] = rows
        reports.setdefault(owner, []).extend(rows)
    require(len(inventory) == 8 and len(reports) == 7, "stack report inventory")
    # Reject malformed and empty records rather than silently dropping rows.
    negatives = 0
    for bad in ("", "f\t-1\tstatic", "f\t8\tunknown", "f\t8"):
        try:
            parse(bad)
        except ValueError:
            negatives += 1
        else:
            raise ValueError("stack negative accepted")
    summary = {}
    for owner, rows in sorted(reports.items()):
        summary[owner] = {
            "rows": len(rows),
            "unbounded_dynamic_rows": sum(r["qualifier"] == "dynamic" for r in rows),
            "bounded_dynamic_rows": sum(r["qualifier"] == "dynamic,bounded" for r in rows),
            "largest_frames": sorted(rows, key=lambda r: (-r["bytes"], r["function"]))[:3],
        }
    # Explicit focus rows supplement the top-three lists; a missing or
    # ambiguous function is a reporting failure, not a zero-byte estimate.
    focus_names = {
        "api_ingress": ("thm_api", "thm::validate_mock_ingress("),
        "http_copy": ("thm_http", "thm::MockHttpRequest::copy_response("),
        "mqtt_dispatch": ("thm_mqtt", "thm::MockMqtt::dispatch("),
        "mqtt_take_inbound": ("thm_mqtt", "thm::MockMqtt::take_inbound("),
        "websocket_take": ("thm_websocket", "thm::MockWebSocket::take("),
    }
    focus = {}
    for name, (owner, token) in focus_names.items():
        matches = [row for row in reports[owner] if token in row["function"]]
        require(len(matches) == 1, "missing or ambiguous focus row: " + name)
        focus[name] = matches[0]
    return {"scope": "compiler_per_function_host_frame_estimates_not_peak",
            "focus_frames": focus,
            "translation_units": len(inventory), "owners": summary,
            "rows": sum(len(r) for r in inventory.values()), "negative_cases": negatives,
            "section_size_matches": len(inventory),
            "inventory_sha256": hashlib.sha256(json.dumps(inventory, sort_keys=True).encode()).hexdigest()}
