# THERMION — Agent 98 R004 | Resource measurement blind spots and bounded diagnostic evidence

**Date:** 2026-12-24  
**Baseline:** [3ddf7bcb5fa65b1d793c1dde92780647957a4911](https://github.com/decopa-eng/THERMION/tree/3ddf7bcb5fa65b1d793c1dde92780647957a4911)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED SDK CONTRACTS / ORIGINAL ABSTRACT ENUMERATIONS PASS / ACTUAL TARGET MEASUREMENT OPEN

## 1. Scope and nonduplication

Agent 00 Stages 42–45 already trace selected OEM heap/TLSF allocation, coalescing and startup region accounting. Agent 02 R015/R018 investigate resource contracts and synthetic allocation failure. Agent 98 R002 covers crash capture and lifetime, R003 covers periodic sample aliasing. This round addresses interpretation of aggregate measurements, noncoincident regional minima, finite telemetry loss and observation overhead. It does not repeat allocator reverse engineering, invent OEM settings, or claim new OEM disassembly. Existing AC18/19/20/22/23/25 are cross-references only.

## 2. Exact public SDK contracts

- [components/heap/include/esp_heap_caps.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/include/esp_heap_caps.h) — blob `235b02ca9940288373056db21f98b11f4c3d6305`.
- [docs/en/api-reference/system/heap_debug.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/heap_debug.rst) — blob `cfe1ea605d96a1d1da6d7e20a5c9476d1a12838a`.
- [docs/en/api-reference/system/mem_alloc.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/mem_alloc.rst) — blob `0f8bb1ab5ef603c9f9d4b1f0eabc779da2292cfe`.
- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — blob `a52179fccd3abb2515e13a7e5e153239a7d1a181`.
- [docs/en/api-reference/system/freertos_idf.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/freertos_idf.rst) — blob `b8231bb07725c8d391c0a8e5673144bc03655991`.

| ID | Observed contract or research implication |
|---|---|
| M01 | Total free bytes for a capability set aggregate matching regions; fragmentation means the same size need not be allocatable as one block. Largest free block is a different observation, not a reservation against competing callers. |
| M02 | Capability masks can overlap; sums of separately queried capability totals can double-count physical memory. An OR-mask specifies required capabilities, not a union of distinct pools. Allocation placement policy may also differ from capability availability. |
| M03 | Aggregate minimum free size sums per-region minima that may occur at different times. It can be less than the minimum simultaneous aggregate. Runtime-added heaps are explicitly excluded from that minimum calculation in the header. |
| M04 | Local minimum monitoring changes the observation window; starting/stopping can fail on state mismatch. Preserve exact window identity, call results, region set and boot epoch. Do not compare local and lifetime minima as equivalent. |
| M05 | Heap hooks may run in ISR context. Trace collection itself has constraints; avoid blocking, unbounded allocation, and recursive instrumentation. This is a research concern, not an implementation proposal. |
| M06 | Standalone trace overflow makes the dataset incomplete. In all-events mode old records can be replaced; new entries while dumping can produce duplicates. No overflow indicator is not proof of complete coverage of operations outside the trace window. |
| M07 | RISC-V heap tracing defaults to no caller PCs per selected documentation; frame-pointer configuration and trace-depth options change the diagnostic build. Exact record size and overhead require target measurement. Do not transfer the Xtensa-specific eight-byte-per-frame statement to C3 without evidence. |
| M08 | FreeRTOS task-state snapshot is documented as debugging-oriented because it suspends the scheduler for an extended interval; insufficient array capacity returns zero. Zero returned records is not proof of zero tasks. |
| M09 | ESP-IDF stack watermark APIs report bytes, not standard FreeRTOS word units. They report historical minimum free stack since task creation, not current usage or a bound on future demand. |
| M10 | Runtime counters are conditional on configuration and their clock. Distinguish per-task CPU accounting, ISR accounting, wall time, clock frequency changes, boot/task generation and measurement perturbation. No CPU or energy reduction inferred. |

## 3. Original finite contiguity experiment

Use two disjoint six-cell regions (twelve cells total). Each cell is free or occupied. Enumerate all 4096 layouts for request lengths 1–6. The model computes the maximum free run with region boundaries; a separate sliding-window oracle checks actual availability in this abstract model. No alignment, allocator metadata, actual byte sizes, allocation policy or concurrency modeled.

| Requested cells | Layouts | Total-free-only false feasibility | Boundary-ignoring false feasibility |
|---:|---:|---:|---:|
| 1 | 4096 | 0 | 0 |
| 2 | 4096 | 428 | 64 |
| 3 | 4096 | 1857 | 231 |
| 4 | 4096 | 2837 | 264 |
| 5 | 4096 | 2927 | 196 |
| 6 | 4096 | 2383 | 129 |

All 24576 comparisons agreed between run and window oracles. Across layout/request pairs, total-free-only classification gave 10432 false feasible answers; ignoring the disjoint region boundary gave 884. These counts overlap; do not add them as unique failures. This is a finite invented layout experiment, not an ESP32 allocator test or estimate of fragmentation probability. The independent example of overlapping capability sets uses three invented regions totaling 18 free cells; byte-capable=14, DMA=8, executable=4. Naively summing the query results gives 26 because one region appears twice. These are not real ESP32 memory totals or capability assignments.

## 4. Noncoincident low-watermark experiment

Two abstract regions, three observations each, values 0–3 free units. Enumerate all 4096 histories. Compare sum of individual regional minima with minimum of contemporaneous sums. The former must never exceed the latter; strict inequality is possible when lows occur at different times.

- 4096 histories checked; 1680 strict inequalities and 2416 equalities; no reversed inequality.
- Maximum selected gap 3 units; witness: region A [0,3,3], region B [3,0,0], sum of minima 0, joint minimum 3.
- Neither quantity alone identifies the responsible allocation, lifetime, largest block, or current availability. Actual separate API calls can also observe different times; no atomic multi-metric snapshot is assumed.

## 5. Bounded diagnostic queue model

For six intervals, enumerate arrivals of 0–3 abstract records per interval (4096 arrival histories). Test capacities 1,2,4; fixed service of at most one record per interval after arrival, drop-new on full. Compare explicit FIFO to scalar occupancy and loss recurrence and check generated = delivered + dropped + pending after every interval. This is a generic invented queue, **not** the SDK heap trace implementation (which documents a different replacement mode).

| Capacity | Histories with loss | Histories ending empty despite earlier loss | Maximum dropped records |
|---:|---:|---:|---:|
| 1 | 4032 | 4032 | 12 |
| 2 | 3719 | 1133 | 11 |
| 4 | 2277 | 15 | 9 |

12288 capacity/history pairs; 73728 interval checks. All conservation and oracle checks passed. A final empty queue does not imply the trace was complete. Example: {"cap":1,"arrivals":[2,0,0,0,0,0],"generated":2,"served":1,"dropped":1,"pending":0}. No queue size or service rate is selected for THERMION. Distinguish attempted, admitted, delivered, explicitly dropped, overwritten, pending, reset and unknown counts. Record trace window and epoch, saturation/overflow state and whether the observer itself altered workload. An incomplete trace cannot prove leak absence or deadline compliance.

## 6. Candidate measurement evidence matrix

| Objective | Required distinction |
|---|---|
| Memory capacity | Region identity, capability intersection, current free, largest eligible block, local versus lifetime minima. |
| Leak investigation | Retained allocations after matched workload and quiescence; distinguish expected persistent allocations, trace losses, reset and incomplete windows. |
| Fragmentation | Same capability class, repeated matched allocation sizes and observed success/failure; free total alone insufficient. |
| CPU attribution | Exact firmware/ELF/config/clock, interval start/end, task generation and raw counters, denominator and ISR-accounting limits. |
| Stack | Configured size and actual unit, historical watermark, task lifetime and workload coverage, debug instrumentation differences. |
| Long-duration tests | Warm-up, steady phase, reconnect/update/failure bursts, post-quiescence recovery; report actual duration and missed observation intervals. |
| Diagnostics budget | Compare observer off/on in separate matched runs; buffer memory, trace loss, snapshot latency, CPU and output volume; no product tuning or protection setting inferred. |

The recommended evidence contract is an analyst proposal: preserve raw observations and uncertainty, do not treat aggregate resource metrics as physical safety or deployment acceptance. Actual target workload, allocator behavior, trace overhead, CPU, stack, energy and physical safety remain OPEN. No standards survey, firmware build, virtual/physical execution or OEM code transfer in this round.

## 7. Reproduction and disposition

[Original model](R004-resource-observation.js) and [machine-readable results](R004-evidence.json). Executed in connector JavaScript; the exact function is preserved. All finite checks passed. Source identities and limitations recorded. No new approved requirements, resource savings, or closed P0 gates. Independent Clean-Room Firmware remains mandatory.
