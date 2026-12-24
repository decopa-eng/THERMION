# THERMION — Agent 98 R021 | Numeric validation code generation and compiler assumptions

**Date:** 2026-12-24  
**Baseline:** [49f0de2156f2bbf18e4c88a4f81a65601f14f9cf](https://github.com/decopa-eng/THERMION/tree/49f0de2156f2bbf18e4c88a4f81a65601f14f9cf)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** GENERIC RV32IMC OBJECT ANALYSIS COMPLETE / OFFICIAL SDK RUN IN_PROGRESS / PRODUCT ACCEPTANCE OPEN

## 1. Incremental purpose

R020 measured numeric validity predicates on a host compiler. Agent 00 documented selected OEM ADC/filter floating helper workload and calibration. R021 does not repeat those experiments or extract OEM code. It adds actual RISC-V object-level evidence of how compiler assumptions change independent numeric checks, and separates source-level SDK options from effective command and predefined macro evidence.

## 2. Pinned SDK and prior command review

- [tools/cmake/build.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/build.cmake) — blob `1def8e5690e91dee1154ecadebda8e7891131908`, 178,208,246.
- [tools/cmake/toolchain_flags.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/toolchain_flags.cmake) — blob `cd273040fdb01baebc2ce5dcc93f58498d73dc62`, screened for math option names.
- [Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/Kconfig) — blob `0ccdeb5cc6ef0aa9b844268467acb4d2de4a9cd3`, 407–440.
- [components/esp_libc/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/CMakeLists.txt) — blob `ce2529d143c31fdaa0f697f090b59352721f9db0`, screened for math option names.
- [components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld) — blob `bda6a38058041402db60f96cb3047e0f005b6c29`, 62–69.
- [components/esp_rom/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_rom/CMakeLists.txt) — blob `eed0702b9fb0c2bc993599532c0c0104e08fe10d`, 85–111.

The SDK Kconfig distinguishes -Og, -Os (GCC size), -O2 and -O0. The optimization level is not itself evidence of fast-math semantics. The build source supplies per-function/data sections and the GNU C++26 default; the research component explicitly selects GNU C++23. The previously successful R016 runner's actual generated compile command (run 51506176310, job 159176309999) was re-read: explicit -Os, earlier -std=gnu++26 and later -std=gnu++23, with no explicit math/FP-contract option in the printed outer command. A toolchain response file was referenced and not expanded in that log; therefore absence of a visible flag does not prove its absence in the effective invocation. Nor do these selected source searches constitute an exhaustive SDK or dependency flag audit.

All four undefined single-precision comparison symbols observed below are declared by the pinned ESP32-C3 ROM libgcc linker script. The SDK ROM CMake selects libgcc versus RVFP scripts conditionally. A guessed C3 RVFP path returned NOT_FOUND; no claim about that script's contents or applicability. This is source-level candidate-provider evidence, not actual final provider selection, address placement, execution, or equivalent semantics.

## 3. Actual independent local cross-compiler experiment

[Original source](R021-target-numeric.cpp), Git blob 0a3ae011121661eaa219aef2fe384036787229a6, SHA256 303e0c14a594fbb22fedd05ca8c903064a677bc6764bb58d104eee5b22df7034. The local source identity was checked with git hash-object and matched the committed file. Clang 17, generic riscv32-unknown-elf, RV32IMC/ILP32, GNU C++23, freestanding, no exceptions/RTTI, function/data sections. Five compile invocations completed; every output was checked with readelf as ELF32 RISC-V ET_REL, zero entry and no program headers. llvm-objdump and readelf were used to inspect actual code, symbols and relocations. No final link or execution. Source contains only original predicates with an invented [-1,1] interval and int32 representability bounds. The raw-bit inputs are synthetic, not product data or physical temperature limits.

| Function | O2 / Os / fast-no-finite (B) | Finite-only / fast-math (B) |
|---|---:|---:|
| finite_check | 14 | 4 |
| outside_negated | 30 | 30 |
| ordered_interval | 30 | 30 |
| combined_check | 44 | 30 |
| raw_finite | 14 | 14 |
| raw_interval | 16 | 16 |
| bitcast_finite | 8 | 8 |
| widened_i32 | 60 | 60 |
| Sum of eight function symbol sizes | 216 | 192 |

| Profile | Object bytes | Undefined names | Raw relocations |
|---|---:|---:|---:|
| strict_O2 | 2188 | 4 | 12 |
| size_Os | 2188 | 4 | 12 |
| finite_only | 2140 | 3 | 12 |
| fast_math | 2140 | 3 | 12 |
| fast_no_finite | 2188 | 4 | 12 |

Five builds and forty function-size observations yield only two distinct object hashes: O2, Os and fast-no-finite match byte-for-byte; finite-only and fast-math match byte-for-byte. This is scoped to this one source, compiler and flags. Neither result establishes general equivalence of optimization modes.

### Direct machine-code witness

Normal profiles implement finite_check with five instructions (14 B): clear the sign bit by paired shifts, materialize the positive infinity representation, compare, return. Both finite-only profiles emit two instructions (4 B), loading the Boolean true return value and returning. The compiler issued two warnings in each finite-only profile about infinity use under the selected options. This is direct static evidence that the numeric validation operation was removed under a finite-domain assumption. The ten-byte difference is not an optimization benefit to pursue. No behavior outside the assumed finite domain is portable.

The combined predicate changes from 44 B to 30 B, and loses the separate finite comparison. Under normal options outside_negated and combined_check call __gtsf2; under finite-only options they call __lesf2 instead. ordered_interval calls __lesf2 in all five. Thus identical source-level Boolean intent or identical function size does not establish identical helper semantics.

The raw_finite and raw_interval integer-only witnesses have no CALL_PLT dependency and retain sizes 14 B and 16 B across all five builds. bitcast_finite is an eight-byte tail-transfer pattern with a relocation to the original raw_finite function in all five. These observations do not prove a safe interface, representation transport, compiler-independent correctness or final-link closure; no replacement implementation is admitted. The widened int32 range predicate is 60 B in all five and calls __gesf2 and __ltsf2, with no observed double-precision conversion helper in this exact object. No invalid float-to-int conversion is performed. 

### Dependency boundary

Strict profiles contain four distinct undefined soft-float comparison symbols; finite-assumption profiles contain three, eliminating __gtsf2 from this fixture. Each object retains 12 raw relocation records (six CALL_PLT and six RELAX in the observed disassembly/relocation inventory). These include the internal raw_finite reference. Counts are static records, not dynamic calls or measured execution cost. Final memory placement, selected ROM/archive providers, ABI and arithmetic behavior require independent evidence.

## 4. Official compiler experiment

[Workflow](https://github.com/decopa-eng/THERMION/blob/bb3275192e8212d4e755ba84f3d0c69c4892dbf2/.github/workflows/agent98-r021-numeric-codegen.yml), revision bb3275192e8212d4e755ba84f3d0c69c4892dbf2. [Run 51511444711 / job 159193580458](https://github.com/decopa-eng/THERMION/actions/runs/51511444711/job/159193580458). Observed status **in_progress**, conclusion **not reported**. The owner-authorized free standard public Ubuntu runner uses the pinned ESP-IDF container, verifies SDK commit and Picolibc setting, configures a research-only component, then replays the actual generated compile command across five profiles. No application main, component archive build, link or executable. The [harness](R021-sdk-numeric.py) records effective command, actual predefined math-domain macros and language mode, eight function symbol sizes, undefined symbols, disassembly, relocations and hashes for each object. Planned five target compiles, five header checks and five macro receipts are not reported as completed until the actual job result is verified. No target behavior test.

## 5. Independent acceptance objectives

- Verify effective flags and predefined assumptions per translation unit, including response files and any LTO stage; source-level configuration or the optimization level alone is insufficient.
- Keep untrusted numeric observation validation distinct from calculations that are independently proven to have finite inputs. Review actual compiler output and independently established representation and ABI contracts. No production flag or algorithm decision in this report.
- Compare target compiler objects and selected provider semantics before accepting any footprint or performance claim. Actual final-link and timing evidence remains separate.
- Preserve the existing physical safety, fault, freshness and re-arm gates; no arithmetic predicate alone is proof of safe output.

[Machine-readable measured local and launch evidence](R021-evidence.json). No new OEM decompilation, firmware build, target execution, physical operation, product change, standards/certification survey or physical P0 closure. Independent Clean-Room Firmware remains mandatory.
