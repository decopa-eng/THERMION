"""Focused selected capacity regression; parser internals tested separately."""
import hashlib
import struct
import unittest
from selected_image_fit import audit_image_fit

CONFIG = 'CONFIG_ESPTOOLPY_FLASHSIZE="4MB"\nCONFIG_PARTITION_TABLE_OFFSET=0x8000\n'


def row(name=b"factory", kind=0, subtype=0, offset=0x10000, size=0x100000, flags=0):
    return struct.pack("<HBBII16sI", 0x50aa, kind, subtype, offset, size, name, flags)


def sealed(*rows):
    body = b"".join(rows)
    return (body + bytes.fromhex("ebeb" + "ff"*14) +
            hashlib.md5(body, usedforsecurity=False).digest()).ljust(3072, b"\xff")


class FitTests(unittest.TestCase):
    def test_actual_capacity_arithmetic(self):
        report = audit_image_fit(CONFIG, sealed(row(), row(b"nvs",1,2,0x9000,0x6000)), 656544)
        self.assertEqual(report["remaining_app_bytes"], 0x100000 - 656544)
        self.assertEqual(report["app_slot"]["offset"], 0x10000)
        self.assertEqual(report["partition_count"], 2)
        for key in ("device_geometry_verified", "authenticated", "write_authorized", "ota_admitted"):
            self.assertIs(report[key], False)
        self.assertEqual(audit_image_fit(CONFIG, sealed(row()), 0x100000)["remaining_app_bytes"], 0)

    def test_size_refusals(self):
        for bad in (0, -1, True, 0x100001):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                audit_image_fit(CONFIG, sealed(row()), bad)

    def test_geometry_and_layout_refusals(self):
        good = sealed(row())
        for config, table in (
            ("", good), (CONFIG + CONFIG, good),
            (CONFIG.replace("4MB","1MB"), good),
            (CONFIG, good[:-1]),
            (CONFIG, good[:48] + bytes([good[48] ^ 1]) + good[49:]),
            (CONFIG, sealed(row(subtype=16))),
            (CONFIG, sealed(row(flags=1))),
            (CONFIG, sealed(row(), row(b"other",0,16,0x110000))),
        ):
            with self.subTest(config=config, length=len(table)), self.assertRaises(ValueError):
                audit_image_fit(config, table, 1)


if __name__ == "__main__":
    unittest.main()
