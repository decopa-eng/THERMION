# THERMION — Agent 98 R053 | Descriptor budget and readiness-query cost

**Date:** 2026-12-24  
**Baseline:** 6c35da4460bb4ace8e32e3fffa5bd0415a80897d  
**Status:** PINNED SDK CONTRACT AND ACTUAL HOST MEASUREMENTS COMPLETE / TARGET ACCEPTANCE OPEN

## Scope

R051 verified host readiness paths; R052 measured host wait strategy CPU and latency. This stage isolates descriptor count and descriptor-number extent during readiness queries, and identifies the ESP-IDF descriptor budget and conditional VFS dispatch constraints. It does not repeat blocking-wait timing, choose a production readiness mechanism, or decode new OEM binaries.

## SDK contracts and resource implications

Pinned public SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63:

- [components/vfs/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/Kconfig) — blob 7b874a35bc3fa646a108094fb93ac6c331bd2106, lines 41–69
- [components/lwip/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/Kconfig) — blob 9500ed266b2e1026a59e9dae1f4e6cacd3ab3809, lines 137–153
- [components/lwip/port/esp32xx/vfs_lwip.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/port/esp32xx/vfs_lwip.c) — blob dc466e4c4f882ba6777db4a45e0ed4d6bc4aabf1, lines 21–29,108–145
- [components/lwip/port/include/lwipopts.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/port/include/lwipopts.h) — blob 85e7b6037c241da57b7beb98d861919bface0df4, lines 987–996
- [components/vfs/vfs.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs.c) — blob e0ffc7c4dbb6e73c03f321e0b3eb735ea0a685e7, lines 878–902
- [docs/en/api-guides/lwip.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/lwip.rst) — blob 22a4d1c0019847de6f7e121937fb396b33163159, lines 114,417,582,604

- The VFS select option defaults enabled, depends on VFS I/O and the absence of the legacy lwIP-only option, and permits combined peripheral/socket descriptor sets. Disabling it selects the socket-only lwIP implementation; the SDK documents potential size and performance benefits conditional on that reduced feature scope.
- The socket limit defaults to 10 with Kconfig range 1–253. The practical limit is resource-dependent, not the Kconfig maximum. The lwIP port defines socket offset as FD_SETSIZE minus configured socket count, reserves upper descriptor numbers for sockets and lower numbers for non-sockets. Consequently reducing the number of sockets changes the descriptor-number partition as well as capacity; it does not necessarily reduce the highest descriptor value.
- Actual VFS registration source asserts MAX_FDS and FD_SETSIZE are at least the configured socket count, and additionally requires socket offset >=6. The Kconfig help's example of reserving at least three standard descriptors does not override that stricter source condition. For this port, the source condition implies configured sockets <= FD_SETSIZE-6, in addition to MAX_FDS and other effective build constraints. No specific target FD_SETSIZE assumed. Registration uses a static descriptor range from offset to MAX_FDS (exclusive upper endpoint). Inspect effective ABI and range before selecting settings.
- The VFS pending-close cleanup source iterates fd=0 through nfds-1 while holding a table lock; this establishes extent-dependent loop work in that particular routine, not measured select cost or universal invocation frequency. Select callback members and optional IRAM placement are conditional. Disabling mixed-descriptor select requires verified absence of peripheral select consumers, including UART and any registered VFS. Do not disable I/O or diagnostic observability merely to reduce size.
- The IDF guide states poll delegates to select internally. Linux host results below therefore cannot determine a target poll-vs-select winner. The guide also describes more rapid recycling of waiting-to-close TCP sockets when reducing socket capacity. This is a documented resource/lifetime trade-off, not measured memory savings or authorization to reduce concurrent connection capacity.

## Actual host experiment

[Original C17 fixture](R053-descriptor-cost.c), [structured evidence](R053-evidence.json) blob dcffb9442c4bcbbd4d0317084395ade39ac1b259. Linux 6.18.64, GCC 14.2, O2 with warnings treated as errors. Local AF_UNIX stream socketpairs only: no IP, external network, RF or target device. Four descriptor counts (1,4,16,32), three requested descriptor bases (64,512,960), two readiness states (none or one permanently readable descriptor at the highest number), two zero-timeout methods, five batches of 20,000 calls per method and cell. Descriptor numbers allocated with F_DUPFD, bounded by FD_SETSIZE and explicitly observed. All 240 batches completed: 4,800,000 readiness queries, 2,400,000 positive single-descriptor results; assertions verified returned readiness counts and expected last descriptor. The one-byte payload is intentionally retained during the ready-state batches and drained afterward. No delivered application traffic counted. Method order alternates by repeat to reduce fixed first-method ordering bias; full independent randomization was not used. CPU time measured with CLOCK_THREAD_CPUTIME_ID over each entire batch, including user-side fd_set copying, timeout initialization, assertions and system calls.

| Watched descriptors | Observed max fd | Ready | Median select ns/query | Median poll ns/query |
|---:|---:|---:|---:|---:|
| 1 | 64 | 0 | 262.28 | 181.53 |
| 1 | 64 | 1 | 296.88 | 161.77 |
| 1 | 512 | 0 | 313.90 | 202.70 |
| 1 | 512 | 1 | 439.21 | 182.16 |
| 1 | 960 | 0 | 310.60 | 139.44 |
| 1 | 960 | 1 | 623.72 | 280.48 |
| 4 | 67 | 0 | 271.20 | 252.53 |
| 4 | 67 | 1 | 292.75 | 225.00 |
| 4 | 515 | 0 | 371.22 | 253.87 |
| 4 | 515 | 1 | 325.92 | 246.28 |
| 4 | 963 | 0 | 465.28 | 185.78 |
| 4 | 963 | 1 | 457.67 | 232.51 |
| 16 | 79 | 0 | 437.50 | 348.35 |
| 16 | 79 | 1 | 526.39 | 422.25 |
| 16 | 527 | 0 | 634.14 | 602.79 |
| 16 | 527 | 1 | 628.30 | 321.88 |
| 16 | 975 | 0 | 526.47 | 302.32 |
| 16 | 975 | 1 | 473.49 | 318.47 |
| 32 | 95 | 0 | 653.62 | 588.02 |
| 32 | 95 | 1 | 659.07 | 668.62 |
| 32 | 543 | 0 | 728.66 | 656.10 |
| 32 | 543 | 1 | 676.25 | 629.74 |
| 32 | 991 | 0 | 777.30 | 585.42 |
| 32 | 991 | 1 | 776.76 | 609.26 |

The host poll median is lower in 23 of 24 matched cells; select is lower in the remaining cell (32 watched descriptors, maximum fd 95, one ready). At fixed watched count, descriptor-number extent and readiness state affect the sampled costs, but not every comparison is monotonic. Both methods' costs include different user-side preparation. The selected host experiment thus shows why one must record both watched count and maximum descriptor number rather than treating all readiness queries as equal. It is not an isolated kernel benchmark, a target timing prediction, or a universal method ranking. Five batches per cell; no CPU affinity, controlled frequency, confidence interval, or outlier exclusion. All exact integer batch times are preserved; local source Git hash and source, executable and raw CSV SHA256 recorded. Independent Python CSV checks and JS transcribed-count reconciliation passed.

## Acceptance and progress

For actual C3 trials, inventory effective FD_SETSIZE/MAX_FDS/socket offsets, all socket and non-socket descriptor consumers, ownership and close lifetimes, configured and peak concurrent sockets, and target implementation selected by actual generated configuration and final map. Compare equivalent functional coverage and measured code/IRAM/DRAM, task stack and heap, readiness latency and CPU cost under matched target traffic. Include UART/diagnostic requirements and adverse network/teardown paths before proposing any change. No target ABI measurement, config change, final link, CPU/RAM or RF measurement, new OEM decoding, production setting, firmware, deployment or P0 closure. Fixed [optimization evidence index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%); host and source evidence strengthen existing CPU/WIFI/FW checkpoints without qualifying a new target checkpoint. Independent Clean-Room Firmware mandatory.
