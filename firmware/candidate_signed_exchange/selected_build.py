"""Guarded local selected C3 evidence production; no target execution or deployment."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import sys
import tarfile
import zipfile

from selected_reproducibility import EPOCH, IMAGE, SDK, PROJECT, compare, evidence, require
from selected_receipt import load_anchor, equal, verify_bound_notices
from selected_observed_notices import PATH as NOTICE_PATH, MARKER as NOTICE_MARKER, MAX_SIDECAR
from selected_quarantine_package import (bounded_read, expected_identities, publish_local_archive,
                                         strict_parent, strict_json, MAX_APP, MAX_MANIFEST, MAX_INVENTORY, MAX_SBOM, README)

# Explicitly the existing CI input closure, never the whole repository.
STAGE_PATHS = tuple("firmware/" + p for p in (
    "candidate_signed_exchange", "candidate_signed_target", "candidate_sodium",
    "software_candidate", "host", "web_ui/web_asset.cpp", "web_ui/web_response.cpp",
    "web_ui/web_wire.cpp", "web_ui/web_transfer.cpp", "web_ui/include", "web_ui/assets",
    "web_ui/pack_asset.py", "update_mock/inspect_partition_table.py",
    "target_mock/components/thm_board", "target_mock/components/thm_hal",
)) + tuple("firmware/sdk_wifi_probe/" + p for p in (
    "sdk_wifi_boot_preparation.hpp", "sdk_wifi_boot_preparation.cpp",
    "sdk_wifi_start_probe.hpp", "sdk_wifi_start_probe.cpp", "sdk_wifi_stop_probe.hpp",
    "sdk_wifi_stop_probe.cpp", "sdk_wifi_drain_probe.hpp", "sdk_wifi_drain_probe.cpp",
    "sdk_resource_sample.hpp", "sdk_resource_sample.cpp",
)) + tuple("firmware/network_mock/components/thm_wifi/include/thm/" + p for p in (
    "wifi_teardown.hpp", "wifi_registration.hpp", "wifi_stop_witness.hpp",
    "wifi_drain_fence.hpp", "wifi_marker_ids.hpp",
)) + ("tools/offline/printer_advisory_model.hpp", "tools/offline/bounded_json_syntax.hpp")
COMPONENT = Path("managed_components/espressif__libsodium")
COMPONENT_TREE = "4fd7b3e98dfb72d4c91dd1e4fdc3bcce698176a1e7392ba6f0862ac4e6cf94c2"
LOCK_SHA = "3bbf9c61ecc8b2dc155e43e363dabeae4b96a02a875f70f1f04635ec088df747"
ARCHIVE = "selected-quarantine-evidence.zip"
DOCKER = ("docker", "--host=unix:///var/run/docker.sock")
SDK_CHECK = f'''
git config --global --add safe.directory "$IDF_PATH"
test "$(git -C "$IDF_PATH" rev-parse HEAD)" = {SDK}
'''
FIXTURE_CONFIGURE = '''
idf.py -B build -DIDF_TARGET=esp32c3 -DTHERMION_SELECTED_RUNTIME=OFF -DTHERMION_RETAINED_PREVIEW_BRIDGE=OFF reconfigure
'''
FIXTURE = SDK_CHECK + '''
python3 check_policy.py /work/firmware/candidate_signed_exchange dependency
''' + FIXTURE_CONFIGURE + '''
ninja -C build thm_candidate_signed_exchange.elf
set -o pipefail
python3 audit_link.py /work/firmware/candidate_signed_exchange | tee /work/fixture-link.log
test ! -e build/generated/thermion_web/web_asset_data.hpp
'''
SELECTED = SDK_CHECK + '''
set -o pipefail
python3 selected_reproducibility.py start "$1" "$THERMION_SOURCE_COMMIT"
python3 check_policy.py /work/firmware/candidate_signed_exchange dependency
idf.py -B build -DIDF_TARGET=esp32c3 -DCCACHE_ENABLE=OFF -DTHERMION_SELECTED_RUNTIME=ON -DTHERMION_RETAINED_PREVIEW_BRIDGE=OFF reconfigure
idf.py -B build app partition-table
test -s build/generated/thermion_web/web_asset_data.hpp
test ! -e ../web_ui/generated/web_asset_data.hpp
export PYTHONPATH=/work/firmware/update_mock
if [ "$1" = 1 ]; then
  python3 test_selected_image_fit.py
  python3 test_selected_dependency_inventory.py
  python3 test_selected_retained_inputs.py
  python3 test_selected_load_preamble.py
  python3 test_selected_spdx.py
  python3 test_selected_observed_notices.py
  python3 test_selected_quarantine_package.py
fi
python3 audit_selected_runtime.py /work/firmware/candidate_signed_exchange /work/fixture-link.log | tee /work/selected-link.log
python3 selected_reproducibility.py snapshot
python3 selected_metrics_cost.py on
'''
METRICS_OFF = SDK_CHECK + '''
python3 check_policy.py /work/firmware/candidate_signed_exchange dependency
idf.py -B build -DIDF_TARGET=esp32c3 -DCCACHE_ENABLE=OFF -DTHERMION_SELECTED_RUNTIME=ON -DTHERMION_RETAINED_PREVIEW_BRIDGE=OFF -DTHERMION_SELECTED_BOOT_METRICS=OFF reconfigure
idf.py -B build app partition-table
python3 selected_metrics_cost.py off
'''
BRIDGE = SDK_CHECK + '''
idf.py -B build -DTHERMION_SELECTED_RUNTIME=ON -DTHERMION_RETAINED_PREVIEW_BRIDGE=ON reconfigure
ninja -C build thm_retained_preview_bridge.elf
python3 audit_retained_preview_bridge.py /work/firmware/candidate_signed_exchange /work/selected-link.log
'''


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args])


def verify_source(repo, source):
    # Expected-source is an externally supplied exact SHA, never a branch name.
    expected_identities(source, "0"*64, required=True)
    require(git(repo, "rev-parse", "HEAD").decode().strip() == source, "checkout differs from expected source")
    require(not git(repo, "status", "--porcelain", "--untracked-files=no"),
            "tracked checkout contains changes")


def stage_committed(repo, source, target, paths=STAGE_PATHS):
    """Export only named committed regular blobs; ignore worktree/ignored files."""
    listing = git(repo, "ls-tree", "-r", "-z", "--full-tree", source, "--", *paths)
    expected = {}
    for line in listing.split(b"\0"):
        if not line:
            continue
        head, name = line.decode("utf-8").split("\t", 1)
        mode, kind, sha = head.split()
        p = PurePosixPath(name)
        require(mode in ("100644", "100755") and kind == "blob" and
                not p.is_absolute() and ".." not in p.parts and name == p.as_posix(),
                "nonregular/unsafe committed input " + name)
        expected[name] = sha
    require(expected and all(any(n == p or n.startswith(p + "/") for n in expected) for p in paths),
            "missing staged input")
    target.mkdir(mode=0o700)
    seen = set()
    with tarfile.open(fileobj=io.BytesIO(git(repo, "archive", "--format=tar", source, "--", *paths)),
                      mode="r:") as archive:
        for member in archive:
            name = member.name
            p = PurePosixPath(name)
            require(not p.is_absolute() and ".." not in p.parts and name == p.as_posix(),
                    "unsafe archive path")
            if member.isdir():
                continue
            require(member.isfile() and name in expected and name not in seen,
                    "unexpected committed archive entry " + name)
            raw = archive.extractfile(member).read()
            require(hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest() ==
                    expected[name], "committed blob identity differs " + name)
            out = target / name
            out.parent.mkdir(parents=True, exist_ok=True)
            with out.open("xb") as sink:
                sink.write(raw)
            os.chmod(out, 0o755 if member.mode & 0o111 else 0o644)
            seen.add(name)
    require(seen == expected.keys(), "archive omitted committed inputs")
    return len(seen)


def new_workspace(repo, path):
    path = Path(path)
    require(path.is_absolute() and path == Path(os.path.abspath(path)) and
            "," not in str(path) and "\n" not in str(path), "workspace requires an absolute local Docker-safe path")
    require(not path.is_relative_to(repo) and not repo.is_relative_to(path), "workspace must be outside source checkout")
    with strict_parent(path) as (parent, name):
        os.mkdir(name, mode=0o700, dir_fd=parent)
    return path


def cache_identity(project):
    """Check the complete exact local dependency tree, before any build."""
    lock = bounded_read(project / "dependencies.lock", 65536, strict=True)
    require(hashlib.sha256(lock).hexdigest() == LOCK_SHA, "dependency lock identity differs")
    parent = project / COMPONENT.parent
    require(parent.is_dir() and not parent.is_symlink() and
            {p.name for p in parent.iterdir()} == {COMPONENT.name}, "unexpected managed component tree")
    root = project / COMPONENT
    require(root.is_dir() and not root.is_symlink(), "missing pinned component")
    rows = {}
    for path in sorted(root.rglob("*")):
        require(not path.is_symlink(), "symlink in dependency inputs")
        if not path.is_dir():
            rows[path.relative_to(root).as_posix()] = evidence(path)["sha256"]
    tree = hashlib.sha256(json.dumps(rows, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
    require(len(rows) == 733 and tree == COMPONENT_TREE, "dependency tree identity differs")
    return {"lock_sha256": LOCK_SHA, "component_tree_sha256": tree, "component_files": len(rows)}


def stage_cache(cache, project):
    identity = cache_identity(cache)
    shutil.copytree(cache / COMPONENT.parent, project / COMPONENT.parent, symlinks=True)
    with (project / "dependencies.lock").open("xb") as f:
        f.write(bounded_read(cache / "dependencies.lock", 65536, strict=True))
    require(cache_identity(project) == identity, "copied dependency identity differs")
    return identity


def docker_command(root, source, script, *args, online=False):
    require(root.is_absolute() and "," not in str(root) and "\n" not in str(root), "invalid mount root")
    return [*DOCKER, "run", "--rm", "--pull=never", "--network", "bridge" if online else "none",
            "-e", "SOURCE_DATE_EPOCH=" + EPOCH, "-e", "TZ=UTC", "-e", "LC_ALL=C.UTF-8",
            "-e", "THERMION_SOURCE_COMMIT=" + source, "-e", "THERMION_SDK_IMAGE=" + IMAGE,
            "--mount", f"type=bind,src={root},dst=/work", "-w", "/work/" + PROJECT.as_posix(),
            IMAGE, "bash", "-ec", script, "bash", *args]


def docker_run(root, source, script, *args, online=False, quiet=False):
    command = docker_command(root, source, script, *args, online=online)
    if not quiet:
        subprocess.run(command, check=True)
        return
    log = root / "driver-container.log"
    with log.open("xb") as f:
        result = subprocess.run(command, stdout=f, stderr=subprocess.STDOUT)
    if result.returncode:
        with log.open("rb") as f:
            f.seek(max(0, log.stat().st_size - 24000))
            print(f.read().decode(errors="replace"), file=sys.stderr)
        result.check_returncode()


def require_image():
    digests = json.loads(subprocess.check_output([*DOCKER, "image", "inspect", "--format",
                                                   "{{json .RepoDigests}}", IMAGE]))
    require(IMAGE in digests, "pinned image is not locally available")


def prepare(seed, workspace, source):
    # Network acquisition is explicit, separate from all actual target links.
    subprocess.run([*DOCKER, "pull", IMAGE], check=True)
    require_image()
    root = workspace / "resolver"
    shutil.copytree(seed, root)
    docker_run(root, source, SDK_CHECK + FIXTURE_CONFIGURE, online=True)
    cache = root / PROJECT
    cache_identity(cache)
    return cache


def single_build(seed, workspace, source, cache, attempt, quiet=False):
    identity = cache_identity(cache)
    fixture = workspace / "fixture"
    selected = workspace / "selected"
    for root in (fixture, selected):
        shutil.copytree(seed, root)
        require(stage_cache(cache, root / PROJECT) == identity, "staged cache differs")
    docker_run(fixture, source, FIXTURE, quiet=quiet)
    shutil.copyfile(fixture / "fixture-link.log", selected / "fixture-link.log")
    docker_run(selected, source, SELECTED, str(attempt), quiet=quiet)
    return selected


def publish_recovery(selected, output, source, digest, receipt_anchor=None):
    expected_identities(source, digest, required=True)
    # Audit emitted only after full canonical/semantic verification in pinned SDK.
    prefix = "THERMION_SELECTED_QUARANTINE_ANCHORED_VERIFY "
    log = selected / "selected-link.log"
    # One bounded, regular-file snapshot for every marker. JSON types and
    # duplicate keys must be rejected consistently across all audit rows.
    lines = bounded_read(log, 16 * 1024 * 1024, strict=True).decode("utf-8").splitlines()
    rows = [strict_json(line[len(prefix):]) for line in lines if line.startswith(prefix)]
    require(len(rows) == 1 and equal(rows[0], {
        "source_commit": source, "archive_sha256": digest, "canonical_encoding_verified": True,
        "expected_identity_verified": True, "physical_operation_authorized": False,
        "release_authorized": False}), "archive audit does not match trusted expected identity")
    raw = bounded_read(selected / PROJECT / "build" / ARCHIVE,
                       len(README) + MAX_APP + MAX_MANIFEST + MAX_INVENTORY + MAX_SBOM + 16384, strict=True)
    require(hashlib.sha256(raw).hexdigest() == digest, "recovered archive differs from expected digest")
    notices_verified = False
    if receipt_anchor is not None:
        # The exact package semantic verification was executed inside the
        # pinned SDK, against the same archive digest checked just above.
        # Bind its full observation to the receipt BEFORE publication.
        prefix = "THERMION_SELECTED_QUARANTINE_PACKAGE "
        rows = [strict_json(line[len(prefix):]) for line in lines
                if line.startswith(prefix)]
        require(receipt_anchor.source_commit == source and receipt_anchor.archive_sha256 == digest
                and len(raw) == receipt_anchor.package["archive_bytes"] and len(rows) == 1
                and equal(rows[0], receipt_anchor.package), "recovered archive observations differ from receipt")
        if receipt_anchor.notices is not None:
            rows = [strict_json(line[len(NOTICE_MARKER):]) for line in lines
                    if line.startswith(NOTICE_MARKER)]
            require(len(rows) == 1 and equal(rows[0], receipt_anchor.notices),
                    "recovered notice observations differ from receipt")
            notice_raw = bounded_read(selected / PROJECT / "build" / NOTICE_PATH, MAX_SIDECAR, strict=True)
            verify_bound_notices(notice_raw, raw, receipt_anchor)
            notices_verified = True
    publish_local_archive(output, raw)
    require(bounded_read(output, len(raw), strict=True) == raw, "published archive bytes differ")
    return {"source_commit": source, "archive_sha256": digest, "archive_bytes": len(raw),
            "expected_identity_verified": True, "local_publication_verified": True,
            "scope": "OFFLINE_LOCAL_QUARANTINE_EVIDENCE_RECOVERY_ONLY",
            "network_acquisition": False, "runtime_executed": False, "physical_operation_authorized": False,
            "artifact_uploaded": False, "release_authorized": False,
            **({"notices_verified": notices_verified} if receipt_anchor is not None else {})}


def execute(args, repo):
    verify_source(repo, args.expected_source)
    source = args.expected_source
    if getattr(args, "receipt_anchor", None):
        require(git(repo, "rev-parse", "HEAD^{tree}").decode().strip() == args.receipt_anchor.tested_tree,
                "checkout differs from receipt tree")
    if args.mode == "recover":
        expected_identities(source, args.expected_sha256, required=True)
        cache = args.dependency_project.absolute()
        identity = cache_identity(cache)
        require_image()
    workspace = new_workspace(repo, args.workspace)
    seed = workspace / "source"
    count = stage_committed(repo, source, seed)
    if args.mode == "recover":
        selected = single_build(seed, workspace, source, cache, 2, quiet=True)
        result = publish_recovery(selected, workspace / ARCHIVE, source, args.expected_sha256, getattr(args, "receipt_anchor", None))
        print("THERMION_SELECTED_BUILD_RECOVERY " + json.dumps(
            {**result, "staged_committed_blobs": count, "dependency": identity}, sort_keys=True), flush=True)
        if getattr(args, "receipt_anchor", None):
            print("THERMION_SELECTED_RECEIPT_RECOVERY " + json.dumps(
                {**args.receipt_anchor.summary(), "archive_verified": True,
                 "package": args.receipt_anchor.package, "notices_verified": result.get("notices_verified", False)}, sort_keys=True), flush=True)
        return
    cache = prepare(seed, workspace, source)
    if args.mode == "prepare":
        print("THERMION_SELECTED_BUILD_CACHE " + json.dumps(
            {"source_commit": source, "dependency": cache_identity(cache),
             "dependency_project": str(cache), "runtime_executed": False, "release_authorized": False},
            sort_keys=True), flush=True)
        return
    first_workspace = workspace / "first"
    first_workspace.mkdir()
    first = single_build(seed, first_workspace, source, cache, 1)
    digest = evidence(first / PROJECT / "build" / ARCHIVE)["sha256"]
    # Actually invoke the public recovery CLI for the second independent
    # build, with a trusted identity from the qualified first build and
    # only its pinned dependency inputs (not its build or fixture output).
    second_workspace = workspace / "recovery"
    recovery_run = subprocess.run([sys.executable, "-B", str(Path(__file__).resolve()), "recover",
                    "--expected-source", source, "--expected-sha256", digest,
                    "--dependency-project", str(cache), "--workspace", str(second_workspace)], check=True, stdout=subprocess.PIPE, text=True)
    print(recovery_run.stdout, end="", flush=True)
    second = second_workspace / "selected"
    result = compare(first, second, source)
    require(evidence(second_workspace / ARCHIVE) == result["attempts"][0]["outputs"]["zip"],
            "public recovered archive identity differs")
    from selected_handover import MARKER as HANDOVER_MARKER, NAME as HANDOVER_NAME, audit_rows, qualify
    recovery = audit_rows(recovery_run.stdout.splitlines(), "THERMION_SELECTED_BUILD_RECOVERY ")
    handover = qualify(repo, source, first, result, recovery, second_workspace, workspace / HANDOVER_NAME)
    print(HANDOVER_MARKER + json.dumps(handover, sort_keys=True), flush=True)
    print("THERMION_SELECTED_HANDOVER_LOCAL_OUTPUTS 10/10 PASS", flush=True)
    baseline = workspace / "metrics-off"
    shutil.copytree(seed,baseline)
    require(stage_cache(cache,baseline / PROJECT)==cache_identity(cache),"metrics comparison cache differs")
    docker_run(baseline,source,METRICS_OFF,quiet=True)
    subprocess.run([sys.executable,"-B",str(Path(__file__).with_name("selected_metrics_cost.py")),"compare",
                    str(first/"selected-metrics-cost.json"),str(baseline/"selected-metrics-cost.json")],check=True)
    docker_run(first, source, BRIDGE)
    print("THERMION_SELECTED_BUILD_DRIVER " + json.dumps({
        "source_commit": source, "archive_sha256": digest, "staged_committed_blobs": count,
        "dependency": cache_identity(cache), "public_recovery_cli_executed": True,
        "recovery_build_offline": True, "recovered_archive_verified": True,
        "cross_build_outputs_equal": result["all_outputs_equal"],
        "runtime_executed": False, "physical_operation_authorized": False,
        "artifact_uploaded": False, "release_authorized": False}, sort_keys=True), flush=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    for name in ("prepare", "recover", "qualify", "recover-receipt"):
        opt = modes.add_parser(name)
        opt.add_argument("--workspace", required=True, type=Path)
        if name == "recover-receipt":
            opt.add_argument("--receipt", required=True, type=Path)
            opt.add_argument("--expected-receipt-sha256", required=True)
        else:
            opt.add_argument("--expected-source", required=True)
        if name in ("recover", "recover-receipt"):
            if name == "recover":
                opt.add_argument("--expected-sha256", required=True)
            opt.add_argument("--dependency-project", required=True, type=Path)
    args = parser.parse_args(argv)
    repo = Path(__file__).resolve().parents[2]
    try:
        anchor = None
        if args.mode == "recover-receipt":
            # Validate the single trusted receipt snapshot before creating
            # a workspace, inspecting Docker/cache or acquiring anything.
            anchor = load_anchor(args.receipt, args.expected_receipt_sha256)
            args.mode = "recover"
            args.expected_source, args.expected_sha256 = anchor.source_commit, anchor.archive_sha256
            args.receipt_anchor = anchor
        execute(args, repo)
    except (OSError, ValueError, KeyError, TypeError, AttributeError, RecursionError, subprocess.CalledProcessError, zipfile.BadZipFile) as exc:
        print("THERMION_SELECTED_BUILD_REFUSED: " + str(exc), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
