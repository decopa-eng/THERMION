# THERMION — Agent 98 R026 | Notification loss, class isolation and obsolete acknowledgements

**Date:** 2026-12-24  
**Baseline:** [14941e7763716db1e73d858deeebd32c235eb0ef](https://github.com/decopa-eng/THERMION/tree/14941e7763716db1e73d858deeebd32c235eb0ef)  
**Status:** PINNED CONTRACT REVIEW AND EXECUTED ABSTRACT MODELS COMPLETE / ACTUAL DELIVERY AND PRODUCT ACCEPTANCE OPEN

## 1. Distinct research scope

Agent 00 Stage 58 identifies selected OEM logical request clearing and a separate notification word; Stage 50 traces selected task notification paths. Agent 02 R018 studies diagnostic resource limits; Agent 98 R004 examines generic finite trace loss. R026 adds class-specific event identity conservation under mixed traffic and the separate issue of an obsolete acknowledgement suppressing a later pending notification. No vendor code, mask, record schema or device behavior copied. No new OEM decoding.

## 2. Public SDK contract

- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — blob a52179fccd3abb2515e13a7e5e153239a7d1a181, selected lines 116–119,1955–1969,2239–2244.
- [components/freertos/FreeRTOS-Kernel/include/freertos/queue.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/queue.h) — blob 2b131bc2f9b4578e1b219fbf101aaa09789aa5fe, selected lines 267–270,344,417–420,568–575,891,954.
- [components/esp_event/include/esp_event.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/include/esp_event.h) — blob 2d0f5ff4be9204934da0b80a3fbd4efc05f96b88, selected lines 93,358,386.

- Task notification bit-set, increment, overwrite and no-overwrite operations have distinct meaning; a bit is not an event log and an overwritten value may never have been consumed.
- The wait interface can copy a notification value and clear configured bits. A returned observation is distinct from later application-level acknowledgement. An application-level read/process/clear sequence must not be assumed equivalent to an indivisible kernel operation.
- Queue send reports failure when full. Event posting also has timeout outcomes; distinguish attempted publication, admitted records, handler dispatch and actual processing. Do not equate an API success with physical fault resolution.
- No specific FreeRTOS notification index, queue or event-loop API is selected as a product fault mechanism here.

## 3. Executed mixed-traffic model

The [original model](R026-notification-model.js) enumerates 3^8 = 6,561 ordered arrival histories: eight positions, each none, normal or fault, arranged as two arrivals per slot across four slots. Service removes one item at the end of slots 2 and 4. A capacity-two abstract queue is initially empty. Compare three invented policies: shared FIFO drop-new; shared FIFO overwrite oldest; and class-priority with at most one pending normal item, eviction of a pending normal item when a fault arrives to a full queue, and fault-first service. The last policy does not guarantee fault delivery under fault-only overload.

The model tracks distinct original event IDs offline. After every slot, generated IDs must equal the disjoint delivered, dropped and pending IDs and capacity must be respected. All 78,732 slot checks across the 19,683 policy-history evaluations passed. The observer's identity tracking is part of the synthetic oracle, not an embedded implementation.

| Policy | Histories losing a fault | Fault delivered | Fault dropped | Fault pending | Normal dropped |
|---|---:|---:|---:|---:|---:|
| shared_drop_new | 4720 | 6516 | 7776 | 3204 | 7776 |
| shared_overwrite_oldest | 4720 | 6516 | 7776 | 3204 | 7776 |
| reserved_fault_priority | 1953 | 11058 | 2709 | 3729 | 13582 |

Each policy encounters 17,496 fault arrivals across its 6,561 histories. Shared policies exhibit the same aggregate totals under this symmetric enumeration, but not identical lost event identities: a shared drop-new example loses a fault arriving after two normal items; an overwrite-oldest example loses an earlier fault replaced by normal arrivals. The class-priority model lowers aggregate fault drops from 7,776 to 2,709 while increasing normal drops from 7,776 to 13,582; it also leaves more fault items pending. Fault-only overload remains a counterexample. A pending item is not a delivered item, and a delivered item is not proof of physical protection. These are bounded combinatorial counts, not probabilities, actual queue sizing, or a recommendation to adopt a policy.

## 4. Executed acknowledgement model

A separate invented pending-notification state is superseded by each new publication. The reader takes an indivisible snapshot, then later issues an indivisible abstract acknowledgement. For one through five publications, every ordered placement of the two reader operations is enumerated. Compare unconditional clearing after an observed record, clearing on equality of the observed/current token, and clearing on exact abstract publication identity. Counter modulus zero represents no wrap; 2, 4 and 8 are intentionally small synthetic values. No real concurrent memory operations or physical fault clearing modeled.

660 schedule-policy evaluations across 60 profiles. Independent counting of all positive generation differences reproduces the aggregate selected results.

| Five publications | Modulus | Cases | Newer notification incorrectly cleared |
|---|---:|---:|---:|
| unconditional | unbounded | 21 | 10 |
| token_equal | unbounded | 21 | 0 |
| identity_equal | unbounded | 21 | 0 |
| unconditional | 2 | 21 | 10 |
| token_equal | 2 | 21 | 4 |
| identity_equal | 2 | 21 | 0 |
| unconditional | 4 | 21 | 10 |
| token_equal | 4 | 21 | 1 |
| identity_equal | 4 | 21 | 0 |
| unconditional | 8 | 21 | 10 |
| token_equal | 8 | 21 | 0 |
| identity_equal | 8 | 21 | 0 |

An unconditional acknowledgement after observing generation 1 can clear generation 2; a repeated modular token can cause the same error even when equality is checked. A separate reset witness demonstrates equal generation 1 in different epochs. Exact identity comparison has zero newer-clear cases within this model by definition of its indivisible identity operation. This is not a synchronization proof or implementation: it assumes unique identity and atomic comparison/clearing, and does not model persistence or reboot storage.

**Notification acknowledgement is not permission to clear a fault latch, restore an output, or re-arm a device.** Retain the independent physical and logical safety requirements without alteration.

## 5. Evidence objectives

- Identify distinct fault state, reporting, transport, audit and acknowledgement contracts. Validate identity and epoch boundaries separately from event delivery.
- Verify failure visibility and bounded service under ordinary and fault-only traffic, including reset, duplicate/coalesced reports, queue saturation and obsolete acknowledgement. No queue policy or capacity selected.
- Preserve independent protection paths regardless of telemetry delivery or resource exhaustion; actual physical validation remains open.
- Verify synchronization and lifetime before using any conditional acknowledgement operation. No automatic fault clearing or re-arm inferred.

[Machine-readable receipt](R026-evidence.json). Total 20,343 model evaluations plus one explicit reset witness, with repeated schedules across policies counted. No device execution, firmware build, OEM decompilation, deployment, standards/certification survey, production change or P0 closure. Independent Clean-Room Firmware remains mandatory.
