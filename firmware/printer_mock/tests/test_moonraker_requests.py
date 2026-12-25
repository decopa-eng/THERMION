import unittest
from unittest.mock import patch

from moonraker_envelope import MAX_ID
from moonraker_requests import Delivery, Pending, RequestOwner
from test_moonraker_envelope import SENSOR, fixture


class RequestTests(unittest.TestCase):
    def start(self):
        owner = RequestOwner()
        self.assertTrue(owner.begin(3, 10, SENSOR))
        self.assertTrue(owner.issue(3, 7, 11, 5))
        return owner

    def test_one_outstanding_and_consumption(self):
        owner = self.start()
        self.assertEqual(owner.pending, Pending(7, 11, 16))
        self.assertFalse(owner.issue(3, 8, 12, 5))
        result = owner.receive(3, fixture(), 15)
        self.assertEqual(result.status, "correlated_observation")
        self.assertEqual(result.request, Pending(7, 11, 16))
        self.assertEqual(result.received_at, 15)
        self.assertEqual(result.response.remote_eventtime, 12.5)
        self.assertIsNone(owner.pending)
        self.assertEqual(owner.receive(3, fixture(), 15), Delivery("no_pending"))
        self.assertFalse(owner.issue(3, 7, 15, 5))
        self.assertTrue(owner.issue(3, 8, 15, 5))
        self.assertEqual(owner.receive(3, fixture(stamp=13, request_id=8), 16).status,
                         "correlated_observation")

    def test_expiry_before_parse(self):
        for tick in (16, 17, MAX_ID):
            owner = self.start()
            with patch("moonraker_requests.parse_query_response",
                       side_effect=AssertionError("late parse")):
                self.assertEqual(owner.receive(3, fixture(), tick), Delivery("timeout"))
            self.assertIsNone(owner.session)
            self.assertIsNone(owner.pending)
            self.assertFalse(owner.begin(3, tick, SENSOR))

    def test_poll_expiry_and_reconnect(self):
        owner = self.start()
        self.assertEqual(owner.poll(15), "active")
        self.assertEqual(owner.poll(16), "timeout")
        self.assertEqual(owner.poll(16), "inactive")
        self.assertTrue(owner.begin(4, 16, SENSOR))
        self.assertTrue(owner.issue(4, 7, 16, 1))
        self.assertEqual(owner.receive(3, fixture(), 16), Delivery("session_mismatch"))
        self.assertEqual(owner.receive(4, fixture(stamp=0), 16).status, "correlated_observation")

    def test_wrong_session_does_not_consume(self):
        owner = self.start()
        for session in (2, 4, True, None):
            self.assertEqual(owner.receive(session, fixture(), 12), Delivery("session_mismatch"))
            self.assertEqual(owner.pending, Pending(7, 11, 16))
        self.assertEqual(owner.receive(3, fixture(), 12).status, "correlated_observation")

    def test_bad_current_response_retires(self):
        for raw, reason in ((fixture(request_id=8), "request_mismatch"),
                            (b"bad", "invalid_json"),
                            (fixture({}), "printer_unavailable")):
            owner = self.start()
            self.assertEqual(owner.receive(3, raw, 12), Delivery(reason))
            self.assertIsNone(owner.session)
            self.assertEqual(owner.receive(3, fixture(), 12), Delivery("inactive"))

    def test_remote_duplicate_and_regression(self):
        for stamp in (12.5, 12, 0):
            owner = self.start()
            self.assertEqual(owner.receive(3, fixture(), 12).status, "correlated_observation")
            self.assertTrue(owner.issue(3, 8, 13, 3))
            self.assertEqual(owner.receive(3, fixture(stamp=stamp, request_id=8), 14),
                             Delivery("remote_order_invalid"))
            self.assertIsNone(owner.session)

    def test_clock_regression_and_invalid(self):
        for tick in (10, -1, True, MAX_ID+1):
            owner = self.start()
            self.assertEqual(owner.receive(3, fixture(), tick), Delivery("clock_invalid"))
            self.assertIsNone(owner.session)
            self.assertFalse(owner.begin(3, 11, SENSOR))
            self.assertTrue(owner.begin(4, 11, SENSOR))

    def test_uint_boundaries_no_wrap(self):
        owner = RequestOwner()
        self.assertTrue(owner.begin(MAX_ID, MAX_ID-2))
        self.assertFalse(owner.issue(MAX_ID, MAX_ID, MAX_ID-2, 3))
        self.assertTrue(owner.issue(MAX_ID, MAX_ID, MAX_ID-2, 2))
        self.assertEqual(owner.receive(MAX_ID, fixture(request_id=MAX_ID), MAX_ID-1).status,
                         "correlated_observation")
        self.assertFalse(owner.issue(MAX_ID, 1, MAX_ID-1, 1))
        owner.retire()
        self.assertFalse(owner.begin(MAX_ID, MAX_ID))

    def test_invalid_issue_no_pending(self):
        owner = RequestOwner()
        self.assertTrue(owner.begin(3, 10))
        for session, request, timeout in ((True,7,5),(4,7,5),(3,0,5),(3,True,5),
                                          (3,MAX_ID+1,5),(3,7,0),(3,7,True)):
            self.assertFalse(owner.issue(session, request, 10, timeout))
            self.assertIsNone(owner.pending)

    def test_session_sensor_binding(self):
        owner = self.start()
        self.assertFalse(owner.begin(4, 11, "temperature_sensor other"))
        result = owner.receive(3, fixture(), 12)
        self.assertEqual(result.response.temperature.value, 0.0)
        owner.retire()
        self.assertTrue(owner.begin(4, 12, "temperature_sensor other"))
        self.assertTrue(owner.issue(4, 7, 12, 5))
        result = owner.receive(4, fixture(), 12)
        self.assertEqual(result.response.temperature.kind, "omitted")

    def test_begin_invalid_context(self):
        owner = RequestOwner()
        for session, sensor in ((0,None),(True,None),(3,""),(3,"webhooks"),(3,"x"*97)):
            self.assertFalse(owner.begin(session, 10, sensor))
        self.assertTrue(owner.begin(3, 10))
        self.assertFalse(owner.begin(4, 10))
        owner.retire()
        self.assertFalse(owner.begin(2, 10))
        self.assertTrue(owner.begin(4, 10))


if __name__ == "__main__":
    unittest.main()
