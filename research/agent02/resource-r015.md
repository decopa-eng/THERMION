# THM-A02-R015 — Task resource cross-audit and timer lifecycle contracts
24/12/2026 | Ajan 02 | Research-only, independent clean-room firmware.

## Baseline and method
Starting THERMION main 8cebaa50b9bdf1747eed9f370f3531777fa834b0, tree bf0df30684960f5d2f4a3b62390cb8a42204adad. Agent 00 stage 32, Agent 01 Prusa stage 07 and Agent 02 R014 handoffs read. [Primary task inventory](../task-resource-inventory.md), blob aeb0b6c106675f2bbe6cb0fd060676ab06d9ed44, and structured task/image records reread at baseline. Dragon-family R008 release metadata reread. This is a fresh independent arithmetic reconciliation of existing static and upstream-log records, not another direct BIN decode, target benchmark or claim of independent primary observations. No upstream replacement implementation, code, asset, dependency or hardware access. Public SDK timer headers and selected implementation contracts read at exact official v6.1.1 commit; no SDK source copied into THERMION.

## 1. Recomputed resource evidence
[Structured arithmetic results](resource-r015-evidence.json), commit 780a71e5303d6220f1f66e74c21b72c4962b7056. Input blobs 6b52c1d6ffbfddbafc2a6fdeb35ef3246be98704 (Agent 00) and 5da5210d54c2f68700e9c0a79dd341a77ee656c1 (R008). Actual V8 arithmetic checks independently summed the raw segment fields, per-site known stack values and app partition differences rather than copying totals. All six image identities reconcile; both 22-site inventories reconcile; all three available DragonBreath app partition calculations reconcile. No new synthetic test count fabricated.

| Official version | Image bytes | Mapped flash | File-backed internal RAM |
|---|---:|---:|---:|
| 1.0.1 | 1123136 | 1056152 | 66860 |
| 1.0.2 | 1122560 | 1055576 | 66860 |
| 1.0.3 | 1318176 | 1251120 | 66936 |
| 1.0.4 | 1347680 | 1280596 | 66960 |
| 1.0.5 | 1176464 | 1109380 | 66960 |
| 04.00.00.02 | 1233184 | 1153300 | 79772 |

Other segment (4 B) and variable image overhead (108–120 B) reconcile each total. 1.0.4 -> 04.x: file size -114496 B, mapped flash -127296 B, file-backed internal RAM +12812 B. Smaller binary does not imply smaller resident RAM. BSS, runtime task/heap allocations, caches, allocator overhead and actual stack high-water remain unknown. Earlier UI size correlation remains a hypothesis, not attribution to copied or reused assets.

| Task creation inventory | Sites | Known stack arguments | Unknown | Known literal-site sum |
|---|---:|---:|---:|---:|
| 1.0.4 | 22 | 14 | 8 | 47616 B |
| 04.00.00.02 | 22 | 16 | 6 | 58880 B |

44 direct site records, 30 known stack arguments and 14 unknown. Difference between known-site sums +11264 B (23.66% of earlier known-site sum); different coverage and lifecycles make this **not a runtime RAM increase estimate**. Nine exact-name matches with resolved stack values: four changed stack requests (DNS, temp, button, Bambu UDP), five unchanged. One matched site NVS priority differs; exact name is only a comparison key, not proof equivalent code or workload. Dynamic/indirect and simultaneous task lifetimes are unresolved. No priority or stack values adopted as production configuration.

DragonBreath upstream v1.1.20/21/22 binary sizes 1168768/1170512/1181056 B, partition remaining 797312/795568/785024 B, independently recomputed. OEM raw image and third-party logged app binary sizes are not feature-equivalent benchmarks. No cross-product percentage saving or THERMION resource target asserted. Keep R010 upstream stress heap evidence separate from these static counts.

## 2. Timer and scheduling semantics — pinned SDK
Official [ESP-IDF tree](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63), retrieved 24/12/2026.
- [esp_timer.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_timer/include/esp_timer.h), blob e48a213634d3e2cd6ba1dec657687a756d48c291, declarations esp_timer_start_periodic, esp_timer_stop, esp_timer_stop_blocking, esp_timer_get_time. Standard stop disarms but does not preempt already dispatched/executing callback. Blocking variant's guarantees depend on calling context and return status; timeout/not-finished retain in-flight possibility, own-callback success has explicit exception (callback finishes naturally when it returns). This is not a blanket quiescence guarantee. Boot-relative microsecond timestamp is not wall-clock, reset-continuous age or actual acquisition success.
- [esp_timer.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_timer/src/esp_timer.c), blob a37485bb361b406f4bd753300efe8d69e1c142c0, timer_process_alarm: selected due-timer path tracks running callbacks; periodic rearm uses missed-event policy and scheduling arithmetic; callback runs with timer-list lock released. This establishes distinct alarm and execution state, not timing guarantees or a complete concurrency proof. No upstream skip policy or period adopted.
- [FreeRTOS task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h), blob a52179fccd3abb2515e13a7e5e153239a7d1a181, xTaskDelayUntil contract (around lines 830–895): scheduled wake time and delay return status are distinct from actual execution start/finish and successful new measurement. A late iteration may not delay at all; even an iteration that delayed has no demonstrated hard deadline.
- [gptimer.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_driver_gptimer/include/driver/gptimer.h), blob fecacf84386cdec9252676c5f1346d278f573b10, enable/disable contract (around 190–222): enabled is not counting; disabling is not stopping; selected clock and PM configuration affect lock acquisition/release. No hardware timer selected for THERMION or actual clock behavior established. Cross-reference Agent 00 stage31 and R014 PM API audit.

## 3. Acceptance-domain refinements (no new counted finding IDs)
| Domain | Additional acceptance question |
|---|---|
| AC03 / AC06 | Distinguish scheduled wake, actual execution, successful acquisition, publication and consumption. Test missed deadlines, late callbacks from prior ownership epoch and reset-related clock discontinuity. Callback count alone cannot establish data freshness. |
| AC08 / AC11 | Cancellation or task progress cannot establish physical energy isolation; stale work must not recreate prior authority. No actuation mechanism or deadline selected. |
| AC17 / AC18 | Timer, asynchronous HTTP and PM handle lifecycles have different retirement semantics; verify each context and error result, including in-flight work. Avoid network progress dependence for independent supervision. |
| AC19 | Measure actual concurrent task lifetime, peak resource classes and matched feature profiles. Account for unknown stack arguments rather than assuming zero. Establish clock/radio configuration before timing or energy comparison. |
| AC20 / AC21 | Diagnostics should identify scheduled vs actual sample time and missing evidence; instrumentation overhead is a separate measurement. |
| AC22 / AC23 | Retain R012 actual SDK component compile as partial compiler evidence; full application link, map, libc linkage and runtime remain open. |

Clarification to R014 matrix: the word "Physical" in several existing-evidence labels describes a relevant evidence class or upstream-reported observation, **not independent THERMION physical validation**. All 25 domain acceptance states remain OPEN; no physical gates closed. Original 151-record index unchanged. No new hosted runner, firmware build, target operation, code or dependency transfer. Next: independently review candidate host acceptance cases using actual oracle-based tests when original modules exist, retain resource measurement backlog; no duplicate upstream-review count. Agent 00 and Agent 01 lanes preserved.
