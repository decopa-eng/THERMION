# AJAN 01 — Klipper final evidence and sample-delivery audit

2026-12-24. [Evidence](klipper-04-evidence.json). All 41 prior source references across 36 unique paths match the pinned upstream tree. This verifies provenance only, not all cited line ranges or semantic conclusions. A single large reread exceeded the tool call limit; no full content audit claimed.

## Last targeted source pass
- [klippy/mcu.py](https://github.com/Klipper3d/klipper/blob/f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19/klippy/mcu.py#L560): ADC state begins with zero pair; legacy single-value and newer batched response paths reconstruct sample times from next clock and report interval. Host configuration bounds aggregate to 16-bit range. Independent receiver should validate record count, complete sample width, nonempty batches and explicit first-valid observation; received data is not automatically valid physical data.
- [klippy/extras/bulk_sensor.py](https://github.com/Klipper3d/klipper/blob/f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19/klippy/extras/bulk_sensor.py#L118): Thread-protected queue, batch drain, sequence and overflow counters, timestamp regression. Session start clears stale queue. Queue count and clock reconstruction require explicit independent capacity, ordering and uncertainty policies.
- [src/sensor_bulk.c](https://github.com/Klipper3d/klipper/blob/f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19/src/sensor_bulk.c#L12): MCU reports sequence, buffered count and possible-overflow count separately; resets counters and pending sample count at session reset.
- [docs/Protocol.md](https://github.com/Klipper3d/klipper/blob/f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19/docs/Protocol.md#L307): Host-to-MCU command delivery is sequenced with retries and ACKs; MCU-to-host responses may be lost and are not automatically retransmitted. Response sequence field is not a telemetry sequence counter.
- [docs/Debugging.md](https://github.com/Klipper3d/klipper/blob/f80637c298f8cfe7bf4c3fe57b5dbf7d40266e19/docs/Debugging.md#L5): Upstream regression harness requires generated platform dictionaries. Not executed: no upstream toolchain or dictionaries installed; independent research model does not substitute for native tests.

Independent requirement: distinguish transport receipt, command acknowledgement, sample validity and physical sample age. Explicitly validate batch shape, timestamps, missing data, sequence wrap and reset; do not equate protocol ACKs with current sensor readings. No imported source or hardware parameters.

34/34 synthetic checks executed in connector JS. [Results](klipper-04-tests.json). Test-only 16-bit words and sequence numbers, limits and timestamps are illustrative; no actual Klipper protocol or native regression execution. Existing free CI extended, result verified separately.

**Closure:** targeted public Klipper research is complete. No additional broad search is needed unless a concrete integration blocker appears. Hardware, real network and ESP32 resource tests remain open. All P0 gates remain unchanged. No primary Panda Breath reanalysis; no EmberCore/EmberBase.
