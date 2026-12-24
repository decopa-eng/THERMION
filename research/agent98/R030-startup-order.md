# THERMION — Agent 98 R030 | Static initialization and translation-unit ordering

**Date:** 2026-12-24  
**Baseline:** [d54ffe1c4d97d95442b04e171565d9e381493a69](https://github.com/decopa-eng/THERMION/tree/d54ffe1c4d97d95442b04e171565d9e381493a69)  
**Status:** ACTUAL HOST COMPILE, LINK AND EXECUTION COMPLETE / TARGET ACCEPTANCE OPEN

## 1. Incremental purpose

Agent 00 Stage 61 established selected application BSS zero-fill and Stage 62 investigated task/GPIO startup ordering. R012 measured guard dependencies and pre-scheduler limitations; R029 studied partial construction and termination. R030 isolates a different source of early observation: dynamic initialization of nonlocal objects in separate translation units. No vendor implementation, startup sequence, record layout or thresholds reused. Four prior records screened.

## 2. Pinned SDK contracts

- [components/esp_system/startup.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/startup.c) — blob 3b56183dcdb9a6626f1ba795e263fc33ed0d2612, 207–228 selected matches.
- [components/esp_system/port/cpu_start.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/port/cpu_start.c) — blob 408b39e14837a27218df4c33f07fc105f38380cc, 282,299 selected matches.
- [docs/en/api-guides/startup.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/startup.rst) — blob 5e478b88b134e6240cc10de2a6c52a6d89fa7a88, 97–101,151–170.
- [components/esp_system/ld/esp32c3/sections.ld.in](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/esp32c3/sections.ld.in) — blob 7e9194b284e4b57619d6544769241d01c1e9f7e3, screened, no selected matching constructor/init_array text.

The startup guide places global C++ constructors and attributed C constructors before scheduler startup and app_main. The selected startup.c call to __libc_init_array precedes the later application startup call. The CPU startup source also describes pre-scheduler constraints. These are pinned public source observations, not proof that a selected product constructor executes or has access to a specific service. A bounded screen of the C3 linker template did not find the selected constructor/array terms; no exact target init-array placement or order established from that template. Earlier R012 guard findings remain separate.

C++23 language clauses [basic.start.static](https://timsong-cpp.github.io/cppwp/std23/basic.start.static), [basic.start.dynamic](https://timsong-cpp.github.io/cppwp/std23/basic.start.dynamic) and [dcl.constinit](https://timsong-cpp.github.io/cppwp/std23/dcl.constinit) distinguish static and dynamic initialization and the constinit requirement. These clauses are language references; the observed link-order behavior below is implementation-specific, not a universal language ordering rule. Constant initialization of a scalar does not establish readiness of an application service.

## 3. Actual experiment

[Shared declarations](R030-shared.hpp), [producer](R030-producer.cpp), [consumer](R030-consumer.cpp), [main](R030-main.cpp), [reproduction harness](R030-run.py). The producer defines an invented scalar initialized dynamically by an out-of-line function or statically using constinit. The consumer has a nonlocal scalar initialized by reading the producer through an out-of-line function. Main prints the observed value followed by the current provider value. Reading the zero-initialized scalar in this fixture is an intentionally defined observation, not an invalid dereference or use of an unconstructed class instance. No device calls, actual resource availability or actuator decisions.

GCC 14.2 and Clang 17 on x86_64, C++23, -O0 and -Os, exceptions and RTTI disabled. Each of eight compiler/optimization/provider combinations compiles three separate units. Each group links the same three objects twice, changing producer/consumer order. No LTO. Actual 24 object compilations, 16 links, 16 host executions. All expected-output assertions pass, and readelf checks inspect init-array sections on each compiled object. Four dynamic producer objects contain .init_array; four constant producer objects do not. All eight consumer objects contain .init_array. Object and executable hashes are retained; binaries not published.

| Compiler | Optimization | Provider | Producer first output | Consumer first output | Host executable bytes (each order) |
|---|---|---|---|---|---:|
| g++ | -O0 | dynamic | 37 37 | 0 37 | 16360 |
| g++ | -O0 | constant | 37 37 | 37 37 | 16304 |
| g++ | -Os | dynamic | 37 37 | 0 37 | 16264 |
| g++ | -Os | constant | 37 37 | 37 37 | 16240 |
| clang++ | -O0 | dynamic | 37 37 | 0 37 | 16400 |
| clang++ | -O0 | constant | 37 37 | 37 37 | 16320 |
| clang++ | -Os | dynamic | 37 37 | 0 37 | 16336 |
| clang++ | -Os | constant | 37 37 | 37 37 | 16280 |

All eight dynamic executions reach a final provider value of 37, but four consumer-first executions retain the initial observed value of zero. All eight constant-provider executions observe 37. This result demonstrates early scalar observation in the tested toolchain/profile combinations. Merely checking final provider state would miss the four earlier observations. The dynamic and constant variants use different initializers, and the file sizes are total host executable bytes, not isolated initialization cost or target savings.

## 4. Acceptance objectives

- Separate zero-initialized storage, constant initialization, dynamic constructor completion and actual subsystem readiness. Establish explicit evidence before dependent operations; do not infer valid sensor observations from zeroed state.
- Inventory actual nonlocal and function-local initialization dependencies, SDK scheduling/context eligibility, linker input ordering, archive extraction and final init-array retention. A successful build does not prove an appropriate application startup order.
- Require explicit, independently verified hardware and service readiness where needed. constinit can constrain the selected variable initialization, but does not initialize a physical resource or authorize output.
- Test failure and reset paths separately from nominal C++ initialization. No production constructor, static initialization policy, linker ordering or configuration selected.

[Measured receipt](R030-evidence.json) records actual hashes and stdout. No target build or execution, new OEM decompilation, physical test, firmware, deployment, standards/certification survey or P0 closure. Independent Clean-Room Firmware mandatory.
