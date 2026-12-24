# Stage 100 — Task TLS pointer cleanup and C++ lifetime separation

Agent 00 / 2026-12-24. Starting snapshot f4a0e2e193a87e984715b559adcd14789d3427bd. Official primary 04.00.00.02 image, source commit 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Target SDK v6.1.1 pin 051e4c4eb20346e043cdd47bc388fde75ff8af63. Extends Stage 93, 96–99. No vendor implementation, executable bytes, or production settings transferred.

## Primary evidence — selected pre-delete hook

Stage 93 previously reached the selected hook at 0x420e6484 before TCB cleanup. Fresh primary image checks refine this boundary:

| Group | Selected evidence |
|---|---|
| Presence | 0x420e6484 loads TCB +84; 0x420e6486 bypasses work on null. |
| Range check | Four selected conditional branches at 0x420e6492, 0x420e64a0, 0x420e64b4 and 0x420e64c0 distinguish accepted path and rejection continuation; exact approved memory-region policy is not reconstructed. |
| Callback dispatch | 0x420e64a4 loads TCB +80 as the second argument, 0x420e64a6 supplies index zero, and 0x420e64a8 tail-transfers via the callback pointer. |
| Rejection and exit | 0x420e64c8/cc reaches candidate 0x4038e950; null path returns at 0x420e64d0. |

These selected observations are consistent with the public TLSP deletion callback contract and one observed index. They do not prove the full OEM callback registration inventory, callback identity, arbitrary C++ destructor behavior, or complete cleanup. Four semantic groups PASS connector-side; added to pinned-image replay checker, runner result pending.

## Target SDK lifetime contracts (source review)

All paths relative to [pinned ESP-IDF](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63).

| Source | Blob | Review boundary |
|---|---|---|
| components/freertos/FreeRTOS-Kernel/portable/riscv/port.c | 61c02998fb700d614c0e5cc1b3a5c9acdba8500b | 709–751: conditional deletion callbacks, half-array pointer/callback pairs, executable pointer check before call. |
| components/freertos/FreeRTOS-Kernel-SMP/portable/riscv/port.c | e77a989c3d942de745404969ba4e592418c73770 | 244–283: comparable callback mechanism. |
| components/freertos/FreeRTOS-Kernel/tasks.c | ee5b800eabd136efded02fdcfb179f6a07ef4495 | 4890–4920: cleanup hook, conditional runtime TLS cleanup, then stack/TCB ownership release. |
| components/freertos/FreeRTOS-Kernel-SMP/tasks.c | 29e1cd988aef05a1c12efd225f07ef93cd23a0c8 | 6413–6440: comparable cleanup order, different runtime TLS condition. |
| components/freertos/config/riscv/include/freertos/FreeRTOSConfig_arch.h | 69764abb1163a17dc4a64c3ca3b749d7c0f5d524 | 39–54: Newlib reentrancy condition and esp_reent_init/_reclaim_reent macros. |
| components/pthread/pthread_local_storage.c | a9e17a7a6806d1548df0a544226f0fe6bcd06d56 | 117–177, 206–260: key destructor invocation and entry/list free; early cleanup clears TLSP pointer/callback to avoid repeated idle cleanup; destructor may register new values. |
| components/pthread/pthread.c | 69f0c440f0d6371d70921aad8696509857ad603e | 517–563: pthread_exit invokes early key cleanup before join notification or detached self-delete. |
| components/esp_libc/src/picolibc/errno.c | 1f70a6abaaf402c79891beac2c2724e7087bedc8 | 16: errno declared in TLS. |
| components/esp_libc/src/picolibc/picolibc_init.c | 2e6731b5bf3d00a710befeea060a9d1d33725c46 | 153–157: three TLS stdio pointers conditional on Newlib compatibility. |

Separate (a) compiler language TLS data/zero area, (b) C runtime reentrancy/TLS block, (c) FreeRTOS pointer slots and deletion callbacks, (d) pthread key/value ownership, and (e) C++ nontrivial thread-local destructor registration/provider. Do not infer (e) from evidence of (c) or (d). The pthread cleanup path processes entries and may encounter newly added values; no finite application-independent destructor workload established. No claim of actual task cleanup latency, no proof of C++ destructor execution in raw FreeRTOS tasks, and no proof that all source TLS objects survive final link. Explicit worker-owned cleanup, lifecycle acknowledgement and memory-reclamation evidence remain separate acceptance objectives. No reduction of safety protections.

## Stage 99 correction

Initial [run 51571093213](https://github.com/decopa-eng/THERMION/actions/runs/51571093213), job 159389722814, exact head f4a0e2e193a87e984715b559adcd14789d3427bd: FAILED after global profile completed. Generated C++23 flags and strict warnings reject deprecated volatile increment in zero TLS fixture (-Werror=volatile). Replaced increment with explicit read, unsigned addition, separate write and return; no warning suppressed, no product code altered. Corrected workflow will rerun all five profiles; no completed experiment count yet. Stage 97 cumulative 7473 remains unchanged pending new successful runs.

All physical P0 gates open. Independent Clean-Room Firmware mandatory.
