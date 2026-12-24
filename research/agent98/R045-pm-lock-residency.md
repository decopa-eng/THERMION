# THERMION — Agent 98 R045 | CPU and Wi-Fi PM lock residency accounting

**Date:** 2026-12-24  
**Baseline:** 9b4dcae86ea5b41dadcb221b19645f41e4a10bca  
**Status:** PINNED CONTRACT AND EXECUTED ABSTRACT MODEL COMPLETE / ACTUAL RESIDENCY AND PERFORMANCE OPEN

## Scope and non-duplication

The owner prioritizes firmware size, RAM, CPU and Wi-Fi optimization. R038 established actual Wi-Fi configuration profiles; R039–R044 measured static archive, storage, stack and memory-provider evidence. This round addresses a different CPU/Wi-Fi coupling: overlapping power-management constraints and the validity of residency accounting. Agent 00 already screened OEM clock and power-save references and timer dispatch. R045 does not repeat OEM decoding or infer active OEM policies. R025 covered scheduler progress; this model concerns constraint ownership, not task scheduling.

- [research/clock-power-saving.md](https://github.com/decopa-eng/THERMION/blob/9b4dcae86ea5b41dadcb221b19645f41e4a10bca/research/clock-power-saving.md) — dd0442e54e0f0cbc2e5f438c59a097a1bf90c164
- [research/esp-timer-dispatch.md](https://github.com/decopa-eng/THERMION/blob/9b4dcae86ea5b41dadcb221b19645f41e4a10bca/research/esp-timer-dispatch.md) — 7d0dc18bd8211764d6c98532c2e6a8a888e921b1
- [research/agent98/R038-wifi-resource-baseline.md](https://github.com/decopa-eng/THERMION/blob/9b4dcae86ea5b41dadcb221b19645f41e4a10bca/research/agent98/R038-wifi-resource-baseline.md) — 42b231726efd034e9053e02eb26c1a8b00c8195f
- [research/agent98/R025-progress-priority.md](https://github.com/decopa-eng/THERMION/blob/9b4dcae86ea5b41dadcb221b19645f41e4a10bca/research/agent98/R025-progress-priority.md) — 1610df8a0b71f268233060ce3da295e2ba654eab

## Pinned ESP-IDF contracts

- [docs/en/api-reference/system/power_management.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/power_management.rst) — f8cb54b3913d2f883eb18955dab3cd66e4a6c343; 24–53,65–103,148–177
- [docs/en/api-reference/system/inc/power_management_esp32c3.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/inc/power_management_esp32c3.rst) — d67a602aaa29c147538d0795cca7cc3853d5e2db; complete frequency table
- [components/esp_pm/include/esp_pm.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_pm/include/esp_pm.h) — 8ba33b16da70bbe7a6b8bc9856c7f19c541b5cb9; 25–155
- [components/esp_pm/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_pm/Kconfig) — 092b36edea46fb44a0f565f2c43239b67593b813; selected PM dependencies and sleep options
- [components/esp_pm/pm_impl.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_pm/pm_impl.c) — a5fab99f16654e5f39ecfa64f7613815f5bf52d5; 74–156,204–208
- [docs/en/api-reference/system/esp_timer.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/esp_timer.rst) — cbbc390a3d8b33e04192d9459b6a47581c48010a; 142–155,254–284
- [components/esp_timer/src/esp_timer.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_timer/src/esp_timer.c) — a37485bb361b406f4bd753300efe8d69e1c142c0; 41,120,511,843–844
- [components/esp_timer/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_timer/Kconfig) — 9ffe0f5d1e887b79885348eccc820890f43603d8; 7,25

The C3 table distinguishes the configured maximum CPU value from the APB constraint. When maximum CPU is configured at 160 MHz, CPU-max acquisition requests CPU 160 MHz/APB 80 MHz; APB-max alone requests CPU 80 MHz/APB 80 MHz. Without those constraints, configured minima apply subject to other system state. A configured maximum of 80 MHz changes the table. These are SDK contracts, not observed THERMION clock values. PM must be enabled and runtime configuration must succeed. Automatic light sleep additionally requires tickless idle and appropriate wake sources. No-lock state is not proof of sleep residence. The Wi-Fi driver may hold the APB constraint while started, releasing it during radio-disabled periods when modem sleep is enabled. PM lock acquire/release is recursive; all acquisitions must be balanced. Same-handle calls have documented thread-safety restrictions. Do not infer that a user-space Boolean or summed acquisition durations represents actual ownership or residency.

Timer skip-unhandled behavior changes whether the timer causes wakeups and how overdue periodic callbacks are dispatched. It is not permission to skip safety sampling or to extend deadlines. SDK source includes wakeup compensation and sleep-related conditions. Actual supported configuration, all constraint owners, timer deadlines, clock transitions and actual wake behavior remain separate verification tasks.

## Executed original model

[Model](R045-pm-lock-model.js), [evidence](R045-evidence.json). Eight dimensionless slots, all 36 nonempty half-open intervals, all 1296 ordered pairs of two balanced acquisitions of one logical CPU-max constraint, and all 256 binary radio/APB masks. Releases precede acquisitions at each boundary. This is a sequential abstract ownership model, not a concurrency test. The correct counter is compared to independent interval membership at every slot; union/bitmask arithmetic verifies each history's high, APB-only and free partition. Two deliberately incorrect accounting models are examined: Boolean cleared by every release, and radio-only attribution. No physical clock transition, scheduling, SDK call, Wi-Fi frame, energy, or thermal control simulated. Uniform enumeration is not a field probability.

| Metric | Count |
|---|---:|
| histories | 331,776 |
| slots | 2,654,208 |
| correctHigh | 1,708,032 |
| correctAPBOnly | 473,088 |
| correctFree | 473,088 |
| booleanHigh | 1,342,464 |
| booleanAPBOnly | 655,872 |
| booleanFree | 655,872 |
| falseLowSlots | 365,568 |
| falseFreeSlots | 182,784 |
| falseLowHistories | 172,032 |
| falseFreeHistories | 119,796 |
| doubleCountSlots | 503,808 |
| radioOnlyFalseFreeSlots | 854,016 |
| radioOnlyFalseFreeHistories | 312,841 |

All 331,776 histories and 2,654,208 slots completed. Correct CPU-max residency demand partitions into 1,708,032 CPU-max slots, 473,088 APB-only slots and 473,088 slots unconstrained by the two modeled lock types. The Boolean variant misses 365,568 CPU-max slots and falsely declares 182,784 free slots; 172,032 histories contain at least one false-low slot. Summing the two acquisition durations instead of taking their union double-counts 503,808 overlap slots. Ignoring the CPU constraint and attributing residency only to radio misses 854,016 constrained slots with radio inactive. These results are counts under invented exhaustive histories, not product failure rates, CPU utilization, or actual time. Free means neither of the two modeled constraints active, not light sleep.

A separate actually executed interval arithmetic calculation, without replaying the per-slot counter, summed union length 6672, intersection length 1968 and unequal-release overlapping error length 1428 over 1296 interval pairs. There were 672 erroneous pairs for the Boolean abstraction. Multiplication by 256 masks, or 128 inactive-at-a-given-slot masks, independently reproduces the aggregate counts of high demand, double count, false low and false free. This is independent aggregate corroboration, not independent target testing.

## Measurement admission

Capture matched timestamped CPU frequency residency and PM lock transitions, APB clock dependencies, task runtime and deadline distributions, timer wake reasons, callback backlog and Wi-Fi connection/reconnect/traffic conditions. Distinguish constraint-hold intervals from actual measured clock and sleep residency, and per-task execution time from frequency-normalized cycle counts. Use paired workload and instrumentation profiles; retain output safety and freshness invariants. Measure actual heap and linked bytes separately rather than extrapolating from residency. A reduced clock rate or skipped wakeup is not a proven optimization without equivalent functional coverage, independent physical safety and latency evidence. No production PM/DFS/sleep settings, safety timer policy, firmware, target execution or P0 closure. No new OEM decoding. Independent Clean-Room Firmware mandatory.
