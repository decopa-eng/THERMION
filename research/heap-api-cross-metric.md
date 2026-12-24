# Stage 115 — Free-heap API cross-metric semantics and Stage 114 checker correction

Agent 00 / 2026-12-24. Baseline f40523e4ef6f61356328a302e2be3ae12180dda6. Pinned ESP-IDF 6.1.1 source commit 051e4c4eb20346e043cdd47bc388fde75ff8af63. Extends Stages 112–114. No OEM scan, implementation, or target execution.

## Stage 114 CI correction

Initial run 51579991463 failed at exact comparison of generated row order, not at any arithmetic assertion. The evidence builder enumerated base-3 digits with the first region changing fastest; the checker used itertools.product whose first region changes slowest. Updated the checker to reproduce the evidence's documented deterministic order. No evidence values, formulas or findings changed. New rerun is registered; success must be independently observed.

## THM-A00-FIND-115-01 — Conditional free metric discrepancy

Pinned heap_caps.c lines 294–315:
- heap_caps_get_free_size sums multi_heap_free_size for each capability-matching region.
- heap_caps_get_info separately sums hinfo.total_free_bytes minus MULTI_HEAP_BLOCK_OWNER_SIZE per matching region.

The poison wrapper's multi_heap_free_size subtracts poison head/tail accounting from the underlying free metric, but does not subtract the task owner prefix. The info path calls multi_heap_get_info, which also subtracts poison overhead and then the heap_caps aggregation subtracts the owner width once per region. With CONFIG_HEAP_TASK_TRACKING and conditionally 4-byte TaskHandle_t, these two public free metrics can differ by 4*N for N matching regions, if underlying per-region values and sampling instant are identical. This compares API meanings, not necessarily a defect: one API may intentionally report raw aggregate free while the info structure adjusts for allocation metadata. The public heap_caps_get_info docs say fields have multi_heap_info meanings, while heap_caps_get_free_size says amount of free bytes. The observed source does not establish that they are required to match.

A second related but distinct distinction: total_allocated_bytes subtracts owner size per allocated block; total_free_bytes subtracts owner size once per heap; largest_free_block subtracts it from the cross-region max recurrence each iteration (Stage 114). These are three different accounting units. Do not mix them into one global "heap available" number.

| Matching regions | get_free_size if each raw region contributes 1000 B | info.total_free_bytes | Conditional delta |
|---:|---:|---:|---:|
| 1 | 1000 | 996 | 4 |
| 2 | 2000 | 1992 | 8 |
| 3 | 3000 | 2988 | 12 |
| 4 | 4000 | 3984 | 16 |

This is illustrative arithmetic only; it assumes each API sees same underlying per-region metrics, no concurrent allocations, task tracking enabled, owner width 4, and ignores other allocator/configuration costs. It does not establish an actual API mismatch for a production build. [Pinned public API docs](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/include/esp_heap_caps.h#L175-L238).

## Measurement acceptance

Capture both APIs back-to-back under a serialized heap snapshot if a supported target test becomes authorized; record region count, capabilities, CONFIG_HEAP_TASK_TRACKING, poison level, owner width, allocated-block count and whether heaps changed. Compare each against independent per-region multi_heap_get_info and successful allocations. No stack/runtime/target measurement here, no production setting or SDK patch, no diagnostic disablement, no physical P0 closure. Independent Clean-Room Firmware mandatory.
