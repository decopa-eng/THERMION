"""Observed Ninja dependency records for bounded mock first-party objects.

These are transitive recorded input paths, not direct module dependency edges,
compiler execution attestation, or proof of product isolation.
"""
import hashlib
import json
from pathlib import Path
import re
import shlex


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def parse_deps(output, target):
    lines = output.splitlines()
    require(bool(lines), "empty dependency record")
    match = re.fullmatch(re.escape(target) + r": #deps ([0-9]+), deps mtime ([0-9]+) \(VALID\)", lines[0])
    require(match is not None, "missing or invalid Ninja dependency record: " + target)
    paths = [line[4:] for line in lines[1:] if line]
    require(all(not line or line.startswith("    ") for line in lines[1:]) and
            len(paths) == int(match[1]) and len(paths) == len(set(paths)) and
            all(p and not p.isspace() for p in paths), "dependency path inventory")
    return paths


def project_inputs(paths, work, build, source):
    resolved = [(build / p).resolve() for p in paths]
    require(source in resolved and len(resolved) == len(set(resolved)), "dependency source identity")
    inputs = sorted(str(p.relative_to(work)) for p in resolved
                    if p.is_relative_to(work) and not p.is_relative_to(build))
    require(str(source.relative_to(work)) in inputs, "project source outside inventory")
    return inputs


def capture(work, build, expected, link, run):
    require(str(work) in ("/work", "/work-alt") and build == work / "target_mock/build",
            "not disposable dependency inventory")
    def identity():
        for filename, key in (("thm_target_mock.elf", "elf_sha256"),
                              ("thm_target_mock.map", "map_sha256")):
            require(hashlib.sha256((build / filename).read_bytes()).hexdigest() == link[key],
                    "dependency link identity")
    identity()
    rows = json.loads((build / "compile_commands.json").read_text())
    seen, records = set(), {}
    for row in rows:
        cwd = Path(row["directory"])
        source = (cwd / row["file"]).resolve()
        if source not in expected:
            continue
        args = row.get("arguments") or shlex.split(row["command"])
        indices = [i for i, arg in enumerate(args) if arg == "-o"]
        require(len(indices) == 1 and indices[0]+1 < len(args), "dependency object output")
        obj = (cwd / args[indices[0]+1]).resolve()
        require(obj.is_relative_to(build) and obj.is_file() and obj.suffix == ".obj" and
                obj not in seen, "dependency object identity")
        seen.add(obj)
        target = str(obj.relative_to(build))
        name = str(source.relative_to(work))
        require(name not in records, "duplicate dependency source")
        paths = parse_deps(run("ninja", "-C", str(build), "-t", "deps", target), target)
        inputs = project_inputs(paths, work, build, source)
        require(all((work / p).is_file() for p in inputs), "missing recorded project input")
        records[name] = {"project_inputs": inputs, "total_recorded_inputs": len(paths)}
    require(set(records) == {str(p.relative_to(work)) for p in expected} and
            len(records) == link["first_party_units"], "dependency source inventory")
    identity()
    return {"units": len(records), "records": records, "elf_sha256": link["elf_sha256"],
            "map_sha256": link["map_sha256"], "sdkconfig_sha256": link["sdkconfig_sha256"]}


def compare(base, full, extension):
    a, b = base["records"], full["records"]
    require(base["units"] == len(a) == 41 and full["units"] == len(b) == 57 and
            len(extension) == 16 and set(a) <= set(b) and set(b)-set(a) == set(extension) and
            "target_mock/main/entry.cpp" in a, "matched dependency inventory")
    require(base["sdkconfig_sha256"] == full["sdkconfig_sha256"], "dependency configuration mismatch")
    changed = sorted(name for name in a if a[name]["project_inputs"] != b[name]["project_inputs"])
    return {"scope": "NINJA_RECORDED_TRANSITIVE_PROJECT_INPUTS_ONLY",
            "baseline": base, "full": full, "shared_project_input_sets_changed": changed,
            "shared_nonentry_project_inputs_equal": all(name == "target_mock/main/entry.cpp" for name in changed),
            "direct_module_edges_verified": False, "actual_execution_attested": False,
            "product_isolation_verified": False, "physical_operation_authorized": False}
