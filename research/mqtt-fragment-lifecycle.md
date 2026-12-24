# Stage 108 — MQTT fragment result and reset ownership boundaries

Agent 00 / 2026-12-24. Starting snapshot 9f6cc10b88aa3ac52d1bf29e0f82000e7d2cb36f. Official 04.00.00.02 image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Extends [Stage 21](mqtt-event-projection.md) and [Stage 86](source-field-freshness.md). No credentials, private topics, crafted payloads, firmware bytes, implementation reuse or network operation.

## Selected primary lifecycle evidence

Prior analysis established fragment length, continuity and completion checks. This pass distinguishes the result and ownership routes of the selected ingest function, rather than repeating the raw timestamp-reader scan.

- A new-fragment route reaches the selected projection reset at 0x4202234c. A separate selected common rejection path invokes that reset at 0x42022358 and tail-transfers to a different helper at 0x42022372. Earlier Stage 21 verified the reset span (424 B); this pass does not establish the tail helper's ultimate result or all callers.
- Three selected direct rejection edges converge on the literal result 2 at 0x4202237a, distinct from the common reset-and-tail route. Do not assume identical cleanup for all rejected events, or infer runtime acceptance of malformed input.
- Active indicator and declared extent have separate selected stores. The continuation path compares saved and current extent; selected continuity/bounds/nonzero-null-data rejection branches reach the common reset route. These observations corroborate Stage 21 and are not independent discoveries of new fields.
- The feed helper at 0x420223f6 has a selected return comparison to 3 at 0x420223fc that reaches the common reset path. Its complete return contract and semantics remain unresolved.
- Accumulated length store at 0x42022402 precedes selected result 0 and completion comparison. On selected equal completion, the active indicator is cleared before the finalizer tail-transfer. Partial progress is not a newly published observation. Stage 86 already established that only selected result 1 reaches accepted-message timestamp publication; no full dominance or per-field freshness claim.

Six selected static semantic groups were independently checked connector-side. Some are corroborative of Stage 21; do not treat the six as six independent discoveries. [Structured evidence](mqtt-fragment-lifecycle-evidence.json) and [host replay](../tools/verify_agent00_mqtt_fragment_lifecycle.py) are registered for the existing pinned-input CI.

## Independent review boundary

A neutral receiver specification should separately account for ownership of incomplete input, deterministic rejection cleanup, bounded accumulation, complete validated-message publication and session invalidation. No transport state or partial parse should be treated as fresh authorized data. A completed report is not proof that each individual field was received, valid or fresh. Independently verify these properties in synthetic isolated tests, without reconstructing private authentication or exercising the OEM device. No production limits, parser implementation or payload adopted.

## Status

CI result pending. Historical primary suite 7,477, separate 24-case model replay, three archive observations, five target objects and one partial link unchanged. No actual network/target execution, physical load state, measured resource saving, or P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 108 CI closure:** run 51575607780 succeeded, 6/6 groups. [Receipt](agent00-stage108-ci-result.json). [Stage 109](mqtt-finalization-lifecycle.md) refines the common reject helper and finalization result boundary.
