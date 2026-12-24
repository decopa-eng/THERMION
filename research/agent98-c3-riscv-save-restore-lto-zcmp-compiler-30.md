# Agent 98 — ESP32-C3 RISC-V Save/Restore Calls, LTO Availability and Zcmp Gate 30
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core RISC-V)
Status: exact pinned-tag Kconfig/docs/SoC capability contracts verified; generated compiler command lines, ELF/map and benchmark results remain open.

## 1. Executive findings
1. ESP-IDF v6.1.1 exposes `CONFIG_COMPILER_SAVE_RESTORE_LIBCALLS`, gated on `IDF_TARGET_ARCH_RISCV`. It adds `-msave-restore` to C/C++ compilation. The Kconfig explains that register save/restore sequences in function prologues/epilogues are replaced by library calls, reducing overall code size at the expense of slightly reduced performance.
2. This option is directly relevant to ESP32-C3 because C3 is an ESP-IDF RISC-V target. It is not enabled by an explicit default in the pinned Kconfig entry, so the Kconfig boolean default is off. Treat it as a candidate A/B profile, not a current optimization already present in the firmware.
3. The ESP-IDF v6.1.1 root Kconfig contains no `CONFIG_COMPILER_LTO_*` options, the pinned v6.1.1 size guide contains no LTO instructions, and `tools/cmake/lto.cmake` is absent at that tag. Search results from newer ESP-IDF revisions do show LTO options, but those later-branch facts must not be backported into a v6.1.1 project. For this pinned SDK baseline, do not claim that the normal v6.1.1 build has project-level LTO support.
4. Newer ESP-IDF build-system documentation explicitly warns that LTO can increase task stack use because cross-translation-unit inlining can merge several small stack frames into fewer larger frames; it also complicates debugging and is incompatible with components using custom linker fragments because LTO merges/renames object files. These are valuable future migration constraints, not v6.1.1 feature availability.
5. `CONFIG_COMPILER_ENABLE_RISCV_ZCMP` exists in v6.1.1 Kconfig but depends on `SOC_CPU_ZCMP_WORKAROUND`. The inspected ESP32-C3 SoC capability header does not define that capability or any ZCMP gate. Therefore the option is not enabled/available for the inspected C3 target configuration; do not confuse standard RISC-V compressed instructions already supported by the core with the separate Zcmp prologue/epilogue extension.
6. The `-msave-restore` and Zcmp mechanisms are not interchangeable. Save/restore uses library calls to reduce repeated inline prologue/epilogue code; Zcmp uses special compressed push/pop instructions and has silicon/workaround gating. Only the former is exposed as a relevant candidate by the C3 v6.1.1 configuration.
7. The official size guide cautions that `-Os` or even `-O2` may change binary size, and higher optimization can expose C/C++ undefined behavior. Compiler-level size experiments must be accompanied by correctness, timing and stack validation.
8. A smaller image does not prove lower CPU time, lower RAM or improved thermal-loop jitter. The `-msave-restore` documentation explicitly trades code size for slightly reduced performance; compare instruction fetch/call overhead and worst-case execution rather than optimizing bytes alone.
9. The right experiment is a clean pair: same source/toolchain/sdkconfig except `CONFIG_COMPILER_SAVE_RESTORE_LIBCALLS`; capture final app BIN/ELF/map, text/rodata/IRAM/DRAM, libgcc/runtime helper pulls, stack high-water and cycle-count timing for representative shallow/deep call paths.
10. Do not write an LTO optimization claim into the v6.1.1 baseline. If the SDK is later upgraded to a revision with LTO, re-open the new tag's Kconfig/build scripts, component opt-outs, custom linker fragments and task stack high-water requirements before enabling it.

## 2. Exact v6.1.1 Kconfig contract
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig

The pinned `COMPILER_SAVE_RESTORE_LIBCALLS` entry states:
- Boolean option named `Enable -msave-restore flag to reduce code size`.
- Depends on `IDF_TARGET_ARCH_RISCV`.
- Adds `-msave-restore` to C/C++ compiler flags.
- Replaces inlined register save/restore prologues/epilogues with library calls.
- Reduces overall code size at the expense of slightly reduced performance.
- Can be enabled for RISC-V targets only.

The entry has no explicit `default y`; under Kconfig boolean semantics its default is `n`. This is the expected baseline until a project's generated sdkconfig proves otherwise.

## 3. ESP32-C3 applicability
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

The ESP32-C3 SoC capabilities identify a single CPU core (`SOC_CPU_CORES_NUM=1`) and the target is built under ESP-IDF's RISC-V architecture condition, so `COMPILER_SAVE_RESTORE_LIBCALLS` is a valid target-specific experiment.

Do not infer that enabling it automatically saves a fixed number of bytes. Savings depend on function count, call graph, register pressure, compiler version, library helper implementation and linker garbage collection. A binary may gain/lose bytes in different components.

## 4. Distinguish save/restore from Zcmp
`CONFIG_COMPILER_ENABLE_RISCV_ZCMP` appears in v6.1.1 root Kconfig but depends on `SOC_CPU_ZCMP_WORKAROUND`. The inspected C3 `soc_caps.h` has no `SOC_CPU_ZCMP_WORKAROUND` definition. Thus the Kconfig option is not a usable C3 optimization knob under the pinned target capability set.

Do not enable Zcmp by forcing a Kconfig symbol or adding `-march` flags manually. The Kconfig help itself points to CPU hardware issues on selected chips and requires a specific SoC workaround gate. A forced compiler ISA option could emit unsupported instructions or bypass a hardware erratum guard.

Standard RISC-V compressed instruction support (for example the C extension represented by the toolchain's `-march`) is a separate ISA property from Zcmp. The fact that C3 supports compressed instructions does not make Zcmp push/pop available.

## 5. LTO: version-scoped finding
Exact v6.1.1 checks:
- Root `Kconfig` contains no `COMPILER_LTO`, `-flto` or link-time-optimization entries.
- `docs/en/api-guides/performance/size.rst` at v6.1.1 documents `-Os`, `-O2`, save/restore calls and other size methods, but no LTO workflow.
- `tools/cmake/lto.cmake` is not present at the v6.1.1 tag.

Newer ESP-IDF revisions have added `CONFIG_COMPILER_LTO_LINKTIME` and `CONFIG_COMPILER_LTO_COMPILETIME` workflows. Newer docs state that LTO may increase task stack use, complicate debugging and must not be enabled for components with custom linker fragments. This newer behavior is deliberately excluded from the v6.1.1 findings and must be revisited only if THERMION upgrades to a tag that contains those settings.

## 6. Optimization and acceptance matrix
| ID | Build | Expected lever | Required measurements |
|---|---|---|---|
| RISCV-SR-01 | Baseline v6.1.1; save/restore off | Current compiler prologue/epilogue sequences | ELF/BIN, linker map, stack high-water, cycles |
| RISCV-SR-02 | `CONFIG_COMPILER_SAVE_RESTORE_LIBCALLS=y` | Smaller repeated save/restore code via helper calls | Binary delta, helper pulls, flash fetch/call overhead, CPU cycles |
| RISCV-SR-03 | Same option with `-Os` | Combined size profile | Isolated delta vs `-Os` alone; no assumed additive saving |
| RISCV-SR-04 | Representative leaf/shallow/deep functions | Identify call-depth sensitivity | Per-function code size and worst-case cycles |
| RISCV-SR-05 | C++ call chains and exception-free code | Verify prologue/epilogue impact in C++ | Stack watermark and control-loop max execution |
| LTO-FUTURE-01 | Only after upgrading SDK to a tag with explicit LTO support | Cross-TU inlining/dead-code elimination | Linker fragment opt-outs, stack growth, debug/symbolication and map placement |
| ZCMP-NOT-APPLICABLE-01 | C3 v6.1.1 | No forced Zcmp | Keep unavailable; no generated Zcmp instructions |

Acceptance:
- Use identical source, compiler, dependencies and sdkconfig except the one candidate option.
- Build from clean state to prevent stale object files.
- Capture `idf.py size`, `size-components`, `size-files`, ELF, BIN and linker map.
- Disassemble selected call paths to confirm save/restore helpers are emitted and inspect helper implementation location.
- Measure cycle counter / GPIO timing with interrupts and cache state representative of production.
- Check every critical task's stack high-water and guard margin under peak nested call paths.
- Run full functional, OTA, Wi-Fi and thermal-control regression tests.

## 7. Measurement pitfalls
- Linker garbage collection may discard unused helper symbols; count only live linked sections.
- Helper calls may increase execution time even when total code shrinks.
- A smaller flash image can alter I-cache behavior and instruction-fetch pattern; measure on hardware.
- Do not count debug-only ELF sections as flashed application bytes.
- Do not compare different compiler/IDF versions or different `-Os` settings in the same A/B and attribute the difference to save/restore.
- Do not use task-tracking/heap-tracing diagnostic builds for final CPU/stack acceptance.

## 8. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 Kconfig, size guide and ESP32-C3 SoC capability header.
- No vendor binary, proprietary source, private firmware or credentials copied.
- No compiler flags, SDK version, Zcmp option or production configuration changed.
- No THERMION byte/cycle/stack improvement claimed.
- Generated compile commands, exact toolchain, ELF/map and runtime cycle measurements remain open.
- Independent clean-room review and applicable thermal P0 safety gates remain open.

## 9. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
4. Newer-branch LTO example (not v6.1.1 behavior): https://github.com/espressif/esp-idf/blob/master/Kconfig
5. Newer-branch linker-fragment exclusion implementation (not v6.1.1 behavior): https://github.com/espressif/esp-idf/blob/master/tools/cmake/lto.cmake

## 10. Conclusion
For the pinned ESP-IDF v6.1.1 C3 baseline, the actionable RISC-V compiler experiment is `-msave-restore`: it can shrink repeated register save/restore sequences but explicitly trades some performance for size. LTO is not present as a documented v6.1.1 build option, and Zcmp is gated out by the inspected C3 capability definitions. Keep the baseline honest, test save/restore in isolation, and require stack/cycle/functional evidence before adoption.