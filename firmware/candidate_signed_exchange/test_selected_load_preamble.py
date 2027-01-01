"""GNU ld map-preamble presence tests, not runtime/release evidence."""
import copy
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from selected_dependency_inventory import evidence
from selected_load_preamble import (
    BODY, DISCARD, DISPOSITIONS, EXTRACT, MEMORY, SCOPE,
    observe_preamble, summarize_preamble, validate_preamble_binding, map_snapshot)


def synthetic_preamble_fixture(inv):
    # Test-only structural fixture: NOT observations of the real C3 map.
    # Real positive evidence is created by observe_preamble during C3 audit.
    retained={r["input"] for r in inv["retained_link_evidence"]["retained_inputs"] if r["member"] is not None}
    groups={}
    for n,(name,identity) in enumerate(sorted(inv["link_archive_inputs"].items())):
        groups[name]={"identity":identity,
                      "extraction":{"line":2+n,"member":"fixture.o","reference":"fixture.o (symbol)","wrapped":False},
                      "positive_discard":None,
                      "disposition":DISPOSITIONS[0] if name in retained else DISPOSITIONS[1]}
    inv["schema_version"]=7
    count=len(groups)
    result={"scope":SCOPE,"source_commit":inv["source_commit"],"link_map_sha256":inv["link_map_sha256"],
            "map_bytes":1000,"map_lines":count+6,
            "headings":{"extraction":1,"discarded":count+3,"memory":count+4,"body":count+5},
            "extraction_end_line":count+3,
            "ignored_archive_rows":{"malformed_extraction_rows":0,"malformed_discarded_archive_rows":0,
                                    "unresolved_input_path":0,"archive_not_in_load_inventory":0},
            "archives":groups,"complete_sbom":False,"linked_code_attribution_complete":False,
            "license_review_complete":False,"member_occurrence_inferred":False}
    inv["retained_link_evidence"]["load_preamble"]=result
    return summarize_preamble(result,inv,inv["retained_link_evidence"]["retained_inputs"])


class PreambleTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.build = Path(temp.name)/"build"
        self.build.mkdir()
        self.roots = [("build", self.build)]
        self.archives = {}
        for name in ("libretained.a","libextract.a","libdiscard.a","libnoobservation.a","libnotloaded.a"):
            p = self.build/name
            p.write_bytes(name.encode("ascii"))
            self.archives["build/"+name] = evidence(p)
        self.unloaded = self.archives.pop("build/libnotloaded.a")
        self.retained = [{"input":"build/libretained.a","member":"repeat.o"},
                         {"input":"build/direct.o","member":None}]
        self.raw = (EXTRACT + """
libretained.a(repeat.o)        direct.o (symbol)
libextract.a(repeat.o)
                              (--whole-archive)
libextract.a(repeat.o)        other.o (symbol2)

Merging program properties
libnoobservation.a(spurious.o)  direct.o (not an extraction row)

""" + DISCARD + """
 .text.positive  0x00000000 0x4 libretained.a(repeat.o)
 .text.long_discarded_name
                 0x00000000 0x8 libdiscard.a(repeat.o)
 .text.empty     0x00000000 0x0 libnoobservation.a(repeat.o)
 .text.direct    0x00000000 0x4 direct.o

""" + MEMORY + "\n\n" + BODY + """
LOAD libretained.a
LOAD libextract.a
START GROUP
LOAD libdiscard.a
LOAD libnoobservation.a
LOAD libextract.a
END GROUP
.flash.text
 .text.live 0x42000000 0x4 libnoobservation.a(fake.o)
""").encode("utf-8")
        self.inv = {"schema_version":7,"source_commit":"1"*40,
                    "link_archive_inputs":self.archives,
                    "link_map_sha256":hashlib.sha256(self.raw).hexdigest()}

    def run_map(self, raw=None):
        if raw is not None:
            self.inv["link_map_sha256"] = hashlib.sha256(raw).hexdigest()
        return observe_preamble(self.raw if raw is None else raw,self.build,self.roots,self.inv,self.retained)

    def test_exact_load_partition_and_no_retention_promotion(self):
        obs = self.run_map()
        summary = summarize_preamble(obs,self.inv,self.retained)
        self.assertEqual(summary["scope"],SCOPE)
        self.assertEqual(summary["load_archive_count"],4)
        self.assertEqual(summary["disposition_counts"],dict(zip(DISPOSITIONS,[1,2,1])))
        self.assertEqual(summary["archive_extraction_observed_count"],2)
        self.assertEqual(summary["archive_positive_discard_observed_count"],2)
        self.assertFalse(summary["linked_code_attribution_complete"])
        self.assertFalse(summary["member_occurrence_inferred"])
        unknown=obs["archives"]["build/libnoobservation.a"]
        self.assertIsNone(unknown["extraction"]); self.assertIsNone(unknown["positive_discard"])
        self.assertEqual(unknown["disposition"],DISPOSITIONS[2])

    def test_same_line_and_wrapped_first_witness_only(self):
        obs=self.run_map()["archives"]
        self.assertFalse(obs["build/libretained.a"]["extraction"]["wrapped"])
        self.assertEqual(obs["build/libretained.a"]["extraction"]["reference"],"direct.o (symbol)")
        self.assertTrue(obs["build/libextract.a"]["extraction"]["wrapped"])
        self.assertEqual(obs["build/libextract.a"]["extraction"]["reference"],"(--whole-archive)")
        row=obs["build/libdiscard.a"]["positive_discard"]
        self.assertTrue(row["wrapped"]); self.assertEqual(row["bytes"],8)
        self.assertEqual(row["input_section"],".text.long_discarded_name")
        self.assertNotIn("archive_occurrence",row)
        self.assertFalse(obs["build/libretained.a"]["positive_discard"]["wrapped"])

    def test_unknown_archive_paths_do_not_count_as_evidence(self):
        raw=self.raw.replace(b"libextract.a(repeat.o)        other.o (symbol2)",
            b"missing.a(repeat.o)        other.o (symbol2)\nlibnotloaded.a(repeat.o)        other.o (symbol2)")
        raw=raw.replace(b".text.direct    0x00000000 0x4 direct.o",
            b".text.unknown 0x00000000 0x4 ../escape.a(repeat.o)\n .text.extra 0x00000000 0x3 libnotloaded.a(repeat.o)")
        obs=self.run_map(raw)
        self.assertEqual(obs["ignored_archive_rows"]["unresolved_input_path"],2)
        self.assertEqual(obs["ignored_archive_rows"]["archive_not_in_load_inventory"],2)
        self.assertEqual(set(obs["archives"]),set(self.archives))

    def test_malformed_rows_and_zero_discards_do_not_count(self):
        raw=self.raw.replace(b"libextract.a(repeat.o)\n                              (--whole-archive)",
            b"libextract.a(repeat.o)\nnot_a_reference")
        raw=raw.replace(b"libextract.a(repeat.o)        other.o (symbol2)",
            b"libextract.a(repeat.o)        missing-symbol")
        raw=raw.replace(b" .text.long_discarded_name\n                 0x00000000 0x8",
            b" .text.long_discarded_name\n\n                 0x00000000 0x8")
        obs=self.run_map(raw)
        self.assertEqual(obs["archives"]["build/libextract.a"]["disposition"],DISPOSITIONS[2])
        self.assertEqual(obs["archives"]["build/libdiscard.a"]["disposition"],DISPOSITIONS[2])
        self.assertEqual(obs["ignored_archive_rows"]["malformed_extraction_rows"],3)
        self.assertEqual(obs["ignored_archive_rows"]["malformed_discarded_archive_rows"],1)

    def test_missing_duplicate_and_wrong_order_headings(self):
        for name in (EXTRACT,DISCARD,MEMORY,BODY):
            for replacement in (b"",name.encode()+b"\n"+name.encode()):
                with self.subTest(name=name,replacement=replacement):
                    with self.assertRaisesRegex(ValueError,"missing or ambiguous"):
                        self.run_map(self.raw.replace(name.encode(),replacement))
        with self.assertRaisesRegex(ValueError,"out-of-order"):
            self.run_map(self.raw.replace(DISCARD.encode(),b"TEMP").replace(MEMORY.encode(),DISCARD.encode()).replace(b"TEMP",MEMORY.encode()))

    def test_load_coverage_and_archive_digest(self):
        with self.assertRaisesRegex(ValueError,"coverage"):
            self.run_map(self.raw.replace(b"LOAD libnoobservation.a\n",b""))
        with self.assertRaisesRegex(ValueError,"outside exact inventory"):
            self.run_map(self.raw.replace(b"LOAD libnoobservation.a",b"LOAD libnotloaded.a"))
        (self.build/"libextract.a").write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError,"identity changed"):
            self.run_map(self.raw)

    def test_snapshot_bound_and_digest(self):
        p=self.build/"map";p.write_bytes(self.raw)
        self.assertEqual(map_snapshot(p,self.inv["link_map_sha256"]),self.raw)
        with self.assertRaisesRegex(ValueError,"identity changed"):
            map_snapshot(p,"0"*64)
        with self.assertRaisesRegex(ValueError,"snapshot"):
            observe_preamble(self.raw+b"x",self.build,self.roots,self.inv,self.retained)
        with patch("selected_load_preamble.MAX_MAP",10):
            with self.assertRaisesRegex(ValueError,"bound"):
                map_snapshot(p,self.inv["link_map_sha256"])
        with patch("selected_load_preamble.MAX_LINE",5):
            with self.assertRaisesRegex(ValueError,"line inventory"):
                self.run_map()

    def test_json_replay_exact_summary(self):
        obs=self.run_map()
        original=summarize_preamble(obs,self.inv,self.retained)
        replay=json.loads(json.dumps(obs))
        self.assertEqual(summarize_preamble(replay,self.inv,self.retained),original)
        self.inv["retained_link_evidence"]={"load_preamble":obs,"retained_inputs":self.retained}
        self.assertEqual(validate_preamble_binding(self.inv,{"load_preamble":original}),original)
        bad=copy.deepcopy(original);bad["archive_extraction_observed_count"]-=1
        with self.assertRaisesRegex(ValueError,"summary mismatch"):
            validate_preamble_binding(self.inv,{"load_preamble":bad})

    def test_replay_identity_coverage_and_no_promotion(self):
        obs=self.run_map()
        for mutate in (
            lambda x: x["archives"].pop("build/libextract.a"),
            lambda x: x["archives"]["build/libextract.a"]["identity"].update(sha256="0"*64),
            lambda x: x["archives"]["build/libextract.a"].update(disposition=DISPOSITIONS[0]),
            lambda x: x["archives"]["build/libretained.a"].update(disposition=DISPOSITIONS[2]),
            lambda x: x.update(link_map_sha256="0"*64),
            lambda x: x.update(source_commit="0"*40),
            lambda x: x.update(member_occurrence_inferred=True),
            lambda x: x.update(linked_code_attribution_complete=True),
        ):
            bad=copy.deepcopy(obs);mutate(bad)
            with self.assertRaises(ValueError):
                summarize_preamble(bad,self.inv,self.retained)

    def test_replay_witness_semantics_bounds_and_unique_lines(self):
        obs=self.run_map()
        for mutate in (
            lambda x: x["archives"]["build/libdiscard.a"]["positive_discard"].update(bytes=0),
            lambda x: x["archives"]["build/libdiscard.a"]["positive_discard"].update(bytes=True),
            lambda x: x["archives"]["build/libdiscard.a"]["positive_discard"].update(address=-1),
            lambda x: x["archives"]["build/libdiscard.a"]["positive_discard"].update(input_section="??"),
            lambda x: x["archives"]["build/libextract.a"]["extraction"].update(reference="nonsymbol"),
            lambda x: x["archives"]["build/libextract.a"]["extraction"].update(line=x["headings"]["discarded"]),
            lambda x: x["archives"]["build/libextract.a"]["extraction"].update(line=x["archives"]["build/libretained.a"]["extraction"]["line"]),
            lambda x: x["archives"]["build/libextract.a"]["extraction"].update(occurrence=1),
            lambda x: x["headings"].update(discarded=True),
            lambda x: x["ignored_archive_rows"].update(unresolved_input_path=x["map_lines"] + 1),
        ):
            bad=copy.deepcopy(obs);mutate(bad)
            with self.assertRaises(ValueError):
                summarize_preamble(bad,self.inv,self.retained)

    def test_version_binding_legacy_and_required_evidence(self):
        self.inv["retained_link_evidence"]={"retained_inputs":self.retained}
        with self.assertRaisesRegex(ValueError,"missing required"):
            validate_preamble_binding(self.inv,{})
        self.inv["schema_version"]=6
        self.assertIsNone(validate_preamble_binding(self.inv,{}))
        with self.assertRaisesRegex(ValueError,"legacy"):
            validate_preamble_binding(self.inv,{"load_preamble":{}})
        self.inv["retained_link_evidence"]["load_preamble"]={}
        with self.assertRaisesRegex(ValueError,"legacy"):
            validate_preamble_binding(self.inv,{})


    def test_receipt_preamble_binding_and_reproduction_map(self):
        from selected_load_preamble import validate_receipt_preamble
        obs=self.run_map();summary=summarize_preamble(obs,self.inv,self.retained)
        retained={"load_preamble":summary,"matched_archive_count":1}
        inv={"retained_link_evidence":retained,"link_map_sha256":summary["link_map_sha256"],"archive_input_count":4}
        spdx={"link_map_sha256":summary["link_map_sha256"],"load_preamble_observations_sha256":summary["observations_sha256"],
              "archive_input_count":4,"unresolved_archive_retention_count":3,"unresolved_archive_with_preamble_observation_count":2}
        target={"load_preamble":summary,"dependency_inventory":inv,"retained_input_evidence":retained,
                "quarantine_manifest":{"manifest":{"dependency_inventory":inv}},"spdx_export":spdx,
                "clean_reproducibility":{"attempts":[{"outputs":{"map":{"bytes":summary["map_bytes"],"sha256":summary["link_map_sha256"]}}}
                                                     for _ in range(2)]}}
        self.assertEqual(validate_receipt_preamble(target,self.inv["source_commit"]),summary)
        for mutate in (
            lambda x: x.update(load_preamble={}),
            lambda x: x["spdx_export"].update(unresolved_archive_with_preamble_observation_count=3),
            lambda x: x["retained_input_evidence"].update(matched_archive_count=2),
            lambda x: x["clean_reproducibility"]["attempts"][0]["outputs"]["map"].update(bytes=5)
        ):
            bad=copy.deepcopy(target);mutate(bad)
            with self.assertRaises(ValueError):
                validate_receipt_preamble(bad,self.inv["source_commit"])

if __name__=="__main__":
    unittest.main()
