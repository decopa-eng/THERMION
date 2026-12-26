"""Synthetic ELF section fixtures; never substitute for target observations."""
import struct
import unittest

from archive_section_inventory import observe


def fixture(text=b"abcd", debug=b"abc"):
    names = b"\0.shstrtab\0.text\0.bss\0.debug_info\0.rela.text\0"
    raw = bytearray(52)
    records = [(0,) * 10]
    for label, kind, flags, data, size, link, info in (
        (b".shstrtab", 3, 0, names, len(names), 0, 0),
        (b".text", 1, 6, text, len(text), 0, 0),
        (b".bss", 8, 3, b"", 8, 0, 0),
        (b".debug_info", 1, 0, debug, len(debug), 0, 0),
        (b".rela.text", 4, 0, b"\0"*12, 12, 0, 2)):
        records.append((names.index(label), kind, flags, 0, len(raw), size, link, info, 1, 0))
        raw.extend(data)
    offset = len(raw)
    for row in records:
        raw.extend(struct.pack("<10I", *row))
    raw[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", raw, 16, 1, 243, 1, 0, 0, offset, 0,
                     52, 0, 0, 40, len(records), 1)
    return raw


class ArchiveSectionTests(unittest.TestCase):
    def test_groups_and_nobits(self):
        result = observe(fixture())
        rows = {r["name"]: r for r in result["sections"]}
        self.assertEqual(rows[".text"]["group"], "ALLOCATED")
        self.assertEqual(rows[".bss"]["bytes"], 8)
        self.assertIsNone(rows[".bss"]["sha256"])
        self.assertEqual(rows[".debug_info"]["group"], "DEBUG")
        self.assertEqual(rows[".rela.text"]["group"], "RELOCATION")
        self.assertFalse(result["runtime_equivalence_verified"])

    def test_debug_and_text_differences_distinguished(self):
        def rows(raw):
            return {r["name"]: r for r in observe(raw)["sections"]}
        base = rows(fixture())
        debug = rows(fixture(debug=b"xyz"))
        self.assertEqual([k for k in base if base[k] != debug[k]], [".debug_info"])
        text = rows(fixture(text=b"1234"))
        self.assertEqual([k for k in base if base[k] != text[k]], [".text"])

    def test_invalid_header_and_truncation(self):
        for raw in (b"", fixture()[:-1]):
            with self.subTest(raw=len(raw)), self.assertRaises(ValueError):
                observe(raw)
        raw = fixture()
        struct.pack_into("<H", raw, 18, 62)
        with self.assertRaisesRegex(ValueError, "section table"):
            observe(raw)

    def test_invalid_section_bounds(self):
        raw = fixture()
        offset = struct.unpack_from("<I", raw, 32)[0]
        struct.pack_into("<I", raw, offset + 2 * 40 + 16, len(raw) + 1)
        with self.assertRaisesRegex(ValueError, "section bounds"):
            observe(raw)
