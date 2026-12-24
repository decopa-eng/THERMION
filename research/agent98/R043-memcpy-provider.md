# THERMION — Agent 98 R043 | C3 memory-copy provider selection and static cost

**Date:** 2026-12-24  
**Baseline:** 1bacad08469276987aa8d88970836e38f6a65f1f  
**Status:** SDK CONFIGURATION AND PROVIDER COMPILE-ONLY EVIDENCE COMPLETE / FINAL RESOLUTION AND RUNTIME OPEN

## 1. Scope

R042 measured FIFO code and local stack frames but left memcpy unresolved. R043 establishes the actual generated SDK configuration paths for that dependency and measures the selected SDK source object in isolation. This is not a product implementation or a new OEM decompilation. The optimized-versus-ROM option is examined as a research variable, not a proposed production change.

Pinned SDK contracts:
- [components/esp_libc/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/CMakeLists.txt) — blob ce2529d143c31fdaa0f697f090b59352721f9db0, lines 53–72,135–145
- [components/esp_libc/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/Kconfig) — blob 4ebdf757a4be31f867593d51ed4002d32b1decfe, lines 177–195
- [components/esp_rom/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/CMakeLists.txt) — blob eed0702b9fb0c2bc993599532c0c0104e08fe10d, lines 313–330
- [components/esp_rom/esp32c3/ld/esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/ld/esp32c3.rom.libc-suboptimal_for_misaligned_mem.ld) — blob 61aa184d24da42eb7cf78568498acddeb829b993, lines 6–15
- [components/esp_libc/src/port/riscv/memcpy.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/port/riscv/memcpy.c) — blob fbc6c1df9f33b357b5c38241dd0390bf2a659ced, lines 20–152
- [components/esp_libc/src/esp_libc.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/esp_libc.lf) — blob 401418ee7a070e9da884925df582548caa82f291, lines 2–11
- [components/esp_rom/esp32c3/Kconfig.soc_caps.in](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/Kconfig.soc_caps.in) — blob be2fb4402c62653f5e1405bb8d3da8cd53a9aec9, lines 106–108

The C3 capability declares suboptimal ROM memory functions for misaligned memory. The SDK option LIBC_OPTIMIZED_MISALIGNED_ACCESS defaults to enabled and affects a group of memory/string implementations. The component build lists seven source files and forced inclusion anchors under this condition. It applies a source-specific O2 setting to the selected C files, including memcpy. Its linker fragment selects noflash placement. Disabling the option enables the conditional ROM linker script, which declares memcpy at 0x40000358 and related memory/string symbols. The SDK source includes target-specific instruction-spacing constraints and an explicit size-optimization diagnostic; a blanket Os override must not be assumed safe. These public SDK contracts are not copied into THERMION implementation.

## 2. Actual official SDK evidence

[Run 51551667030](https://github.com/decopa-eng/THERMION/actions/runs/51551667030), job 159324974912, completed success. Pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, pinned container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91, exact workflow head eebfbd6fbd0d135e2ca9d4586111171c114119e8, harness marker and both completion markers verified from the actual normalized log (60,752 characters). [Harness](R043-provider.py), [workflow](../../.github/workflows/agent98-r043-memcpy-provider.yml), [machine-readable evidence](R043-evidence.json) blob e6b9cd7eb8f0a45bd194d4f4002ef033e0693b3d.

Two actual independent ESP-IDF 6.1.1 reconfigurations for C3, Picolibc, project size optimization. No app entry point, final link, ELF executable, BIN, hardware operation or production settings.

| Generated configuration | Optimized source entry | Forced memcpy anchor marker | ROM misalignment script referenced |
|---|---:|---|---|
| Optimized access enabled | 1 | yes | no |
| Optimized access disabled | 0 | no | yes |

The generated build.ninja marker is a configuration-level observation, not evidence of resolved addresses in a final image. The optimized profile's exact generated provider command was executed once with added -fstack-usage and output redirected to a research ET_REL object. Outer command selects GNU C23 for the SDK C source, project Os and later source-specific O2; response-file contents not expanded. Application C++23 policy is unchanged. Object header confirms ELF32 RISC-V, entry zero, no program headers. Both function symbols and matching allocated executable input section sizes reconcile:

| Symbol | Bytes | Compiler-reported local static frame |
|---|---:|---:|
| memcpy | 210 | 0 B |
| esp_libc_include_memcpy_impl | 2 | 0 B |
| Total | 212 | not a task stack total |

No undefined symbols in this provider object; empty ordinary data/BSS sections. Object and source SHA256, stack report SHA256, raw generated command, ELF and section metadata preserved. No provider disassembly or independent stack-pointer audit in R043. Zero static stack in the report is not a general ABI, interrupt or task-stack bound. The ROM alternative's implementation, stack and speed were not measured. The 212 B is a measured isolated source object text pool, not a final linked IRAM or Flash delta, and does not include the other six source files. The SDK option's documented approximate group-wide IRAM cost is not a C3 measurement of this pair of profiles.

## 3. R042 integration and alignment evidence boundary

Readback of [R042 actual SDK receipt](R042-sdk-stack-evidence.json), blob ce01af86ede7b4c9d61a3fc1ee9ad0c4ed74c23c, confirms all three queue-object NOBITS sections in both profiles have section alignment 4. This is six actual section metadata observations, not an assertion about type ABI alignment, every object instance, every source/destination buffer or runtime pointer. The queue fixture's admitted lengths and capacities are multiples of four; that does not independently establish alignment of caller-supplied buffers. Matched aligned and misaligned cases must be included in eventual CPU measurement.

R042 measured known local nested frame subtotals at memcpy of 64 B for Os and 32 B for O2, excluding memcpy. The separately compiled optimized provider's reported local frame is zero. **Conditionally**, if this exact provider is linked and the observed paths are retained unchanged, the known subtotal remains 64/32 B. Actual provider selection, final calls, higher frames, asynchronous context and task machinery still require evidence. The ROM path cannot be assigned a zero stack assumption.

## 4. Optimization acceptance

OPT-FW/RAM: resolve the actual final map, forced extraction, retained sections, ROM assignments and group-wide placement before attributing IRAM or Flash changes. OPT-CPU: compare matched bytes, source/destination alignment, copy lengths, cache state, provider and frequency with measured runtime timing; compiler code size is not a latency estimate. OPT-WIFI: verify representative traffic, buffer residency and copy paths under the same connection conditions; no packet performance result here. Do not disable the option, change flags, reduce stack budgets or alter fault behavior based on this experiment. No final firmware, target execution, physical measurement, new OEM decoding, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
