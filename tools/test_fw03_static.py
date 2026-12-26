"""Synthetic static comparisons, no actual product or device artifacts."""
import hashlib
import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from check_fw03_static import observe, config_geometry, load_pair, read_manifest, read_exact
from measure_elf import fixture
from static_artifact_observation import executable_section_observation


def image(elf, payload_size=256):
    raw = bytearray(24)
    raw[0], raw[1], raw[23] = 0xe9, 1, 1
    raw[12:14] = b"\x05\x00"
    payload = bytearray(payload_size)
    payload[:4] = bytes.fromhex("3254cdab")
    payload[0x90:0xb0] = hashlib.sha256(elf).digest()
    raw.extend(struct.pack("<II", 0, len(payload)))
    raw.extend(payload)
    checksum = 0xef
    for b in payload:
        checksum ^= b
    raw.extend(b"\x00" * ((15-len(raw)) % 16))
    raw.append(checksum)
    return bytes(raw) + hashlib.sha256(raw).digest()


def table(size=0x1000, flags=0, subtype=0):
    row = struct.pack("<HBBII16sI", 0x50aa, 0, subtype, 0x10000, size, b"app", flags)
    md5 = b"\xeb\xeb" + b"\xff"*14 + hashlib.md5(row, usedforsecurity=False).digest()
    return (row + md5).ljust(0xc00, b"\xff")


def config():
    return (b'CONFIG_IDF_TARGET="esp32c3"\nCONFIG_LIBC_PICOLIBC=y\n'
            b'CONFIG_ESPTOOLPY_FLASHSIZE="4MB"\nCONFIG_PARTITION_TABLE_OFFSET=0x8000\n')


def pair():
    elf = bytes(fixture())
    changed = bytearray(elf)
    changed[400] ^= 1
    changed = bytes(changed)
    return {k: {"elf": e, "bin": image(e, n), "sdkconfig": config(), "partition_table": table()}
            for k, e, n in (("baseline", elf, 256), ("candidate", changed, 240))}


class StaticTests(unittest.TestCase):
    def test_matched_bytes_and_delta(self):
        result = observe(pair(), "app")
        self.assertEqual(result["candidate_minus_baseline"]["image_bytes"], -16)
        self.assertEqual(result["candidate_minus_baseline"]["allocated_file_backed_bytes"], 0)
        for key in ("device_geometry_verified", "effective_toolchain_verified", "feature_equivalence_verified",
                    "map_provider_verified", "elf_payload_equivalence_verified", "authenticated", "product_acceptance", "checkpoint_closed",
                    "physical_operation_authorized"):
            self.assertIs(result[key], False)

    def test_mismatched_configuration_and_table(self):
        for key, value in (("sdkconfig", config()+b"\n"), ("partition_table", table(0x2000))):
            data = pair()
            data["candidate"][key] = value
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "differs"):
                observe(data, "app")

    def test_invalid_configuration(self):
        for raw in (config()+b"CONFIG_LIBC_PICOLIBC=y\n", config().replace(b"esp32c3", b"esp32"),
                    config().replace(b'"4MB"', b'"unknown"')):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                config_geometry(raw)

    def test_corrupt_image_and_wrong_elf(self):
        data = pair()
        data["candidate"]["bin"] = data["baseline"]["bin"]
        with self.assertRaisesRegex(ValueError, "embedded ELF digest"):
            observe(data, "app")
        data = pair()
        data["candidate"]["bin"] = data["candidate"]["bin"][:-1]
        with self.assertRaisesRegex(ValueError, "image structure"):
            observe(data, "app")

    def test_invalid_elf(self):
        data = pair()
        data["candidate"]["elf"] = b"not ELF"
        with self.assertRaises(ValueError):
            observe(data, "app")

    def test_partition_integrity_and_capacity(self):
        for raw in (table(flags=1), table(subtype=1), table()[:-1]):
            data = pair()
            for side in data.values():
                side["partition_table"] = raw
            with self.subTest(raw=len(raw)), self.assertRaises(ValueError):
                observe(data, "app")
        data = pair()
        data["candidate"]["bin"] = image(data["candidate"]["elf"], 4096)
        with self.assertRaisesRegex(ValueError, "exceeds declared capacity"):
            observe(data, "app")

    def test_explicit_label(self):
        with self.assertRaisesRegex(ValueError, "explicit application partition"):
            observe(pair(), "unknown")

    def test_file_intake_identity_and_aliases(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            manifest = {"schema_version": 1, "scope": "UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY",
                        "checkpoint": "FW-03"}
            data = pair()
            for side, values in data.items():
                artifacts = {}
                for role, raw in values.items():
                    name = side + "-" + role
                    (root / name).write_bytes(raw)
                    artifacts[role] = {"file": name, "bytes": len(raw),
                                       "sha256": hashlib.sha256(raw).hexdigest()}
                manifest[side] = {"artifacts": artifacts}
            self.assertEqual(load_pair(root, manifest), data)
            item = manifest["candidate"]["artifacts"]["bin"]
            item["file"] = manifest["baseline"]["artifacts"]["bin"]["file"].upper()
            with self.assertRaisesRegex(ValueError, "reused"):
                load_pair(root, manifest)
            metadata = manifest["baseline"]["artifacts"]["elf"]
            (root / metadata["file"]).write_bytes(b"x" * metadata["bytes"])
            with self.assertRaisesRegex(ValueError, "identity mismatch"):
                read_exact(root, metadata)
            (root / "link").symlink_to(root / metadata["file"])
            with self.assertRaises(OSError):
                read_exact(root, {**metadata, "file": "link"})
            with self.assertRaisesRegex(ValueError, "artifact metadata"):
                read_exact(root, {**metadata, "file": "../escape"})

    def test_manifest_duplicate_and_nonregular_rejected(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            p = root / "manifest.json"
            p.write_text('{"schema_version":1,"schema_version":1}')
            with self.assertRaisesRegex(ValueError, "duplicate"):
                read_manifest(p)
            with self.assertRaises((ValueError, OSError)):
                read_manifest(root)

    def test_short_first_segment_rejected(self):
        data = pair()
        data["candidate"]["bin"] = image(data["candidate"]["elf"], 128)
        with self.assertRaisesRegex(ValueError, "application descriptor"):
            observe(data, "app")

    def test_invalid_pair_role_types(self):
        for bad in (None, [], {"baseline": None, "candidate": {}},
                    {"baseline": {**pair()["baseline"], "elf": 1},
                     "candidate": pair()["candidate"]}):
            with self.subTest(bad_type=type(bad)), self.assertRaises(ValueError):
                observe(bad, "app")

    def test_two_ota_slots_require_explicit_label(self):
        # Independent synthetic geometry: different capacities, not a device map.
        rows = b"".join(struct.pack("<HBBII16sI", 0x50aa, 0, subtype, offset, size, label, 0)
                        for subtype, offset, size, label in (
                            (0x10, 0x10000, 0x10000, b"first"),
                            (0x11, 0x20000, 0x20000, b"second")))
        raw = (rows + b"\xeb\xeb" + b"\xff"*14 +
               hashlib.md5(rows, usedforsecurity=False).digest()).ljust(0xc00, b"\xff")
        data = pair()
        for side in data.values():
            side["partition_table"] = raw
        for label, capacity in (("first", 0x10000), ("second", 0x20000)):
            result = observe(data, label)
            self.assertEqual(result["application_capacity_bytes"], capacity)
            self.assertIs(result["device_geometry_verified"], False)
            self.assertIs(result["physical_operation_authorized"], False)
        with self.assertRaisesRegex(ValueError, "explicit application partition"):
            observe(data, "factory")

    def test_duplicate_ota_subtype_rejected(self):
        rows = b"".join(struct.pack("<HBBII16sI", 0x50aa, 0, 0x10, offset, 0x10000, label, 0)
                        for offset, label in ((0x10000, b"first"), (0x20000, b"second")))
        raw = (rows + b"\xeb\xeb" + b"\xff"*14 +
               hashlib.md5(rows, usedforsecurity=False).digest()).ljust(0xc00, b"\xff")
        data = pair()
        for side in data.values():
            side["partition_table"] = raw
        with self.assertRaises(ValueError):
            observe(data, "first")

    def test_executable_bytes_match_and_rehashed_mutation(self):
        elf = bytes(fixture())
        def pack(payload):
            raw = bytearray(24)
            raw[0], raw[1], raw[23] = 0xe9, 1, 1
            raw[12:14] = b"\x05\x00"
            raw.extend(struct.pack("<II", 0x42000000, len(payload)))
            raw.extend(payload)
            checksum = 0xef
            for b in payload:
                checksum ^= b
            raw.extend(b"\x00" * ((15-len(raw)) % 16))
            raw.append(checksum)
            return bytes(raw) + hashlib.sha256(raw).digest()
        payload = elf[400:416]
        result = executable_section_observation(elf, pack(payload))
        self.assertTrue(result["complete_executable_section_match"])
        self.assertEqual(result["exact_matched_bytes"], 16)
        self.assertFalse(result["elf_payload_equivalence_verified"])
        changed = bytes([payload[0] ^ 1]) + payload[1:]
        result = executable_section_observation(elf, pack(changed))
        self.assertEqual(result["records"][0]["status"], "BYTE_MISMATCH")
        self.assertFalse(result["complete_executable_section_match"])

    def test_executable_unmapped_and_partial(self):
        elf = bytes(fixture())
        self.assertEqual(executable_section_observation(elf, image(elf))["records"][0]["status"],
                         "NOT_MAPPED")
        raw = bytearray(24)
        raw[0], raw[1] = 0xe9, 1
        raw[12:14] = b"\x05\x00"
        raw.extend(struct.pack("<II", 0x42000000, 4))
        raw.extend(b"\x00"*4)
        raw.extend(b"\x00"*((15-len(raw))%16))
        raw.append(0xef)
        result = executable_section_observation(elf, bytes(raw))
        self.assertEqual(result["records"][0]["status"], "PARTIAL_MAPPING")

    def test_executable_ambiguous_and_wrap(self):
        elf = bytes(fixture())
        def pack(addresses):
            raw = bytearray(24)
            raw[0], raw[1] = 0xe9, len(addresses)
            raw[12:14] = b"\x05\x00"
            for address in addresses:
                raw.extend(struct.pack("<II", address, 16))
                raw.extend(b"\x00"*16)
            raw.extend(b"\x00"*((15-len(raw))%16))
            raw.append(0xef)
            return bytes(raw)
        result = executable_section_observation(elf, pack([0x42000000, 0x42000000]))
        self.assertEqual(result["records"][0]["status"], "AMBIGUOUS_OR_SPLIT")
        with self.assertRaisesRegex(ValueError, "address wrap"):
            executable_section_observation(elf, pack([0xfffffff8]))

    def test_entry_must_be_in_unique_matched_section(self):
        def pack(entry):
            raw = bytearray(24)
            raw[0], raw[1] = 0xe9, 1
            raw[12:14] = b"\x05\x00"
            struct.pack_into("<I", raw, 4, entry)
            raw.extend(struct.pack("<II", 0x42000000, 16))
            raw.extend(b"\0"*16)
            raw.extend(b"\0"*((15-len(raw))%16))
            raw.append(0xef)
            return bytes(raw)
        elf = fixture()
        for entry, image_entry, expected in (
                (0x42000000, 0x42000000, True),
                (0x4200000f, 0x4200000f, True),
                (0x42000010, 0x42000010, False),
                (0, 0, False),
                (0x42000000, 0x42000004, False)):
            struct.pack_into("<I", elf, 24, entry)
            r = executable_section_observation(bytes(elf), pack(image_entry))
            with self.subTest(entry=entry, image_entry=image_entry):
                self.assertTrue(r["complete_executable_section_match"])
                self.assertEqual(r["entry_in_unique_matched_executable_section"], expected)
                self.assertEqual(r["unambiguous_executable_section_and_entry_match"], expected)

    def test_overlapping_elf_executable_ranges_not_unambiguous(self):
        elf = fixture()
        struct.pack_into("<I", elf, 24, 0x42000000)
        # Reuse a synthetic section-table row to model an overlapping range,
        # without altering any actual target artifact or partition layout.
        row = 128 + 3*40
        struct.pack_into("<IIIII", elf, row+4, 1, 6, 0x42000004, 404, 12)
        raw = bytearray(24)
        raw[0], raw[1] = 0xe9, 1
        raw[12:14] = b"\x05\x00"
        struct.pack_into("<I", raw, 4, 0x42000000)
        raw.extend(struct.pack("<II", 0x42000000, 16))
        raw.extend(elf[400:416])
        raw.extend(b"\0"*((15-len(raw))%16))
        raw.append(0xef)
        r = executable_section_observation(bytes(elf), bytes(raw))
        self.assertEqual(r["exact_matched_sections"], 2)
        self.assertTrue(r["complete_executable_section_match"])
        self.assertTrue(r["entry_in_unique_matched_executable_section"])
        self.assertFalse(r["executable_section_ranges_nonoverlapping"])
        self.assertFalse(r["unambiguous_executable_section_and_entry_match"])


if __name__ == "__main__":
    unittest.main()
