# AJAN 01 — Klipper3D upstream research 01

2026-12-24. [Source inventory and pinned evidence](klipper-01-evidence.json). Two organization repositories, 7987 listed blobs across nontruncated trees; selected contents read, not full audit. Klipper main snapshot f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19; BIGTREETECH fork 797 behind, 0 ahead at comparison. verify_heater identical blob to earlier review, no duplicate finding count. Translation repo README confirms its role.

## New relevant findings

- Layered thermal architecture: host on/off or PID regulation, separate heat-rise and cumulative error supervision, MCU range checking and scheduled output expiry/default on shutdown. These are conceptual references, not Panda Breath hardware mapping, timing constants, or independent physical protection proof. Preserve all THERMION P0 requirements.
- PID: derivative on measurement, bounded integral and output, integral update conditional on unsaturated output. Thermistor: three-point Steinhart-Hart and beta model; no vendor coefficients imported. Fan RPM may be missing rather than zero. No actuator changes.
- Static candidate A: heater get_temp() substitutes zero for stale reading, while get_status() exposes cached smoothed value without that same test. API eventtime is query time, not a proven physical sample timestamp. Distinguish fresh receipt from fresh sample; missing/unknown is not zero. No runtime failure reproduced.
- Static candidate B: combined sensor's truthiness check skips exactly zero aggregate. Mathematical zero case confirmed, not whole-app behavior. Preserve explicit validity and age.
- Static candidate C: ADC scaled references initialize to zero, division uses reference difference without local zero-span guard. Callback order may protect actual startup; not a confirmed runtime bug. Require valid references and nonzero span before conversion.
- Native Klipper API uses Unix domain socket and ETX (0x03) JSON framing, unlike Moonraker WebSocket transport. Request IDs correlate responses that can finish out of order; subscriptions send asynchronous updates. Discover configured objects dynamically; print_stats depends on virtual_sdcard; idle_timeout state is not print job state. Remote clock and local receipt clock separate. No printer command, endpoint exposure or authentication change.

## Independent checks
48/48 checks executed in connector JS. Native ETX framing tested with fragmented/coalesced ASCII messages, escaped control value, invalid and oversized frames; independent session model verifies ID correlation, old epochs, full baseline and per-field receipt age, without claiming sample freshness. Normalization and state classification are mathematical/context checks only. Test-only sizes and time units are not production settings. [Results](klipper-01-tests.json), [runner](../../tools/test_klipper_research_model.cjs). Existing free CI extended; hosted result must be independently verified.

## Remaining high-value scope
Review MCU shutdown scheduling/clock rollover and public protocol/status subscription implementation, temperature test coverage and relevant upstream changes. Avoid unrelated motion/geometry and translation duplicates. Actual authorized Moonraker/ESP32 integration and hardware safety remain unverified. GPL sources not copied into implementation. No primary Panda Breath reanalysis or other firmware projects.
