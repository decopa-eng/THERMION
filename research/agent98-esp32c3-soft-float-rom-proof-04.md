# Agent 98 — ESP32-C3 Software-Float ROM Attribution and Optimization Boundary 04
Date: 2026-12-24
Pinned target framework: ESP-IDF v6.1.1
Target SoC: ESP32-C3
Research lane: independent reverse-engineering evidence reconciliation and public SDK/ROM contract
Status: exact symbol/capability attribution verified; performance and numerical behavior require isolated target experiments

## 1. Key result

This pass resolves an important optimization branch from Agent 98 Deep Dive 03:

1. ESP32-C3 is RV32IMC. Its architectural MISA reports F=0 and D=0; there is no hardware single- or double-precision floating-point instruction extension.
2. ESP-IDF v6.1.1 ESP32-C3 ROM capability header defines ESP_ROM_HAS_SW_FLOAT=1, but does not define ESP_ROM_HAS_RVFPLIB.
3. The same release's ESP32-C3 ROM capability Kconfig file defines ESP_ROM_HAS_SW_FLOAT and no ESP_ROM_HAS_RVFPLIB.
4. ESP-IDF generic Kconfig exposes CONFIG_COMPILER_FLOAT_LIB_FROM_RVFPLIB only when ESP_ROM_HAS_RVFPLIB is true. Thus the fast-library choice is unavailable for ESP32-C3 in this pinned release; a generic option listing is not proof of C3 support.
5. The exact v6.1.1 ESP32-C3 ROM libgcc linker file resolves three Stage 54 helper targets:
   - 0x40000770 -> __addsf3 (single-precision addition)
   - 0x400007bc -> __divsf3 (single-precision division)
   - 0x40000824 -> __gtsf2 (single-precision greater-than comparison)
6. These exact symbol matches corroborate selected Stage 54 calls to ROM-resident software floating-point support. They are not hardware-FPU instructions and are not a CPU-cycle measurement.

Practical conclusion: do not treat the generic RVfplib menu option as an available C3 optimization. Establish the exact target runtime and ABI before considering any alternative FP implementation.

## 2. Exact ESP-IDF v6.1.1 target evidence

### 2.1 ESP32-C3 ISA: hardware float is absent

ESP-IDF v6.1.1 identifies ESP32-C3 as a 32-bit RV32IMC single-core processor:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/about.html

The ESP32-C3 Technical Reference Manual MISA register reports:
- MXL=1: RV32.
- I=1: base integer ISA.
- M=1: integer multiply/divide extension.
- C=1: compressed instruction extension.
- F=0: no single-precision floating-point extension.
- D=0: no double-precision floating-point extension.
- A=0: no atomic extension.

Official TRM:
https://documentation.espressif.com/esp32-c3_technical_reference_manual_en.pdf

A ROM __addsf3 symbol is a compiler-runtime ABI helper; it does not imply a hardware F instruction.

### 2.2 Target capability: software float yes, RVfplib no

Pinned ESP-IDF v6.1.1 source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/esp_rom_caps.h

The header defines ESP_ROM_HAS_SW_FLOAT (1), documenting ROM libgcc software floating-point emulation functions. It does not define ESP_ROM_HAS_RVFPLIB.

The corresponding generated Kconfig capability source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/Kconfig.soc_caps.in

It defines ESP_ROM_HAS_SW_FLOAT and has no ESP_ROM_HAS_RVFPLIB declaration.

### 2.3 Why the generic RVfplib option is not selectable on C3

Pinned ESP-IDF v6.1.1 generic Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig

The compiler float-library choice says:
- libgcc is the fully IEEE-754-oriented RISC-V soft-float path described by ESP-IDF.
- librvfp is an alternative fast implementation.
- CONFIG_COMPILER_FLOAT_LIB_FROM_RVFPLIB depends on ESP_ROM_HAS_RVFPLIB.
- The default chooses RVfplib only if ESP_ROM_HAS_RVFPLIB is available; otherwise it defaults to GCC libgcc.

Because the C3 target capability is absent, RVfplib is not an admissible C3 Kconfig selection under ESP-IDF v6.1.1. Do not force an unavailable option or bypass the dependency with manual linker flags.

## 3. Exact ROM symbol attribution

Pinned linker interface:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld

| ROM address | Symbol | ABI operation | Stage 54 linkage status |
|---|---|---|---|
| 0x40000770 | __addsf3 | single-precision addition | Exact target confirmed in Stage 54 sum helper |
| 0x400007bc | __divsf3 | single-precision division | Exact target confirmed in Stage 54 rolling-mean divide |
| 0x40000824 | __gtsf2 | single-precision greater-than comparison | Exact target confirmed in Stage 54 lookup comparison |
| 0x40000854 | __mulsf3 | single-precision multiplication | ROM symbol mapping verified; exact Stage 54 callsite not separately asserted here |
| 0x40000898 | __subsf3 | single-precision subtraction | ROM symbol mapping verified; exact Stage 54 callsite not separately asserted here |
| 0x400007e4 | __fixsfsi | float-to-signed-integer conversion | ROM symbol mapping verified; exact Stage 54 callsite not separately asserted here |
| 0x40000800 | __floatsisf | signed-integer-to-float conversion | ROM symbol mapping verified; exact Stage 54 callsite not separately asserted here |

The distinction in the last column is intentional. ROM symbol-to-address mapping is exact for all rows, but only the three Stage 54 target addresses already present in its structured evidence are claimed as callsite-correlated here. The remaining rows are ABI candidates, not newly discovered callsite edges.

### 3.1 Reconciliation with Stage 54

Stage 54 structured evidence records:
- rolling sum helper target 0x40000770;
- divide helper target 0x400007bc;
- lookup comparison helper target 0x40000824;
- derived upper count of 23 selected floating-helper calls per full two-channel populated-ring sample, 230 per ten samples, plus two post-loop float-to-integer conversions.

The v6.1.1 ROM linker file independently assigns those addresses to the symbols above. This strongly corroborates the selected static primary-image observations.

Limits:
- The 230 count remains a derived static upper count for the selected normal path.
- It is not 230 measured helper executions in a physical run.
- It is not 230 floating instructions; the helper calls implement software FP operations.
- It excludes calibration internals, locking, interrupts, scheduler effects and error paths.
- No helper execution time, average cycle cost, worst-case cycle cost or batch deadline impact has been measured.

## 4. RVfplib: IEEE-754 exceptions and provenance boundary

The upstream RVfplib project describes an optimized RISC-V software FP library and lists these IEEE-754 exceptions:
- no floating-point exception flags;
- no signaling NaN support; generated NaNs are quiet;
- only round-to-nearest, ties-to-even (RNE) rounding mode is provided.

Its performance and size-oriented RV32IM[C] variants are separate from variants that do not support subnormal values.

Upstream project:
https://github.com/pulp-platform/RVfplib

This report does not recommend transplanting RVfplib into the C3 target. The upstream behavior is recorded to prevent future generic-target research from assuming that faster soft-float means fully interchangeable IEEE behavior.

The upstream repository metadata identifies GPL-3.0 licensing and the repository is archived. Any independent dependency proposal would require separate license, compatibility, maintenance, provenance and product review. No RVfplib source is copied or proposed for THERMION.

## 5. Updated optimization decision tree

| Candidate | ESP32-C3 / ESP-IDF v6.1.1 status | Decision |
|---|---|---|
| Hardware FPU instructions | MISA F=0, D=0 | Not available |
| ROM libgcc soft-float | ESP_ROM_HAS_SW_FLOAT=1; exact ROM helper symbols present | Baseline ABI; profile it |
| ESP-IDF RVfplib selection | Requires ESP_ROM_HAS_RVFPLIB, absent on C3 | Not selectable for this target |
| Fixed-point thermal arithmetic | Independent implementation path | Candidate only after reference-oracle, calibration and safety tests |
| Manually linking an external soft-FP library | Not the SDK-supported C3 Kconfig path; licensing/ABI/runtime concerns | Do not bypass target contract |
| Algorithm simplification to remove selected FP operations | Could remove helper calls in selected paths | Requires mathematical equivalence, bounded error and response validation |

## 6. Reproducible experiment plan

### FP-ROM-01: helper-call baseline

For a later authorized independent target build:
- Capture final ELF, map and disassembly.
- Confirm unresolved/linked ABI symbols and ROM linker aliases.
- Record exact ESP-IDF toolchain version, compiler triple, target ISA and float ABI from verbose compile/link commands.
- Create tiny standalone microbenchmarks for add, subtract, multiply, divide, compare and conversion, with inputs that cannot be compile-time folded.
- Measure on a verified ESP32-C3 target using a short active-region cycle counter and a separate elapsed-time clock.
- Measure empty-loop/counter overhead and repeat over normal, zero, signed-zero, subnormal, infinity, quiet-NaN and boundary input classes.
- Keep high-volume tracing outside the timing window.
- Store sample count, median, p95, p99, max, CPU frequency state and exact binary/toolchain hash.
- Do not represent microbenchmarks as full application batch WCET.

### FP-SEM-02: compiler/runtime semantic equivalence

Use the compiler's exact selected float runtime as the reference for any optimized alternative. Test:
- normal finite positive and negative values;
- positive and negative zero;
- smallest/largest normal and subnormal values;
- infinities and quiet/signaling NaN payload inputs where representable;
- halfway rounding cases;
- overflow/underflow, cancellation and division by zero;
- conversion at integer bounds and out-of-range values.

Record bitwise results and status/exception behavior. If an alternative deliberately weakens IEEE behavior, constrain its domain and prove excluded inputs cannot reach thermal computation or diagnostics. Do not silently replace IEEE semantics globally.

### FP-FIXED-03: fixed-point reference model

Only after the above:
- define units, scale, signed ranges, intermediate widths and rounding;
- quantify lookup, interpolation and accumulation errors;
- compare all threshold transitions with a high-precision independent oracle;
- run sensor fault/stale/partial-batch tests;
- prove overflow is detected or safely saturated;
- compare end-to-end timing and code size on identical board/configuration;
- retain full diagnostics and independent physical protection.

## 7. Provenance, clean-room and safety boundary

- New target claims rely on official ESP-IDF v6.1.1 source files, public ESP32-C3 TRM, official target documentation and public upstream RVfplib metadata.
- The three callsite-to-symbol matches are a cross-check of existing Stage 54 evidence, not publication of reference firmware bytes, disassembly listings or implementation code.
- No OEM helper implementation, third-party RVfplib source, vendor table or binary is copied into THERMION.
- No CPU percentage, measured cycle saving, flash saving or measured thermal timing is claimed.
- Independent clean-room staffing/review attestation remains open.
- Physical sensor mapping, calibration, independent cutoff and applicable P0 safety gates remain open.

## 8. Conclusion

The C3 software-float path is now accurately bounded: hardware FPU is absent; ROM libgcc soft-float is present; three high-value Stage 54 helper targets are exactly symbol-attributed; and the generic ESP-IDF RVfplib option is unavailable because the required ROM capability is absent.

The next productive action is a matched target microbenchmark of the exact compiler-selected ROM helpers followed by narrowly scoped fixed-point experiments against a high-precision reference oracle. Do not spend time trying to enable unsupported C3 RVfplib through Kconfig.
