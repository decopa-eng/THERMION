"""First-party relocatable object inventory; not linked-byte attribution or peak RAM."""
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shlex
import symbol_inventory
import map_cross_reference
import archive_member_inventory

METRICS = ("text", "data", "bss")
ENTRY = "target_mock/main/entry.cpp"


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def parse_size(output):
    lines = [line.strip() for line in output.splitlines() if line.strip()]
    require(len(lines) == 2 and lines[0].split() == ["text", "data", "bss", "dec", "hex", "filename"],
            "object size output inventory")
    parts = lines[1].split(maxsplit=5)
    require(len(parts) == 6 and all(re.fullmatch(r"[0-9]+", x) for x in parts[:4]) and
            re.fullmatch(r"[0-9a-fA-F]+", parts[4]) is not None, "object size fields")
    values = list(map(int, parts[:4]))
    require(sum(values[:3]) == values[3] == int(parts[4], 16), "object size arithmetic")
    return dict(zip(METRICS, values[:3]))


def owner(source):
    parts = PurePosixPath(source).parts
    require(len(parts) >= 2 and not source.startswith("/") and ".." not in parts and
            source.endswith(".cpp"), "first-party source path")
    return "/".join(parts[:3]) if len(parts) >= 4 and parts[1] == "components" else parts[0]


def summarize(records, expected):
    require(set(records) == set(expected) and bool(records), "first-party object inventory")
    groups = {}
    for source, row in records.items():
        require(all(type(row[k]) is int and row[k] >= 0 for k in (*METRICS, "maximum_frame_bytes")),
                "object metric type")
        require(re.fullmatch(r"[0-9a-f]{64}", row["object_sha256"]) is not None, "object digest")
        key = owner(source)
        group = groups.setdefault(key, dict(units=0, text=0, data=0, bss=0, maximum_frame_bytes=0))
        group["units"] += 1
        for k in METRICS:
            group[k] += row[k]
        group["maximum_frame_bytes"] = max(group["maximum_frame_bytes"], row["maximum_frame_bytes"])
    ranking = {}
    for key in (*METRICS, "maximum_frame_bytes"):
        ranking[key] = [{"source": name, "bytes": row[key]} for name, row in
                        sorted(records.items(), key=lambda x: (-x[1][key], x[0]))[:10]]
    return {"units": len(records), "objects": records, "source_groups": groups,
            "largest_objects": ranking,
            "totals": {k: sum(row[k] for row in records.values()) for k in METRICS},
            "maximum_single_frame_bytes": max(row["maximum_frame_bytes"] for row in records.values())}


def capture(work, build, expected, link, run):
    require(str(work) in ("/work", "/work-alt") and build == work/"target_mock/build",
            "not a disposable object inventory")
    elf, mapfile = build/"thm_target_mock.elf", build/"thm_target_mock.map"
    def linked_identity():
        require(digest(elf.read_bytes()) == link["elf_sha256"] and
                digest(mapfile.read_bytes()) == link["map_sha256"], "object inventory link identity")
    linked_identity()
    rows = json.loads((build/"compile_commands.json").read_text())
    names = {str(source.relative_to(work)) for source in expected}
    frames = link["all_first_party_frames"]
    require(set(frames) == names and len(names) == link["first_party_units"], "frame/source inventory")
    records, seen, symbol_rows = {}, set(), {}
    for row in rows:
        cwd = Path(row["directory"])
        source = (cwd/row["file"]).resolve()
        if source not in expected:
            continue
        name = str(source.relative_to(work))
        args = row.get("arguments") or shlex.split(row["command"])
        indices = [i for i, arg in enumerate(args) if arg == "-o"]
        require(len(indices) == 1 and indices[0]+1 < len(args), "object output option")
        obj = (cwd/args[indices[0]+1]).resolve()
        require(obj.is_relative_to(build) and obj.is_file() and
                obj.suffix == ".obj" and obj not in seen and name not in records,
                "object output identity")
        seen.add(obj)
        before = digest(obj.read_bytes())
        sizes = parse_size(run("riscv32-esp-elf-size", "-B", str(obj)))
        symbols = symbol_inventory.parse_nm(run("riscv32-esp-elf-nm", "-P", "-g", str(obj)))
        symbol_rows[name] = {"symbols": symbols, "object_sha256": before}
        require(digest(obj.read_bytes()) == before, "object changed during measurement")
        records[name] = {**sizes, "object_sha256": before,
                         "maximum_frame_bytes": frames[name]["maximum_frame_bytes"]}
    linked_identity()
    observation = symbol_inventory.observe(symbol_rows, names)
    linked_names = symbol_inventory.observe_linked_names(
        observation, run("riscv32-esp-elf-nm", "-P", "-g", "--defined-only", str(elf)))
    map_names = map_cross_reference.observe(linked_names, mapfile.read_text(), str(work))
    archive_members = archive_member_inventory.capture(map_names, build)
    linked_identity()
    return {**summarize(records, names), "symbol_observation": observation,
            "map_cross_reference": map_names,
            "archive_member_observation": archive_members,
            "linked_symbol_names": linked_names,
            "elf_sha256": link["elf_sha256"],
            "map_sha256": link["map_sha256"], "sdkconfig_sha256": link["sdkconfig_sha256"]}


def compare(base, full, extension):
    a, b = base["objects"], full["objects"]
    require(base["units"] == len(a) == 41 and full["units"] == len(b) == 57 and
            len(extension) == 16 and set(a) <= set(b) and set(b)-set(a) == set(extension) and
            ENTRY in a, "matched object inventory")
    require(base["sdkconfig_sha256"] == full["sdkconfig_sha256"], "object configuration mismatch")
    for name in a:
        if name != ENTRY:
            require(all(a[name][k] == b[name][k] for k in (*METRICS, "maximum_frame_bytes")),
                    "shared object metric drift: " + name)
    return {"scope": "FIRST_PARTY_RELOCATABLE_OBJECTS_NOT_LINKED_CONTRIBUTION",
            "baseline": base, "full": full, "extension_units": sorted(extension),
            "entry_delta": {k: b[ENTRY][k]-a[ENTRY][k] for k in METRICS},
            "extension_object_totals": {k: sum(b[name][k] for name in extension) for k in METRICS},
            "shared_nonentry_metrics_verified": len(a)-1,
            "linked_contribution_measured": False, "peak_runtime_ram_measured": False,
            "cpu_cycles_measured": False, "product_image_measured": False,
            "physical_operation_authorized": False}
