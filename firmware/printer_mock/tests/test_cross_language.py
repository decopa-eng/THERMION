import json
import os
from pathlib import Path
import subprocess
import unittest

from chain_bridge import TimeEvidence, apply_args
from moonraker_requests import RequestOwner
from test_moonraker_envelope import SENSOR, fixture

VALUE, STALE, INVALID, NULL, MISSING, UNAVAILABLE = 6, 5, 4, 3, 2, 0


class ChainTests(unittest.TestCase):
    def setUp(self):
        self.owner = RequestOwner()
        self.assertTrue(self.owner.begin(3, 10, SENSOR))
        self.commands = ["begin", "3", "10"]

    def delivery(self, request, issued, received, stamp, status=None):
        self.assertTrue(self.owner.issue(self.owner.session, request, issued, 5))
        return self.owner.receive(self.owner.session, fixture(status, stamp, request), received)

    def time(self, request, tick):
        return TimeEvidence(self.owner.session, request, tick)

    def append(self, delivery, job=None, temp=None):
        self.commands += apply_args(delivery, job, temp)

    def view(self, tick):
        self.commands += ["view", str(tick)]

    def run_chain(self):
        probe = Path(os.environ["THM_PRINTER_CHAIN"])
        p = subprocess.run([str(probe), *self.commands], text=True,
                           capture_output=True, timeout=10, check=True)
        rows = [json.loads(line) for line in p.stdout.splitlines()]
        for row in rows:
            self.assertIs(row["authority"], False)
        return rows

    def test_independent_field_freshness(self):
        d = self.delivery(7, 11, 13, 1e100)
        self.append(d, self.time(7, 11), self.time(7, 12))
        self.view(13)
        status = {"webhooks":{"state":"ready"}, "print_stats":{"state":"cancelled"}}
        d = self.delivery(8, 14, 15, 1.1e100, status)
        self.append(d, self.time(8, 14))
        self.view(15)
        self.view(19)
        self.view(20)
        rows = self.run_chain()
        self.assertEqual(rows[0]["apply"], [2,2])
        self.assertEqual(rows[1]["job"], {"state":VALUE,"value":2,"tick":11})
        self.assertEqual(rows[1]["temperature"], {"state":VALUE,"value":0,"tick":12})
        self.assertEqual(rows[2]["apply"], [2,0])
        self.assertEqual(rows[3]["job"], {"state":VALUE,"value":6,"tick":14})
        self.assertEqual(rows[3]["temperature"]["tick"], 12)
        self.assertEqual(rows[4]["job"]["state"], STALE)
        self.assertEqual(rows[4]["temperature"]["state"], VALUE)
        self.assertEqual(rows[5]["temperature"]["state"], STALE)

    def test_explicit_measurement_evidence_required(self):
        d = self.delivery(7, 11, 13, 999999)
        for wrong in (None, TimeEvidence(2,7,12), TimeEvidence(3,8,12),
                      TimeEvidence(3,7,10), TimeEvidence(3,7,14),
                      TimeEvidence(3,7,True)):
            with self.subTest(wrong=wrong), self.assertRaises(ValueError):
                apply_args(d, wrong, self.time(7,12))
        self.view(13)
        row = self.run_chain()[0]
        self.assertEqual(row["job"]["state"], MISSING)
        self.assertEqual(row["temperature"]["state"], MISSING)

    def test_null_invalid_and_unknown(self):
        status = {"webhooks":{"state":"ready"}, "print_stats":{"state":None},
                  SENSOR:{"temperature":"0"}}
        d = self.delivery(7,11,12,1,status)
        self.append(d,self.time(7,11),self.time(7,11))
        self.view(12)
        status["print_stats"]["state"]="shutdown"
        status[SENSOR]["temperature"]=-23.125
        d = self.delivery(8,13,14,2,status)
        self.append(d,self.time(8,13),self.time(8,13))
        self.view(14)
        rows=self.run_chain()
        self.assertEqual(rows[1]["job"]["state"],NULL)
        self.assertEqual(rows[1]["temperature"]["state"],INVALID)
        self.assertEqual(rows[3]["job"]["state"],INVALID)
        self.assertEqual(rows[3]["temperature"],{"state":VALUE,"value":-23125,"tick":13})

    def test_timeout_retires_observer(self):
        d=self.delivery(7,11,12,1)
        self.append(d,self.time(7,11),self.time(7,11))
        self.assertTrue(self.owner.issue(3,8,13,2))
        d=self.owner.receive(3,fixture(request_id=8),15)
        self.assertEqual(d.status,"timeout")
        with self.assertRaises(ValueError):
            apply_args(d)
        self.commands += ["retire"]
        self.view(15)
        self.assertTrue(self.owner.begin(4,15,SENSOR))
        self.commands += ["begin","4","15"]
        self.view(15)
        rows=self.run_chain()
        self.assertIsNone(rows[1]["session"])
        self.assertEqual(rows[1]["job"]["state"],UNAVAILABLE)
        self.assertEqual(rows[2]["session"],4)
        self.assertEqual(rows[2]["job"]["state"],MISSING)

    def test_old_session_and_wrong_request(self):
        self.assertTrue(self.owner.issue(3,7,11,5))
        self.assertEqual(self.owner.receive(2,fixture(),12).status,"session_mismatch")
        d=self.owner.receive(3,fixture(request_id=8),12)
        self.assertEqual(d.status,"request_mismatch")
        with self.assertRaises(ValueError):
            apply_args(d)
        self.commands += ["retire"]
        self.view(12)
        self.assertIsNone(self.run_chain()[0]["session"])

    def test_omitted_field_does_not_accept_time(self):
        status={"webhooks":{"state":"ready"}}
        d=self.delivery(7,11,12,1,status)
        with self.assertRaises(ValueError):
            apply_args(d,self.time(7,11))
        self.append(d)
        self.view(12)
        rows=self.run_chain()
        self.assertEqual(rows[0]["apply"],[0,0])
        self.assertEqual(rows[1]["job"]["state"],MISSING)

    def test_cpp_rejects_repeated_delivery(self):
        d=self.delivery(7,11,12,1)
        args=apply_args(d,self.time(7,11),self.time(7,11))
        self.commands += args+args
        self.view(12)
        rows=self.run_chain()
        self.assertEqual(rows[0]["apply"],[2,2])
        self.assertEqual(rows[1]["apply"],[1,1])

    def test_clock_retirement(self):
        d=self.delivery(7,11,12,1)
        self.append(d,self.time(7,11),self.time(7,11))
        self.assertEqual(self.owner.poll(11),"clock_invalid")
        self.commands += ["retire"]
        self.view(12)
        self.assertIsNone(self.run_chain()[1]["session"])


if __name__=="__main__":
    unittest.main()
