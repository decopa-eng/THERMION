"""Receipt-anchored local evidence inspection; no device, release or network operation."""
import argparse
from dataclasses import dataclass
import io
import json
from pathlib import Path
import re
import sys
import zipfile

from selected_quarantine_package import (
    MAX_APP, MAX_MANIFEST, MAX_INVENTORY, MAX_SBOM, README, NAMES,
    bounded_read, strict_json, sha, expected_identities, verify_archive_bytes,
)

from selected_observed_notices import (
    MAX_FILE, MAX_SIDECAR, validate_notice_summary, verify_notices,
)

MAX_RECEIPT = 4 * 1024 * 1024
MAX_ARCHIVE = len(README) + MAX_APP + MAX_MANIFEST + MAX_INVENTORY + MAX_SBOM + 16384
SCOPE = "TRUSTED_RECEIPT_ANCHORED_LOCAL_QUARANTINE_EVIDENCE_ONLY"
NO_AUTHORITY = ("physical_operation_authorized", "product_acceptance", "independent_acceptance",
                "release_authorized", "artifact_uploaded", "write_authorized", "ota_admitted")
PACKAGE_FLAGS = ("artifact_uploaded", "flash_authorized", "ota_admitted",
                 "device_compatibility_verified", "release_authorized", "product_acceptance", "runtime_executed")
SPDX_FLAGS = ("complete_sbom", "license_review_complete", "linked_code_attribution_complete",
              "files_analyzed", "artifact_uploaded", "release_authorized")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(value, length=64):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{%d}" % length, value) is not None


def count(value, lower=0):
    return type(value) is int and value >= lower


def equal(actual, expected):
    # JSON types must also agree (Python bool == int would allow a drift).
    return json.dumps(actual, sort_keys=True, separators=(",", ":"), allow_nan=False) == json.dumps(
        expected, sort_keys=True, separators=(",", ":"), allow_nan=False)


@dataclass(frozen=True)
class ReceiptAnchor:
    revision: int
    source_commit: str
    tested_tree: str
    receipt_sha256: str
    archive_sha256: str
    package: dict
    notices: dict | None = None

    def summary(self):
        return {"scope": SCOPE, "revision": self.revision, "source_commit": self.source_commit,
                "tested_tree": self.tested_tree, "receipt_sha256": self.receipt_sha256,
                "archive_sha256": self.archive_sha256, "archive_bytes": self.package["archive_bytes"],
                "receipt_anchor_matched": True, "archive_verified": False,
                "notices": self.notices, "notices_verified": False,
                "receipt_authenticity_independently_established": False,
                "physical_operation_authorized": False, "release_authorized": False,
                "product_acceptance": False, "artifact_uploaded": False}


# Exact supported path-triggered CI profiles. Job labels alone are not
# globally unique: retained WF04/WF12 builds also use "isolated-link".
CORE_CI = {
    "Documentation consistency": {"docs-consistency"},
    "Neutral specification consistency": {"neutral-specification"},
    "Independent review preparation": {"review-preparation"},
    "Development workflow consistency": {"plan-consistency"},
    "Software actual SDK TLS runtime": {"linux-sdk"},
    "Software isolated signed HTTP exchange": {"native (ON)", "native (OFF)", "isolated-link"},
}
WEB_ASSET_CI = {
    "WF04 original host foundation": {"host (ON)", "host (OFF)"},
    "WF04 full bounded mock integration link": {"full-static"},
    "WF12 isolated web asset retention link": {"isolated-link"},
    "WF04 WF12 matched combined mock link": {"isolated-link"},
    "WF04 bounded mock clean-build comparison": {"compare"},
    "WF04 bounded mock debug-path mapping experiment": {"compare"},
}


def exact_target_job(workflows, source, revision):
    jobs, run_ids, runs = workflows["jobs"], workflows["run_ids"], workflows["runs"]
    require(all(type(x) is list for x in (jobs, run_ids, runs)), "receipt CI collections invalid")
    names = {x["name"] for x in runs}
    if names == set(CORE_CI):
        profile = CORE_CI
    elif names == set(CORE_CI) | set(WEB_ASSET_CI):
        profile = {**CORE_CI, **WEB_ASSET_CI}
    elif revision == 710 and names == (set(CORE_CI) | set(WEB_ASSET_CI)) - {"Development workflow consistency"}:
        # Historical Rev710: the plan-consistency workflow was not triggered.
        profile = {k: v for k, v in {**CORE_CI, **WEB_ASSET_CI}.items()
                   if k != "Development workflow consistency"}
    else:
        raise ValueError("receipt CI workflow profile invalid")
    total, job_count = len(profile), sum(map(len, profile.values()))
    require(type(workflows.get("total")) is int and type(workflows.get("success")) is int
            and workflows["total"] == workflows["success"] == total
            and workflows.get("exact_checkout_verified") is True
            and len(jobs) == job_count and len(run_ids) == len(runs) == total
            and len(set(run_ids)) == total and all(count(x, 1) for x in run_ids)
            and all(count(x["id"], 1) for x in runs)
            and {x["id"] for x in runs} == set(run_ids)
            and all(x.get("conclusion") == "success" for x in runs)
            and len({x["id"] for x in jobs}) == job_count
            and all(count(x["id"], 1) and count(x["run_id"], 1)
                    and x.get("head_sha") == source and x.get("exact_checkout_verified") is True
                    and x.get("conclusion") == "success" and x["run_id"] in run_ids for x in jobs),
            "receipt exact CI binding invalid")
    target = None
    for run in runs:
        associated = [j for j in jobs if j["run_id"] == run["id"]]
        expected = profile[run["name"]]
        require(len(associated) == len(expected) and {j["name"] for j in associated} == expected,
                "receipt CI workflow/job association invalid")
        if run["name"] == "Software isolated signed HTTP exchange":
            target = next(j["id"] for j in associated if j["name"] == "isolated-link")
    require(target is not None, "receipt target workflow missing")
    return target


def extract_anchor(raw, expected_receipt_sha256):
    # Caller must obtain this digest separately from a trusted source. The
    # receipt, sibling file, archive or inferred current HEAD cannot supply it.
    require(type(raw) is bytes and 0 < len(raw) <= MAX_RECEIPT and
            digest(expected_receipt_sha256) and sha(raw) == expected_receipt_sha256,
            "trusted receipt SHA-256 mismatch")
    r = strict_json(raw)
    require(isinstance(r, dict) and type(r.get("schema_version")) is int and r["schema_version"] == 1
            and count(r.get("revision"), 706) and r.get("policy") == "THM-POL-002"
            and r.get("task") == "INT-344-B" and r.get("status") == "VERIFIED_SCOPED"
            and r.get("conclusion") == "success"
            and r["review"]["classification"] == "TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT"
            and all(r.get(k) is False for k in NO_AUTHORITY), "receipt scope or authority invalid")
    source, tree = r["tested_commit"], r["tested_tree"]
    target, workflows = r["target"], r["workflows"]
    package, selected = target["quarantine_package"], target["selected_runtime"]
    spdx, manifest = target["spdx_export"], target["quarantine_manifest"]
    expected_identities(source, package["archive_sha256"], required=True)
    require(digest(tree, 40) and tree != "0"*40, "invalid source tree identity")
    # Verify exact source/job associations already recorded in the trusted
    # receipt. This does not contact GitHub or independently attest CI.
    target_job = exact_target_job(workflows, source, r["revision"])
    require(target["job_id"] == target_job
            and target.get("exact_checkout_commit") == source and target.get("exact_checkout_verified") is True
            and target.get("conclusion") == "success" and target.get("runtime_executed") is False
            and selected.get("runtime_executed") is False and selected.get("artifact_uploaded") is False,
            "receipt target job binding invalid")
    require(package.get("scope") == "QUARANTINED_LOCAL_APP_EVIDENCE_ARCHIVE_ONLY"
            and package.get("source_commit") == source and package.get("archive_created") is True
            and all(package.get(k) is False for k in PACKAGE_FLAGS)
            and count(package.get("archive_bytes"), 1) and package["archive_bytes"] <= MAX_ARCHIVE
            and count(package.get("app_bytes"), 1) and package["app_bytes"] <= MAX_APP
            and package.get("spdx_projection_recomputed") is True
            and set(package["member_sha256"]) == set(NAMES)
            and all(digest(x) for x in package["member_sha256"].values()), "receipt package invalid")
    require(spdx.get("source_commit") == source and spdx.get("scope") == "SPDX_2_3_SELECTED_BUILD_INPUT_METADATA_PARTIAL"
            and spdx.get("spdx_version") == "SPDX-2.3" and all(spdx.get(k) is False for k in SPDX_FLAGS)
            and type(manifest["manifest"].get("schema_version")) is int and manifest["manifest"]["schema_version"] == 7
            and equal(spdx, manifest["manifest"]["spdx_export"]) and equal(spdx, package["spdx_export"])
            and package["member_sha256"]["selected-build-inputs.spdx.json"] == spdx["sha256"]
            and package["member_sha256"]["selected-quarantine-manifest.json"] == manifest["file"]["sha256"]
            and package["member_sha256"]["selected-app.bin"] == selected["image_sha256"] == spdx["app_sha256"]
            and package["app_bytes"] == selected["image_bytes"]
            and spdx["elf_sha256"] == selected["elf_sha256"]
            and package["member_sha256"]["selected-dependency-inventory.json"] == spdx["inventory_sha256"],
            "receipt SPDX and selected image binding invalid")
    notices = None
    outputs = {"app", "compile_commands", "elf", "inventory", "manifest", "map", "partition_table", "spdx", "zip"}
    if r["revision"] >= 708:
        notices = target["observed_license_notices"]
        validate_notice_summary(notices, source, spdx["inventory_sha256"])
        counts = notices["file_counts"]
        distribution_count = counts["sdk"] + counts["managed"]
        toolchain = target["retained_input_evidence"]["toolchain_license_file_evidence"]
        require(distribution_count == target["dependency_inventory"]["license_file_count"]
                and counts["toolchain"] == target["retained_input_evidence"]["toolchain_license_file_count"]
                and counts["toolchain"] == len(toolchain)
                and all(type(x["bytes"]) is int and 0 <= x["bytes"] <= MAX_FILE for x in toolchain.values()),
                "receipt notice inventory counts mismatch")
        toolchain_bytes = sum(x["bytes"] for x in toolchain.values())
        toolchain_empty = sum(x["bytes"] == 0 for x in toolchain.values())
        require(toolchain_bytes <= notices["raw_bytes"] <= toolchain_bytes + distribution_count * MAX_FILE
                and toolchain_empty <= notices["empty_file_count"] <= toolchain_empty + distribution_count,
                "receipt notice inventory aggregate mismatch")
        outputs.add("notices")
    else:
        require("observed_license_notices" not in target, "historical receipt with unexpected notice scope")
    if r["revision"] >= 709:
        from selected_load_preamble import validate_receipt_preamble
        validate_receipt_preamble(target, source)
    repro, recovery = target["clean_reproducibility"], target["local_recovery"]
    require(repro.get("source_commit") == source and repro.get("all_outputs_equal") is True
            and repro.get("runtime_executed") is False and repro.get("release_authorized") is False
            and set(repro["byte_identical"]) == outputs
            and all(v is True for v in repro["byte_identical"].values()) and len(repro["attempts"]) == 2
            and all(x.get("source_commit") == source and x.get("clean_build") is True
                    and set(x["outputs"]) == outputs
                    and (notices is None or equal(x["outputs"]["notices"],
                        {"bytes": notices["bytes"], "sha256": notices["sha256"]}))
                    and equal(x["outputs"]["zip"], {"bytes": package["archive_bytes"], "sha256": package["archive_sha256"]})
                    and equal(x["outputs"]["spdx"], {"bytes": spdx["bytes"], "sha256": spdx["sha256"]})
                    and equal(x["outputs"]["app"], {"bytes": package["app_bytes"], "sha256": selected["image_sha256"]})
                    for x in repro["attempts"])
            and recovery.get("source_commit") == source and recovery.get("archive_sha256") == package["archive_sha256"]
            and recovery.get("archive_bytes") == package["archive_bytes"] and recovery.get("expected_identity_verified") is True
            and recovery.get("local_publication_verified") is True and recovery.get("network_acquisition") is False
            and recovery.get("physical_operation_authorized") is False and recovery.get("release_authorized") is False,
            "receipt reproducibility or recovery binding invalid")
    return ReceiptAnchor(r["revision"], source, tree, expected_receipt_sha256, package["archive_sha256"], package, notices)


def load_anchor(path, digest):
    return extract_anchor(bounded_read(path, MAX_RECEIPT, strict=True), digest)


def verify_bound_notices(raw, archive_raw, anchor):
    """Replay notice bytes against the verified exact ZIP inventory.

    Caller has already semantically verified this same ZIP byte snapshot
    (or the pinned SDK producer did so with an exact matching digest).
    """
    require(anchor.notices is not None, "receipt has no observed notice sidecar")
    require(len(raw) == anchor.notices["bytes"] and sha(raw) == anchor.notices["sha256"],
            "notice sidecar differs from trusted receipt")
    require(len(archive_raw) == anchor.package["archive_bytes"] and sha(archive_raw) == anchor.archive_sha256,
            "archive differs from trusted receipt")
    with zipfile.ZipFile(io.BytesIO(archive_raw)) as archive:
        info = archive.getinfo("selected-dependency-inventory.json")
        require(info.file_size <= MAX_INVENTORY and info.compress_type == zipfile.ZIP_STORED
                and info.compress_size == info.file_size and not info.flag_bits & 1,
                "notice replay inventory outside policy")
        inventory = archive.read(info)
    require(sha(inventory) == anchor.package["member_sha256"]["selected-dependency-inventory.json"],
            "notice replay inventory differs from trusted receipt")
    summary = verify_notices(raw, inventory)
    require(equal(summary, anchor.notices), "notice observations differ from receipt")
    return summary


def verify_bound_archive(path, anchor, notices_path=None):
    require(notices_path is None or anchor.notices is not None, "receipt has no observed notice sidecar")
    raw = bounded_read(path, MAX_ARCHIVE, strict=True)
    # Reject mismatched bytes before parsing archive structures.
    require(len(raw) == anchor.package["archive_bytes"] and sha(raw) == anchor.archive_sha256,
            "archive differs from trusted receipt")
    result = verify_archive_bytes(raw, anchor.source_commit, anchor.archive_sha256)
    require(equal(result, anchor.package), "archive observations differ from receipt")
    summary = {**anchor.summary(), "archive_verified": True, "package": result}
    if notices_path is not None:
        notice_raw = bounded_read(notices_path, MAX_SIDECAR, strict=True)
        summary["notices"] = verify_bound_notices(notice_raw, raw, anchor)
        summary["notices_verified"] = True
    return summary


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--receipt", required=True, type=Path)
    parser.add_argument("--expected-receipt-sha256", required=True,
                        help="Independently obtained trusted receipt SHA-256; never infer from the receipt")
    parser.add_argument("--archive", type=Path, help="Verify local ZIP; omit to inspect the trusted anchor only")
    parser.add_argument("--notices", type=Path, help="Replay local Rev708+ sidecar against the verified ZIP inventory")
    args = parser.parse_args(argv)
    try:
        anchor = load_anchor(args.receipt, args.expected_receipt_sha256)
        require(args.notices is None or args.archive is not None, "--notices requires --archive")
        result = verify_bound_archive(args.archive, anchor, args.notices) if args.archive else anchor.summary()
    except (OSError, ValueError, KeyError, TypeError, AttributeError, RecursionError, ImportError, zipfile.BadZipFile) as exc:
        print("THERMION_SELECTED_RECEIPT_REFUSED: " + str(exc), file=sys.stderr)
        return 1
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
