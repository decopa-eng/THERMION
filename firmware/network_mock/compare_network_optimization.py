"""Matched host-only -Os/-O2 experiment, independent of canonical flags.

Fresh builds, identical sources and normalized actual compile commands apart
from exactly one optimization option. Report archive and whole test ELF
Berkeley sections, not retained firmware Flash or peak target RAM.
"""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

from audit_network_link import ARCHIVES, LINKS, archive_inventory
from collect_network_stack import collect

ROOT = pathlib.Path(__file__).resolve().parent
REPO = ROOT.parents[1]
OPT = re.compile(r"-O(?:[0-3sgz]|fast)?$")


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def run(*args):
    result = subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    if result.returncode:
        print(result.stdout)
        raise ValueError("command failed: " + str(args))
    require("warning:" not in result.stdout.lower(), "warning in " + str(args))
    return result.stdout


def source_inventory():
    paths = [p for p in ROOT.rglob("*") if p.suffix in {".cpp", ".hpp"}]
    paths += list((ROOT.parent / "host/components/thm_contracts/include").rglob("*.hpp"))
    paths.append(ROOT / "CMakeLists.txt")
    return {str(p.relative_to(REPO)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(paths)}


def commands(build, flag):
    db = json.loads((build / "compile_commands.json").read_text())
    result = {}
    for row in db:
        cwd = pathlib.Path(row["directory"]).resolve()
        require(cwd == build, "unexpected compile working directory")
        file = str((cwd / row["file"]).resolve().relative_to(ROOT))
        require(file not in result, "duplicate compile source")
        args = row.get("arguments") or shlex.split(row["command"])
        opts = [a for a in args if OPT.fullmatch(a)]
        require(opts == [flag], "optimization flags: " + str(opts))
        require("-g" in args and "-DNDEBUG" not in args and "-Werror" in args, "profile drift")
        require("-ffunction-sections" in args and "-fdata-sections" in args, "section policy drift")
        result[file] = [a.replace(str(build), "<BUILD>") if a != flag else "<OPT>" for a in args]
    require(len(result) == 16, "compile inventory")
    return result


def size_executable(path):
    rows = run("size", "-B", str(path)).splitlines()
    require(len(rows) == 2 and rows[0].split()[:3] == ["text", "data", "bss"], "size format")
    vals = rows[1].split()
    require(len(vals) >= 6 and all(x.isdecimal() for x in vals[:4]), "size values")
    text, data, bss, total = map(int, vals[:4])
    require(total == text + data + bss, "size arithmetic")
    return {"text": text, "data": data, "bss": bss}


def profile(build, flag):
    require(not build.exists(), "experiment build must be fresh")
    run("cmake", "-S", str(ROOT), "-B", str(build), "-G", "Ninja",
        "-DTHM_SANITIZERS=OFF", "-DCMAKE_BUILD_TYPE=Debug",
        "-DCMAKE_CXX_FLAGS_DEBUG=-g " + flag + " -ffunction-sections -fdata-sections",
        "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--gc-sections")
    run("cmake", "--build", str(build), "--verbose")
    run(sys.executable, str(ROOT / "audit_network_build.py"), str(build / "compile_commands.json"))
    run(sys.executable, str(ROOT / "audit_network_link.py"), str(build))
    output = run("ctest", "--test-dir", str(build), "--output-on-failure", "-V")
    require("100% tests passed, 0 tests failed out of 8" in output, "CTest inventory")
    checks = {}
    for name, passed, total in re.findall(r"THERMION_([A-Z_]+)_CHECKS (\d+)/(\d+)", output):
        require(name not in checks and passed == total, "test assertions")
        checks[name] = int(total)
    require(len(checks) == 8, "assertion inventory")
    objects = re.findall(r"THERMION_NETWORK_OBJECT_BYTES (\{[^\n]+\})", output)
    require(len(objects) == 1, "ABI inventory")
    _, _, archives = archive_inventory(build)
    require(set(archives) == set(ARCHIVES), "archive inventory")
    return commands(build, flag), {
        "archives": archives, "whole_test_executables": {name: size_executable(build / name) for name in sorted(LINKS)},
        "checks": checks, "ctest": 8, "object_bytes": json.loads(objects[0]),
        "compile_audit_negatives": 8, "link_audit_negatives": 6,
        "stack": collect(build, ROOT),
    }


def compare(left, right):
    require(left == right, "normalized actual compile commands differ")
    return hashlib.sha256(json.dumps(left, sort_keys=True).encode()).hexdigest()


def main():
    base = pathlib.Path(sys.argv[1]).resolve()
    before = source_inventory()
    os_cmd, os_result = profile(base / "os", "-Os")
    o2_cmd, o2_result = profile(base / "o2", "-O2")
    digest = compare(os_cmd, o2_cmd)
    require(before == source_inventory(), "source changed during comparison")
    require(os_result["checks"] == o2_result["checks"] and os_result["object_bytes"] == o2_result["object_bytes"], "behavior/ABI mismatch")
    # Negative comparison fixtures verify accidental option/source inventory drift.
    negatives = 0
    key = next(iter(os_cmd))
    for mode in range(3):
        bad = {k: list(v) for k, v in o2_cmd.items()}
        if mode == 0:
            bad[key].append("-DUNMATCHED")
        elif mode == 1:
            bad.pop(key)
        else:
            bad[key].append("-O0")
        try:
            compare(os_cmd, bad)
        except ValueError:
            negatives += 1
        else:
            raise ValueError("comparison negative accepted")
    print("THERMION_NETWORK_OPTIMIZATION " + json.dumps({
        "scope": "matched_host_gnu_debug_with_gc_sections_no_sanitizers",
        "compiler": run("g++", "--version").splitlines()[0],
        "normalized_command_sha256": digest,
        "source_inventory_sha256": hashlib.sha256(json.dumps(before, sort_keys=True).encode()).hexdigest(),
        "source_files": len(before), "translation_units": len(os_cmd),
        "negative_cases": negatives, "Os": os_result, "O2": o2_result,
    }, sort_keys=True))


if __name__ == "__main__":
    main()
