# Stage 84 — Cloud MQTT admission, subscription readiness and teardown

Agent 00 / 2026-12-24. Official 04.00.00.02 application pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241; [structured evidence](cloud-mqtt-session-lifetime-evidence.json). Refines Stages 20, 21 and 33. Public SDK correlation: [esp-mqtt pinned source](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/mqtt_client.c). No vendor source, binary bytes, credentials or private topic contents distributed.

## THM-NET-018A — Selected cloud client admission

The cloud-associated constructor saves the initialized handle, checks null, registers a callback for event selector -1, checks registration result and starts the client only on registration success. Selected registration or start failure reaches destroy, clears the handle, and writes local state 7. The callback address materializes to 0x4200cd6e. This is distinct from the Bambu-associated event callback studied in Stage 21. Selected initialization/start success is not broker acceptance, subscription success or authenticated telemetry. Failure cleanup success not inferred.

## THM-NET-019A — Subscription event count versus session readiness

The callback gates processing on a separate byte and branches on event IDs 1, 2 and 3, correlated with CONNECTED, DISCONNECTED and SUBSCRIBED. Selected connected processing initializes a pair of adjacent byte fields with a halfword literal 512 (little-endian count 0, threshold 2), submits two subscription requests with QoS argument 1, and does not locally test the first returned message identifier before the second submission. The selected subscribed route reads count and threshold, increments and masks the count to 8 bits, stores it, then compares against threshold. Once the threshold is reached it stores event ID 3 in the selected session state word. This is evidence of local count-based readiness, not proof of distinct successful subscription acknowledgments, broker authorization, complete event correlation or valid/fresh incoming telemetry. The disconnected branch stores event ID 2, clears a separate byte and invokes parser/reset candidate. No private topic text or identity material extracted.

## THM-NET-020A — Stop/destroy ownership and waiting contract

Two cloud-associated teardown paths are selected: the helper checks stop and destroy returns before clearing handle and state; the loop path retries after nonzero stop or destroy results and clears the handle only on selected successful destroy. The generic MQTT stop candidate checks running state and current task identity; selected failure returns -1, while selected successful path clears the run byte, stores state 1, releases the API lock and calls the event-group wait with mask 1, clear false, all true, maximum wait argument -1. This matches the pinned SDK stop semantics (lines 1833–1868). The generic destroy caller is separate and its own stop result is not checked before subsequent cleanup (Stage 33; upstream lines 896–918). A bounded direct-transfer scan identifies three stop callers. No guaranteed bounded shutdown, complete callback exclusion, successful transport close, or concurrent safety proof.

## Independent review implications

Distinguish initialization, registration, task start, transport connected, individually correlated subscription acceptance, valid/fresh data, and completion of teardown. Treat stale or duplicate subscription events as test cases; do not let a local count stand for authenticated readiness. Require explicit ownership of accepted work and a defined cancellation/timeout contract independent of physical protection. These are proposed acceptance considerations, not owner-approved implementation choices. No physical tests, actual broker traffic, firmware execution, deployment or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host-only static verification groups are recorded separately from runtime acceptance.

**CI execution follow-up:** [run 51540896765](https://github.com/decopa-eng/THERMION/actions/runs/51540896765), job 159289335055, exact commit c74c2bada2599432822927d86dd531780d9131d9. Success; 12/12 new selected static groups and all 40 prior PASS summary lines verified. [CI result](agent00-stage84-ci-result.json). No actual broker or teardown behavior measured.

**Stage 85 follow-up:** [MQTT reconnect and task exit](mqtt-reconnect-lifetime.md) separates selected disabled SDK auto reconnect, network timeout, manual reconnect admission and worker exit cleanup. No runtime timing or stale-data proof.

**Stage 89 follow-up:** [MQTT TLS verification](mqtt-tls-verification.md) differentiates selected broker verification construction from transport, and resolves the cloud bundle attachment candidate. No runtime authentication proof.
