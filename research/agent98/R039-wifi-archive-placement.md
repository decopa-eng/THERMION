# THERMION — Agent 98 R039 | Measured Wi-Fi archive input sections and conditional IRAM/Flash placement

**Date:** 2026-12-24  
**Baseline:** 01ddbe92b5bceaac21c82430203300c35e995b3a  
**Status:** ACTUAL SHIPPED SDK ARCHIVE INVENTORY AND CONDITIONAL SOURCE-RULE ACCOUNTING COMPLETE / FINAL LINK AND RUNTIME ACCEPTANCE OPEN

## 1. Purpose and boundary

R038 verified five independent ESP-IDF configuration profiles, but did not measure the bytes in the prebuilt Wi-Fi section families. R039 addresses that gap using actual ESP32-C3 archive metadata from the pinned SDK distribution. This complements Agent 02's OEM image-segment accounting and R015's helper reachability studies, without repeating OEM decoding or importing any implementation. The measurement is input-section inventory, not a final image or observed RAM usage. All four owner priorities (firmware size, RAM, CPU, Wi-Fi) remain active.

Prior records:
- [research/agent98/R038-wifi-resource-baseline.md](https://github.com/decopa-eng/THERMION/blob/01ddbe92b5bceaac21c82430203300c35e995b3a/research/agent98/R038-wifi-resource-baseline.md) — blob 42b231726efd034e9053e02eb26c1a8b00c8195f
- [research/agent98/R015-measured-helper-costs.md](https://github.com/decopa-eng/THERMION/blob/01ddbe92b5bceaac21c82430203300c35e995b3a/research/agent98/R015-measured-helper-costs.md) — blob c37d724482715970f97285174423207e9316af5c
- [research/agent02/resource-r015.md](https://github.com/decopa-eng/THERMION/blob/01ddbe92b5bceaac21c82430203300c35e995b3a/research/agent02/resource-r015.md) — blob 658ad87a183ce98cdb619f82f3aec82f2d9348da

## 2. Public source contract

- [components/esp_wifi/linker.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/linker.lf) — blob 830cdef2de8456696a738a67d461cbde18f99b6c; selected lines 1–166
- [components/esp_wifi/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/CMakeLists.txt) — blob a0c6f614167afc5515f23bab83238242ef434b54; selected lines 88–124
- [components/esp_wifi/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/Kconfig) — blob c8803d747f5f3c51242ad2145b843585b0928ce2; selected lines 273–307,364–377
- [tools/ldgen/ldgen/fragments.py](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/ldgen/ldgen/fragments.py) — blob e0290fe229b8fcb127b6a3aa24f6f8e67dca9926; selected lines 88–113
- [components/esp_system/ld/ld.flash.sections](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.flash.sections) — blob 22cc9e2ae47a55f5ff3d9c13da6c72fc88ae752b; selected lines 4–53
- [components/esp_system/ld/ld.iram.sections](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.iram.sections) — blob 42f1b50d7525678e2a8d90aec3da9ee37d92bb02; selected lines 40
- [docs/en/api-guides/memory-types.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/memory-types.rst) — blob 844c33c479e2c13fc44857a5783f721b83e2311b; selected lines 35,81,91,126,132
- [docs/en/api-guides/performance/ram-usage.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/ram-usage.rst) — blob 142ccdf864971c51004323ebddab3032b0a5db3a; selected lines 171–185
- [docs/en/api-guides/performance/size.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/size.rst) — blob 88156f6cbda98a8934279ad167eeed8ecb778098; selected lines 19–28
- [docs/en/api-guides/performance/speed.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/speed.rst) — blob e632a3f4d3f4a224b2d1f276bed33beb6bc5fa6a; selected lines 61,152–154

The component CMake file selects target-specific prebuilt archives including libpp and libnet80211 for native ESP32-C3. The linker fragment gives the six Wi-Fi code section families default flash placement and conditionally overrides them for the named archives. The ldgen plus notation expands to both the exact section name and dot-suffixed subsections; the inventory uses exactly that match. Separate source-function noflash mappings in libesp_wifi are outside this archive inventory. Static IRAM can reduce heap availability; placement in flash may introduce cache-dependent execution delays. The source contract is a reason to measure runtime behavior, not permission to alter safety-critical placement.

## 3. Actual SDK metadata experiment

[Run 51543359912](https://github.com/decopa-eng/THERMION/actions/runs/51543359912), job 159297424548, completed successfully on the authorized standard public Ubuntu runner. Pinned container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91, SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63, exact workflow head 4106dad68391a902a328d9b2d24e8842320c96cf. Full normalized log (19,264 characters), source blob and SHA256, both archive markers and completion marker checked. [Harness](R039-archive.py), [workflow](../../.github/workflows/agent98-r039-wifi-archive.yml), [structured evidence](R039-evidence.json) blob 45bfce0ed95ad1ccf3abced13efade2c5ee70816.

Read-only ar member listing and readelf section headers, with no disassembly, linking, archive extraction to a product, application entry point, or target execution. Eighty member headers match the archive member counts. The 1,399 matched sections are allocated PROGBITS; the six code families have executable flags, and the five log-rodata families do not. Twenty-two archive/family member-byte reconciliation checks passed. Only section metadata and aggregate/member section sizes are retained; no library bytes or code copied.

| Archive | Members | Archive file bytes | SHA256 |
|---|---:|---:|---|
| libpp.a | 30 | 541180 | cc2a0cf532757f799aa1ff12c5dcf5f192988c32ae263050e35df6b8c4b16333 |
| libnet80211.a | 50 | 1287346 | ce1d11b74e544258c206275be6176366a24528e53190dd8fa310f78436791290 |

Archive file bytes include metadata and sections outside this study. They are not final firmware costs.

| Input section family | libpp bytes | libnet80211 bytes | Combined bytes | Section count |
|---|---:|---:|---:|---:|
| .wifi0iram | 9832 | 2322 | 12154 | 59 |
| .wifirxiram | 2936 | 2970 | 5906 | 23 |
| .wifislpiram | 5676 | 8 | 5684 | 56 |
| .wifiorslpiram | 54 | 0 | 54 | 1 |
| .wifislprxiram | 8810 | 512 | 9322 | 51 |
| .wifiextrairam | 5284 | 1554 | 6838 | 39 |
| .rodata_wlog_error | 972 | 8997 | 9969 | 324 |
| .rodata_wlog_warning | 633 | 8050 | 8683 | 206 |
| .rodata_wlog_info | 2837 | 4651 | 7488 | 200 |
| .rodata_wlog_debug | 351 | 15846 | 16197 | 379 |
| .rodata_wlog_verbose | 0 | 1839 | 1839 | 61 |

Measured input inventory: 39,958 bytes across six code families and 44,176 bytes across five log-rodata families. These are actual archived input-section byte sums, not actual retained or loaded bytes. Section alignment, linker relaxation, extraction, GC and other sections are unmeasured.

## 4. Conditional placement model using actual measured input inventory

Let I = Wi-Fi general IRAM, R = RX IRAM, S = sleep IRAM, E = extra IRAM. Apply the pinned rules separately to each archive. For libpp, the general-or-sleep family follows I or S; the corresponding explicit override is absent for libnet80211, which has zero bytes in this family. The RX-or-sleep family follows R or S for both. Every other family follows its own flag. These are source-rule conditional evaluations, not claims that all flag combinations are supported or actually generated by Kconfig.

| I | R | S | E | Candidate IRAM input B | Candidate Flash input B |
|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 0 | 0 | 0 | 39958 |
| 1 | 0 | 0 | 0 | 12208 | 27750 |
| 0 | 1 | 0 | 0 | 15228 | 24730 |
| 1 | 1 | 0 | 0 | 27436 | 12522 |
| 0 | 0 | 1 | 0 | 15060 | 24898 |
| 1 | 0 | 1 | 0 | 27214 | 12744 |
| 0 | 1 | 1 | 0 | 20966 | 18992 |
| 1 | 1 | 1 | 0 | 33120 | 6838 |
| 0 | 0 | 0 | 1 | 6838 | 33120 |
| 1 | 0 | 0 | 1 | 19046 | 20912 |
| 0 | 1 | 0 | 1 | 22066 | 17892 |
| 1 | 1 | 0 | 1 | 34274 | 5684 |
| 0 | 0 | 1 | 1 | 21898 | 18060 |
| 1 | 0 | 1 | 1 | 34052 | 5906 |
| 0 | 1 | 1 | 1 | 27804 | 12154 |
| 1 | 1 | 1 | 1 | 39958 | 0 |

Sixteen partition checks passed: every row sums to 39958 B. Holding S and E fixed, changing I/R from on/on to off/off changes the candidate placement of:

| Sleep flag | Extra flag | On/on IRAM candidates B | Off/off IRAM candidates B | Difference B |
|---|---|---:|---:|---:|
| false | false | 27436 | 0 | 27436 |
| true | false | 33120 | 15060 | 18060 |
| false | true | 34274 | 6838 | 27436 |
| true | true | 39958 | 21898 | 18060 |

Four independently derived difference checks passed. The two direct families total 18,060 B. Shared general/sleep and RX/sleep families add 9,376 B when S is off. Thus the examined input pool affected by the two flags is 18,060 or 27,436 B depending on S, **not** a measured IRAM or heap gain. E remains fixed in each comparison. Do not equate the model to the R038 generated profiles without checking their effective S/E settings, final extraction and linker map. Neither disabling these flags nor transferring code from IRAM to flash automatically reduces BIN size; cache timing, critical path eligibility and memory placement must be verified.

## 5. Log-rodata inventory

The pinned default scheme selects rodata_noload for log categories at or above the corresponding maximum-level exclusion rule, otherwise flash_rodata. Evaluate the six integer levels independently on the same measured two-archive input pool:

| Maximum level value | noload candidate input B | Flash-rodata candidate input B |
|---:|---:|---:|
| 0 | 44176 | 0 |
| 1 | 34207 | 9969 |
| 2 | 25524 | 18652 |
| 3 | 18036 | 26140 |
| 4 | 1839 | 42337 |
| 5 | 0 | 44176 |

Six partition checks reconcile the 44176 B log input pool. Level 3 versus 4 changes candidate placement by 16,197 B of debug-log input data. This is not a claim of removed diagnostics, a final linker reduction or permission to alter logging policy. Runtime log emission, compile-time filtering, retention, other libraries and actual load behavior are separate. Fault observability and required diagnostic retention must remain independently established.

## 6. Optimization implications and acceptance

- OPT-FW: derive final retained Flash text, rodata, load segments, image overhead and partition fit from actual link maps in authorized profiles. Do not use archive file length or input-pool differences as BIN savings.
- OPT-RAM: candidate IRAM placement may shift the available shared memory budget. Measure actual static IRAM/DRAM, matching-capability heap and largest free block at comparable stages before claiming a gain.
- OPT-CPU: compare cache and timing effects, application deadline jitter and task load with identical workloads. No CPU or cycle measurements here.
- OPT-WIFI: evaluate receive/transmit performance, reconnect, loss and network pressure under identical environmental conditions and security settings. No RF or Wi-Fi throughput experiment here.

R039 closes the bounded archive-metadata objective (read-only section inventory, conditional arithmetic, evidence and canonical readback). Actual generated linker placement, archive extraction/GC, full product footprint and runtime acceptance remain open. No firmware build, product flags, OEM decoding, target executable, hardware action, deployment, security weakening or P0 closure. Independent Clean-Room Firmware mandatory.
