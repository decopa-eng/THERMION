import json
import unittest
from moonraker_envelope import Field, Response, MAX_RESPONSE, MAX_DEPTH, MAX_ID, parse_query_response

SENSOR = "temperature_sensor chamber"


def fixture(status=None, stamp=12.5, request_id=7):
    if status is None:
        status = {"webhooks": {"state": "ready"}, "print_stats": {"state": "printing"},
                  SENSOR: {"temperature": 0}}
    return json.dumps({"jsonrpc": "2.0", "id": request_id,
                       "result": {"eventtime": stamp, "status": status}}).encode()


class EnvelopeTests(unittest.TestCase):
    def parse(self, raw=None, **kwargs):
        ctx = dict(expected_id=7, expected_session=3, delivered_session=3, selected_sensor=SENSOR)
        ctx.update(kwargs)
        return parse_query_response(fixture() if raw is None else raw, **ctx)

    def test_valid_and_zero(self):
        self.assertEqual(self.parse(), Response("decoded_observation", 12.5,
                         Field("value", "printing"), Field("value", 0.0)))

    def test_omitted_fields(self):
        self.assertEqual(self.parse(fixture({"webhooks": {"state": "ready"}})),
                         Response("decoded_observation", 12.5))

    def test_null_distinct(self):
        status = {"webhooks": {"state": "ready"}, "print_stats": {"state": None},
                  SENSOR: {"temperature": None}}
        self.assertEqual(self.parse(fixture(status)).job, Field("null"))
        self.assertEqual(self.parse(fixture(status)).temperature, Field("null"))

    def test_bad_fields_independent(self):
        for value in (True, [], {}, 5, "", "x"*33):
            status = {"webhooks": {"state": "ready"}, "print_stats": {"state": value},
                      SENSOR: {"temperature": -1.5}}
            result = self.parse(fixture(status))
            self.assertEqual(result.job, Field("invalid"))
            self.assertEqual(result.temperature, Field("value", -1.5))
        for value in (True, "20", [], {}):
            status[SENSOR] = {"temperature": value}
            self.assertEqual(self.parse(fixture(status)).temperature, Field("invalid"))

    def test_invalid_object(self):
        status = {"webhooks": {"state": "ready"}, "print_stats": None, SENSOR: []}
        result = self.parse(fixture(status))
        self.assertEqual(result.job, Field("invalid"))
        self.assertEqual(result.temperature, Field("invalid"))

    def test_selected_sensor_only(self):
        status = {"webhooks": {"state": "ready"}, "temperature_sensor other": {"temperature": 99}}
        self.assertEqual(self.parse(fixture(status)).temperature, Field())
        self.assertEqual(self.parse(selected_sensor=None).temperature, Field())

    def test_readiness_separate(self):
        for state in ("startup", "shutdown", "error", None, "printing"):
            status = {"webhooks": {"state": state}, "print_stats": {"state": "printing"}}
            self.assertEqual(self.parse(fixture(status)), Response("printer_unavailable"))
        self.assertEqual(self.parse(fixture({})), Response("printer_unavailable"))

    def test_request_id_and_session(self):
        for identity in (True, None, 8, "7", 7.0, -1):
            self.assertEqual(self.parse(fixture(request_id=identity)).status, "request_mismatch")
        self.assertEqual(self.parse(delivered_session=2).status, "session_mismatch")
        self.assertEqual(self.parse(fixture(request_id=MAX_ID), expected_id=MAX_ID).status,
                         "decoded_observation")

    def test_context_invalid(self):
        for ctx in ({"expected_id": 0}, {"expected_session": True}, {"delivered_session": -1},
                    {"selected_sensor": ""}, {"selected_sensor": "webhooks"},
                    {"selected_sensor": "x"*97}):
            self.assertEqual(self.parse(**ctx).status, "invalid_context")

    def test_error_and_envelope(self):
        for obj, expected in (
            ({"jsonrpc":"2.0","id":7,"error":{"code":1}}, "remote_error"),
            ({"jsonrpc":"2.0","id":7,"error":{},"result":{}}, "invalid_envelope"),
            ({"jsonrpc":"2.0","method":"notify_status_update"}, "request_mismatch"),
            ({"jsonrpc":"1.0","id":7,"result":{}}, "invalid_envelope"),
            ([], "invalid_envelope"),
            ({"jsonrpc":"2.0","id":7,"result":[]}, "invalid_envelope")):
            self.assertEqual(self.parse(json.dumps(obj).encode()).status, expected)

    def test_remote_time_not_local(self):
        for stamp in (0, 1.25, 1e100):
            self.assertEqual(self.parse(fixture(stamp=stamp)).remote_eventtime, stamp)
        for stamp in (-1, None, True, "12"):
            self.assertEqual(self.parse(fixture(stamp=stamp)).status, "invalid_result")

    def test_duplicate_keys_and_json_limits(self):
        for raw in (b'{"id":7,"id":8}', b'{"nested":{"state":1,"state":2}}',
                    b'{"x":NaN}', b'{"x":Infinity}', b'{"x":1e999}', b'\xff',
                    b'['*1500+b']'*1500, b'{}{}'):
            self.assertEqual(self.parse(raw).status, "invalid_json")
        for raw in (b"", b"x"*(MAX_RESPONSE+1), bytearray(fixture())):
            self.assertEqual(self.parse(raw).status, "invalid_size_or_input")

    def test_explicit_depth_boundary(self):
        # Response/root/result/status have three open containers; an extra
        # field below status consumes the remaining permitted depth.
        for container in ("array", "object", "mixed"):
            for depth in (MAX_DEPTH-1, MAX_DEPTH, MAX_DEPTH+1, 1000):
                with self.subTest(container=container, depth=depth):
                    opens = []
                    closes = []
                    for n in range(depth-3):
                        obj = container == "object" or (container == "mixed" and n % 2 == 0)
                        opens.append(b'{"x":' if obj else b'[')
                        closes.append(b'}' if obj else b']')
                    raw = (b'{"jsonrpc":"2.0","id":7,"result":{"eventtime":0,'
                           b'"status":{"webhooks":{"state":"ready"},"extra":'
                           + b''.join(opens) + b'0' + b''.join(reversed(closes)) + b'}}}')
                    self.assertLessEqual(len(raw), MAX_RESPONSE)
                    self.assertEqual(self.parse(raw).status,
                                     "decoded_observation" if depth <= MAX_DEPTH else "invalid_json")

    def test_quoted_delimiters_and_escapes(self):
        for text in ("["*100, "}"*100, '"'*100, chr(92)*101,
                     (chr(92)+'"'+"]{")*30, "雪"+"["*100):
            with self.subTest(text=text):
                status = {"webhooks": {"state": "ready"}, "extra": text}
                self.assertEqual(self.parse(fixture(status)).status, "decoded_observation")

    def test_depth_rejected_before_decoder(self):
        from unittest.mock import patch
        raw = b'['*(MAX_DEPTH+1) + b'0' + b']'*(MAX_DEPTH+1)
        with patch("moonraker_envelope.json.loads", side_effect=AssertionError("decoder invoked")):
            self.assertEqual(self.parse(raw).status, "invalid_json")

    def test_unbalanced_and_unterminated(self):
        for raw in (b']', b'{', b'["unfinished', b'{"x":[0}', b'{"x":1}}'):
            self.assertEqual(self.parse(raw).status, "invalid_json")


if __name__ == "__main__":
    unittest.main()
