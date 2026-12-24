# THM-A02-R020 — libc provider verification correction and lwIP ownership boundary
24/12/2026 | Ajan 02 | Independent clean-room research only.

## Baseline
Starting main 70ffac5e5a1c837281895d6af9b4dae181f6687c, tree 8e6b6de1d5fb2963fa020210163b6364aec0b8c9. Agent 00 stage36, Agent 01 Moonraker contract and Agent 02 R019 handoffs reviewed. No new primary BIN decoding, replacement firmware code, product implementation, external dependency admission or hardware operation.

## R019 failed — correction of experimental method
[Initial run 51485127033](https://github.com/decopa-eng/THERMION/actions/runs/51485127033), job 159106974466, completed failure. Full 626-line log retrieved. Both configured profiles compiled original C++23 probe and produced ET_REL, but the final distinct-archive assertion failed. The Picolibc response file contained generated specs and __PICOLIBC_ERRNO_FUNCTION; the Newlib response did not. However, compiler -print-file-name=libc.a returned the same default archive for BOTH configurations: suffix rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a, SHA256 233ba870ed9e95f1f665541be24e4492ace40d41c0f263eaf91adb996d574442. The explicit raw linker invocation used that path and bypassed the specs-controlled library search. Both maps selected libc_a-strtoul.o, libc_a-ctype_.o, libc_a-strlen.o from the same archive. Newlib partial object TEXT 813 B, remaining __getreent reference; do NOT interpret any first-run profile size difference as Picolibc versus Newlib. The diagnostic guard worked; this is an experiment-method failure, not evidence that ESP-IDF Picolibc is broken. R019 fixture tests remain independent PASS.

Official [Picolibc usage guide](https://github.com/picolibc/picolibc/blob/main/doc/using.md) explains specs-driven header and linker library search; [ESP-IDF 6.1 C guide](https://documentation.espressif.com/projects/esp-idf/en/v6.1/esp32/api-guides/c.html) confirms distinct selectable libc configurations. Retrieved 24/12/2026. No published performance percentage adopted.

Corrected [workflow](../../.github/workflows/agent02-r019-libc-relocatable.yml), commit 67e6b86809624c8f6a8d21191a8f76046b36693f: pass generated response file to GCC driver during actual -r -nostdlib -lc link, inspect generated Picolibc specs, resolve selected archive from strtoul map provider, hash provider file, retain distinct-hash assertion. The default archive lookup is now diagnostic only. No app_main, executable, application link, flash layout or hardware. [Corrected run 51485615813](https://github.com/decopa-eng/THERMION/actions/runs/51485615813), job 159108603277, last observed in_progress. No result, comparative footprint or production libc linkage claim pending actual output.

## Current SDK network dependency identity
Official ESP-IDF commit 051e4c4eb20346e043cdd47bc388fde75ff8af63, complete recursive tree 798452144f9675ca32cd3700eac2f0b961da279a. Verified gitlinks:
- components/lwip/lwip: c6f2f878e7b0f86033214b85547d579be43351e3.
- components/mbedtls/mbedtls: ce3f3485a121c100f58f36d700cb35b060f6e866.
These are SDK-selected source identities, not independent binary or link-map proof.

[Agent 00 stage36](../netconn-pbuf-resource.md), blob f2b804b81458cd19823e624f2f999846c896f04f, structured evidence blob eb1d941b8a45ee5d83941cc121d7df8380b96888: selected original six-slot mailbox now attributed to per-connection receive queue, not listener accept queue or simultaneous connections. Selected byte refcount and release/custom-free branches corroborated against historic SDK. Narrow default TCP window literal scan returned no hits; actual values unresolved.

Pinned target SDK [lwIP Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/Kconfig), blob 9500ed266b2e1026a59e9dae1f4e6cacd3ab3809, and [lwipopts.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/port/include/lwipopts.h), blob 85e7b6037c241da57b7beb98d861919bface0df4: 8 separate configuration entries checked.
| Reference configuration | SDK declared default | OEM evidence boundary |
|---|---:|---|
| Max sockets | 10 | actual concurrent sockets unknown |
| TCPIP receive mailbox | 32 | selected 32 in six originals |
| TCP send buffer | 5760 | actual unknown |
| TCP receive window | 5760 | actual unknown |
| TCP receive mailbox | 6 | selected per-connection mailbox 6, group-specific semantics not exhaustive |
| TCP accept mailbox | 6 | actual unknown |
| UDP receive mailbox | 6 | group-specific configuration not exhaustive |
| TCPIP task stack | 3072 | selected historical requests 3584, not runtime use |

Default declarations are not generated THERMION configuration or actual OEM settings. Similar values do not prove identical implementation or resource lifetime; distinct socket and mailbox limits are not memory caps. TCP window and send buffer can be altered per socket according to Kconfig. No sizing decision or imported OEM constants.

Target lwIP exact gitlink public [pbuf.h](https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/pbuf.h), blob 5a4fc88b37da8e89497dc0b8450bed25ddc8fdfe, [opt.h](https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/opt.h), blob bea0f4cc576d491426a118f5aa19ea914d93ac0e, [pbuf.c](https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/pbuf.c), blob 1fb64d411511d19fa4da61a4310ba88cb533c8a1. Reviewed declarations and selected documented contracts, not implementation import:
- Refcount type is configurable; reference default u8_t not proof of actual configured ABI. Pool default not heap allocation measurement.
- Free reports number of reclaimed nodes; release of one reference may not reclaim the chain. Chain ownership differs from individual buffer lifetime.
- Concatenate transfers caller's tail reference; chain retains caller reference. Dechain may return null if remainder reclaimed. These are distinct ownership operations, not interchangeable. Concatenate contract also places responsibility for representable total lengths on caller.
- Future independent resource tests should distinguish borrowed/owned references, transfer versus retain, allocation domains and custom cleanup, failed admission, retained tail and duplicate release. No claim of SDK defect, real concurrency correctness or leak-free execution. No production code or actual network calls.

## Status
R019 comparison FAIL recorded and corrected non-executable experiment pending; R012/R018 component compile evidence unchanged. AC18/19/22/23 refined. 151 historical records and 25 domains retained; no inflated finding or synthetic test count. No new physical tests or P0 closure; true resource baseline, full application link and runtime remain open. All new external work limited to official SDK contract evidence and experiment. Preserve agents' lanes; status-only chat.
