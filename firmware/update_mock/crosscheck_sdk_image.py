"""Cross-check only an SDK-generated, non-actuating link fixture in isolated CI."""
from dataclasses import asdict
import hashlib
import importlib.metadata
import json
from pathlib import Path
import re
import subprocess
import sys

from inspect_esp_image import inspect_image, MAX_INSPECTION_BYTES
from verify_artifact import verify_artifact

SDK_COMMIT = "051e4c4eb20346e043cdd47bc388fde75ff8af63"


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    # Only the fixed build output, no arbitrary path or device input.
    path = Path("/work/target/build/thm_wf04_target.bin")
    size = path.stat().st_size
    require(0 < size <= MAX_INSPECTION_BYTES, "unexpected generated image size")
    raw = path.read_bytes()
    require(len(raw) == size, "generated artifact changed")
    result = inspect_image(raw)
    require(result.status == "structure_matches" and result.appended_hash,
            f"generated image structure: {result}")
    # Version-specific documented CLI, offline image-info only.
    version = importlib.metadata.version("esptool")
    major = int(version.split(".")[0])
    require(major in (4, 5), f"unsupported esptool major: {version}")
    args = [sys.executable, "-m", "esptool", "--chip", "esp32c3",
            "image-info" if major == 5 else "image_info"]
    if major == 4:
        args += ["--version", "2"]
    output = subprocess.check_output(args + [str(path)], text=True)
    print(output)
    # Require explicit valid checksum and validation hash, not exit code alone.
    require(re.search(r"checksum[^\n]*\(valid\)", output, re.I),
            "SDK checksum validation missing")
    require(re.search(r"validation hash[^\n]*\(valid\)", output, re.I),
            "SDK digest validation missing")
    require(re.search(r"\b(?:segment count|segments)\s*:\s*"
                      + str(result.segments) + r"\b", output, re.I),
            "SDK segment inventory mismatch")
    sha = hashlib.sha256(raw).hexdigest()
    # This expectation is derived from the same generated artifact: read-path
    # correlation only, NOT independent trust or authenticity.
    require(verify_artifact(path, size, sha).status == "bytes_match",
            "generated artifact read correlation failed")
    mutations = {
        "header": raw[:4] + bytes([raw[4] ^ 1]) + raw[5:],
        "digest": raw[:-1] + bytes([raw[-1] ^ 1]),
        "truncation": raw[:-1],
        "trailing": raw + b"\0",
    }
    outcomes = {name: inspect_image(data).status for name, data in mutations.items()}
    require(outcomes == {"header": "appended_hash_mismatch",
                         "digest": "appended_hash_mismatch",
                         "truncation": "truncated_hash",
                         "trailing": "unsupported_trailing_data"}, outcomes)
    print("THERMION_WF14_SDK_IMAGE " + json.dumps({
        "scope": "GENERATED_NON_ACTUATING_ARTIFACT_ONLY",
        "sdk_commit": SDK_COMMIT, "esptool_version": version,
        "image_bytes": size, "image_sha256": sha,
        "structure": asdict(result), "sdk_checksum_valid": True,
        "sdk_validation_hash_valid": True, "sdk_segment_count_match": True,
        "read_correlation_only": True, "mutations": outcomes,
        "authenticated": False, "device_compatible": False,
        "physical_operation_authorized": False,
    }, sort_keys=True))


if __name__ == "__main__":
    main()
