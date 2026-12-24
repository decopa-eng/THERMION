# THERMION — Agent 98 R012 | SDK runtime-provider provenance and cache-off evidence boundaries

**Date:** 2026-12-24  
**Baseline:** [828e3ad9516c8bca41c9ef4281b3013c98ef7492](https://github.com/decopa-eng/THERMION/tree/828e3ad9516c8bca41c9ef4281b3013c98ef7492)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** SOURCE-LEVEL PROVIDER REVIEW COMPLETE / RUN IN_PROGRESS / FINAL LINK AND PHYSICAL ACCEPTANCE OPEN

## 1. Incremental scope

Agent 02 R022 already verified distinct explicit Picolibc and Newlib archives using strlen and strtoul, with a partial-link difference and residual Newlib __getreent; do not repeat that experiment. Agent 98 R011 verified the official compiler on the original R007–R009 fixtures. The new gap is provenance and conditional selection of the five compiler/runtime helper symbols observed in R007/R011, plus the deliberately external seed input. No new OEM disassembly or reference implementation transfer. Only the official public SDK and original research fixtures are used.

## 2. Pinned source evidence

- [components/cxx/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/CMakeLists.txt) — blob `8ce7bb6005a39f5462d817aea30d2ac3562bc483`, selected lines 7–16, 61–99.
- [components/cxx/cxx_guards.cpp](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/cxx_guards.cpp) — blob `e4f9f905a66e345967da6af49a6d9c44af8cf405`, selected lines 20–54, 66–95, 113–176.
- [components/esp_libc/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/CMakeLists.txt) — blob `ce2529d143c31fdaa0f697f090b59352721f9db0`, selected lines 27, 71–117.
- [components/esp_libc/src/stdatomic.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/stdatomic.c) — blob `428a800eca518e00b17ead979b2c7acef5aa9633`, selected lines 16–34, 61–88.
- [components/esp_libc/priv_include/esp_stdatomic.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/priv_include/esp_stdatomic.h) — blob `a988075a6ffd3022b6be10e5c0d038467ec2b41c`, selected lines 26–48, 145–158, 274–282.
- [components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld) — blob `bda6a38058041402db60f96cb3047e0f005b6c29`, selected lines 98.
- [components/esp_rom/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/CMakeLists.txt) — blob `eed0702b9fb0c2bc993599532c0c0104e08fe10d`, selected lines 85–111.
- [components/esp_libc/src/esp_libc.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/esp_libc.lf) — blob `401418ee7a070e9da884925df582548caa82f291`, selected lines 21–25.
- [components/esp_libc/src/system_libs.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/system_libs.lf) — blob `9c22bbfd4754000ca02d97feb143ff3920f2498e`, selected lines 1–17.
- [components/esp_libc/src/picolibc/libc.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/picolibc/libc.lf) — blob `f2a97b4cc9bb2d5e7d251592002272e962d02387`, selected lines 9–40.
- [components/esp_libc/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/Kconfig) — blob `4ebdf757a4be31f867593d51ed4002d32b1decfe`, selected lines 4–54.
- [Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/Kconfig) — blob `0ccdeb5cc6ef0aa9b844268467acb4d2de4a9cd3`, selected lines 509–527, 731–752.

## 3. Runtime-provider map (source evidence)

| ID | Observed contract | Independent implication |
|---|---|---|
| P01 | The ordinary embedded cxx component includes the guard implementation and initialization support; the SDK also links compiler runtime and C++ libraries and introduces explicit guard/init roots. | A toolchain symbol is not necessarily provided by the compiler archive in the actual SDK image. Inspect exact effective link order and roots. |
| P02 | Guard initialization distinguishes pre-scheduler and started-scheduler cases. Simultaneous pre-scheduler initialization can abort. | Startup context and first-use lifetime are separate from steady-state function cost. |
| P03 | When scheduler is started, selected guard paths lazily create mutex/counting semaphore resources, abort on failed creation and use waiting paths. | An eight-byte guard object is not a complete RAM/latency budget; first-use allocation, contention, scheduler dependency and failure path require separate evidence. |
| P04 | The SDK libc component compiles stdatomic support. The private header conditions hardware atomic availability on architecture macros, not on C++ source type or CPU count alone. | Check exact compiler architecture options and generated configuration before assuming inline/lock-free behavior. |
| P05 | Software atomic paths on single-core SoCs use interrupt mask/restore facilities (different selected paths for SMP versus non-SMP configuration). | An atomic operation may affect interrupt latency; a helper's caller size does not establish execution cost, context validity or worst-case timing. |
| P06 | The libc linker fragment maps stdatomic to noflash when LIBC_MISC_IN_IRAM is enabled; corresponding Kconfig defaults on. | Conditional intended mapping is not proof of final region placement or transitive closure. Verify effective configuration and actual final map, including helper dependencies. |
| P07 | The C3 ROM libgcc script declares an unsigned-wide-division provider. SDK CMake selects libgcc versus RVFP scripts according to configuration; compiler runtime library selection is also conditional. | Distinguish archive availability, script declaration, actual linked provider and board/ROM compatibility. No physical ROM validation or selected address asserted. |
| P08 | Compiler-library linker fragments map selected members/functions to noflash; they are not blanket placement for all compiler helper routines. | Actual selected archive member and final placement must be verified, not inferred from archive name. |
| P09 | Picolibc is selected by default for applicable non-Clang targets; the compatibility option with Newlib is enabled by default when applicable. | The generated configuration and dependency build headers are authoritative, not a library name or C++ dialect. |
| P10 | The compatibility layer supplies limited TLS-based stdio/reentrancy interoperability. The SDK warns that prebuilt dependencies accessing Newlib's private reentrancy structure can corrupt task-stack memory; overriding standard streams also has compatibility limitations. | Require dependency ABI/header provenance and independently verified interface usage. Do not treat successful symbol resolution as proof of ABI compatibility. |
| P11 | The compatibility layer contributes TLS variables and its own initialization path. | Include it in task-level RAM/resource accounting and negative tests; no unmeasured savings claimed or option disabled. |
| P12 | SDK CMake adds exception/unwind wraps under specific configurations and preserves order between runtime/provider archives. | A manually grouped partial link bypasses these final-image semantics; its residual undefined symbols are evidence, not a defect list or a product link failure. |

### Candidate providers for original fixture

| Symbol | Candidate | Evidence boundary |
|---|---|---|
| __udivdi3 | compiler runtime archive or selected SDK ROM libgcc script | conditional, final selection unknown |
| __atomic_fetch_add_4 | esp_libc stdatomic compilation | conditional source evidence |
| __atomic_fetch_add_8 | esp_libc stdatomic compilation | conditional source evidence |
| __cxa_guard_acquire | cxx guards compilation | source evidence |
| __cxa_guard_release | cxx guards compilation | source evidence |
| seed | deliberate external original fixture input | intentionally unresolved, no stub supplied |

## 4. New bounded experiment

The owner-authorized standard public Ubuntu 24.04 workflow was committed at [ff3105ca12a714fba61d038fa5852c663b28cca0](https://github.com/decopa-eng/THERMION/commit/ff3105ca12a714fba61d038fa5852c663b28cca0), blob 0aefdb929c1cec166b2d88401a432738d282e6bb. It uses the same exact SDK container digest as verified Agent 02 R022, checks SDK commit and Picolibc config, compiles only selected archives and original R007 source, records actual compiler and multilib, inventories exact provider definitions in four archives, and attempts an explicit GNU ld -r link. No app_main, board accesses, executable, firmware, execution or publication of binaries. It records hashes, map extraction and residual symbols; the intentionally external seed is not stubbed. No false success assertion requiring complete runtime closure.

[Run 51502743343 / job 159165055021](https://github.com/decopa-eng/THERMION/actions/runs/51502743343/job/159165055021). Observed status at source-report creation: **in_progress**, conclusion **not yet reported**. Do not claim the build or partial-link results before a completed-run log is verified. The machine-readable receipt records this snapshot. If the job completes, add a separately attributed measured result without rewriting the historical launch status.

## 5. Admission objectives

- Distinguish symbol declaration, compiled definition, extraction, linker-selected provider, final memory placement, ABI compatibility and executed behavior as separate evidence tiers.
- Capture exact generated SDK configuration and effective compile/link arguments, multilib and selected archive hash. Verify all externally compiled dependencies' header/ABI provenance, especially Picolibc/Newlib interoperability.
- Review guard first-use, resource allocation and fault behavior; avoid relying on first-use allocation or a waiting path in time-critical contexts. Do not disable thread-safe initialization solely for size.
- Measure software atomic latency and its context constraints independently, including transitive code/data placement; no assumption that the absence of an A-extension instruction proves safety.
- Preserve explicit unresolved symbols rather than inserting stub providers to obtain a superficially successful link. Do not use relocatable link sizes as final product Flash/RAM or timing estimates.
- Actual SDK final link, product runtime, physical safety and independently staffed clean-room admission remain OPEN.

[Source and launch receipt](R012-evidence.json). No standards/certification survey, OEM decompilation, application implementation or deployment.
