"""Serialized offline request correlation; no transport or observation authority."""
from dataclasses import dataclass
from moonraker_envelope import MAX_ID, MAX_SENSOR_NAME, Response, parse_query_response


def _uint(value):
    return type(value) is int and 0 <= value <= MAX_ID


def _positive(value):
    return _uint(value) and value != 0


@dataclass(frozen=True)
class Pending:
    request_id: int
    issued_at: int
    deadline: int


@dataclass(frozen=True)
class Delivery:
    status: str
    response: Response | None = None
    request: Pending | None = None
    received_at: int | None = None
    session: int | None = None


class RequestOwner:
    """One outstanding query; external serialized caller and synthetic clocks.

    Local ticks bracket request/receipt only. They are NOT acquisition times.
    Remote eventtime is used solely as a conservative ordering watermark.
    No authenticated transport, clock mapping, sensor freshness, or commands.
    """
    def __init__(self):
        self._session = None
        self._highest_session = 0
        self._highest_id = 0
        self._last_now = None
        self._remote_time = None
        self._sensor = None
        self._pending = None

    @property
    def session(self):
        return self._session

    @property
    def pending(self):
        return self._pending

    def retire(self):
        self._session = None
        self._pending = None
        self._remote_time = None
        self._sensor = None

    def _advance(self, now):
        if not _uint(now) or (self._last_now is not None and now < self._last_now):
            self.retire()
            return "clock_invalid"
        self._last_now = now
        if self._pending is not None and now >= self._pending.deadline:
            self.retire()
            return "timeout"
        return "active" if self._session is not None else "inactive"

    def poll(self, now):
        return self._advance(now)

    def begin(self, session, now, selected_sensor=None):
        if self._advance(now) != "inactive":
            return False
        if (not _positive(session) or session <= self._highest_session
                or (selected_sensor is not None and (
                    type(selected_sensor) is not str
                    or not 0 < len(selected_sensor) <= MAX_SENSOR_NAME
                    or selected_sensor in ("webhooks", "print_stats")))):
            return False
        self._session = session
        self._highest_session = session
        self._highest_id = 0
        self._sensor = selected_sensor
        return True

    def issue(self, session, request_id, now, timeout):
        if self._advance(now) != "active":
            return False
        if (not _positive(session) or session != self._session
                or self._pending is not None or not _positive(request_id)
                or request_id <= self._highest_id or not _positive(timeout)
                or timeout > MAX_ID - now):
            return False
        self._highest_id = request_id
        self._pending = Pending(request_id, now, now + timeout)
        return True

    def receive(self, delivered_session, raw, now):
        state = self._advance(now)
        if state != "active":
            return Delivery(state)
        if not _positive(delivered_session) or delivered_session != self._session:
            return Delivery("session_mismatch")
        if self._pending is None:
            return Delivery("no_pending")
        pending = self._pending
        response = parse_query_response(raw, expected_id=pending.request_id,
                                        expected_session=self._session,
                                        delivered_session=delivered_session,
                                        selected_sensor=self._sensor)
        # Any invalid current-session envelope retires the witness rather than
        # trying to recover ambiguous ordering from subsequent input.
        if response.status != "decoded_observation":
            self.retire()
            return Delivery(response.status)
        if self._remote_time is not None and response.remote_eventtime <= self._remote_time:
            self.retire()
            return Delivery("remote_order_invalid")
        self._remote_time = response.remote_eventtime
        self._pending = None
        return Delivery("correlated_observation", response, pending, now, self._session)
