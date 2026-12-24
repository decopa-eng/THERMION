# THERMION — Agent 98 R028 | Diagnostic allocation failure and re-entry evidence

**Date:** 2026-12-24  
**Baseline:** [61789327b5ab4cd26d3631f79c81211f6b9a1770](https://github.com/decopa-eng/THERMION/tree/61789327b5ab4cd26d3631f79c81211f6b9a1770)  
**Status:** PINNED SDK CONTRACT REVIEW AND ACTUAL HOST FIXTURE COMPLETE / TARGET ACCEPTANCE OPEN

## 1. Scope

R004 already identifies heap-hook observation overhead, fragmented resources and trace loss. R026 studies notification identity loss and obsolete acknowledgement. Agent 00 allocator and Agent 02 resource records, plus Agent 99 diagnostic review, are preserved separately. R028 adds an original bounded re-entry experiment: what happens when reporting an allocation failure itself requests unavailable allocation resources? No OEM code or record is reused.

## 2. Pinned public contracts

- [docs/en/api-reference/system/heap_debug.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/heap_debug.rst) — blob cfe1ea605d96a1d1da6d7e20a5c9476d1a12838a, selected lines 33–40,68–86,211–222.
- [components/heap/include/esp_heap_caps.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/include/esp_heap_caps.h) — blob 235b02ca9940288373056db21f98b11f4c3d6305, selected lines 55–90.
- [components/heap/heap_caps.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/heap/heap_caps.c) — blob b34a9b4408202dcce373c7705d6de6c302325a85, selected lines 25–93.
- [docs/en/api-reference/system/log.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/log.rst) — blob abf8b0d9cc8f3de11bee6ea80fbb58ac1d6db85c, selected lines 145–156,314.

- Successful allocation/free trace hooks and failed-allocation callbacks are distinct contracts. The trace hook documentation warns against blocking, allocation, logging, flash writes and locking in applicable contexts. Do not transfer every trace-hook restriction to a different API as a documented guarantee.
- The selected heap_caps.c failure function calls the registered callback before the optional configured system abort. The shown function contains no explicit re-entry guard; registration stores a callback pointer and rejects null. This is a bounded source observation, not proof of all allocator paths, callback contexts, or a reproduced SDK fault.
- In the selected malloc wrapper a positive-size null result enters the failure helper. Zero-size behavior and other wrappers require separate review. If a user callback calls a failing allocation API that reaches the same helper, nested callback execution is a plausible control-flow concern. Actual selected call graph, configuration, callback ownership and hardware behavior remain unverified.
- Abort-on-failure is conditional configuration, not an independent physical protection mechanism. The callback precedes the optional abort in the selected function; neither operation proves a physical safe state.
- Standard, early and constrained-context logging macros have different contracts. The pinned documentation describes dynamic per-tag linked-list allocation in applicable logging configurations. This is not proof that every log call allocates; it is a reason to qualify effective logging settings and dependencies.
- Heap task tracking has observation overhead and documented visibility limits. Diagnostic silence, an empty buffer, or a successful callback return does not prove complete fault evidence.

## 3. Actual host C++23 fixture

[Original source](R028-hook-probe.cpp) compiled with GCC 14.2.0, ISO C++23, -Wall -Wextra -Werror, under three profiles: -O0, -O2 and -O1 -fsanitize=undefined -fno-sanitize-recover=all. All three builds and processes succeeded, identical numeric stdout, no UBSan diagnostic observed. Source Git blob and SHA256 match the published fixture; executable hashes retained in the receipt, binaries not published.

This is real host execution of **simulated** allocation failure, not actual heap exhaustion or an SDK callback. For each of three illustrative policies enumerate 1–8 root failure notifications, diagnostic allocation budget 0–4, record capacity 0–4 (200 input combinations per policy). Allocation budgets are dimensionless counters; no actual dynamic allocation performed by the modeled callback. A fixed array records root identities. No consumer service, replenishment, interrupts or concurrency.

Policies: 0 = diagnostic allocation with deliberate fixture-only recursion ceiling of 8; 1 = same allocation dependency with a single-threaded re-entry guard; 2 = preallocated record storage without modeled diagnostic allocation. Nested failures refer to the same root record and are not counted as new root events. All cases verify root-record conservation, recorded prefix identity, callback-count conservation and predicted saved/nested/ceiling/suppressed counts.

| Policy | Cases | Root events | Saved | Dropped | Nested calls | Suppressed | Ceiling hits | Max depth |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 200 | 900 | 220 | 680 | 3850 | 0 | 550 | 8 |
| 1 | 200 | 900 | 220 | 680 | 550 | 550 | 0 | 2 |
| 2 | 200 | 900 | 350 | 550 | 0 | 0 | 0 | 1 |

Values are per host build profile. Across all three builds: 1,800 policy-input executions (600 distinct policy-input combinations repeated), 8,100 root notifications. Independent arithmetic count obtains 900 roots per policy, 350 capacity-limited records, 350 budget-admitted allocation attempts, and 220 records with both constraints. No aggregate count is a product event rate.

## 4. Findings and acceptance objectives

- In the unguarded model, exhaustion reaches the deliberately bounded depth of eight. A real stack-overflow threshold is not inferred. The guard reduces nested calls from 3,850 to 550 per profile but records the same 220 roots: re-entry protection and evidence retention are distinct.
- Avoiding modeled diagnostic allocation preserves 350 roots but still drops 550 under finite capacity without draining. Preallocation is not a completeness guarantee. The fixture intentionally still attempts diagnostic allocation when storage is full in policies 0/1; this is an explicit counterexample policy, not a recommended implementation.
- Verify actual failure-path call graphs, effective logging and abort configuration, memory placement, stack bounds, context restrictions and registration lifetime before admitting any target diagnostic mechanism.
- Require independently qualified failure accounting, bounded capture and observer overhead evidence, while keeping physical fault containment independent of reporting. No production callback, guard, buffer capacity, logging configuration or abort policy selected.
- No actual ESP32 heap failure, real concurrent callback, target compilation, new OEM decompilation, timing, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.

[Machine-readable receipt](R028-evidence.json). No standards/certification survey.
