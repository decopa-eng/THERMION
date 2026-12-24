# THERMION — Agent 98 R054 | VFS descriptor ABI and select allocation ownership

**Date:** 2026-12-24  
**Baseline:** 24b9d5b1a8fd4ca3c675d903226214a2c1f81d07  
**Status:** PINNED SOURCE AUDIT AND FOUR SDK COMPILE-ONLY PROFILES COMPLETE / RUNTIME ACCEPTANCE OPEN

R053 demonstrated host readiness-query cost dependence on watched count and descriptor extent. R054 examines the actual SDK descriptor partition, conditional VFS dispatch, allocation lifecycle and input object inventory. No production policy or configuration selected.

## Pinned source evidence
- [components/vfs/include/esp_vfs.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/include/esp_vfs.h) — blob c9b3a87c11a88368dce06878e327949e72c21250, lines 29–44
- [components/vfs/include/esp_vfs_ops.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/include/esp_vfs_ops.h) — blob c0ad980ee69e1612cb2fd20d88ea108912212c1e, lines 219–252,335–339
- [components/vfs/private_include/esp_vfs_private.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/private_include/esp_vfs_private.h) — blob 3a796776e70a36a64c124b5c154bd91161e36da8, lines 38–52
- [components/vfs/vfs_calls.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs_calls.c) — blob a8c4695426a7154f93ee5a898181e06f78ec5383, lines 501–530,547–608,630–697,697–759
- [components/vfs/vfs.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs.c) — blob e0ffc7c4dbb6e73c03f321e0b3eb735ea0a685e7, lines 878–902
- [components/lwip/port/esp32xx/vfs_lwip.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/port/esp32xx/vfs_lwip.c) — blob dc466e4c4f882ba6777db4a45e0ed4d6bc4aabf1, lines 21–66,105–141
- [components/lwip/port/include/lwipopts.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/port/include/lwipopts.h) — blob 85e7b6037c241da57b7beb98d861919bface0df4, lines 987–996
- [components/vfs/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/Kconfig) — blob 7b874a35bc3fa646a108094fb93ac6c331bd2106, lines 41–69
- [components/lwip/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/Kconfig) — blob 9500ed266b2e1026a59e9dae1f4e6cacd3ab3809, lines 137–153
- [components/vfs/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/CMakeLists.txt) — blob 788e4e5cb0846340576b19a3f073c9daa56c2894, lines 42–48

## Resource and ownership findings

1. The public VFS header defines MAX_FDS equal to FD_SETSIZE. The lwIP offset is FD_SETSIZE minus configured sockets, and registration asserts at least six lower descriptors remain. Decreasing socket capacity alone does not imply reduced fd_set size or VFS table extent.
2. The VFS operation structure conditionally includes the select-subcomponent pointer. Socket-only configuration supplies a direct select wrapper in vfs_lwip.c, while mixed VFS configuration registers callback operations. ABI consumers must match effective generated headers. Do not substitute the structure layout across configurations.
3. The actual mixed select implementation resides in vfs_calls.c, not merely vfs.c. It checks nfds against MAX_FDS, captures the VFS upper bound, allocates a triple of descriptor sets and presence metadata per VFS entry, scans the requested descriptor extent, and separately allocates an array of driver argument pointers. Nominal request size depends on the captured upper bound, not simply the number of watched sockets. Normal cleanup frees both arrays and handles the local or borrowed semaphore according to ownership.
4. Result reconstruction can iterate MAX_FDS for each participating VFS entry, in addition to the initial nfds scan. This is source-level loop structure, not a measured cycle count. Neither shrinking socket capacity nor reducing the number of watched descriptors alone guarantees proportional reduction.
5. **R054-FIND-001 — conditional cleanup concern, static source evidence only.** In the non-socket path the source creates a local binary semaphore before allocating the driver-argument array. If that later allocation fails, the inspected early return frees the descriptor-set array and returns ENOMEM, but contains no local-semaphore deletion. The normal exit and a later callback-failure exit do explicitly delete the owned semaphore. This is a candidate resource-lifetime defect in the pinned SDK path, not an experimentally reproduced leak or proof of THERMION reachability. Confirm under isolated allocator-failure injection, verify ownership and cleanup at every exit, and check upstream resolution before making any production decision. Also examine whether pending-select bookkeeping remains consistent on early returns; this source screen does not establish a defect there.

## Experiment and limits

[Original configuration/compile-only harness](R054-descriptor-abi.py) and [workflow](../../.github/workflows/agent98-r054-descriptor-abi.yml) compare four requested C3 Picolibc profiles: socket count 10/4 and VFS select enabled/disabled, preserving VFS I/O. The harness encodes header values as symbol sizes and compiles vfs.c and vfs_lwip.c using generated commands. It excludes vfs_calls.c, therefore cannot quantify the complete mixed-select implementation or all allocation costs. The main implementation is covered by source review above. No final link or executable. The [actual CI run](https://github.com/decopa-eng/THERMION/actions/runs/51565463207), job 159370867638, completed successfully. Twelve ET_REL object compiles and four generated configurations verified from the normalized 202,800-character log; harness and completion markers matched. [Measured structured receipt](R054-evidence.json), blob 0eb0dca72f82abbcd4af09197601598df3bf7013.

Physical CPU, heap, Wi-Fi and linked-image acceptance remain open. No production configuration, new OEM decoding, device execution, deployment, safety waiver or P0 closure. Fixed [optimization progress index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%). Independent Clean-Room Firmware mandatory.

## Measured SDK input object and ABI results

| Profile | Socket count | Socket offset | FD_SETSIZE / MAX_FDS | fd_set B | VFS ops B | lwIP VFS executable input B | VFS executable input B | Combined NOBITS B | Combined other allocated B |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| base | 10 | 54 | 64 | 8 | 52 | 248 | 3604 | 40 | 804 |
| socket_only | 10 | 54 | 64 | 8 | 48 | 210 | 3712 | 40 | 1164 |
| bounded | 4 | 60 | 64 | 8 | 52 | 248 | 3604 | 40 | 804 |
| combined | 4 | 60 | 64 | 8 | 48 | 210 | 3712 | 40 | 1164 |

Actual C3 Picolibc FD_SETSIZE and MAX_FDS are 64 in these four configurations, fd_set is 8 B. Reducing requested sockets 10 to 4 moves the offset 54 to 60, without changing fd_set, the observed 192-byte VFS table symbol, or these two objects' allocated section totals. Disabling mixed select changes the public VFS ops structure 52 to 48 B; the emitted socket-only select wrapper is 8 B. Mixed mode has a 24 B callback object. The combined observed executable input increases 3852 to 3922 B and other allocated bytes increase 804 to 1164 B, NOBITS remains 40 B. This counterintuitive input result is **not** a final feature cost: the principal vfs_calls.c implementation is excluded, and retention, provider closure and placement are unknown. No actual linked Flash or heap delta is established. All twelve outputs are ELF32 RISC-V ET_REL with entry/program headers zero; the four artificial ABI witness objects are excluded from resource sums. The evidence receipt preserves raw generated commands (response files not expanded), hashes, selected symbols, undefined names and section sizes. The conditional cleanup concern remains source-only, not fault-injected. No configuration or safety decision.
