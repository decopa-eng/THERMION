# Ajan 99 — R005: network lifetime, observation ownership and resource accounting

Date: 2026-12-24. Previous [R004](R004-measurement-resources.md). Independent Clean-Room Firmware: exposed comparative analyst quarantine only. No private implementations or product contracts admitted.

## Scope

The fixed private reference trees from R002 remain unchanged and untruncated. Four EmberCore source files (Wi-Fi, MQTT, WebSocket printer adapter and HTTP printer adapter) structurally screened; six focused ranges read at exact pinned revision, including one full small file. Four EmberBase historical research records consulted (callback ownership, original host lifecycle, management/discovery lifecycle and network worker mock tests); bounded excerpts, not a new reproduction. Five THERMION records cross-checked at [546c46be4d99aeabc230a5a2e9a5b423ec98ce40](https://github.com/decopa-eng/THERMION/tree/546c46be4d99aeabc230a5a2e9a5b423ec98ce40). No private source snippets, paths, wire fields, endpoints, credentials, configurations, algorithms or fixtures published. Public note is not a complete reproducible private source receipt. Existing analyst exception and original implementation prohibition remain distinct.

## Public independent SDK contract review

Retrieved on 2026-12-24; versioned Wi-Fi guide and current managed-provider documentation are not proof of the exact future configured package graph.

- [ESP-IDF 6.1.1 ESP32-C3 Wi-Fi API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/network/esp_wifi.html), scan API: driver-owned result memory requires explicit documented retrieval/cleanup. Resource ownership, notification and result readiness need separate accounting. No real scan performed.
- [ESP-MQTT guide](https://docs.espressif.com/projects/esp-mqtt/en/latest/esp32/), events and API reference: a publication can span data events; later fragments need not repeat the topic. Stop and destroy are disallowed in the event handler. Queueing, network transmission and acknowledgement are separate; queued sending allocates memory. Latest documentation only; exact resolved package remains to be proven.
- [ESP WebSocket Client guide](https://docs.espressif.com/projects/esp-protocols/esp_websocket_client/docs/latest/index.html), events and API reference: thread-start, connected, data, error, disconnect, closed and impending thread-exit have distinct meanings. Data events can contain fragments or control frames. Stop/destroy cannot run in its event callback. Destruction on exit and explicit destruction are mutually exclusive. Exact selected package and actual completion evidence remain open.

## Additional comparative research questions (OPEN)

These are proposed independent review scenarios, not established defects, code designs or accepted requirements. Reuse neither private behavior nor private test inputs.

| ID | Distinction to investigate | Proposed independent verification | Relation |
|---|---|---|---|
| A99-082 | Radio association is not usable IP connectivity | Model association with no usable address, delayed address and disconnect; distinguish layer readiness. | OPEN-008 |
| A99-083 | Initial connection failure differs from loss of established service | Independently define reconnect and user recovery outcomes, including bounded attempts and cancellation. No retry constant adopted. | OPEN-008 |
| A99-084 | Scan admission is not a completed scan | Model accepted request, allocation refusal, pending operation and terminal result separately. | OPEN-008/009 |
| A99-085 | Caller timeout is not provider resource retirement | Verify documented cleanup for an independently configured driver; abstract timeout and unknown cleanup as nonterminal evidence. | OPEN-008/009 |
| A99-086 | Delayed completion can belong to a superseded operation | Model old and new benign observation requests, late success and failure; require attribution before accepting a result. | SAF-007, OPEN-008 |
| A99-087 | Empty result set differs from unavailable result | In synthetic reports distinguish zero observations, incomplete work, failed work and unknown capability. | OPEN-008 |
| A99-088 | Notification can precede caller's completed startup | Test ordering abstractly with a synchronous notification and deferred notification; owner validity must be independently established before processing. | OPEN-008/009 |
| A99-089 | Failed startup and failed cleanup are distinct | Retain original failure and independently account for cleanup result; do not assert successful disposal from a failed setup. | OPEN-009 |
| A99-090 | Revoking delivery is not proving that all users retired | Model an already-admitted caller, a queued event and completed work separately; see abstract truth-table below. | OPEN-008/009 |
| A99-091 | Retiring a transport can require a different execution context | Establish exact selected public SDK restrictions; verify ownership and blocking boundaries with non-actuating test harness. | OPEN-008/009 |
| A99-092 | A valid empty message differs from absent message | Independent benign status examples distinguish empty observation, missing observation and invalid application data. | SAF-007, OPEN-008 |
| A99-093 | Transport fragments differ from full application messages | Independently assess ordered complete reception, interruption and resource bounds using benign synthetic data; no private framing adopted. | OPEN-008/009 |
| A99-094 | Connection health differs from useful observation delivery | Simulate live connection with no current valid status; maintain distinct evidence for connection and field validity. | SAF-007/011 |
| A99-095 | Reconnect responsibility can be ambiguous | Distinguish provider reconnect, owner-initiated replacement and disabled mode; independently assess duplicated work and retained resource cost. | OPEN-008/009 |
| A99-096 | A terminal notification does not automatically prove last worker return | Compare impending exit with completed exit and documented destruction guarantees; do not claim a real SDK race from a mock. | OPEN-008/009 |
| A99-097 | Periodic status and auxiliary metadata have different latency | Model slow metadata request alongside current status; measure independent scope and age, without assuming the same freshness window. | SAF-007, OPEN-008 |
| A99-098 | A response may be correct for a previous job or configuration | Use abstract observation identities to distinguish current and obsolete results; no private identity scheme imported. | SAF-007, OPEN-008 |
| A99-099 | Network send success does not prove consumer receipt | Separate admission, queue, actual transport, acknowledgement and application observation; account for unavailable evidence. | OPEN-008 |
| A99-100 | Repeated failures may retain memory or work | In independent mock workload, track allocation, retirement and outstanding work after each failure; actual memory leakage requires measurements, not source inference. | OPEN-009 |
| A99-101 | Historical exact-source host tests do not qualify a new package | Require exact current dependency version, real configured graph, matched execution and negative outcomes. Host mocks cannot prove target SDK behavior. | OPEN-009/010 |

## Independent abstract evidence experiment (executed)

This is a finite logic sanity check of a deliberately conservative research-evidence classification, NOT a network client, teardown algorithm, real concurrency simulation or independently admitted production policy. No SDK or private test executed.

Enumerated Cartesian product of:
- new work admission open/closed (2)
- terminal witness confirmed/failed/unknown (3)
- owned resource count 0/1/2 (3)
- outstanding work count 0/1/2 (3)

Research verdict complete iff all four independent evidence predicates are true: admission closed, terminal witness confirmed, owned count zero, outstanding count zero. Cross-check conjunction versus number of satisfied predicates equals four. Actual connector JavaScript execution: 54 combinations; 1 complete; 53 incomplete; 0 mismatches; 17 combinations have confirmed terminal witness but are still incomplete. The comparison validates only the truth table for the stated abstract rule; it is not evidence that the rule is sufficient for a real system. Counts and categorical labels are test-only and not private provider representations. Reproduce with four nested loops over the listed finite sets.

## Existing THERMION evidence and deduplication

- [Primary MQTT event projection](../mqtt-event-projection.md): independently observed connection/subscription/data states and selected assembly path. Per-field expiry remains unresolved; does not prove actual physical shutdown. A99-092/093/094 are complementary test questions, not new primary decoding.
- [Ajan 02 SDK R012](../agent02/sdk-r012.md): actual isolated SDK component compile and asynchronous HTTP lifetime review; no final product link or real retirement proof. Do not count its build actions or prior tests as Ajan 99 executions.
- [Ajan 01 Klipper final evidence](../agent01/klipper-04.md): primary upstream provenance and separate acknowledgement/observation evidence already covered. No new broad Klipper research needed here.
- [Ajan 01 Prusa stage 08](../agent01/prusa-08.md): release ancestry and source identity already reviewed. Actual installed provider and runtime interoperability remain open; do not duplicate.
- [R004](R004-measurement-resources.md): resource scope unchanged. The prior note asserted a Python numerical check without a captured execution receipt in this workstream record. In R005 the same six points and tolerance were actually rechecked in connector JavaScript; 6/6 passed, maximum relative difference 3.3287e-9. This is a newly witnessed calculation, not verification of the earlier Python execution or board calibration.

## Accounting / continuation

20 new research questions (A99-082–101), cumulative 101, all analyst leads. Four private source files screened, six focused range reads, four historical private research records and five public THERMION records reviewed, three official SDK guides verified. One new abstract truth-table experiment (54 cases, no mismatch); one independent R004 numerical recheck (6/6). No firmware test, network/device action, broker run, target build, confirmed memory leak, new primary binary decoding, source import, accepted requirement or closed physical gate. Next: configuration transaction and recovery evidence; distinguish Ajan 02 prior independent work from comparative research, avoid duplicated questions and obtain independent review before admission. No changes to other agents' files or project policy.
