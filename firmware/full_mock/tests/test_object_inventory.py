"""Synthetic object inventory tests; no measured target values in fixtures."""
import unittest
from object_inventory import parse_size, owner, summarize, compare, ENTRY


def row(text=4, data=2, bss=1, frame=16):
    return dict(text=text, data=data, bss=bss, maximum_frame_bytes=frame, object_sha256="a"*64)


class ObjectInventoryTests(unittest.TestCase):
    def test_size_fields(self):
        self.assertEqual(parse_size("text data bss dec hex filename\n16 4 2 22 16 a.obj\n"),
                         {"text": 16, "data": 4, "bss": 2})

    def test_size_rejects_bad_output(self):
        for value in ("text data bss dec hex filename\n16 4 2 23 17 a.obj",
                      "text data bss dec hex filename\n16 4 2 22 17 a.obj",
                      "text data bss dec hex filename\n-1 4 2 5 5 a.obj",
                      "text data bss dec hex filename\n1 2 3 6 6 a\n1 2 3 6 6 b"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                parse_size(value)

    def test_groups_and_ranking(self):
        rows = {"host/components/thm_sensor/a.cpp": row(8),
                "host/components/thm_sensor/b.cpp": row(8, frame=32),
                "web_ui/a.cpp": row(10)}
        s = summarize(rows, rows)
        self.assertEqual(s["totals"], dict(text=26, data=6, bss=3))
        self.assertEqual(s["source_groups"]["host/components/thm_sensor"]["maximum_frame_bytes"], 32)
        self.assertEqual([r["source"] for r in s["largest_objects"]["text"]],
                         ["web_ui/a.cpp", "host/components/thm_sensor/a.cpp",
                          "host/components/thm_sensor/b.cpp"])

    def test_missing_duplicate_identity(self):
        with self.assertRaisesRegex(ValueError, "object inventory"):
            summarize({"web_ui/a.cpp": row()}, {"web_ui/b.cpp"})

    def test_invalid_metrics_and_path(self):
        for bad in (row(text=True), row(data=-1), dict(row(), object_sha256="bad")):
            with self.assertRaises(ValueError):
                summarize({"web_ui/a.cpp": bad}, {"web_ui/a.cpp"})
        with self.assertRaisesRegex(ValueError, "source path"):
            owner("../escape.cpp")

    def pair(self):
        a = {ENTRY: row()}
        a.update({"host/unit" + str(i) + ".cpp": row() for i in range(40)})
        ext = {"printer_mock/unit" + str(i) + ".cpp": row(20) for i in range(16)}
        b = dict(a, **ext)
        b[ENTRY] = row(12)
        return (dict(summarize(a, a), sdkconfig_sha256="a"*64),
                dict(summarize(b, b), sdkconfig_sha256="a"*64), set(ext))

    def test_matched_pair(self):
        a, b, ext = self.pair()
        result = compare(a, b, ext)
        self.assertEqual(result["entry_delta"]["text"], 8)
        self.assertEqual(result["extension_object_totals"]["text"], 320)
        self.assertEqual(result["shared_nonentry_metrics_verified"], 40)
        self.assertFalse(result["linked_contribution_measured"])

    def test_shared_metric_drift(self):
        a, b, ext = self.pair()
        b["objects"]["host/unit0.cpp"] = row(5)
        with self.assertRaisesRegex(ValueError, "shared object metric drift"):
            compare(a, b, ext)

    def test_extension_and_config_mismatch(self):
        a, b, ext = self.pair()
        with self.assertRaisesRegex(ValueError, "matched object inventory"):
            compare(a, b, set())
        b["sdkconfig_sha256"] = "b"*64
        with self.assertRaisesRegex(ValueError, "configuration mismatch"):
            compare(a, b, ext)


if __name__ == "__main__":
    unittest.main()
