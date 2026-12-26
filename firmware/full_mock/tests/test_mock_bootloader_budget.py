"""Synthetic bootloader budget tests; never a device image."""
import hashlib
import struct
import unittest
import sys
from pathlib import Path

# The tests must also run alone, before full_link initializes sibling imports.
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "update_mock"))
from mock_bootloader_budget import assess, boot_offset
from mock_partition_budget import geometry

CONFIG = """CONFIG_PARTITION_TABLE_SINGLE_APP=y
CONFIG_PARTITION_TABLE_MD5=y
CONFIG_PARTITION_TABLE_FILENAME="partitions_singleapp.csv"
CONFIG_ESPTOOLPY_FLASHSIZE="2MB"
CONFIG_PARTITION_TABLE_OFFSET=0x8000
CONFIG_BOOTLOADER_OFFSET_IN_FLASH=0x0
CONFIG_APP_BUILD_BOOTLOADER=y
CONFIG_APP_BUILD_GENERATE_BINARIES=y
"""


def image():
    header = bytearray(24)
    header[0], header[1], header[12], header[23] = 0xe9, 1, 5, 1
    body = bytes(header)+struct.pack("<II", 0, 4)+b"abcd"
    check = 0xef
    for b in b"abcd":
        check ^= b
    body += bytes(15-len(body)%16)+bytes([check])
    return body+hashlib.sha256(body).digest()


class BootloaderBudgetTests(unittest.TestCase):
    def setUp(self):
        self.raw = image()
        self.table = {**geometry(CONFIG), "authenticated": False, "write_authorized": False,
                      "table_bytes": 3072, "table_sha256": "a"*64,
                      "partitions": [{"kind": 0, "subtype": 0, "label": "factory",
                                      "offset": 65536, "size": 1048576}]}
        self.pair = {"baseline": {"image_bytes": 156128}, "full": {"image_bytes": 169920}}

    def test_footprint(self):
        r = assess(self.raw, CONFIG, self.table, self.pair)
        self.assertEqual(r["full_component_sum_bytes"], len(self.raw)+3072+169920)
        self.assertEqual(r["bootloader_remaining_bytes"], 32768-len(self.raw))
        self.assertFalse(r["merged_image_measured"])
        self.assertFalse(r["write_authorized"])
        self.assertFalse(r["bootloader_reproducibility_verified"])

    def test_bootloader_overlap(self):
        with self.assertRaisesRegex(ValueError, "exceeds reserved range"):
            assess(bytes(32769), CONFIG, self.table, self.pair)

    def test_retained_size_ceiling(self):
        with self.assertRaisesRegex(ValueError, "retained size ceiling"):
            assess(bytes(20625), CONFIG, self.table, self.pair)

    def test_corrupt_image(self):
        with self.assertRaisesRegex(ValueError, "appended_hash_mismatch"):
            assess(self.raw[:-1]+bytes([self.raw[-1]^1]), CONFIG, self.table, self.pair)

    def test_config_drift(self):
        with self.assertRaisesRegex(ValueError, "configuration/table mismatch"):
            assess(self.raw, CONFIG+"CONFIG_EXTRA=y\n", self.table, self.pair)

    def test_secure_config_denied(self):
        with self.assertRaisesRegex(ValueError, "security configuration"):
            boot_offset(CONFIG+"CONFIG_SECURE_BOOT=y\n")

    def test_table_overlap(self):
        self.table["partitions"][0]["offset"] = 32768
        with self.assertRaisesRegex(ValueError, "table partition overlap"):
            assess(self.raw, CONFIG, self.table, self.pair)

    def test_app_capacity(self):
        self.pair["full"]["image_bytes"] = 1048577
        with self.assertRaisesRegex(ValueError, "app range"):
            assess(self.raw, CONFIG, self.table, self.pair)

    def test_duplicate_offset(self):
        with self.assertRaisesRegex(ValueError, "bootloader offset"):
            boot_offset(CONFIG+"CONFIG_BOOTLOADER_OFFSET_IN_FLASH=0x1000\n")


if __name__ == "__main__":
    unittest.main()
