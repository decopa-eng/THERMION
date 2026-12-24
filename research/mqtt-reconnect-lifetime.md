# Stage 85 — MQTT reconnect configuration, event wait and task exit

Agent 00 / 2026-12-24. Pinned official 04.00.00.02 image 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](mqtt-reconnect-lifetime-evidence.json). Extends Stages 20, 21, 33, 34 and 84 without repeating their inventories. Public SDK reference: [esp-mqtt pinned source](https://github.com/espressif/esp-mqtt/tree/cac1552e62b0474c162547b7cce345d7cd1aecfe). No vendor implementation, executable bytes, credentials or private topic contents published.

## THM-NET-021A — Selected client network policy

Both selected application constructors zero their configuration prefix and set the following fields, corroborated by the pinned RV32 SDK header and consumer operands.

| Field | Bambu-associated | Cloud-associated |
|---|---:|---:|
| Keepalive request (s) | 30 | 30 |
| Network operation timeout request (ms) | 35000 | 35000 |
| Disable SDK automatic reconnect | 1 | 1 |
| Reconnect timeout override in selected construction | 0 | 0 |
| Connection refresh override in selected construction | 0 | 0 |

The timeout literal is 0x9000 minus 1864. The selected config consumer defaults nonpositive network timeout to 10000, inverts disable-auto into the internal boolean, and defaults zero reconnect timeout to 10000. These are separate settings: the selected 35000 ms network operation timeout does not define a whole-session deadline; the 10000 ms reconnect default does not mean that SDK automatic reconnect is enabled. The zero-initialized refresh field is not an observed periodic refresh. No subsequent mutation coverage or measured timing inferred. Keepalive is a protocol setting, not a telemetry freshness limit.

## THM-NET-022A — Explicit reconnect admission and SDK wait state

The selected abort path closes the transport candidate, copies configured reconnect timeout, records the two-word millisecond timestamp, sets internal state 3, publishes event 2 and clears the ping-wait byte. The generic reconnect candidate accepts internal state 3, clears its current wait timeout, sets event bit 2, returns zero; null/other-state results are separate. The bounded direct IROM scan resolves one incoming transfer, the selected Bambu application call at 0x4200b55e, which checks the result. No absence claim for indirect or other executable-region references.

The selected wait-state path reads internal automatic reconnect enable. Its automatic branch compares elapsed two-word time against the current timeout before clearing state and refreshing the timestamp. Its manual branch tests event bit 2, calls the corresponding event service with bit 2, clears state and restores default timeout 10000. The public SDK source establishes the intended get/clear semantics; the exact underlying event service identity is not recovered. The selected wait call uses bit 2, clear false and all true. No measured sleep duration, reconnect cadence, backoff bound or eventual connection guarantee.

## THM-NET-023A — Task exit and queued data boundary

The selected MQTT worker exit closes transport, invokes the already established outbox delete-all candidate, signals stopped bit 1 and then stores internal state 1. The ordering is static evidence that the stopped notification and final state write are separate operations. It does not prove a race, cleanup success or no further execution. The reconnect-abort path differs from the final exit and does not invoke the selected delete-all helper in its bounded local region. Thus outbound queue expiry/cleanup, manual reconnect, subscription readiness and inbound freshness must be treated separately. No claim that a particular message survives or is delivered across reconnect.

Independent acceptance proposals: distinct session epochs, correlation of subscription results, reject stale or invalid source data independently of transport readiness, bounded reconnect/cancellation policy, explicit queue ownership and teardown completion. These are review criteria only, not an adopted implementation or safety limit. No network interaction, hardware operation, deployment or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host-only replay verifies ten selected groups. CI evidence recorded separately.

**CI execution follow-up:** [run 51544292747](https://github.com/decopa-eng/THERMION/actions/runs/51544292747), job 159300525040, exact commit a3396e02f0d438d73ecf3e806eedec40619f7761. Success; 10/10 new selected static groups and all 41 prior PASS summary lines verified. [CI result](agent00-stage85-ci-result.json). No actual reconnect timing or broker behavior measured.
