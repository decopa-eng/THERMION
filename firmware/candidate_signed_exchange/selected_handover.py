"""Deterministic local-only handover identities for the non-actuating C3 build."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import subprocess
import sys

from selected_quarantine_package import bounded_read, publish_local_archive, sha, strict_json, strict_parent
from selected_receipt import (MAX_RECEIPT, NO_AUTHORITY, count, digest, equal,
                              extract_anchor, require)
from selected_reproducibility import EPOCH, IMAGE, SDK, OUTPUTS, PROJECT

MARKER = "THERMION_SELECTED_HANDOVER "
SCOPE = "LOCAL_NON_ACTUATING_QUARANTINE_HANDOVER_ONLY"
NAME = "selected-handover-manifest.json"
DOCUMENTS = ("SOFTWARE-HANDOVER.md", "SOFTWARE-DELIVERY.md",
             "firmware/candidate_signed_exchange/README.md",
             "spec/SELECTED-APPLICATION-FEATURES.md",
             "spec/PRODUCT-FIRMWARE-ACCEPTANCE-MATRIX.md",
             "spec/ACCEPTANCE-INTAKE-REV737.json")
AUDIT = {
    "selected_runtime": "THERMION_SELECTED_RUNTIME_LINK ",
    "quarantine_manifest": "THERMION_SELECTED_QUARANTINE_MANIFEST ",
    "quarantine_package": "THERMION_SELECTED_QUARANTINE_PACKAGE ",
    "dependency_inventory": "THERMION_SELECTED_DEPENDENCY_INVENTORY ",
    "spdx_export": "THERMION_SELECTED_SPDX_EXPORT ",
    "observed_license_notices": "THERMION_SELECTED_OBSERVED_LICENSE_NOTICES ",
    "load_preamble": "THERMION_SELECTED_LOAD_PREAMBLE ",
}


def canonical(row):
    return (json.dumps(row, sort_keys=True, separators=(",", ":"), allow_nan=False) + "\n").encode()


def identity(raw):
    return {"bytes": len(raw), "sha256": sha(raw)}


def file_id(row):
    return {k: row[k] for k in ("bytes", "sha256")}


def check_id(row):
    require(type(row) is dict and set(row) == {"bytes", "sha256"} and
            count(row["bytes"], 1) and digest(row["sha256"]), "invalid output identity")


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args])


def source_documents(repo, source):
    require(digest(source, 40) and source != "0"*40, "invalid exact source SHA")
    require(git(repo, "rev-parse", source + "^{commit}").decode().strip() == source,
            "source not exact commit")
    tree = git(repo, "rev-parse", source + "^{tree}").decode().strip()
    docs = {}
    for path in DOCUMENTS:
        row = git(repo, "ls-tree", source, "--", path).decode().strip()
        fields, name = row.split("\t", 1)
        mode, kind, blob = fields.split()
        require(name == path and mode == "100644" and kind == "blob" and digest(blob, 40),
                "support document is not a committed regular blob")
        raw = git(repo, "cat-file", "blob", blob)
        docs[path] = {**identity(raw), "git_blob": blob}
    return tree, docs


def audit_rows(lines, marker):
    rows = [strict_json(line[len(marker):]) for line in lines if line.startswith(marker)]
    require(len(rows) == 1, "missing or ambiguous handover witness " + marker)
    return rows[0]


def make_manifest(repo, source, target):
    tree, docs = source_documents(repo, source)
    repro, recovery = target["clean_reproducibility"], target["local_recovery"]
    package, manifest_row = target["quarantine_package"], target["quarantine_manifest"]
    m = manifest_row["manifest"]
    selected, inv, spdx = target["selected_runtime"], target["dependency_inventory"], target["spdx_export"]
    notices, load = target["observed_license_notices"], target["load_preamble"]
    require(all(x.get("source_commit") == source for x in (repro, recovery, package, m, spdx, notices, load)),
            "handover source mismatch")
    require(m["profile"] == "SELECTED_NON_ACTUATING_RUNTIME" and
            selected["scope"] == "SELECTED_NON_ACTUATING_RUNTIME_LINK_AND_IMAGE_ONLY" and
            m["sdk"]["commit"] == SDK and m["sdk"]["container"] == IMAGE and m["sdk"]["target"] == "esp32c3",
            "handover profile/toolchain mismatch")
    for row in (repro, recovery, package, m, selected, spdx, notices, inv, load):
        require(all(row[k] is False for k in (*NO_AUTHORITY, "runtime_executed", "flash_authorized",
                    "complete_sbom", "license_review_complete", "linked_code_attribution_complete",
                    "effective_license_determined", "authenticated") if k in row), "handover authority claimed")
    require(repro["all_outputs_equal"] is True and repro["differing_context"] == [] and
            equal(repro["byte_identical"], dict.fromkeys(OUTPUTS, True)) and len(repro["attempts"]) == 2,
            "handover comparison incomplete")
    a, b = repro["attempts"]
    require(type(a["attempt"]) is int and type(b["attempt"]) is int and a["attempt"] == 1 and b["attempt"] == 2 and
            equal({k:v for k,v in a.items() if k != "attempt"}, {k:v for k,v in b.items() if k != "attempt"}) and
            a["source_commit"] == source and a["sdk_commit"] == SDK and a["sdk_image"] == IMAGE and
            a["source_date_epoch"] == EPOCH and a["timezone"] == "UTC" and a["locale"] == "C.UTF-8" and
            a["work_path"] == "/work/" + PROJECT.as_posix() and a["clean_build"] is True and
            a["compile_time_enabled"] is False and a["reproducible_config_enabled"] is True,
            "handover clean build context mismatch")
    out = a["outputs"]
    require(set(out) == set(OUTPUTS), "handover output closure mismatch")
    for row in (*out.values(), a["compiler"], a["dependency_lock"], a["sdkconfig"]):
        check_id(row)
    require(count(a["staged_inputs"]["files"], 1) and digest(a["staged_inputs"]["sha256"]),
            "invalid staged source identity")
    members = package["member_sha256"]
    require(equal(out["app"], file_id(m["app_payload"])) and
            equal(out["app"], {"bytes": selected["image_bytes"], "sha256": selected["image_sha256"]}) and
            out["app"]["sha256"] == members["selected-app.bin"] == spdx["app_sha256"] and
            equal(out["elf"], file_id(m["companion_evidence"]["linked_elf"])) and
            equal(out["elf"], {"bytes":selected["elf_bytes"], "sha256":selected["elf_sha256"]}) and
            out["elf"]["sha256"] == spdx["elf_sha256"] and
            out["map"]["sha256"] == inv["link_map_sha256"] == spdx["link_map_sha256"] == load["link_map_sha256"] and
            out["map"]["bytes"] == load["map_bytes"] and
            equal(out["partition_table"], file_id(m["companion_evidence"]["partition_table"])) and
            equal(out["manifest"], file_id(manifest_row["file"])) and
            equal(out["inventory"], file_id(inv)) and equal(inv, m["dependency_inventory"]) and
            equal(out["spdx"], file_id(spdx)) and equal(spdx, m["spdx_export"]) and
            equal(out["notices"], file_id(notices)) and notices["inventory_sha256"] == out["inventory"]["sha256"] and
            out["inventory"]["sha256"] == members["selected-dependency-inventory.json"] == spdx["inventory_sha256"] and
            out["manifest"]["sha256"] == members["selected-quarantine-manifest.json"] and
            out["spdx"]["sha256"] == members["selected-build-inputs.spdx.json"] and
            out["compile_commands"]["sha256"] == m["inputs"]["compile_commands_sha256"] and
            a["sdkconfig"]["sha256"] == m["inputs"]["sdkconfig_sha256"] and
            a["dependency_lock"]["sha256"] == m["inputs"]["dependency_lock_sha256"],
            "handover output/manifest cross-binding mismatch")
    dep = recovery["dependency"]
    require(equal(dep, {"component_files": m["dependency_evidence"]["file_count"],
                        "component_tree_sha256": m["dependency_evidence"]["tree_sha256"],
                        "lock_sha256": a["dependency_lock"]["sha256"]}) and
            equal(out["zip"], {"bytes":package["archive_bytes"], "sha256":package["archive_sha256"]}) and
            equal(out["zip"], {"bytes":recovery["archive_bytes"], "sha256":recovery["archive_sha256"]}) and
            recovery["expected_identity_verified"] is True and recovery["local_publication_verified"] is True and
            recovery["network_acquisition"] is False, "handover recovery/dependency binding mismatch")
    unresolved = spdx["unresolved_archive_retention_count"]
    dispositions = load["disposition_counts"]
    require(count(unresolved) and sum(dispositions[k] for k in (
            "EXTRACTION_OR_DISCARD_OBSERVED_RETENTION_UNRESOLVED",
            "NO_POSITIVE_PREAMBLE_OBSERVATION_RETENTION_UNRESOLVED")) == unresolved,
            "handover unresolved attribution mismatch")
    require(all(spdx[k] is False for k in ("complete_sbom","license_review_complete","linked_code_attribution_complete")) and
            all(notices[k] is False for k in ("complete_sbom","license_review_complete","effective_license_determined")),
            "handover legal scope must be partial")
    return {"schema_version": 1, "scope": SCOPE, "source_commit": source, "source_tree": tree,
            "profile": m["profile"], "sdk": m["sdk"], "build_context": {
                k:a[k] for k in ("compiler","dependency_lock","sdkconfig","staged_inputs","source_date_epoch",
                                 "timezone","locale","work_path")}, "dependency": dep,
            "outputs": {k:{"path":OUTPUTS[k], **v} for k,v in out.items()},
            "clean_outputs_equal": len(OUTPUTS), "offline_recovered_archive": out["zip"],
            "archive_member_sha256":members, "observed_notice_summary":notices,
            "legal": {"complete_sbom":False, "effective_license_determined":False,
                      "license_review_complete":False,"linked_code_attribution_complete":False,
                      "unresolved_archive_retention_count":unresolved,"preamble_dispositions":dispositions,
                      "exact_linker_map_replay":"DEFERRED_NOT_CLOSED"},
            "support_documents":docs, "runtime_executed":False,
            **dict.fromkeys(NO_AUTHORITY, False)}


def witness(manifest):
    return {"manifest": manifest, **identity(canonical(manifest))}


def qualify(repo, source, first, repro, recovery, recovery_workspace, output):
    lines = bounded_read(first / "selected-link.log", 16*1024*1024, strict=True).decode().splitlines()
    target = {k:audit_rows(lines, prefix) for k,prefix in AUDIT.items()}
    target.update(clean_reproducibility=repro, local_recovery=recovery)
    row = make_manifest(repo, source, target)
    verify_workspace(recovery_workspace, row)
    publish_local_archive(output, canonical(row))
    require(bounded_read(output, len(canonical(row)), strict=True) == canonical(row),
            "published handover manifest mismatch")
    return witness(row)


def from_receipt(repo, raw, expected_digest):
    anchor = extract_anchor(raw, expected_digest)
    r = strict_json(raw)
    row = make_manifest(repo, anchor.source_commit, r["target"])
    require(row["source_tree"] == anchor.tested_tree and
            equal(witness(row), r["target"].get("handover")), "receipt handover witness missing or mismatched")
    return row


def verify_file(path, expected):
    check_id(expected)
    with strict_parent(path) as (parent, name):
        fd = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=parent)
        try:
            before = os.fstat(fd)
            require(stat.S_ISREG(before.st_mode) and before.st_size == expected["bytes"], "local output size/type mismatch")
            stream = os.fdopen(fd, "rb")
        except BaseException:
            os.close(fd)
            raise
        with stream as f:
            h = hashlib.sha256()
            remaining = expected["bytes"]
            while remaining:
                data = f.read(min(remaining, 1024*1024))
                require(data, "local output truncated")
                h.update(data)
                remaining -= len(data)
            after = os.fstat(f.fileno())
            require(not f.read(1) and (before.st_size,before.st_mtime_ns,before.st_ctime_ns) ==
                    (after.st_size,after.st_mtime_ns,after.st_ctime_ns) and h.hexdigest() == expected["sha256"],
                    "local output integrity mismatch")


def verify_workspace(workspace, row):
    for name, value in row["outputs"].items():
        verify_file(workspace / "selected" / PROJECT / "build" / OUTPUTS[name], file_id(value))
    verify_file(workspace / "selected" / PROJECT / "sdkconfig", row["build_context"]["sdkconfig"])
    verify_file(workspace / "selected" / PROJECT / "dependencies.lock", row["build_context"]["dependency_lock"])
    verify_file(workspace / OUTPUTS["zip"], row["offline_recovered_archive"])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--receipt", type=Path, required=True)
    parser.add_argument("--expected-receipt-sha256", required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--recovery-workspace", type=Path)
    args = parser.parse_args(argv)
    try:
        repo = Path(__file__).resolve().parents[2]
        row = from_receipt(repo, bounded_read(args.receipt, MAX_RECEIPT, strict=True), args.expected_receipt_sha256)
        require(bounded_read(args.manifest, len(canonical(row)), strict=True) == canonical(row),
                "canonical handover file differs from trusted receipt")
        if args.recovery_workspace:
            verify_workspace(args.recovery_workspace, row)
        print("THERMION_SELECTED_HANDOVER_VERIFIED " + json.dumps({
            "source_commit":row["source_commit"], "source_tree":row["source_tree"],
            **identity(canonical(row)), "record_manifest_verified":True,
            "local_output_hashes_verified":bool(args.recovery_workspace),
            "runtime_executed":False, **dict.fromkeys(NO_AUTHORITY, False)}, sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError, AttributeError, subprocess.CalledProcessError) as exc:
        print("THERMION_SELECTED_HANDOVER_REFUSED: " + str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
