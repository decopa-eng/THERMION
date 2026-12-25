"""Bounded offline parser for a solicited Moonraker JSON-RPC query response."""
from dataclasses import dataclass
import json
import math

MAX_RESPONSE = 8192
MAX_DEPTH = 32
MAX_ID = (1 << 64) - 1
MAX_SENSOR_NAME = 96


@dataclass(frozen=True)
class Field:
    kind: str = "omitted"
    value: str | float | None = None


@dataclass(frozen=True)
class Response:
    status: str
    remote_eventtime: float | None = None
    job: Field = Field()
    temperature: Field = Field()


def _check_depth(text):
    # Bound structural nesting before the runtime JSON decoder is invoked.
    # Quoted delimiters and escaped quotes/backslashes are not structure.
    # Full syntax checking remains the responsibility of json.loads.
    depth = 0
    quoted = False
    escaped = False
    for char in text:
        if quoted:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                quoted = False
        elif char == '"':
            quoted = True
        elif char in "[{":
            depth += 1
            if depth > MAX_DEPTH:
                raise ValueError("nesting limit")
        elif char in "]}":
            depth -= 1
            if depth < 0:
                raise ValueError("unbalanced nesting")
    if depth or quoted or escaped:
        raise ValueError("incomplete JSON")


def _unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate member")
        result[key] = value
    return result


def _finite_float(text):
    value = float(text)
    if not math.isfinite(value):
        raise ValueError("nonfinite number")
    return value


def _reject_constant(_):
    raise ValueError("nonstandard JSON constant")


def _id(value):
    return type(value) is int and 0 < value <= MAX_ID


def _field(status, obj, key, value_type):
    if obj not in status:
        return Field()
    record = status[obj]
    if type(record) is not dict:
        return Field("invalid")
    if key not in record:
        return Field()
    value = record[key]
    if value is None:
        return Field("null")
    if value_type == "job":
        if type(value) is str and 0 < len(value) <= 32:
            return Field("value", value)
    elif type(value) in (int, float):
        try:
            converted = float(value)
            if math.isfinite(converted):
                return Field("value", converted)
        except OverflowError:
            pass
    return Field("invalid")


def parse_query_response(raw, *, expected_id, expected_session,
                         delivered_session, selected_sensor=None):
    """Decode a bounded immutable snapshot, never authenticate the peer.

    External session labels are fixture correlation, not transport trust.
    Only solicited printer.objects.query responses with webhooks.state ready
    are supported. Remote eventtime is metadata, not a local freshness tick.
    No request tracking, network I/O, control, or local time conversion.
    """
    if (not _id(expected_id) or not _id(expected_session)
            or not _id(delivered_session)
            or (selected_sensor is not None and (
                type(selected_sensor) is not str or
                not 0 < len(selected_sensor) <= MAX_SENSOR_NAME or
                selected_sensor in ("webhooks", "print_stats")))):
        return Response("invalid_context")
    if expected_session != delivered_session:
        return Response("session_mismatch")
    if type(raw) is not bytes or not 0 < len(raw) <= MAX_RESPONSE:
        return Response("invalid_size_or_input")
    try:
        decoded = raw.decode("utf-8", errors="strict")
        _check_depth(decoded)
        root = json.loads(decoded,
                          object_pairs_hook=_unique, parse_float=_finite_float,
                          parse_constant=_reject_constant)
    except (ValueError, UnicodeError, RecursionError, OverflowError):
        return Response("invalid_json")
    if type(root) is not dict or root.get("jsonrpc") != "2.0":
        return Response("invalid_envelope")
    if not _id(root.get("id")) or root["id"] != expected_id:
        return Response("request_mismatch")
    if set(root) == {"jsonrpc", "id", "error"}:
        return Response("remote_error")
    if set(root) != {"jsonrpc", "id", "result"} or type(root["result"]) is not dict:
        return Response("invalid_envelope")
    result = root["result"]
    stamp = result.get("eventtime")
    status = result.get("status")
    if type(stamp) not in (int, float) or type(status) is not dict:
        return Response("invalid_result")
    try:
        stamp = float(stamp)
    except OverflowError:
        return Response("invalid_result")
    if not math.isfinite(stamp) or stamp < 0:
        return Response("invalid_result")
    ready = status.get("webhooks")
    if type(ready) is not dict or ready.get("state") != "ready":
        return Response("printer_unavailable")
    return Response("decoded_observation", stamp,
                    _field(status, "print_stats", "state", "job"),
                    _field(status, selected_sensor, "temperature", "temperature")
                    if selected_sensor is not None else Field())
