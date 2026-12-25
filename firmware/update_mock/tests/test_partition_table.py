"""Synthetic independent byte vectors for the read-only partition inspector."""
import hashlib
import struct
import unittest
from unittest.mock import patch

import inspect_partition_table as table


def entry(label=b"app0", kind=0, subtype=16, offset=0x10000,
          size=0x100000, flags=0):
    return struct.pack("<HBBII16sI", 0x50aa, kind, subtype, offset, size, label, flags)


def sealed(*rows):
    raw = b"".join(rows)
    md5 = hashlib.md5(raw, usedforsecurity=False).digest()
    return (raw + bytes.fromhex("ebeb" + "ff"*14) + md5).ljust(3072, b"\xff")


def inspect(data, flash_size=0x400000, table_offset=0x8000):
    return table.inspect_table(data, flash_size=flash_size, table_offset=table_offset)


class PartitionTableTests(unittest.TestCase):
    def reject(self, data, expected, **kwargs):
        result = inspect(data, **kwargs)
        self.assertEqual(result, table.TableResult(expected))

    def test_normal_unsorted_inventory(self):
        app = entry(flags=1)
        data = entry(b"nvs", 1, 2, 0x9000, 0x6000, 2)
        result = inspect(sealed(app, data))
        self.assertEqual(result, table.TableResult("table_matches", (
            table.Partition("app0", 0, 16, 0x10000, 0x100000, 1),
            table.Partition("nvs", 1, 2, 0x9000, 0x6000, 2))))
        self.assertFalse(result.authenticated)
        self.assertFalse(result.write_authorized)

    def test_input_bounds(self):
        good = sealed(entry())
        for bad in (good[:-1], good+b"\xff", bytearray(good), memoryview(good), None):
            self.reject(bad, "unsupported_table_size_or_input")

    def test_explicit_geometry(self):
        for size, offset in ((True, 0x8000), (0, 0x8000), (0x400001, 0x8000),
                             (2**32+0x1000, 0x8000), (0x400000, True),
                             (0x400000, -4096), (0x400000, 0x8001),
                             (0x8000, 0x8000)):
            self.reject(sealed(entry()), "invalid_geometry", flash_size=size, table_offset=offset)

    def test_partition_bounds_and_alignment(self):
        for row in (entry(offset=0), entry(offset=0x9000), entry(offset=0x10001),
                    entry(size=0), entry(size=0x100001), entry(offset=0x400000),
                    entry(offset=0xffff0000, size=0x20000),
                    entry(kind=1, offset=0x9001)):
            self.reject(sealed(row), "partition_outside_geometry")
        self.reject(sealed(entry()), "partition_outside_geometry", table_offset=0x10000)
        self.assertEqual(inspect(sealed(entry(offset=0x300000))).status, "table_matches")

    def test_overlap_and_adjacency(self):
        a = entry()
        for offset in (0x10000, 0x20000, 0x100000):
            self.reject(sealed(a, entry(b"other", offset=offset)), "partition_overlap")
            self.reject(sealed(entry(b"other", offset=offset), a), "partition_overlap")
        self.assertEqual(inspect(sealed(a, entry(b"next", offset=0x110000))).status,
                         "table_matches")

    def test_labels(self):
        for name in (b"", b"a\x00b", b"\x80", b"a b", b"\x7f"):
            self.reject(sealed(entry(label=name)), "unsupported_label")
        self.reject(sealed(entry(), entry(offset=0x200000)), "duplicate_label")
        self.assertEqual(inspect(sealed(entry(label=b"abcdefghijklmnop"))).status, "table_matches")

    def test_unknown_type_and_flags(self):
        for row in (entry(kind=2), entry(kind=0x40), entry(flags=4), entry(flags=0x80000000)):
            self.reject(sealed(row), "unsupported_entry")

    def test_integrity_and_termination(self):
        good = sealed(entry())
        for index, status in ((0, "invalid_entry_magic"), (34, "invalid_md5_record"),
                              (48, "checksum_mismatch"), (64, "invalid_termination"),
                              (3071, "invalid_termination")):
            bad = bytearray(good)
            bad[index] ^= 1
            self.reject(bytes(bad), status)
        self.reject(entry().ljust(3072, b"\xff"), "missing_md5")
        self.reject(sealed(), "invalid_md5_record")
        self.reject(b"\xff"*3072, "missing_md5")
        with patch.object(table.hashlib, "md5", side_effect=ValueError):
            self.reject(good, "checksum_unavailable")

    def test_maximum_inventory(self):
        rows = [entry(str(n).encode(), 1, 2, 0x9000+n*4096, 4096)
                for n in range(95)]
        self.assertEqual(len(inspect(sealed(*rows[:94])).partitions), 94)
        self.reject(sealed(*rows), "invalid_termination")

    def test_failure_never_exposes_valid_prefix(self):
        self.reject(sealed(entry(), entry(b"bad", size=0)), "partition_outside_geometry")
        self.reject(sealed(entry(), entry(b"bad", flags=4)), "unsupported_entry")


if __name__ == "__main__":
    unittest.main()
