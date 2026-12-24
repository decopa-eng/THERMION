# THERMION — Agent 98 R044 | Complete C3 memory/string provider group resource inventory

**Date:** 2026-12-24  
**Baseline:** e9f841002928ae04924b21fbd439c88fb91bbf3d  
**Status:** ACTUAL SDK CONFIGURATION AND SEVEN PROVIDER OBJECTS COMPLETE / FINAL PLACEMENT AND RUNTIME ACCEPTANCE OPEN

## 1. Scope and source contracts

R043 measured the individual memcpy provider and identified a group-wide configuration change. R044 closes the group input-inventory gap: all seven conditional SDK objects, not merely memcpy, and both effective configuration paths. No product implementation, OEM binary decoding, or selection of production settings.

Pinned public SDK source evidence:

- [components/esp_libc/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/CMakeLists.txt) — blob ce2529d143c31fdaa0f697f090b59352721f9db0, lines 53–72,135–145
- [components/esp_libc/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/Kconfig) — blob 4ebdf757a4be31f867593d51ed4002d32b1decfe, lines 177–195
- [components/esp_libc/src/esp_libc.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/esp_libc.lf) — blob 401418ee7a070e9da884925df582548caa82f291, lines 2–19
- [components/esp_system/app.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/app.lf) — blob 728957b221a8f0354a089bb7c5027c25cd4c7c5f, lines 36–39
- [components/esp_rom/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/CMakeLists.txt) — blob eed0702b9fb0c2bc993599532c0c0104e08fe10d, lines 313–330
- [components/esp_rom/esp32c3/ld/esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/ld/esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld) — blob 61aa184d24da42eb7cf78568498acddeb829b993, lines 6–15
- [components/esp_rom/esp32c3/ld/esp32c3.rom.libc.ld](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/ld/esp32c3.rom.libc.ld) — blob f206243491b5da34dfa57b8075f884ab906addcb, lines 7
- [components/esp_libc/src/port/riscv/memcpy.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/port/riscv/memcpy.c) — blob fbc6c1df9f33b357b5c38241dd0390bf2a659ced, lines 20–152
- [components/esp_libc/src/port/riscv/memmove.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/port/riscv/memmove.c) — blob 3b5d5568a6bd1f9e94e3a48b473c5b252a5f0e90, lines 15–148
- [components/esp_libc/src/string/memcmp.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/string/memcmp.c) — blob 4445d09da21b36db63a91b3b2660e8d269d2305b, lines 12–56
- [components/esp_libc/src/port/riscv/strcpy.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/port/riscv/strcpy.c) — blob 76bda0d39092690d1b19e67eb382b64d4a687dbe, lines 34–104
- [components/esp_libc/src/string/strncpy.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/string/strncpy.c) — blob 0916244d354cb0b36b38a98586d95663f8d76f78, lines 13–54
- [components/esp_libc/src/string/strncmp.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/string/strncmp.c) — blob ed71b484e7dcca4ed8dfb221e0d7fe0824e08423, lines 13–60
- [components/esp_libc/src/port/riscv/strcmp.S](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/port/riscv/strcmp.S) — blob c67edec6ad3724efd482a68ad2c87d2d3691e578, lines 22–195

The conditional build includes seven source files and forced extraction anchors. The C sources receive source-specific O2 where declared. The noflash scheme directs text to IRAM and rodata to DRAM; actual retained and padded section sizes require the final map. The ROM fallback assigns the seven corresponding names in the conditional script. A separate C3 common ROM libc script assigns memset at 0x40000354. Although the Kconfig help lists memset, the inspected C3 optimized group does not compile a separate memset source. The ESP32 PSRAM-workaround branch is distinct. Do not infer a universal memset replacement from this option.

Public source inspection also confirms different semantic contracts: overlap-safe memmove, nonoverlapping memcpy, bounded comparison and string termination/padding behavior. The source includes alignment-dependent paths and C3-specific load/store scheduling constraints. No instruction sequence or reference implementation is copied into product code. No blanket Os override or substitute for these distinct functions is recommended.

## 2. Actual official SDK experiment

[Run 51552840722](https://github.com/decopa-eng/THERMION/actions/runs/51552840722), job 159328829998, completed success. Exact workflow head 6b33f3055a782fde009fe2c4ef6bee6172e48556, pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91. Full normalized log 99,228 characters, embedded JSON 48,196 characters, harness, seven object markers and both configuration markers verified. [Harness](R044-group.py), [workflow](../../.github/workflows/agent98-r044-memory-group.yml), [evidence](R044-evidence.json) blob af260c9249d325519d3a8807de9f7a24224338eb.

Two actual SDK reconfigurations, Picolibc and size optimization. Both effective sdkconfig hashes match R043 exactly. Enabled: seven generated source entries, seven forced anchor markers, no conditional ROM script marker. Disabled: zero group entries, no forced group anchor markers, conditional ROM script marker present. These are generated build inputs, not final link resolution. Seven actual isolated object compiles from the exact generated commands (six C and one assembly), seven ELF32 RISC-V ET_REL header checks, zero entry, no program headers. No app entry, executable or BIN. C stack reporting added; assembly stack not measured.

| Provider | Main symbol B | Anchor symbol reported B | Allocated executable input B | Main local stack report B | Undefined names |
|---|---:|---:|---:|---:|---|
| memcpy | 210 | 2 | 212 | 0 | none |
| memmove | 204 | 2 | 206 | 0 | none |
| strcmp | 278 | 0 | 278 | unknown (assembly) | none |
| strcpy | 90 | 2 | 92 | 0 | none |
| memcmp | 60 | 2 | 62 | 0 | none |
| strncmp | 114 | 2 | 116 | 0 | none |
| strncpy | 116 | 2 | 118 | 32 | memset |
| Total | 1072 | 12 | 1084 | not additive | one name |

Seven independent per-object symbol/allocated-executable-section sum checks passed. All seven objects contain zero other allocated bytes in the observed inventory. The 1,084 B total comprises 1,072 B of primary symbol sizes and 12 B of reported C anchor sizes. The assembly anchor has a zero reported symbol size; this is not evidence that it executes no instructions. The section-byte total, rather than the anchor size alone, is the reliable input-byte observation. The R043 memcpy source SHA256 and 210 B primary symbol size match. The two builds' object hashes are retained separately; no whole-object identity assertion.

## 3. Stack, dependency and optimization implications

Twelve compiler-generated static frame reports from six C objects: eleven zero-byte entries, one 32-byte strncpy entry. strcmp is assembly, without a compiler stack report; unknown rather than zero. No provider SP disassembly audit in this round. The only observed undefined name is memset from strncpy. The public ROM assignment does not establish which provider would be resolved in a final build or how much stack it would use. A caller's stack, nested provider frames and asynchronous task/interrupt context cannot be inferred from these local reports. Do not sum local frame reports as a task stack requirement.

The observed group input text is 1,084 B, slightly above the generic SDK help estimate of approximately 800–1,000 B IRAM. This is not an inconsistency proof: input-section totals, final retained IRAM, padding, relaxation, and configuration variants are different measurement domains. It is not measured RAM or Flash savings from selecting ROM. The optimized configuration may be useful for CPU and Wi-Fi copy workloads; the ROM option may alter residence and timing. Neither relative latency nor throughput was tested.

OPT-FW: require final image and retained section/map attribution. OPT-RAM: require actual IRAM/DRAM residency and capability-specific heap measurement, plus task stack high water. OPT-CPU: use equivalent aligned/unaligned sizes and valid overlap/termination semantics; measure actual cycles and workload-level latency. OPT-WIFI: matched copy workload, throughput, reconnect, pressure and deadline effects under identical network conditions. Do not alter production flags or fault safeguards based on isolated input byte counts. R044 closes the bounded group inventory; final resolution, timing and physical acceptance remain open. Independent Clean-Room Firmware mandatory.
