"""Read-only offline identity correlation. Never establishes installed state."""
from selected_receipt import extract_anchor, require, equal, digest, count
from selected_quarantine_package import strict_json

SCOPE = "OFFLINE_RECOVERY_PREREQUISITE_METADATA_ONLY"


def nonzero_digest(value):
    return digest(value) and value != "0" * 64


def _inspect_build_identity(raw, trusted_receipt_digest):
    # The existing verifier binds the exact source, CI, package and recovery
    # anchor; this adds cross-binding of the partition and image observations.
    anchor = extract_anchor(raw, trusted_receipt_digest)
    r = strict_json(raw)
    target = r["target"]
    selected = target["selected_runtime"]
    image = selected["image_identity"]
    table = selected["generated_partition_fit"]
    require(image["scope"] == "EXACT_GENERATED_UNSIGNED_APP_INTEGRITY_ONLY"
            and image["checksum_matches"] is True
            and image["validation_digest_matches"] is True
            and image["elf_identity_matches"] is True
            and all(image[k] is False for k in ("authenticated", "device_compatibility_verified",
                                               "product_acceptance", "write_authorized"))
            and nonzero_digest(selected["image_sha256"])
            and selected["image_sha256"] == image["image_sha256"]
            == anchor.package["member_sha256"]["selected-app.bin"]
            and image["embedded_elf_sha256"] == selected["elf_sha256"],
            "offline app identity mismatch")
    require(table["scope"] == "GENERATED_BUILD_TABLE_CAPACITY_ONLY"
            and all(table[k] is False for k in ("authenticated", "device_geometry_verified",
                                               "write_authorized", "ota_admitted"))
            and nonzero_digest(table["table_sha256"]) and count(table["table_bytes"], 1)
            and count(table["image_bytes"], 1) and table["image_bytes"] == selected["image_bytes"]
            and count(table["remaining_app_bytes"]) and count(table["app_slot"]["size"], 1)
            and table["image_bytes"] + table["remaining_app_bytes"] == table["app_slot"]["size"]
            and all(equal(a["outputs"]["partition_table"],
                          {"bytes": table["table_bytes"], "sha256": table["table_sha256"]})
                    for a in target["clean_reproducibility"]["attempts"]),
            "offline partition identity mismatch")
    return {"source_commit": anchor.source_commit, "image_sha256": image["image_sha256"],
            "partition_sha256": table["table_sha256"], "receipt_sha256": anchor.receipt_sha256}


def inspect_build_identity(raw, trusted_receipt_digest):
    try:
        return _inspect_build_identity(raw, trusted_receipt_digest)
    except (KeyError, TypeError, AttributeError, RecursionError) as exc:
        raise ValueError("incomplete offline build identity") from exc


def inspect_recovery_prerequisites(raw, trusted_receipt_digest, expected_board, evidence,
                                   now, maximum_age, expected_boot_generation):
    """Correlate generated references with independently supplied expectations.

    The input is metadata only. The verifier cannot authenticate the board,
    boot evidence, independent reviewer, local device, or physical flash.
    No transport, provider, hardware I/O, writes or authorization.
    """
    build = inspect_build_identity(raw, trusted_receipt_digest)
    if evidence is None:
        raise ValueError("missing boot and local identity evidence")
    fields = {"board", "build", "boot", "local", "physical_reference_sha256"}
    require(type(evidence) is dict and set(evidence) == fields, "invalid evidence fields")
    require(type(expected_board) is dict and set(expected_board) ==
            {"board", "variant", "hardware_revision", "board_record_sha256"}
            and all(count(expected_board[k], 1) for k in ("board", "variant", "hardware_revision"))
            and nonzero_digest(expected_board["board_record_sha256"])
            and equal(evidence["board"], expected_board), "unknown or foreign board")
    require(equal(evidence["build"], build), "wrong source/image/partition/receipt")
    boot, local = evidence["boot"], evidence["local"]
    require(type(boot) is dict and set(boot) ==
            {"generation", "observed_at", "validation", "security", "boot_record_sha256", "security_record_sha256"}
            and count(expected_boot_generation, 1) and equal(boot["generation"], expected_boot_generation)
            and count(boot["observed_at"])
            and boot["validation"] == "confirmed" and boot["security"] == "verified"
            and nonzero_digest(boot["boot_record_sha256"]) and nonzero_digest(boot["security_record_sha256"])
            and boot["boot_record_sha256"] != boot["security_record_sha256"],
            "missing or invalid boot/security evidence")
    require(type(local) is dict and set(local) ==
            {"generation", "observed_at", "board", "build", "local_record_sha256"}
            and equal(local["generation"], boot["generation"])
            and equal(local["observed_at"], boot["observed_at"])
            and equal(local["board"], expected_board) and equal(local["build"], build)
            and nonzero_digest(local["local_record_sha256"]),
            "local read-only identity mismatch")
    require(count(now) and count(maximum_age) and boot["observed_at"] <= now
            and now - boot["observed_at"] <= maximum_age, "missing, future or stale observation")
    refs = [expected_board["board_record_sha256"], boot["boot_record_sha256"],
            boot["security_record_sha256"], local["local_record_sha256"],
            evidence["physical_reference_sha256"]]
    require(all(nonzero_digest(x) for x in refs) and len(set(refs)) == len(refs),
            "missing or ambiguous evidence references")
    return {"scope": SCOPE, "build": build, "reference_metadata_consistent": True,
            "installed_image": None, "actual_board_verified": False, "actual_boot_verified": False,
            "actual_security_verified": False, "actual_recovery_verified": False,
            "independent_acceptance": False, "product_acceptance": False,
            "physical_operation_authorized": False, "write_authorized": False,
            "ota_admitted": False, "release_authorized": False}
