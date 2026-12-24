# THERMION — Agent 98 R025 | Progress, priority inversion and retained inheritance

**Date:** 2026-12-24  
**Baseline:** [57c6bab868e2b15374461410e442a967af37f830](https://github.com/decopa-eng/THERMION/tree/57c6bab868e2b15374461410e442a967af37f830)  
**Status:** PINNED CONTRACT REVIEW AND EXECUTED ABSTRACT MODEL COMPLETE / ACTUAL SCHEDULER AND PRODUCT ACCEPTANCE OPEN

## 1. Distinct research objective

R024 tested snapshot consistency, but a rejected observation was not retried and no reader completion bound was established. Agent 00 Stages 46, 51 and 52 cover selected OEM scheduling, priority inheritance, timeout and mutex paths. R025 adds an independent progress model and a separate retained-inheritance comparison. No further OEM decoding, private algorithm, priority values or product configuration imported. Four project source identities are retained in the receipt.

## 2. Pinned public SDK contract

- [components/freertos/FreeRTOS-Kernel/tasks.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/tasks.c) — blob ee5b800eabd136efded02fdcfb179f6a07ef4495, lines 5143–5190, 5243–5298.
- [components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h) — blob 3228e979fed969c0ea6cbfe97d1e16489eb37240, lines 71–72, 635–655.
- [docs/en/api-reference/system/freertos_idf.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/freertos_idf.rst) — blob b8231bb07725c8d391c0a8e5673144bc03655991, lines 131–151, 184, 264, 287–302.

- The ready-task priority rule and core affinity affect scheduling. Yielding among peers does not itself establish a lower-priority producer's progress; actual kernel configuration and ready states must be established.
- Binary semaphores do not provide mutex priority inheritance. Mutexes require the holder's release and are not usable from an ISR. Do not substitute them blindly for signaling primitives.
- In the pinned kernel release path, the held-mutex count is decremented and inherited priority is restored to base only after the count becomes zero. The timeout path computes the maximum of base and remaining waiter priority, but its adjustment is restricted to the single-held-mutex case. This is a direct source-contract observation, not a complete execution proof or proof of a kernel defect.
- Scheduler suspension in SMP is core-local and is not a general mutual exclusion mechanism. The cited SDK documentation also distinguishes tick accounting from scheduler suspension. Do not infer physical time bounds from abstract scheduling slots.

## 3. Executed single-CPU model

[Original JavaScript model](R025-progress-model.js). One lower-priority producer initially holds the resource and needs h execution slots to release it. A medium-priority task has m slots of ready work. A high-priority reader needs one attempt slot after release to complete. All work is ready initially. A dimensionless deadline is counted from slot zero; completion at the deadline counts as success. No other high-priority task, ISR, later arrivals, overhead, additional lock or queue is modeled.

Five policies: continuous spin, yield while still the sole highest-priority ready task, block without inheritance, block with ideal immediate inheritance, and retry every r slots (one attempt then r-1 slots of non-high execution). The blocking profiles omit a separate initial failed-attempt cost; retry profiles explicitly charge each attempted slot. Consequently the comparison is conditional on those cost conventions and not a real API benchmark. For all 8 x 9 x 16 x 4 parameter combinations per policy, the simulation checks completion against a separate arithmetic oracle. Irrelevant retry values repeat the blocking and spinning cases.

| Policy | Evaluations | Completed by deadline | Missed |
|---|---:|---:|---:|
| spin | 4608 | 0 | 4608 |
| yield_same_priority | 4608 | 0 | 4608 |
| block_no_inheritance | 4608 | 2160 | 2448 |
| block_inheritance | 4608 | 3312 | 1296 |
| periodic_retry | 4608 | 1005 | 3603 |

A separate aggregate calculation uses the deadline count max(0,17-T) for a completion slot T, and independently matches all five counts. For continuous spin and same-priority yield, the sole high-priority ready reader prevents the lower-priority producer from running in this strict-priority model. This does not establish that a real task necessarily spins, or that every yield implementation behaves identically. Ideal inheritance improves progress relative to blocking without inheritance in this bounded model, but still misses deadlines shorter than the remaining holder work plus reader completion. It is not a deadline guarantee.

For a selected h=3, m=5, deadline=12 and retry=3, the actual abstract traces are:

| Policy | Trace | Completion slot |
|---|---|---:|
| spin | HHHHHHHHHHHH | not by deadline |
| yield_same_priority | HHHHHHHHHHHH | not by deadline |
| block_no_inheritance | MMMMMLLLH | 9 |
| block_inheritance | LLLH | 4 |
| periodic_retry | HMMHMMHMLHLL | not by deadline |

H = reader attempt, M = medium work, L = holder work. No physical time unit or production timeout selected.

## 4. Retained priority after waiter departure

Separate abstract comparison: after a high-priority waiter has departed, a ready former holder has residual work and an observer is ready at a priority strictly between the holder's base and retained inherited priority. No remaining high-priority waiter or new arrivals. Compare immediate restoration with retention while other mutexes are held; for one held mutex assume restoration in both cases. This isolates the conditional effect suggested by the pinned timeout path, not every actual kernel path.

Three held-count values, eight residual lengths, eight observer lengths and sixteen deadlines give 3,072 cases. In 576 cases immediate restoration meets the observer deadline but retention misses it. An independent arithmetic count confirms 576. The first witness is held=2, residual=1, observer=1, deadline=1: completion 1 versus 2. No claim that all combinations are reachable in FreeRTOS or that changing its implementation is warranted.

## 5. Independent acceptance objectives

- Establish actual producer/consumer priorities, ready/blocking paths, all lock owners, maximum hold times, waiter timeouts and nested-lock release order.
- Test progress separately from data consistency, including reader retry exhaustion, stale-but-coherent observations and producer delay. No unbounded retry or automatic output authorization implied.
- Evaluate actual task/ISR API eligibility, tick/wall-time divergence, equal-priority scheduling and kernel priority restoration on an isolated qualified target. Measure latency and deadline evidence, not just successful calls.
- Preserve independent physical protection and existing P0 conditions. No mutex, semaphore, queue, priority, deadline, retry interval or production implementation chosen.

[Machine-readable receipt](R025-evidence.json): 23,040 schedule-policy evaluations and 3,072 retention comparisons, total 26,112. Counts are from bounded synthetic cases, not distinct physical tests or probabilities. No new OEM decompilation, real concurrent execution, target build, deployment, standards/certification survey or physical gate closure. Independent Clean-Room Firmware remains mandatory.
