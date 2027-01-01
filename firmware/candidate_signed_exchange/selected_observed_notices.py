"""Bounded exact observed license-file byte corpus; never a license conclusion.

Only already inventoried path identities are read from the three local build
distribution roots. No network, arbitrary file enumeration or installation.
The separate sidecar does not change the schema-7 ZIP or its assembly inputs.
"""
import base64
import hashlib
import json
from pathlib import Path
import re

from selected_dependency_inventory import validate_license_observations
from selected_quarantine_package import MAX_INVENTORY, bounded_read, strict_json

PATH = "selected-observed-license-notices.json"
MARKER = "THERMION_SELECTED_OBSERVED_LICENSE_NOTICES "
SCOPE = "SELECTED_OBSERVED_LICENSE_FILE_BYTES_PARTIAL_NO_LICENSE_CONCLUSION"
MAX_FILE = 1024 * 1024
MAX_TOTAL = 8 * 1024 * 1024
MAX_ROWS = 256
MAX_PATH = 1024
MAX_SIDECAR = 4 * ((MAX_TOTAL + 2 * MAX_ROWS + 2) // 3) + (6 * MAX_PATH + 256) * MAX_ROWS + 4096
ROOTS = ("sdk", "managed", "toolchain")
FLAGS = {"complete_sbom": False, "license_review_complete": False,
         "effective_license_determined": False, "artifact_uploaded": False,
         "release_authorized": False}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def identity(raw):
    return {"bytes": len(raw), "sha256": sha(raw)}


def digest(value, length=64):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{%d}" % length, value) is not None


def canonical(value):
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                       allow_nan=False) + "\n").encode("ascii")


def inventory_observations(raw):
    require(type(raw) is bytes and 0 < len(raw) <= MAX_INVENTORY, "notice inventory outside limits")
    inv = strict_json(raw)
    require(isinstance(inv, dict) and digest(inv.get("source_commit"), 40)
            and inv["source_commit"] != "0" * 40, "notice inventory source identity")
    distribution = inv["license_file_evidence"]
    toolchain = inv["sbom_evidence"]["toolchain_license_file_evidence"]
    validate_license_observations(distribution, "build_distribution", inv["sdk_component_dispositions"])
    validate_license_observations(toolchain, "toolchain")
    require(not set(distribution) & set(toolchain), "notice path overlap")
    expected = {**distribution, **toolchain}
    require(0 < len(expected) <= MAX_ROWS, "notice row count outside limits")
    require(all(len(name.encode("utf-8")) <= MAX_PATH and x["bytes"] <= MAX_FILE
                for name, x in expected.items()), "notice file/path outside limits")
    require(sum(x["bytes"] for x in expected.values()) <= MAX_TOTAL, "notice aggregate outside limits")
    return inv["source_commit"], expected


def header(raw):
    source, expected = inventory_observations(raw)
    return {"schema_version": 1, "scope": SCOPE, "source_commit": source,
            "inventory_sha256": sha(raw), **FLAGS}, expected


def build_notices(inventory_raw, roots):
    meta, expected = header(inventory_raw)
    require(set(roots) == set(ROOTS), "invalid observed notice roots")
    # Canonical names are inventory-derived and already validated against
    # their domain. Use the no-symlink descriptor walk, not a permissive
    # resolve() of the input, to refuse ancestor/leaf substitution.
    bases = {name: Path(root) for name, root in roots.items()}
    require(all(base.is_absolute() for base in bases.values()) and
            len(set(bases.values())) == len(ROOTS), "invalid observed notice root paths")
    rows = {}
    for name, record in sorted(expected.items()):
        root, rel = name.split("/", 1)
        content = bounded_read(bases[root] / rel, record["bytes"], strict=True)
        require(identity(content) == record, "observed notice identity changed: " + name)
        rows[name] = {**record, "base64": base64.b64encode(content).decode("ascii")}
    raw = canonical({**meta, "files": rows})
    return raw, verify_notices(raw, inventory_raw)


def verify_notices(raw, inventory_raw):
    meta, expected = header(inventory_raw)
    require(type(raw) is bytes and 0 < len(raw) <= MAX_SIDECAR, "notice sidecar outside limits")
    obj = strict_json(raw)
    require(isinstance(obj, dict) and set(obj) == set(meta) | {"files"}
            and all(type(obj[k]) is type(v) and obj[k] == v for k, v in meta.items()),
            "notice sidecar scope or inventory identity mismatch")
    rows = obj["files"]
    require(isinstance(rows, dict) and set(rows) == set(expected), "observed notice coverage mismatch")
    for name, record in expected.items():
        row = rows[name]
        require(isinstance(row, dict) and set(row) == {"bytes", "sha256", "base64"}
                and type(row["bytes"]) is int and row["bytes"] == record["bytes"]
                and row["sha256"] == record["sha256"] and isinstance(row["base64"], str)
                and len(row["base64"]) == 4 * ((record["bytes"] + 2) // 3),
                "observed notice row mismatch: " + name)
        content = base64.b64decode(row["base64"], validate=True)
        require(base64.b64encode(content).decode("ascii") == row["base64"]
                and identity(content) == record, "observed notice byte mismatch: " + name)
    require(canonical(obj) == raw, "noncanonical notice sidecar")
    by_root = {root: sum(name.startswith(root + "/") for name in expected) for root in ROOTS}
    return {"path": PATH, "scope": SCOPE, "source_commit": meta["source_commit"],
            "inventory_sha256": meta["inventory_sha256"], **identity(raw),
            "file_count": len(expected), "file_counts": by_root,
            "empty_file_count": sum(x["bytes"] == 0 for x in expected.values()),
            "raw_bytes": sum(x["bytes"] for x in expected.values()), **FLAGS}


def validate_notice_summary(summary, source, inventory_sha256):
    """Check trusted receipt marker shape and boundaries (not raw bytes)."""
    expected_keys = {"path", "scope", "source_commit", "inventory_sha256", "bytes", "sha256",
                     "file_count", "file_counts", "empty_file_count", "raw_bytes"} | set(FLAGS)
    require(isinstance(summary, dict) and set(summary) == expected_keys and
            summary["path"] == PATH and summary["scope"] == SCOPE and
            summary["source_commit"] == source and summary["inventory_sha256"] == inventory_sha256 and
            digest(summary["sha256"]) and all(summary[k] is False for k in FLAGS),
            "receipt notice identity or scope invalid")
    limits = (("bytes", 1, MAX_SIDECAR), ("file_count", 1, MAX_ROWS),
              ("empty_file_count", 0, MAX_ROWS), ("raw_bytes", 0, MAX_TOTAL))
    require(all(type(summary[key]) is int and lo <= summary[key] <= hi for key, lo, hi in limits),
            "receipt notice size/count outside limits")
    counts = summary["file_counts"]
    require(isinstance(counts, dict) and set(counts) == set(ROOTS) and
            all(type(n) is int and 0 <= n <= MAX_ROWS for n in counts.values()) and
            sum(counts.values()) == summary["file_count"] and
            summary["empty_file_count"] <= summary["file_count"],
            "receipt notice domain counts invalid")
