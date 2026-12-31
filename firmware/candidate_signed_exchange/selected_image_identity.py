"""Read-only generated unsigned C3 app integrity; no target or write capability."""
import hashlib
import re
import struct
from esptool.util import FatalError
from esptool import __version__ as esptool_version
from esptool.bin_image import LoadFirmwareImage

def audit_image_identity(data, elf_sha256):
    # Use the SDK-installed image parser, not a second firmware parser or
    # a successful image-info exit code (invalid checksums can be printed).
    if esptool_version != "5.6.0":
        raise ValueError("unreviewed esptool version")
    if type(data) is not bytes or not data or not isinstance(elf_sha256, str) or not re.fullmatch(r"[0-9a-f]{64}", elf_sha256):
        raise ValueError("invalid selected image identity input")
    try:
        image = LoadFirmwareImage("esp32c3", data)
    except (FatalError, ValueError, struct.error, IndexError, TypeError) as exc:
        raise ValueError("selected image structure") from exc
    if image.chip_id != 5 or not image.segments:
        raise ValueError("selected image target")
    if image.checksum != image.calculate_checksum():
        raise ValueError("selected image checksum")
    if not image.append_digest or image.stored_digest != image.calc_digest:
        raise ValueError("selected image validation digest")
    # Ordinary unsigned selected app only: no appended signature, padding,
    # concatenated image or other bytes outside the validated image domain.
    if image.data_length + 32 != len(data):
        raise ValueError("selected image trailing bytes")
    # ESP-IDF esp_app_desc_t in the first DROM segment, SDK's ELF hash
    # injection at absolute image offset 0xb0. Match the exact local ELF.
    first = image.segments[0]
    desc = first.data[:256]
    if first.file_offs != 24 or not 0x3c000000 <= first.addr < 0x3c800000:
        raise ValueError("selected application descriptor location")
    if len(desc) != 256 or desc[:4] != bytes.fromhex("3254cdab"):
        raise ValueError("selected application descriptor header")
    if desc[48:80].split(bytes([0]), 1)[0] != b"thm_selected_runtime":
        raise ValueError("selected application descriptor project name")
    if desc[144:176].hex() != elf_sha256:
        raise ValueError("selected image ELF identity")
    return {
        "scope": "EXACT_GENERATED_UNSIGNED_APP_INTEGRITY_ONLY",
        "esptool_version": esptool_version, "chip_id": image.chip_id,
        "segment_count": len(image.segments), "entrypoint": image.entrypoint,
        "checksum": image.checksum, "checksum_matches": True,
        "validation_sha256": image.stored_digest.hex(),
        "validation_digest_matches": True,
        "validated_prefix_bytes": image.data_length,
        "trailing_bytes": 0, "project_name": "thm_selected_runtime",
        "embedded_elf_sha256": desc[144:176].hex(), "elf_identity_matches": True,
        "image_sha256": hashlib.sha256(data).hexdigest(),
        "authenticated": False, "device_compatibility_verified": False,
        "write_authorized": False, "product_acceptance": False,
    }

