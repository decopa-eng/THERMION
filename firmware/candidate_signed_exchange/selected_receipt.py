"""Receipt-anchored local evidence inspection; no device, release or network operation."""
import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
import sys
import zipfile

from selected_quarantine_package import (
    MAX_APP, MAX_MANIFEST, MAX_INVENTORY, MAX_SBOM, README, NAMES,
    bounded_read, strict_json, sha, expected_identities, verify_archive_bytes,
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

    def summary(self):
        return {"scope": SCOPE, "revision": self.revision, "source_commit": self.source_commit,
                "tested_tree": self.tested_tree, "receipt_sha256": self.receipt_sha256,
                "archive_sha256": self.archive_sha256, "archive_bytes": self.package["archive_bytes"],
                "receipt_anchor_matched": True, "archive_verified": False,
                "receipt_authenticity_independently_established": False,
                "physical_operation_authorized": False, "release_authorized": False,
                "product_acceptance": False, "artifact_uploaded": False}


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
    jobs, run_ids, runs = workflows["jobs"], workflows["run_ids"], workflows["runs"]
    require(type(workflows.get("total")) is int and type(workflows.get("success")) is int and workflows["total"] == workflows["success"] == 6
            and workflows.get("exact_checkout_verified") is True and len(jobs) == 8 and len(run_ids) == 6
            and len(set(run_ids)) == 6 and all(count(x, 1) for x in run_ids)
            and len(runs) == 6 and {x["id"] for x in runs} == set(run_ids)
            and all(x.get("conclusion") == "success" for x in runs)
            and {x["run_id"] for x in jobs} == set(run_ids)
            and {x["name"] for x in jobs} == {"docs-consistency","neutral-specification","review-preparation","plan-consistency","linux-sdk","native (ON)","native (OFF)","isolated-link"}
            and len({x["id"] for x in jobs}) == 8 and all(count(x["id"], 1) for x in jobs)
            and all(x.get("head_sha") == source and x.get("exact_checkout_verified") is True
                    and x.get("conclusion") == "success" and x.get("run_id") in run_ids for x in jobs),
            "receipt exact CI binding invalid")
    link_jobs = [x for x in jobs if x.get("name") == "isolated-link"]
    require(len(link_jobs) == 1 and target["job_id"] == link_jobs[0]["id"]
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
    repro, recovery = target["clean_reproducibility"], target["local_recovery"]
    require(repro.get("source_commit") == source and repro.get("all_outputs_equal") is True
            and repro.get("runtime_executed") is False and repro.get("release_authorized") is False
            and set(repro["byte_identical"]) == {"app", "compile_commands", "elf", "inventory", "manifest", "map", "partition_table", "spdx", "zip"}
            and all(v is True for v in repro["byte_identical"].values()) and len(repro["attempts"]) == 2
            and all(x.get("source_commit") == source and x.get("clean_build") is True
                    and equal(x["outputs"]["zip"], {"bytes": package["archive_bytes"], "sha256": package["archive_sha256"]})
                    and equal(x["outputs"]["spdx"], {"bytes": spdx["bytes"], "sha256": spdx["sha256"]})
                    and equal(x["outputs"]["app"], {"bytes": package["app_bytes"], "sha256": selected["image_sha256"]})
                    for x in repro["attempts"])
            and recovery.get("source_commit") == source and recovery.get("archive_sha256") == package["archive_sha256"]
            and recovery.get("archive_bytes") == package["archive_bytes"] and recovery.get("expected_identity_verified") is True
            and recovery.get("local_publication_verified") is True and recovery.get("network_acquisition") is False
            and recovery.get("physical_operation_authorized") is False and recovery.get("release_authorized") is False,
            "receipt reproducibility or recovery binding invalid")
    return ReceiptAnchor(r["revision"], source, tree, expected_receipt_sha256, package["archive_sha256"], package)


def load_anchor(path, digest):
    return extract_anchor(bounded_read(path, MAX_RECEIPT, strict=True), digest)


def verify_bound_archive(path, anchor):
    raw = bounded_read(path, MAX_ARCHIVE, strict=True)
    # Reject mismatched bytes before parsing archive structures.
    require(len(raw) == anchor.package["archive_bytes"] and sha(raw) == anchor.archive_sha256,
            "archive differs from trusted receipt")
    result = verify_archive_bytes(raw, anchor.source_commit, anchor.archive_sha256)
    require(equal(result, anchor.package), "archive observations differ from receipt")
    return {**anchor.summary(), "archive_verified": True, "package": result}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--receipt", required=True, type=Path)
    parser.add_argument("--expected-receipt-sha256", required=True,
                        help="Independently obtained trusted receipt SHA-256; never infer from the receipt")
    parser.add_argument("--archive", type=Path, help="Verify local ZIP; omit to inspect the trusted anchor only")
    args = parser.parse_args(argv)
    try:
        anchor = load_anchor(args.receipt, args.expected_receipt_sha256)
        result = verify_bound_archive(args.archive, anchor) if args.archive else anchor.summary()
    except (OSError, ValueError, KeyError, TypeError, AttributeError, RecursionError, ImportError, zipfile.BadZipFile) as exc:
        print("THERMION_SELECTED_RECEIPT_REFUSED: " + str(exc), file=sys.stderr)
        return 1
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
