"""Compare two independently clean, same-path selected C3 builds; no deployment."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
IMAGE = "espressif/idf@sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91"
EPOCH = "1798156800"  # Fixed test input, not a release or build date.
PROJECT = Path("firmware/candidate_signed_exchange")
OUTPUTS = {
    "app": "thm_selected_runtime.bin",
    "elf": "thm_selected_runtime.elf",
    "manifest": "selected-quarantine-manifest.json",
    "inventory": "selected-dependency-inventory.json",
    "spdx": "selected-build-inputs.spdx.json",
    "notices": "selected-observed-license-notices.json",
    "zip": "selected-quarantine-evidence.zip",
    "map": "thm_selected_runtime.map",
    "partition_table": "partition_table/partition-table.bin",
    "compile_commands": "compile_commands.json",
}
MARKER = "THERMION_SELECTED_CLEAN_REPRODUCIBILITY "


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def evidence(path):
    require(path.is_file() and not path.is_symlink(), "missing/nonregular input " + str(path))
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        while data := stream.read(1024 * 1024):
            digest.update(data)
            size += len(data)
    return {"bytes": size, "sha256": digest.hexdigest()}


def source_tree(root):
    rows = {}
    for directory in ("firmware", "tools"):
        for path in sorted((root / directory).rglob("*")):
            require(not path.is_symlink(), "symlink in staged inputs " + str(path))
            if not path.is_dir():
                rows[path.relative_to(root).as_posix()] = evidence(path)
    require(rows, "empty staged inputs")
    return {"files": len(rows), "sha256": hashlib.sha256(
        json.dumps(rows, sort_keys=True, separators=(",", ":")).encode()).hexdigest()}


def start(root, attempt, source):
    project = root / PROJECT
    require(root == Path("/work") and Path.cwd() == project, "unexpected container path")
    require(attempt in (1, 2) and re.fullmatch(r"[0-9a-f]{40}", source) and source != "0"*40,
            "invalid attempt/source")
    require(not any((project / name).exists() or (project / name).is_symlink()
                    for name in ("build", "sdkconfig", "sdkconfig.old")),
            "selected build must begin without generated build/config")
    require(not (root / "firmware/web_ui/generated").exists(), "unexpected generated web input")
    require(os.environ.get("SOURCE_DATE_EPOCH") == EPOCH and
            os.environ.get("TZ") == "UTC" and os.environ.get("LC_ALL") == "C.UTF-8" and
            os.environ.get("THERMION_SDK_IMAGE") == IMAGE and
            os.environ.get("THERMION_SOURCE_COMMIT") == source, "unpinned build context")
    sdk = Path(os.environ["IDF_PATH"]).resolve()
    require(subprocess.check_output(["git", "-C", str(sdk), "rev-parse", "HEAD"],
                                    text=True).strip() == SDK, "SDK identity")
    compiler = shutil.which("riscv32-esp-elf-g++")
    require(compiler is not None, "missing compiler")
    row = {"attempt": attempt, "source_commit": source, "sdk_commit": SDK, "sdk_image": IMAGE,
           "source_date_epoch": EPOCH, "timezone": "UTC", "locale": "C.UTF-8",
           "work_path": str(project), "clean_build": True,
           "staged_inputs": source_tree(root), "compiler": evidence(Path(compiler).resolve()),
           "dependency_lock": evidence(project / "dependencies.lock")}
    with (root / "selected-repro-start.json").open("x") as f:
        json.dump(row, f, sort_keys=True)


def snapshot(root):
    project = root / PROJECT
    row = json.loads((root / "selected-repro-start.json").read_text())
    config = (project / "sdkconfig").read_text().splitlines()
    require("CONFIG_APP_REPRODUCIBLE_BUILD=y" in config and
            "CONFIG_APP_COMPILE_TIME_DATE=y" not in config, "SDK reproducible configuration absent")
    require(evidence(project / "dependencies.lock") == row["dependency_lock"],
            "dependency lock changed")
    row["sdkconfig"] = evidence(project / "sdkconfig")
    row["reproducible_config_enabled"] = True
    row["compile_time_enabled"] = False
    row["outputs"] = {name: evidence(project / "build" / relative)
                      for name, relative in OUTPUTS.items()}
    with (root / "selected-repro-result.json").open("x") as f:
        json.dump(row, f, sort_keys=True)


def compare(first, second, source):
    require(first.resolve() != second.resolve(), "same build directory")
    require(re.fullmatch(r"[0-9a-f]{40}", source) and source != "0"*40, "invalid source")
    rows = [json.loads((d / "selected-repro-result.json").read_text()) for d in (first, second)]
    for index, row in enumerate(rows, 1):
        require(row["attempt"] == index and row["source_commit"] == source and
                row["sdk_commit"] == SDK and row["sdk_image"] == IMAGE and
                row["source_date_epoch"] == EPOCH and row["timezone"] == "UTC" and
                row["locale"] == "C.UTF-8" and row["work_path"] == "/work/" + PROJECT.as_posix() and
                row["clean_build"] is True and row["reproducible_config_enabled"] is True and
                row["compile_time_enabled"] is False, "invalid comparison context")
        require(row["outputs"] == {name: evidence((first, second)[index-1] / PROJECT /
                                                   "build" / relative)
                                   for name, relative in OUTPUTS.items()},
                "output changed after snapshot")
        require(row["sdkconfig"] == evidence((first, second)[index-1] / PROJECT / "sdkconfig"),
                "config changed after snapshot")
    a, b = rows
    differing_context = sorted(k for k in (a.keys() | b.keys()) - {"attempt", "outputs"}
                               if a.get(k) != b.get(k))
    def equal(relative):
        with (first / PROJECT / "build" / relative).open("rb") as one, (
                second / PROJECT / "build" / relative).open("rb") as two:
            while True:
                x, y = one.read(1024*1024), two.read(1024*1024)
                if x != y:
                    return False
                if not x:
                    return True
    matches = {name: equal(relative) and a["outputs"][name] == b["outputs"][name]
               for name, relative in OUTPUTS.items()}
    result = {"scope": "TWO_CLEAN_OFFLINE_SELECTED_C3_BUILDS_SAME_CONTAINER_PATH_ONLY",
              "source_commit": source, "attempts": rows, "byte_identical": matches,
              "all_outputs_equal": all(matches.values()), "differing_context": differing_context, "physical_operation_authorized": False,
              "artifact_uploaded": False, "runtime_executed": False, "release_authorized": False}
    print(MARKER + json.dumps(result, sort_keys=True), flush=True)
    require(not differing_context, "build input context differs: " + ", ".join(differing_context))
    require(result["all_outputs_equal"], "clean selected outputs diverged: " +
            ", ".join(name for name, match in matches.items() if not match))
    return result


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "start":
        start(Path("/work"), int(sys.argv[2]), sys.argv[3])
    elif sys.argv[1:] == ["snapshot"]:
        snapshot(Path("/work"))
    elif len(sys.argv) == 5 and sys.argv[1] == "compare":
        compare(Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4])
    else:
        raise SystemExit("usage: start ATTEMPT SOURCE | snapshot | compare FIRST SECOND SOURCE")
