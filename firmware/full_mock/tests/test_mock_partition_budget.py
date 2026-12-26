"""Synthetic partition-budget regression tests; no hardware geometry."""
import hashlib
import struct
import unittest
from full_link import partition_budget as p

CONFIG = """CONFIG_PARTITION_TABLE_SINGLE_APP=y
CONFIG_PARTITION_TABLE_MD5=y
CONFIG_PARTITION_TABLE_FILENAME="partitions_singleapp.csv"
CONFIG_ESPTOOLPY_FLASHSIZE="2MB"
CONFIG_PARTITION_TABLE_OFFSET=0x8000
"""


def fixture():
    rows = b"".join(struct.pack("<HBBII16sI", 0x50aa, kind, subtype, offset, size,
                                name.encode(), 0)
                    for name, kind, subtype, offset, size in (
                        ("nvs", 1, 2, 0x9000, 0x6000),
                        ("phy_init", 1, 1, 0xf000, 0x1000),
                        ("factory", 0, 0, 0x10000, 0x100000)))
    rows += bytes.fromhex("ebeb" + "ff"*14) + hashlib.md5(rows, usedforsecurity=False).digest()
    return rows.ljust(0xc00, b"\xff")


class PartitionBudgetTests(unittest.TestCase):
    def setUp(self):
        self.table = p.table_evidence(fixture(), CONFIG)
        self.pair = {"baseline": {"image_bytes": 156288}, "full": {"image_bytes": 170096}}

    def test_mock_capacity(self):
        out = p.compare_partition_capacity(self.table, self.table, self.pair)
        self.assertEqual(out["full_remaining_bytes"], 878480)
        self.assertTrue(out["mock_partition_capacity_verified"])
        self.assertFalse(out["device_geometry_verified"])
        self.assertFalse(out["write_authorized"])

    def test_exact_capacity(self):
        self.pair["full"]["image_bytes"] = 0x100000
        self.assertEqual(p.compare_partition_capacity(self.table, self.table, self.pair)["full_remaining_bytes"], 0)

    def test_capacity_exceeded(self):
        self.pair["full"]["image_bytes"] = 0x100001
        with self.assertRaisesRegex(ValueError, "exceeds partition"):
            p.compare_partition_capacity(self.table, self.table, self.pair)

    def test_table_drift(self):
        with self.assertRaisesRegex(ValueError, "configuration drift"):
            p.compare_partition_capacity(self.table, dict(self.table, table_sha256="0"*64), self.pair)

    def test_checksum_corruption(self):
        bad = bytearray(fixture())
        bad[3*32+16] ^= 1
        with self.assertRaisesRegex(ValueError, "checksum_mismatch"):
            p.table_evidence(bytes(bad), CONFIG)

    def test_unsupported_config(self):
        for text in (CONFIG.replace("SINGLE_APP=y", "SINGLE_APP=n"),
                     CONFIG.replace("MD5=y", "MD5=n"),
                     CONFIG.replace("partitions_singleapp.csv", "custom.csv")):
            with self.subTest(text=text), self.assertRaises(ValueError):
                p.geometry(text)

    def test_duplicate_config(self):
        with self.assertRaisesRegex(ValueError, "duplicate sdkconfig"):
            p.geometry(CONFIG + "CONFIG_PARTITION_TABLE_OFFSET=0x9000\n")

    def test_invalid_image_size_type(self):
        self.pair["full"]["image_bytes"] = True
        with self.assertRaisesRegex(ValueError, "exceeds partition"):
            p.compare_partition_capacity(self.table, self.table, self.pair)


if __name__ == "__main__":
    unittest.main()
