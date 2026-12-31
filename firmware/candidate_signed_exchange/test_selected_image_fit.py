"""Focused selected capacity regression; parser internals tested separately."""
import hashlib
import struct
import unittest
from selected_image_fit import audit_image_fit, recompute_partition_fit, audit_flash_parameters, recompute_flash_parameters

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

    def test_ordered_table_identity(self):
        table=sealed(row(),row(b"nvs",1,2,0x9000,0x6000),row(b"1234567890abcdef",1,1,0xf000,0x1000))
        report=audit_image_fit(CONFIG,table,656544)
        self.assertEqual(report["table_sha256"],hashlib.sha256(table).hexdigest())
        self.assertEqual([r["label"] for r in report["partition_records"]],["factory","nvs","1234567890abcdef"])
        self.assertEqual(report,recompute_partition_fit(4<<20,0x8000,report["partition_records"],656544))
        reversed_report=recompute_partition_fit(4<<20,0x8000,list(reversed(report["partition_records"])),656544)
        self.assertNotEqual(reversed_report["table_sha256"],report["table_sha256"])

    def test_record_shape_and_count_refusals(self):
        records=audit_image_fit(CONFIG,sealed(row()),1)["partition_records"]
        for bad in (None,[],records*95,[{**records[0],"kind":False}],
                    [{**records[0],"subtype":256}],[{**records[0],"offset":1<<32}],
                    [{**records[0],"flags":-1}],[{**records[0],"label":"a b"}],
                    [{**records[0],"label":"x"*17}],[{**records[0],"label":"ç"}],
                    [{**records[0],"unexpected":1}]):
            with self.subTest(bad=bad),self.assertRaises(ValueError):
                recompute_partition_fit(4<<20,0x8000,bad,1)

    def test_all_record_geometry_refusals(self):
        records=audit_image_fit(CONFIG,sealed(row(),row(b"nvs",1,2,0x9000,0x6000)),1)["partition_records"]
        for fields in ({"label":"factory"},{"offset":0x10000},{"offset":0x8000},
                       {"offset":0x9001},{"size":1},{"size":0},{"offset":4<<20},
                       {"kind":2},{"flags":4},{"kind":0,"subtype":16,"offset":0x110000,"size":0x10000}):
            with self.subTest(fields=fields),self.assertRaises(ValueError):
                recompute_partition_fit(4<<20,0x8000,[records[0],{**records[1],**fields}],1)

    def test_maximum_record_count(self):
        rows=[row()]+[row(f"d{i}".encode(),1,1,0x110000+i*0x1000,0x1000) for i in range(93)]
        table=sealed(*rows)
        report=audit_image_fit(CONFIG,table,1)
        self.assertEqual(report["partition_count"],94)
        self.assertEqual(report["table_sha256"],hashlib.sha256(table).hexdigest())

    def test_flash_header_correlated_config(self):
        config=CONFIG+'CONFIG_ESPTOOLPY_FLASHMODE="dio"\nCONFIG_ESPTOOLPY_FLASHFREQ="80m"\n'
        fit=audit_image_fit(config,sealed(row()),1)
        app=bytes([0xe9,1,2,0x2f])+bytes(20)
        witness=audit_flash_parameters(config,app,fit)
        self.assertEqual(witness["header_codes"],{"mode":2,"size":2,"frequency":15})
        self.assertEqual(witness["declared_capacity_bytes"],4<<20)
        self.assertFalse(witness["device_geometry_verified"])
        self.assertFalse(witness["table_offset_corroborated_by_header"])

    def test_flash_config_refusals(self):
        config=CONFIG+'CONFIG_ESPTOOLPY_FLASHMODE="dio"\nCONFIG_ESPTOOLPY_FLASHFREQ="80m"\n'
        fit=audit_image_fit(config,sealed(row()),1)
        app=bytes([0xe9,1,2,0x2f])+bytes(20)
        for bad in (CONFIG,config+'CONFIG_ESPTOOLPY_FLASHMODE=bad\n',
                    config.replace('"dio"','"qio"'),config.replace('"80m"','"40m"'),
                    config.replace('"4MB"','"8MB"'),config.replace('"dio"','dio')):
            with self.subTest(config=bad),self.assertRaises(ValueError):
                audit_flash_parameters(bad,app,fit)

    def test_flash_header_unknown_codes_refused(self):
        fit={"configured_flash_bytes":4<<20}
        obs={"mode":"dio","frequency":"80m","size":"4MB"}
        for app in (b"",bytes(24),bytes([0xe9,1,4,0x2f])+bytes(20),
                    bytes([0xe9,1,2,0x2e])+bytes(20),bytes([0xe9,1,2,0xff])+bytes(20)):
            with self.subTest(app=app),self.assertRaises(ValueError):
                recompute_flash_parameters(app,obs,fit)

    def test_flash_header_capacity_and_shape_refusals(self):
        app=bytes([0xe9,1,2,0x2f])+bytes(20)
        obs={"mode":"dio","frequency":"80m","size":"4MB"}
        for fit in ({"configured_flash_bytes":8<<20},{"configured_flash_bytes":True},{}):
            with self.subTest(fit=fit),self.assertRaises(ValueError):
                recompute_flash_parameters(app,obs,fit)
        with self.assertRaises(ValueError):
            recompute_flash_parameters(app,{**obs,"unexpected":True},{"configured_flash_bytes":4<<20})


if __name__ == "__main__":
    unittest.main()
