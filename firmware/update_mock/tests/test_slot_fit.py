"""Test the independent immutable-byte correlation boundary."""
import hashlib
import unittest
from unittest.mock import patch

import assess_slot_fit as fit
from test_partition_table import entry, sealed
from test_esp_image import fixture


def digest(data):
    return hashlib.sha256(data).hexdigest()


class SlotFitTests(unittest.TestCase):
    def setUp(self):
        self.table = sealed(entry(b"ota_0", subtype=16), entry(b"ota_1", subtype=17, offset=0x110000))
        self.image = fixture()

    def assess(self, table=None, image=None, **kwargs):
        table = self.table if table is None else table
        image = self.image if image is None else image
        expected = dict(flash_size=0x400000, table_offset=0x8000, label="ota_0",
                        expected_subtype=16, expected_table_sha256=digest(table),
                        expected_image_sha256=digest(image))
        expected.update(kwargs)
        return fit.assess_slot_fit(table, image, **expected)

    def reject(self, status, **kwargs):
        self.assertEqual(self.assess(**kwargs), fit.SlotFit(status))

    def test_exact_fit_identity_and_no_authority(self):
        self.assertEqual(self.assess(), fit.SlotFit("raw_bytes_fit", 0x100000, len(self.image)))
        self.assertEqual(self.assess(label="ota_1", expected_subtype=17),
                         fit.SlotFit("raw_bytes_fit", 0x100000, len(self.image)))
        result = self.assess()
        self.assertFalse(result.authenticated)
        self.assertFalse(result.active_slot_verified)
        self.assertFalse(result.write_authorized)

    def test_capacity_exact_and_overflow(self):
        table = sealed(entry(b"ota_0", size=4096))
        # One segment: 24+8 header bytes, payload, padding/checksum, 32 hash.
        exact = fixture((b"a"*4031,))
        bigger = fixture((b"a"*4032,))
        self.assertEqual(len(exact), 4096)
        self.assertEqual(len(bigger), 4112)
        self.assertEqual(self.assess(table=table, image=exact), fit.SlotFit("raw_bytes_fit", 4096, 4096))
        self.reject("exceeds_capacity", table=table, image=bigger)

    def test_stale_and_substituted_identities(self):
        alternate = sealed(entry(b"ota_0", size=0x80000))
        self.reject("table_identity_mismatch", table=alternate, expected_table_sha256=digest(self.table))
        self.reject("image_identity_mismatch", image=fixture((b"abce",)),
                    expected_image_sha256=digest(self.image))
        self.reject("table_identity_mismatch", expected_table_sha256="0"*64)
        self.reject("image_identity_mismatch", expected_image_sha256="0"*64)

    def test_bad_table_even_with_matching_digest(self):
        raw = bytearray(self.table)
        raw[80] ^= 1
        self.reject("table_rejected", table=bytes(raw))
        self.reject("table_rejected", table_offset=0x10000)
        self.reject("table_rejected", flash_size=0x100000)

    def test_missing_and_unsupported_slot(self):
        self.reject("slot_missing", label="missing")
        self.reject("unsupported_slot", expected_subtype=17)
        for row in (entry(b"ota_0", subtype=0), entry(b"ota_0", kind=1, subtype=16),
                    entry(b"ota_0", flags=1), entry(b"ota_0", flags=2), entry(b"ota_0", flags=3)):
            self.reject("unsupported_slot", table=sealed(row))

    def test_duplicate_ota_subtype(self):
        t = sealed(entry(b"ota_0"), entry(b"other", offset=0x110000))
        self.reject("ambiguous_slot", table=t)
        self.reject("ambiguous_slot", table=t, label="other")

    def test_bad_image_even_with_matching_digest(self):
        self.reject("image_rejected", image=fixture(appended=False))
        self.reject("image_rejected", image=fixture(chip=0))
        self.reject("image_rejected", image=self.image[:-1])
        self.reject("image_rejected", image=self.image+b"\xff")
        self.reject("image_rejected", image=self.image[:-1]+bytes([self.image[-1]^1]))

    def test_invalid_input(self):
        for label in ("", "a"*17, "a b", "\x00", "ş", 1):
            self.reject("invalid_input", label=label)
        for subtype in (True, 0, 15, 32, 16.0):
            self.reject("invalid_input", expected_subtype=subtype)
        for value in ("", "F"*64, "a"*63, None):
            self.reject("invalid_input", expected_table_sha256=value)
            self.reject("invalid_input", expected_image_sha256=value)
        self.reject("invalid_input", table=bytearray(self.table))
        self.reject("invalid_input", image=bytearray(self.image))
        self.reject("invalid_input", image=b"")
        self.reject("invalid_input", table=self.table[:-1])

    def test_rejections_prevent_later_stage(self):
        with patch.object(fit, "inspect_table", side_effect=AssertionError("table parsed")):
            self.reject("table_identity_mismatch", expected_table_sha256="0"*64)
        with patch.object(fit, "inspect_image", side_effect=AssertionError("image parsed")):
            self.reject("image_identity_mismatch", expected_image_sha256="0"*64)
            self.reject("slot_missing", label="missing")
            self.reject("table_rejected", flash_size=0x100000)


if __name__ == "__main__":
    unittest.main()
