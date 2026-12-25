import hashlib
import struct
import unittest

from inspect_esp_image import ImageStructure, inspect_image, MAX_INSPECTION_BYTES


def fixture(segments=(b"abcd",), appended=True, chip=5):
    # Original test data only; no vendor firmware or executable payload.
    header = bytearray(24)
    header[0:2] = bytes((0xe9, len(segments)))
    header[12:14] = struct.pack("<H", chip)
    header[23] = int(appended)
    data = header
    checksum = 0xef
    for payload in segments:
        data.extend(struct.pack("<II", 0, len(payload)))
        data.extend(payload)
        for value in payload:
            checksum ^= value
    while len(data) % 16 != 15:
        data.append(0)
    data.append(checksum)
    if appended:
        data.extend(hashlib.sha256(data).digest())
    return bytes(data)


class ImageTests(unittest.TestCase):
    def test_known_layout(self):
        raw = fixture()
        self.assertEqual(len(raw), 80)
        self.assertEqual(raw[47], 0xef ^ 97 ^ 98 ^ 99 ^ 100)
        self.assertEqual(inspect_image(raw), ImageStructure("structure_matches", 1, True))

    def test_without_hash(self):
        self.assertEqual(inspect_image(fixture(appended=False)),
                         ImageStructure("structure_matches", 1, False))

    def test_all_padding_residues(self):
        for n in range(1, 65):
            for appended in (False, True):
                with self.subTest(n=n, appended=appended):
                    self.assertEqual(inspect_image(fixture((bytes(range(n)),), appended)),
                                     ImageStructure("structure_matches", 1, appended))

    def test_multiple_and_zero_length(self):
        self.assertEqual(inspect_image(fixture((b"", b"abc", b"xyz"))),
                         ImageStructure("structure_matches", 3, True))
        self.assertEqual(inspect_image(fixture((b"a",)*16)),
                         ImageStructure("structure_matches", 16, True))

    def test_every_truncated_prefix(self):
        for appended in (False, True):
            raw = fixture((b"abcd", b"efgh"), appended)
            for n in range(len(raw)):
                self.assertNotEqual(inspect_image(raw[:n]).status, "structure_matches")

    def test_wrong_magic(self):
        raw = bytearray(fixture()); raw[0] = 0
        self.assertEqual(inspect_image(bytes(raw)).status, "wrong_magic")

    def test_wrong_chip(self):
        self.assertEqual(inspect_image(fixture(chip=0)).status, "wrong_chip")

    def test_segment_counts(self):
        for n in (0, 17, 255):
            raw = bytearray(fixture()); raw[1] = n
            self.assertEqual(inspect_image(bytes(raw)).status, "segment_count")

    def test_hash_flag(self):
        raw = bytearray(fixture()); raw[23] = 2
        self.assertEqual(inspect_image(bytes(raw)).status, "unknown_hash_flag")

    def test_excess_length(self):
        raw = bytearray(fixture()); raw[28:32] = b"\xff"*4
        self.assertEqual(inspect_image(bytes(raw)).status, "truncated_segment")

    def test_nonzero_padding(self):
        raw = bytearray(fixture()); raw[36] = 1
        self.assertEqual(inspect_image(bytes(raw)).status, "nonzero_padding")

    def test_xor_corruption(self):
        raw = bytearray(fixture()); raw[32] ^= 1
        self.assertEqual(inspect_image(bytes(raw)).status, "checksum_mismatch")

    def test_header_corruption_detected_by_hash(self):
        raw = bytearray(fixture()); raw[4] ^= 1
        self.assertEqual(inspect_image(bytes(raw)).status, "appended_hash_mismatch")

    def test_hash_corruption(self):
        raw = bytearray(fixture()); raw[-1] ^= 1
        self.assertEqual(inspect_image(bytes(raw)).status, "appended_hash_mismatch")

    def test_trailing_data(self):
        for appended in (False, True):
            for tail in (b"\x00", b"\xff"*4096, fixture()):
                self.assertEqual(inspect_image(fixture(appended=appended)+tail).status,
                                 "unsupported_trailing_data")

    def test_input_and_limit(self):
        self.assertEqual(inspect_image(bytearray(fixture())).status, "invalid_input")
        self.assertEqual(inspect_image(b"\x00"*(MAX_INSPECTION_BYTES+1)).status, "inspection_limit")


if __name__ == "__main__":
    unittest.main()
