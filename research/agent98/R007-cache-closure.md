# THERMION — Agent 98 R007 | RV32IMC compiler-generated dependencies and cache-off closure

> **Evidence correction (R018, 2026-12-24):** The original local Clang execution claim lacked verified execution provenance at reporting time. The exact published source has now actually been compiled in two profiles with the recorded Clang 17 toolchain and flags; both object SHA256 values and sizes match, as do all twenty function-size observations and both complete numerical profiles. See [verified rerun receipt](R007-clang-verification.json), authoritative for local execution provenance. Historical values remain for audit. R011's separate official GCC evidence is unaffected; its Clang comparison values are now independently corroborated. No retroactive claim that the original execution occurred.


**Date:** 2026-12-24  
**Baseline:** [cf52b7305d3b5ae1b320b30adc74b8f2ea1f52b1](https://github.com/decopa-eng/THERMION/tree/cf52b7305d3b5ae1b320b30adc74b8f2ea1f52b1)  
**SDK reference:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED SDK CONTRACT REVIEW / TWO REAL RV32IMC RELOCATABLE OBJECTS / FINAL ESP LINK AND RUNTIME OPEN

## 1. Incremental scope

Agent 00 Stage 44 and Agent 02 AC03 already identify the cache-off closure concern in reference firmware; R006 addresses host link roots and optimization. R007 does not repeat OEM disassembly. It examines a narrower independent question: which hidden compiler-generated dependencies can arise in C++23 code even with exceptions and RTTI disabled, and why an input code-section annotation alone cannot prove a critical path is cache-independent.

No reference project implementation was consulted or imported for the original probe. No standards or certification survey. The official SDK manifest identifies the recommended riscv32-esp-elf package as esp-15.2.0_20251204; the Linux x86_64 archive is listed as 393927372 bytes with SHA256 ace5aae6afe98f754947be043d40173e2e22ace57754b11a394b7238eefa01cf. This package was not downloaded or executed in R007. The local environment instead has Clang 17.0.0 with a functioning generic RV32IMC backend. This is a useful intermediate static evidence tier, not the required official toolchain.

## 2. Exact public SDK contracts

- [docs/en/api-reference/system/intr_alloc.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/intr_alloc.rst) — blob `e734e2a0446eb1b8b921f86cc2459d0e0dca74c9`, selected lines/section 102–138.
- [docs/en/api-guides/cplusplus.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/cplusplus.rst) — blob `435246da61d1fde262d3f3bdb31108eecb4db0df`, selected lines/section 60–94,203.
- [components/soc/esp32c3/include/soc/soc_caps.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/soc/esp32c3/include/soc/soc_caps.h) — blob `95f472f90e692a1e1d8e55db3533e3c87f1f09f9`, selected lines/section 136–142.
- [docs/en/api-reference/peripherals/spi_flash/spi_flash_concurrency.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/peripherals/spi_flash/spi_flash_concurrency.rst) — blob `245d326357de3bcd24fbe1a19b78d1aa4aa95f89`, selected lines/section 64–107.
- [components/esp_common/include/esp_attr.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_common/include/esp_attr.h) — blob `5c799e533d9ecd258826331e6f9a3c3c115976f7`, selected lines/section 23–30.
- [docs/en/api-guides/thread-local-storage.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/thread-local-storage.rst) — blob `8065199430f980fbc19f88c79a774c364049605a`, selected lines/section C11 Standard section.
- [tools/tools.json](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/tools.json) — blob `cb3c9af548a60af831b01b6032d7e3e87b5e97bc`, selected lines/section riscv32-esp-elf recommended entry.

| ID | Evidence and interpretation |
|---|---|
| C01 | ESP32-C3 selected SoC header reports one CPU core and shared instruction/data cache. Single-core scheduling does not remove interrupt interleaving or establish C++ atomic operations as lock-free. |
| C02 | During applicable SPI flash operations, cache-off interrupt paths require accessible code and data, including indirect calls and read-only data. SDK attributes mark input sections; final placement and closure must be independently verified. |
| C03 | The C++ guide explicitly warns that virtual tables reside in flash and that virtual calls should be avoided in IRAM-safe interrupt paths. Disabling RTTI does not remove virtual dispatch. |
| C04 | Exceptions and RTTI default off in the documented SDK configuration. Exception-path cost and emergency allocation are distinct from normal-path cost. No production policy changed. |
| C05 | SDK language TLS guide documents task-stack storage replicated across tasks for the described static thread-local mechanism, including tasks that do not use the variables. Exact C++ initialization/destruction and target TLS layout need separate evidence; do not infer full cost from the payload size alone. |
| C06 | The exact Espressif GCC package remains the target acceptance toolchain. The generic Clang experiment below neither replaces that package nor establishes Picolibc or runtime helper compatibility. |

## 3. Original RV32IMC static experiment

Local compiler: Clang 17.0.0, target riscv32-unknown-elf, -march=rv32imc, -mabi=ilp32, -std=gnu++23, -Os, -ffreestanding, -fno-exceptions, -fno-rtti, -ffunction-sections, -fdata-sections. Compile the same original [probe](R007-rv32-probe.cpp) twice, once with default thread-safe-static behavior and once with -fno-threadsafe-statics. Both compilations succeeded with two atomic-alignment warnings each. The objects are ELF32 little-endian RISC-V REL with RVC and soft-float ABI flags. Neither is a linked executable. The arbitrary constants, section name and functions are research fixtures, not firmware data or an ISR implementation.

Reproduce in a directory containing the original probe (generic compiler only):

```sh
clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -Os -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -c R007-rv32-probe.cpp -o default.o
clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -Os -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fno-threadsafe-statics -c R007-rv32-probe.cpp -o no_guard.o
readelf -hSWrs default.o
llvm-objdump -dr default.o
readelf -hSWrs no_guard.o
llvm-objdump -dr no_guard.o
```

The actual source was named probe.cpp; file-name-sensitive metadata can affect exact reproduction hashes. Raw local observed hashes and symbol/section receipts are preserved in JSON.

| Original function | Default symbol size (B) | No-thread-safe-static size (B) | Observed dependency |
|---|---:|---:|---|
| direct | 6 | 6 | Inline divu, no external helper relocation |
| wide_div | 18 | 18 | __udivdi3 |
| dynamic_local | 68 | 56 | seed; default also __cxa_guard_acquire/release |
| constant_local | 4 | 4 | Immediate constant in this example; no guard call |
| atomic32 | 22 | 22 | __atomic_fetch_add_4 |
| atomic64 | 24 | 24 | __atomic_fetch_add_8 |
| indirect | 6 | 6 | Vptr load, vtable entry load, indirect jump |
| instance | 10 | 10 | Static instance with vtable reference |
| lookup | 18 | 18 | Read-only table reference |
| tls | 14 | 14 | Thread-pointer-relative relocations |

| Object observation | Default | No-thread-safe-static |
|---|---:|---:|
| File bytes | 2920 | 2792 |
| .research_code bytes | 190 | 178 |
| .rela.research_code entries | 43 | 38 |
| Dynamic local guard object size | 8 | 1 |
| Named undefined symbols | 6 | 4 |

All 10 named functions present in both profiles (20 symbol-size observations). Relocations include relaxation records; these counts are not unique calls. The 128-byte difference in object length is not final firmware Flash savings. The 12-byte input code-section difference is local to this fixture; the removed guard calls change synchronization semantics, so these profiles are not behaviorally interchangeable for concurrent first use. **Do not disable thread-safe statics as a general optimization.** No thread-safe behavior was executed.

## 4. Static dependency witnesses

- **Wide arithmetic:** 32-bit unsigned division emitted divu; 64-bit unsigned division emitted a call relocation to __udivdi3. The helper implementation and placement are unknown until an exact final target link. The fixture assumes valid operands; it is not a checked arithmetic API.
- **First-use initialization:** dynamic local static produced guard calls plus an 8-byte guard object in the default profile. The alternate used a one-byte guard and no guard-runtime call; the explicit seed call remained. A constant-initialized value optimized to a literal in this particular case, not a universal guarantee of zero storage.
- **Atomic operations:** generic RV32IMC generated both 4-byte and 8-byte atomic helper calls. Clang warned that both exceed its selected target's maximum lock-free size (0 bytes). This is compiler-target-specific evidence, not proof about Espressif's GCC implementation, critical-section provider, ISR safety or memory-order correctness.
- **Virtual dispatch:** even with RTTI disabled, the 12-byte vtable resides in .rodata._ZTV7Derived, referencing a function in .text._ZNK7Derived4readEv. The instance has a vtable relocation; indirect performs two loads and an indirect jump. This is a concrete static witness of code/data dependencies outside the annotated input section, consistent with the public SDK warning.
- **Read-only lookup:** the 32-byte synthetic table resides in .rodata.cst32; lookup has two address relocations to _ZL5table. The function's input-section annotation does not relocate its referenced data automatically.
- **Thread-local storage:** the 4-byte .tbss payload uses R_RISCV_TPREL_HI20, R_RISCV_TPREL_ADD and R_RISCV_TPREL_LO12_I. Actual task-level replication, alignment, initialization and context rules remain target/runtime questions.

No object provider resolved the named external symbols. No target addresses, placement, transitive closure, memory access, performance or real-time guarantee follows from these relocatable objects.

## 5. Candidate independent acceptance evidence

| ID | Objective |
|---|---|
| A98-R007-01 | Inspect compiler-generated calls and relocations in exact official GNU C++23 target artifacts, then resolve providers in the final map and disassembly. |
| A98-R007-02 | Verify transitive code/data accessibility for any proposed cache-off execution path: direct calls, possible indirect targets, vtables, constant pools, literals, guards, helpers and referenced mutable state. Unresolved indirect targets remain unknown, not safe. |
| A98-R007-03 | Review static initialization timing and lifetime; separate constant initialization from dynamic first use and verify synchronization rather than removing it for size. |
| A98-R007-04 | Establish exact atomic widths, alignment, provider, ordering and context restrictions; no inference from single-core operation or a generic compiler warning alone. |
| A98-R007-05 | Account for per-task TLS replication, startup and teardown; measure actual stack/heap on the authorized target. |
| A98-R007-06 | Compare matched exact-toolchain profiles with actual final link, functional and cache-off evidence; no flag changes or physical safety acceptance based on this probe. |

## 6. Disposition

Seven pinned SDK source identities, two locally compiled real RISC-V relocatable objects, twenty named function-size observations and six candidate closure objectives recorded. See [machine-readable evidence](R007-evidence.json). This advances static target-ISA research beyond x86_64 host-only studies but does not meet the official Espressif GCC, Picolibc, SDK link, emulator or physical test gates. No OEM decompilation, source reuse, device operation, deployment or product configuration change. A98-001 excluded; Independent Clean-Room Firmware and all existing physical P0 gates preserved.
