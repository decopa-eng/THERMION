"""Read-only generated unsigned C3 app integrity; no target or write capability."""
import hashlib
import re
import struct
import zlib
from esptool.util import FatalError
from esptool import __version__ as esptool_version
from esptool.bin_image import LoadFirmwareImage

# Selected ESP32-C3 app virtual address classes. Deliberately no mapping
# of RAM aliases to physical SRAM, no device geometry or execute proof.
# The mapped-flash windows are the same C3 range used for the DROM asset;
# linked RTC data is permitted in its own small virtual window.
_C3_LOAD_WINDOWS = (
    ("DROM", 0x3c000000, 0x3c800000),
    ("DRAM", 0x3fc80000, 0x3fce0000),
    ("IRAM", 0x4037c000, 0x403e0000),
    ("IROM", 0x42000000, 0x42800000),
    ("RTC", 0x50000000, 0x50002000),
)


def audit_segment_layout(app, image):
    """Observe actual SDK-parsed segments and reject unsafe/ambiguous metadata.

    Cross-check the parsed record bytes in their actual image offsets, classify
    only virtual intervals, and require the entrypoint in a loaded code-class
    interval. This is not proof of executable instructions, boot, physical RAM
    alias separation or device compatibility.
    """
    segments = image.segments
    if not 1 <= len(segments) <= 16 or app[1] != len(segments):
        raise ValueError("selected app segment inventory")
    pos, intervals, rows = 24, [], []
    for index, segment in enumerate(segments):
        addr, size = segment.addr, len(segment.data)
        if (segment.file_offs != pos or pos + 8 + size > image.data_length - 1
                or struct.unpack_from("<II", app, pos) != (addr, size)
                or app[pos+8:pos+8+size] != segment.data):
            raise ValueError("selected app segment file bounds")
        stop = addr + size
        if addr == 0:
            if any(segment.data):
                raise ValueError("selected app nonzero padding segment")
            region = "PADDING"
        else:
            region = next((name for name, low, high in _C3_LOAD_WINDOWS
                           if low <= addr < stop <= high), None)
            if region is None:
                raise ValueError("selected app segment virtual range")
            if any(addr < end and start < stop for start, end, _ in intervals):
                raise ValueError("selected app overlapping virtual segments")
            intervals.append((addr, stop, region))
        rows.append({"index": index, "header_offset": pos, "payload_offset": pos+8,
                     "load_address": addr, "bytes": size, "region": region,
                     "payload_sha256": hashlib.sha256(segment.data).hexdigest()})
        pos += 8 + size
    if ((pos + 16) // 16) * 16 != image.data_length or any(app[pos:image.data_length-1]):
        raise ValueError("selected app noncanonical checksum padding")
    entry = image.entrypoint
    entry_regions = [region for start, stop, region in intervals if start <= entry < stop]
    if entry % 2 or len(entry_regions) != 1 or entry_regions[0] not in ("IRAM", "IROM"):
        raise ValueError("selected app entrypoint outside loaded code")
    return {"scope": "EXACT_APP_VIRTUAL_SEGMENT_LAYOUT_ONLY",
            "segments": rows, "entrypoint": entry, "entry_region": entry_regions[0],
            "virtual_overlap_checked": True, "physical_alias_overlap_checked": False,
            "executable_instructions_verified": False, "device_compatibility_verified": False,
            "runtime_executed": False, "write_authorized": False}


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
    layout = audit_segment_layout(data, image)
    return {
        "scope": "EXACT_GENERATED_UNSIGNED_APP_INTEGRITY_ONLY",
        "app_segment_layout": layout,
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


# The preview is intentionally a small static local asset. Bound both
# compressed and decompressed evidence; never execute or render the content.
# Keep the limits of the existing firmware/web_ui/pack_asset.py contract.
MAX_STATIC_WEB_RAW_BYTES = 16 * 1024
MAX_STATIC_WEB_GZIP_BYTES = 8 * 1024


def audit_static_web_payload(app, segment_index, segment_offset, gzip_bytes, raw_bytes):
    """Recompute the exact compressed preview witness from selected app bytes."""
    if (type(app) is not bytes or not app
            or any(type(x) is not int for x in (segment_index,segment_offset,gzip_bytes,raw_bytes))
            or segment_index<0 or segment_offset<0
            or not 1<=gzip_bytes<=MAX_STATIC_WEB_GZIP_BYTES or not 1<=raw_bytes<=MAX_STATIC_WEB_RAW_BYTES):
        raise ValueError("invalid static preview witness bounds")
    try:
        image=LoadFirmwareImage("esp32c3",app)
        segment=image.segments[segment_index]
    except (FatalError,ValueError,struct.error,IndexError,TypeError) as exc:
        raise ValueError("invalid static preview segment") from exc
    stop=segment_offset+gzip_bytes
    address=segment.addr+segment_offset
    if stop>len(segment.data) or not 0x3c000000<=segment.addr<=address<address+gzip_bytes<=0x3c800000:
        raise ValueError("static preview outside selected app DROM")
    payload=segment.data[segment_offset:stop]
    # The pinned deterministic packer emits this exact gzip header.
    if payload[:10]!=bytes.fromhex("1f8b08000000000002ff"):
        raise ValueError("static preview gzip header mismatch")
    try:
        decoder=zlib.decompressobj(31)
        raw=decoder.decompress(payload,raw_bytes+1)
    except zlib.error as exc:
        raise ValueError("invalid static preview gzip stream") from exc
    if len(raw)!=raw_bytes or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:
        raise ValueError("static preview gzip bounds or trailing data mismatch")
    try:
        raw.decode("utf-8",errors="strict")
    except UnicodeDecodeError as exc:
        raise ValueError("static preview asset is not UTF-8") from exc
    if sum(seg.data.count(payload) for seg in image.segments)!=1 or any(raw in seg.data for seg in image.segments):
        raise ValueError("static preview payload uniqueness or raw identity mismatch")
    return {"scope":"EXACT_SELECTED_APP_DROM_GZIP_PAYLOAD_OBSERVATION_ONLY",
            "segment_index":segment_index,"segment_offset":segment_offset,"load_address":address,
            "gzip_bytes":gzip_bytes,"raw_bytes":raw_bytes,
            "gzip_sha256":hashlib.sha256(payload).hexdigest(),"raw_sha256":hashlib.sha256(raw).hexdigest()}


def recompute_elf_image_sections(app, layout, sections, elf_size, elf_sha256):
    """Bind packaged allocated-section metadata to actual app bytes.

    The linked ELF is not an archive member. Its file offsets and NOBITS
    declarations remain build observations, not independently proven by
    replaying this witness. Only file-backed app spans are corroborated.
    """
    from selected_retained_inputs import SECTION
    if (type(elf_size) is not int or elf_size <= 0
            or not isinstance(sections, dict) or not 1 <= len(sections) <= 256
            or not isinstance(elf_sha256, str) or not re.fullmatch(r"[0-9a-f]{64}", elf_sha256)):
        raise ValueError("invalid ELF section binding inputs")
    rows, files, loads = {}, [], []
    for name, section in sorted(sections.items()):
        row = section.get("linker_gap_evidence", {}).get("elf_section_row")
        match = SECTION.fullmatch(row) if isinstance(row, str) else None
        if not match or match[1] != name or "A" not in match[5]:
            raise ValueError("invalid ELF section binding row")
        kind, address, size = match[2], int(match[3], 16), int(match[4], 16)
        # The pinned readelf row is validated above; the fourth whitespace
        # field after the closing bracket is its file offset.
        offset = int(row.split("]", 1)[1].split()[3], 16)
        if (type(section.get("address")) is not int or section["address"] != address
                or type(section.get("elf_bytes")) is not int or section["elf_bytes"] != size
                or size <= 0 or address + size > 1 << 32 or offset > elf_size):
            raise ValueError("invalid ELF section binding bounds")
        record = {"type": kind, "address": address, "bytes": size, "elf_file_offset": offset}
        if kind == "NOBITS":
            record.update(disposition="NOBITS_METADATA_ONLY", app_chunks=[],
                          app_sha256=None, normalized_elf_sha256=None)
        elif kind in ("PROGBITS", "INIT_ARRAY", "FINI_ARRAY", "PREINIT_ARRAY"):
            if offset + size > elf_size or any(offset < end and start < offset+size for start,end in files):
                raise ValueError("ELF file-backed section bounds or overlap")
            files.append((offset, offset+size))
            if any(address < end and start < address+size for start,end in loads):
                raise ValueError("overlapping ELF file-backed virtual sections")
            loads.append((address, address+size))
            # elf2image may split an ELF section into non-adjacent file records
            # (actual C3 DRAM data spans two contiguous virtual segments).
            # Walk in virtual address order, requiring exact contiguous cover,
            # and retain the original file offset of every contributing chunk.
            cursor, chunks, payload_parts = address, [], []
            for segment in sorted(layout["segments"], key=lambda s:s["load_address"]):
                if segment["region"] == "PADDING":
                    continue
                low = segment["load_address"]
                high = low + segment["bytes"]
                if high <= cursor or low >= address+size:
                    continue
                if low > cursor:
                    raise ValueError("ELF file-backed section outside contiguous app payload")
                count = min(high, address+size) - cursor
                app_offset = segment["payload_offset"] + cursor-low
                part = app[app_offset:app_offset+count]
                if len(part) != count:
                    raise ValueError("ELF section app payload bounds")
                chunks.append({"segment_index":segment["index"],"address":cursor,
                               "app_file_offset":app_offset,"bytes":count,
                               "sha256":hashlib.sha256(part).hexdigest()})
                payload_parts.append(part)
                cursor += count
                if cursor == address+size:
                    break
            if cursor != address+size:
                raise ValueError("ELF file-backed section outside contiguous app payload")
            payload = b"".join(payload_parts)
            normalized = payload
            disposition = "EXACT_FILE_BACKED_APP_BYTES"
            if name == ".flash.appdesc":
                # The existing pinned C3 converter injects the ELF SHA-256
                # into the 32-byte descriptor placeholder after linking.
                if size != 256 or payload[:4] != bytes.fromhex("3254cdab") or payload[144:176].hex() != elf_sha256:
                    raise ValueError("ELF section app descriptor injection identity")
                normalized = payload[:144] + bytes(32) + payload[176:]
                disposition = "APP_DESCRIPTOR_ELF_HASH_PLACEHOLDER_NORMALIZED"
            record.update(disposition=disposition, app_chunks=chunks,
                          app_sha256=hashlib.sha256(payload).hexdigest(),
                          normalized_elf_sha256=hashlib.sha256(normalized).hexdigest())
        else:
            raise ValueError("unsupported allocated ELF section type")
        rows[name] = record
    if not files:
        raise ValueError("missing file-backed ELF app section")
    return {"scope": "FILE_BACKED_ELF_SECTION_TO_APP_BYTES_CORRELATION_ONLY",
            "sections": rows, "file_backed_bytes": sum(end-start for start,end in files),
            "file_backed_sections": len(files), "nobits_metadata_sections": len(rows)-len(files),
            "elf_sha256": elf_sha256, "elf_bytes": elf_size,
            "elf_contents_in_archive": False, "physical_memory_verified": False,
            "runtime_executed": False, "write_authorized": False}


def audit_elf_image_sections(app, layout, sections, elf, elf_sha256):
    """At the exact build, compare every file-backed slice to the real ELF."""
    if type(elf) is not bytes or hashlib.sha256(elf).hexdigest() != elf_sha256:
        raise ValueError("ELF section binding companion identity")
    witness = recompute_elf_image_sections(app, layout, sections, len(elf), elf_sha256)
    for record in witness["sections"].values():
        if record["normalized_elf_sha256"] is not None:
            offset, size = record["elf_file_offset"], record["bytes"]
            if hashlib.sha256(elf[offset:offset+size]).hexdigest() != record["normalized_elf_sha256"]:
                raise ValueError("actual linked ELF section differs from app bytes")
    return witness
