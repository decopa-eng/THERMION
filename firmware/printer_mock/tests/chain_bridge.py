"""Test-only typed argv bridge; not a transport, clock mapper or trust boundary."""
from dataclasses import dataclass
import math


@dataclass(frozen=True)
class TimeEvidence:
    session: int
    request_id: int
    observed_at: int


def apply_args(delivery, job_time=None, temperature_time=None):
    """Require explicit independent synthetic time for each present field.

    The fixture restricts acquisition to the request/receipt interval. A real
    provider must establish acquisition semantics independently; the interval
    alone is not proof of a measurement or its freshness.
    """
    if delivery.status != "correlated_observation":
        raise ValueError("not correlated")
    if delivery.session is None or delivery.request is None or delivery.response is None:
        raise ValueError("missing correlation")
    pending = delivery.request

    def encode(field, evidence):
        if field.kind == "omitted":
            if evidence is not None:
                raise ValueError("unexpected time for omitted field")
            return ["0", "omitted", "-"]
        if (not isinstance(evidence, TimeEvidence)
                or type(evidence.session) is not int
                or type(evidence.request_id) is not int
                or type(evidence.observed_at) is not int
                or evidence.session != delivery.session
                or evidence.request_id != pending.request_id
                or not pending.issued_at <= evidence.observed_at <= delivery.received_at):
            raise ValueError("unbound time evidence")
        if field.kind == "value":
            if type(field.value) is str and "\0" not in field.value:
                value = field.value
            elif type(field.value) is float and math.isfinite(field.value):
                value = repr(field.value)
            else:
                # Unrepresentable argv value is explicit invalid data.
                return [str(evidence.observed_at), "invalid", "-"]
        elif field.kind in ("null", "invalid") and field.value is None:
            value = "-"
        else:
            raise ValueError("bad field")
        return [str(evidence.observed_at), field.kind, value]

    return ["apply", str(delivery.session), str(pending.request_id), str(delivery.received_at),
            *encode(delivery.response.job, job_time),
            *encode(delivery.response.temperature, temperature_time)]
