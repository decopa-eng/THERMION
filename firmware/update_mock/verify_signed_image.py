"""Offline Ed25519 fixture-manifest verification; never device admission."""
from dataclasses import dataclass
import hashlib
import hmac
from pathlib import Path
import re
import subprocess
import tempfile

from inspect_esp_image import inspect_image, MAX_INSPECTION_BYTES

# Linux host fixture, not the ESP secure-boot format or a release trust store.
OPENSSL = "/usr/bin/openssl"
SPKI_PREFIX = bytes.fromhex("302a300506032b6570032100")
MAX_MANIFEST = 256
MAX_GENERATION = (1 << 64) - 1
PATTERN = re.compile(
    rb"THERMION-OFFLINE-IMAGE-V1\ntarget=esp32c3\nkind=single-image-fixture\n"
    rb"generation=([1-9][0-9]{0,19})\nsize=([1-9][0-9]{0,7})\n"
    rb"sha256=([0-9a-f]{64})\n"
)


@dataclass(frozen=True)
class SignedResult:
    status: str
    signature_verified: bool = False
    artifact_matches: bool = False
    structure_matches: bool = False
    write_authorized: bool = False


def _signature_matches(manifest, signature, public_key):
    # Private temporary directory; the bounded exact bytes are verified,
    # never caller-controlled file paths. No private signing key is accepted.
    with tempfile.TemporaryDirectory(prefix="thm-verify-") as directory:
        root = Path(directory)
        (root / "manifest").write_bytes(manifest)
        (root / "signature").write_bytes(signature)
        (root / "key").write_bytes(public_key)
        result = subprocess.run(
            [OPENSSL, "pkeyutl", "-verify", "-rawin", "-pubin",
             "-keyform", "DER", "-inkey", str(root / "key"),
             "-in", str(root / "manifest"), "-sigfile", str(root / "signature")],
            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL, timeout=10, check=False,
            env={"PATH": "/usr/bin:/bin", "OPENSSL_CONF": "/dev/null", "LC_ALL": "C"},
        )
        return result.returncode == 0


def verify_signed_image(manifest, signature, public_key, trusted_key_sha256,
                        expected_generation, image):
    """Check immutable bytes against a separately trusted key fingerprint.

    Expected generation is a caller-supplied exact binding, not an anti-rollback
    ledger. The host and OpenSSL executable must be trusted. No real device
    identity, release key provisioning, revocation, secure boot or authority.
    """
    if (type(manifest) is not bytes or not 0 < len(manifest) <= MAX_MANIFEST
            or type(image) is not bytes or not 0 < len(image) <= MAX_INSPECTION_BYTES
            or type(signature) is not bytes or len(signature) != 64
            or type(public_key) is not bytes or len(public_key) != 44
            or not public_key.startswith(SPKI_PREFIX)):
        return SignedResult("invalid_input")
    if (type(trusted_key_sha256) is not str
            or re.fullmatch(r"[0-9a-f]{64}", trusted_key_sha256) is None
            or type(expected_generation) is not int
            or not 0 < expected_generation <= MAX_GENERATION):
        return SignedResult("invalid_trust_context")
    match = PATTERN.fullmatch(manifest)
    if match is None:
        return SignedResult("invalid_manifest")
    generation, size = int(match[1]), int(match[2])
    if generation != expected_generation or generation > MAX_GENERATION:
        return SignedResult("generation_mismatch")
    if not 0 < size <= MAX_INSPECTION_BYTES:
        return SignedResult("invalid_manifest")
    if not hmac.compare_digest(hashlib.sha256(public_key).hexdigest(), trusted_key_sha256):
        return SignedResult("untrusted_key")
    try:
        verified = _signature_matches(manifest, signature, public_key)
    except (OSError, subprocess.SubprocessError):
        return SignedResult("verifier_unavailable")
    if not verified:
        return SignedResult("signature_mismatch")
    if len(image) != size or not hmac.compare_digest(
            hashlib.sha256(image).hexdigest().encode("ascii"), match[3]):
        return SignedResult("artifact_mismatch", signature_verified=True)
    structure = inspect_image(image)
    if structure.status != "structure_matches" or not structure.appended_hash:
        return SignedResult("unsupported_structure", True, True)
    return SignedResult("signed_fixture_matches", True, True, True)
