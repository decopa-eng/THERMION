import copy
import unittest
from selected_metrics_cost import ENTRY, OPTION, SECTIONS, compile_identity, compare

def commands(enabled):
    return [
        {"directory":"/work/firmware/candidate_signed_exchange/build","file":ENTRY,
         "command":f"c++ {OPTION}{int(enabled)} -fstack-usage -c {ENTRY} -o entry.o"},
        {"directory":"/work/firmware/candidate_signed_exchange/build","file":"/work/other.cpp",
         "arguments":["c++","-c","/work/other.cpp","-o","other.o"]}
    ]

def arm(enabled):
    return {"enabled":enabled,"source_commit":"a"*40,"sdk_commit":"b"*40,"sdk_image":"pinned",
            "epoch":"123","sdkconfig":{"bytes":10,"sha256":"a"},"dependency_lock":{"bytes":20,"sha256":"b"},
            "normalized_compile_commands_sha256":compile_identity(commands(enabled),enabled)[0],
            "compile_commands":2,"required_symbols_present":True,"forbidden_symbols_absent":True,
            "optional_symbols_present":enabled,"runtime_executed":False,"artifact_uploaded":False,
            "app":{"bytes":100+int(enabled)*20},"elf":{"bytes":200+int(enabled)*20},
            "sections":{k:100+int(enabled)*10 for k in SECTIONS},"entry_frames":{}}

class MetricsCost(unittest.TestCase):
    def test_normalized_identity(self):
        self.assertEqual(compile_identity(commands(True),True)[0],compile_identity(commands(False),False)[0])
    def test_wrong_flag(self):
        with self.assertRaises(ValueError):compile_identity(commands(True),False)
    def test_missing_entry(self):
        with self.assertRaises(ValueError):compile_identity(commands(True)[1:],True)
    def test_duplicate_entry(self):
        c=commands(True)
        with self.assertRaises(ValueError):compile_identity(c+c[:1],True)
    def test_leaked_option(self):
        c=commands(True);c[1]["arguments"].append(OPTION+"1")
        with self.assertRaises(ValueError):compile_identity(c,True)
    def test_other_compile_difference(self):
        c=commands(False);c[1]["arguments"].append("-O3")
        self.assertNotEqual(compile_identity(c,False)[0],compile_identity(commands(True),True)[0])
    def test_comparison(self):
        row=compare(arm(True),arm(False))
        self.assertEqual(row["enabled_minus_disabled_app_bytes"],20)
        self.assertEqual(row["enabled_minus_disabled_section_bytes"][".flash.text"],10)
        for key in ("runtime_executed","device_metrics_measured","optimization_acceptance","physical_operation_authorized","artifact_uploaded","release_authorized"):
            self.assertIs(row[key],False)
    def test_identity_drift(self):
        for key in ("source_commit","sdk_commit","sdk_image","epoch","sdkconfig","dependency_lock","normalized_compile_commands_sha256","compile_commands"):
            on,off=arm(True),arm(False);off[key]="drift"
            with self.subTest(key=key),self.assertRaises(ValueError):compare(on,off)
    def test_scope_drift(self):
        for key in ("required_symbols_present","forbidden_symbols_absent","optional_symbols_present","runtime_executed","artifact_uploaded"):
            on,off=arm(True),arm(False);on[key]=not on[key]
            with self.subTest(key=key),self.assertRaises(ValueError):compare(on,off)
    def test_no_measured_cost(self):
        on,off=arm(True),arm(False);on["app"]=copy.deepcopy(off["app"])
        with self.assertRaises(ValueError):compare(on,off)
    def test_wrong_arms(self):
        with self.assertRaises(ValueError):compare(arm(False),arm(True))

if __name__=="__main__":unittest.main()
