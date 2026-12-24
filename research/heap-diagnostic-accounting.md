# Stage 112 — Heap diagnostic accounting and configuration-dependent resource comparisons

Agent 00 / 2026-12-24. Baseline e030d3657503d8bb53ec3c56508bda152ba5572b. Extends primary Stages 42, 43, 92 and 98, not Agent 98's measured memory/string provider or FIFO storage experiments. Pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63 and linked TLSF 2867f6883a12920b1969ff9624c0ab0e4185c2ce. [Evidence](heap-diagnostic-accounting-evidence.json).

## Source-level allocation layers

The selected target TLSF header defines one size_t of used-block header overhead and a minimum block derived from its free-list layout. On the RV32 field-width assumption this is 4 B and 12 B respectively; actual allocation size also depends on alignment, split behavior, capabilities, and provider. No allocator ABI measurement in this pass.

The SDK poison wrapper adds a two-field header and one-field trailer, conditionally 8+4 B on RV32. Both light and comprehensive profiles enable this wrapper; comprehensive also checks/fills allocation and free regions. The wrapper subtracts poison overhead from reported allocated bytes per allocated block, and saturatingly adjusts individual region free/minimum/largest values. Raw allocator consumption and user-facing metrics are therefore not interchangeable. The task tracking option separately adds sizeof(TaskHandle_t) to ordinary allocation requests and returns an offset user pointer; conditional RV32 pointer width is 4 B. This is not the complete cost of task tracking metadata, alignment, alias allocations or allocator activity. The Kconfig warns of scheduler-state restrictions when tracking is enabled; do not introduce instrumentation in unsupported contexts.

Relevant sources: [poison wrapper](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/multi_heap_poisoning.c), [owner macros](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/multi_heap_platform.h), [heap configuration](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/Kconfig). An initial lookup of a guessed heap_task_info.h path returned 404; the relevant owner macros were located in multi_heap_platform.h instead.

## THM-A00-FIND-112-01 — Conditional aggregation review

The pinned heap_caps_get_info source performs a maximum against each region's reported largest block, then applies the owner-size deduction to the accumulated result inside the iteration. In contrast the individual free/minimum getters sum their per-region metrics without that additional owner deduction. This is an important measurement comparability question when task tracking is enabled. See [heap_caps.c lines 390–410](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/heap_caps.c#L390-L410).

An independent abstract arithmetic comparison enumerates 64 ordered triples of positive hypothetical largest-fit values (4,8,16,32), with owner-size parameter zero or four. Compare the observed source-level recurrence with a reference maximum of independently owner-adjusted region values. All hypothetical regions are at least the deduction, avoiding unsigned wrap. This tests arithmetic, not actual API behavior or reachable real heap states.

| Owner deduction | Combinations | Different final values | Maximum difference |
|---:|---:|---:|---:|
| 0 | 64 | 0 | 0 B |
| 4 | 64 | 34 | 8 B |

The recurrence can repeatedly deduct from a prior maximum when a later region has a smaller value. This is a conditional source/abstract observation, not a reproduced SDK bug, real allocation failure, target configuration proof or recommendation to modify SDK code. No underflow path modeled. Real region order, tracking profile, fit and actual allocation acceptance require independent tests. Likewise the local-minimum monitoring API allocates its per-region snapshot and resets minima; its own instrumentation cost and region lifetime matter.

## Measurement discipline

Record allocator provider, poison and task-tracking flags, exact capability mask, raw requested size, reported allocated size, free/minimum/largest definitions, and actual allocation success separately. Compare matched profiles, preserve diagnostic coverage, and do not claim that disabling checking is a RAM/CPU optimization with unchanged safety. No actual target heap measurements, production settings or measured savings.

Stage 111 [run 51577335720](https://github.com/decopa-eng/THERMION/actions/runs/51577335720), job 159410503037, exact head d292d8d2a0973e0ba2377cbd6f59954a8a7f1a08 SUCCESS: 24+720=744 schedules, 2232 policy evaluations, tracked separately. [Receipt](agent00-stage111-ci-result.json). Primary suite 7489 unchanged. Stage 112 128 abstract combinations executed connector-side; [host replay](../tools/verify_agent00_heap_diagnostic_accounting.py) pending. No OEM execution, product implementation, physical P0 closure or deployment. Independent Clean-Room Firmware mandatory.

**Stage 112 CI closure:** run 51578329593 SUCCESS, 128/128 abstract cases. [Receipt](agent00-stage112-ci-result.json). [Stage 113](heap-monitor-lifetime.md) investigates separate monitoring lifetime and region identity.

**Stage 113 CI closure:** run 51579175131 SUCCESS, 48/48 abstract region identity cases. [Receipt](agent00-stage113-ci-result.json). [Stage114](heap-aggregate-accounting.md) further examines largest-free normalization.
