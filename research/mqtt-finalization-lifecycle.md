# Stage 109 — MQTT finalization, projection clearing and publication boundary

Agent 00 / 2026-12-24. Baseline b5a3582834483a7445811f57faa4489726c5d971. Official 04.00.00.02 image, primary commit 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Extends [Stage 108](mqtt-fragment-lifecycle.md), [Stage 21](mqtt-event-projection.md) and [Stage 86](source-field-freshness.md). No proprietary implementation, binary bytes, private protocol construction, network or device operation.

## New selected static evidence

Stage 108 left the rejection tail helper's result unresolved. It now resolves to a selected rejection flag store, zeroing call over the first 64 bytes of parser state and literal return 3. This is a local helper contract, not a global error enum or proof that every rejection reaches it.

The selected finalizer first checks the retained rejection indicator and returns 3 if set. A conditional completion path invokes two selected helpers, rechecks the rejection indicator and clears an intermediate parser state on the selected success continuation. A subsequent structural predicate checks two parser state fields before reaching either the rejection helper or the final publication selection. No complete grammar, semantic authorization, or full path coverage is established.

A separate completion marker is stored before the final selected publication predicate is read. The selected positive predicate returns 1; the alternate path clears the first 64 bytes using the same ROM zeroing candidate and returns 2. The broader reset still clears 424 bytes (Stage 21). These spans must not be treated as interchangeable or as clearing the separately published record. The marker and positive result are distinct from per-field freshness and actual externally authorized control.

Six selected static groups independently checked connector-side (reject result, prior rejection, conditional finish, structural predicate, final publication and nonpublication). Some anchors corroborate earlier work. The existing pinned-input checker now includes these checks. No new parser implementation or private payloads admitted. [Structured evidence](mqtt-finalization-evidence.json).

## Verified Stage 108 CI

[Run 51575607780](https://github.com/decopa-eng/THERMION/actions/runs/51575607780), job 159404763692, exact head c72c990e94991757a2c2b053d8127153d23c42b1: SUCCESS; 6/6 MQTT fragment groups and earlier regression groups. [Receipt](agent00-stage108-ci-result.json). Updated primary cumulative count 7,483 (516 static, 8 public source, 6,953 synthetic/abstract, 6 arithmetic). Separate Stage 106 replay 24 and three archive observations, five target objects and one partial link are not added.

## Acceptance boundaries

Independently specify complete-message validation and transactional publication of only valid current-session observations. Treat rejected or incomplete observations separately from the last known published value, and ensure stale state cannot satisfy control admission. No copied parser, vendor state layout or numerical production threshold. No real malformed-input test, authorization claim, resource saving, physical load operation or P0 closure. Stage 109 replay pending. Independent Clean-Room Firmware mandatory.

**Stage 109 CI closure:** run 51576197693 SUCCESS, six finalization groups, [receipt](agent00-stage109-ci-result.json). [Stage 110](auto-observation-acceptance.md) proposes independent abstract acceptance criteria, not OEM runtime verification.
