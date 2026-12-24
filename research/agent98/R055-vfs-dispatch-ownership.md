# THERMION — Agent 98 R055 | VFS dispatch resource inventory and allocation ownership

**Date:** 2026-12-24  
**Status:** SDK COMPILE-ONLY AND ABSTRACT OWNERSHIP EVIDENCE COMPLETE / FAULT INJECTION AND TARGET ACCEPTANCE OPEN

## Scope

R054 left the principal VFS dispatch translation unit outside its measured input inventory and identified R054-FIND-001, a conditional source-level semaphore ownership concern. This continuation measures that unit alongside the two previously measured units and evaluates the explicit resource acquisition/release invariant. No SDK implementation patch, product configuration change or new OEM decoding is authorized or performed.

Pinned source references:
- [components/vfs/vfs_calls.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs_calls.c) — blob a8c4695426a7154f93ee5a898181e06f78ec5383, lines 481–500,562–657,675–759
- [components/vfs/vfs.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs.c) — blob e0ffc7c4dbb6e73c03f321e0b3eb735ea0a685e7, lines 760–800,878–902
- [components/vfs/private_include/esp_vfs_private.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/private_include/esp_vfs_private.h) — blob 3a796776e70a36a64c124b5c154bd91161e36da8, lines 7–52

## Actual official SDK compilation

[Run 51568548710](https://github.com/decopa-eng/THERMION/actions/runs/51568548710), job 159381242453, success. Pinned SDK and container, exact workflow head 833c38678a8c6f0b5142e57ec60bad24cdfdaa5e, normalized log 125875 characters. [Harness](R055-vfs-dispatch.py), [workflow](../../.github/workflows/agent98-r055-vfs-dispatch.yml), [measured receipt](R055-sdk-evidence.json) blob f029885a277cc935bef1d8d44240e5e9732eb26e. Two effective C3 Picolibc configurations, ten sockets each, VFS I/O preserved; mixed select enabled versus disabled. Eight actual ET_REL compiles: six SDK source objects and two artificial ABI witness objects. No final executable, target run or image. Four prior R054 SDK object SHA256 values match exactly and both ABI field sets match. The two ABI witness objects are excluded from the SDK size sums.

| Profile | lwIP VFS executable B | VFS executable B | VFS calls executable B | Total executable B | NOBITS B | Other allocated B |
|---|---:|---:|---:|---:|---:|---:|
| base | 248 | 3604 | 4966 | 8818 | 40 | 804 |
| socket_only | 210 | 3712 | 3448 | 7370 | 40 | 1164 |

The socket-only configuration decreases the observed three-unit executable input by 1,448 B while increasing other allocated input by 360 B, with NOBITS unchanged. The principal calls object accounts for a 1,518 B decrease. These are input-section differences, not final Flash, IRAM or heap savings. The actual mixed select symbol and esp_vfs_select alias have the same 922 B section and address; summing both would double-count. Socket-only select is an 8 B wrapper in vfs_lwip.c; the downstream lwip_select implementation and its providers are not included. The mixed calls object's undefined references include heap_caps_calloc, vQueueDelete, xQueueGenericCreate, xQueueGenericSend, xQueueGiveFromISR and xQueueSemaphoreTake; none appear in the socket-only calls object's undefined list. These are object-level dependencies, not an actual resolved call graph or proof that the entire firmware no longer uses those providers. The VFS descriptor partition and table remain as measured in R054. No permission to remove peripheral select functionality.

## Ownership witness and follow-up

[Original model](R055-ownership-model.js), [actual model receipt](R055-ownership-evidence.json) blob 8d959bba7b854fe72530293daaaf7175b776d1c4. The inspected source allocates descriptor-set metadata before obtaining a local or borrowed semaphore and allocating the driver argument array. If no socket select is chosen and local semaphore creation succeeds, failure of the second allocation returns after freeing descriptor metadata without an explicit semaphore deletion in that branch. Later failure and normal paths explicitly release the owned semaphore. The executed abstract JS accounting enumerates nine owner/path combinations and two policies, 18 conservation checks. One of nine observed-explicit-cleanup paths leaves one owned semaphore unaccounted for; zero of nine all-owned-resources-cleanup paths leave residual resources. The borrowed semaphore is not counted as locally owned. This is a source-derived ownership witness, not a reproduced SDK runtime memory leak or an implementation patch.

The private header also distinguishes internal 8-bit capable allocation flags when select-in-RAM is enabled from default allocation flags. The actual allocator capability and size must be captured during fault injection rather than assumed. Source inspection shows start_select may set a pending-select flag for exception-set descriptors, unregister_fd can defer release when that flag is set, and normal select completion calls close_pending. Early-return bookkeeping and driver-specific callbacks require separate validation; this is not an additional confirmed defect.

Required next evidence: isolated allocator-failure injection at each acquisition boundary, exact locally owned versus borrowed semaphore tracking, descriptor lifetime and callback cleanup, successful and failed exits, and repeated-failure resource recovery. No production patch, target execution or real allocation measurement occurred in R055. No final link, actual CPU/RAM/Wi-Fi measurement, deployment or P0 closure. Fixed [optimization index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%). Independent Clean-Room Firmware mandatory.
