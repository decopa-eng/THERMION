# Agent 98 — ESP32-C3 Compiler, Linker, Logging and C Library Firmware-Size Budget 28
Date: 2026-12-24 | Framework: ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pinned SDK guidance and Kconfig defaults verified; THERMION generated sdkconfig, linker map, target revision floor and per-feature size deltas remain open.

## 1. Executive findings
1. ESP-IDF v6.1.1 compiler optimization defaults to Debug (`-Og`), not size optimization. The documented release-oriented candidate is `CONFIG_COMPILER_OPTIMIZATION_SIZE` (`-Os` with GCC, `-Oz` with Clang); Performance is `-O2`. The Kconfig explicitly says size mode can produce smaller and faster code in its general description, while `-O2` can produce larger but faster code. THERMION must compare actual ELF/map and runtime timing rather than assume -Os always wins.
2. `CONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL` defaults to Enabled. Silent assertions retain failure/abort behavior but remove per-assert message/source-name strings; this is a lower-risk size candidate than disabling assertions entirely. Full disable adds `-DNDEBUG` and removes assertion execution, so it must not be treated as a harmless size cleanup.
3. C++ exceptions and RTTI both default off. Kconfig says exceptions add approximately 500 bytes of heap overhead when an exception is thrown for the first time; RTTI typically adds tens of kilobytes of binary. Do not enable either unless THERMION has an explicit consumer. If code requires them, the resulting build and fault paths need separate acceptance.
4. Stack protector defaults to None. Normal/Strong/Overall modes insert guard checks with increasing coverage and performance/stack cost; Overall protection has a large binary/CPU impact. Do not switch it off/on solely for size: threat model and stack-protection requirements govern. Avoid Overall unless specifically required and measured.
5. ESP-IDF uses Picolibc by default; Newlib is optional. The size guide says Picolibc printf-family functions can reduce binary size by up to 30 KB depending on the application. This is a library-level opportunity; do not switch to Newlib without a compatibility reason and measured map evidence.
6. ESP-IDF's general size guide documents that Picolibc can remain smaller than Newlib even with Newlib Nano formatting enabled: the 6.0 migration note gives a test comparison of 224,592 versus 239,888 bytes (about 6%). These are example results, not THERMION or C3 measured outcomes.
7. Log V1 is the default. Log V1 adds formatting/control characters to stored strings; Log V2 centralizes formatting and stores user format strings without those additions, which can reduce binary size and supports runtime formatting, but may use more stack and affect performance. Log V2 is not an unconditional RAM/CPU win.
8. Binary logging requires Log V2 and stores format strings in a NOLOAD section rather than the firmware image; ESP-IDF Kconfig documents approximately 10–35% reduction of logging-related flash use. The host monitor needs the matching ELF to reconstruct messages; logs can fall back to sending full strings if lookup fails. This affects field diagnostics and artifact retention, not only size.
9. `CONFIG_LOG_DEFAULT_LEVEL` defaults to Info and `CONFIG_LOG_MAXIMUM_LEVEL` defaults equal to it. Anything above the maximum is excluded at compile time. Lowering the compiled maximum removes log strings and call code; retaining a higher maximum allows runtime diagnostics but keeps those strings/code in flash.
10. Disabling dynamic log level control and using `LOG_TAG_LEVEL_IMPL_NONE` is explicitly documented to save approximately 260 bytes IRAM, 264 bytes DRAM and 1 KB flash versus the default, while speeding up logging. It removes runtime per-tag level changes; this is a bounded, concrete candidate only if THERMION does not require dynamic log control.
11. `CONFIG_LOG_API_CONSTRAINED_ENV_SAFE` can cost approximately 1.2 KB IRAM on chips without ROM vprintf support. Disabling it is only correct if all constrained-context logs use safe ROM/DRAM logging APIs and no ordinary ESP_LOGx call can execute with cache disabled/inside ISR. Do not trade cache-disabled crash safety for IRAM based on size alone.
12. `CONFIG_ESP_ERR_TO_NAME_LOOKUP` defaults enabled. Disabling it removes the error-code name lookup table and saves binary size, but logs integer error codes instead of meaningful names. This is a diagnostics-versus-flash trade, not an error-handling behavior change.
13. The ESP-IDF size guide identifies an ESP32-C3-specific optimization: raising `CONFIG_ESP32C3_REV_MIN` to revision 3 can reduce binary size, particularly when using Wi-Fi, because some functionality moved to ROM. This is valid only if every shipped unit is guaranteed to meet that minimum revision; setting it above the oldest physical unit can break compatibility.
14. ESP-IDF already compiles function/data into separate sections and uses linker garbage collection (`-ffunction-sections`, `-fdata-sections`, `--gc-sections`). Unreferenced functions/data are discarded; inspect the linker map before removing components or hand-editing libraries. Debug-only map/ELF sections are not part of the flashed app binary.
15. The correct optimization sequence is measure first (`idf.py size`, `size-components`, `size-files`, linker map), then change one Kconfig dimension, rebuild cleanly, compare flash/IRAM/DRAM/BSS, and run CPU/stack/diagnostic acceptance. Do not sum documented maximum savings because several options overlap the same log/libc strings or ROM-provided routines.

## 2. Compiler optimization baseline
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig (Compiler options)

| Option | v6.1.1 default | Effect |
|---|---|---|
| `COMPILER_OPTIMIZATION` | Debug (`-Og`) | Debug-oriented optimization |
| `COMPILER_OPTIMIZATION_SIZE` | Off unless selected | `-Os` with GCC / `-Oz` with Clang |
| `COMPILER_OPTIMIZATION_PERF` | Off unless selected | `-O2`, typically larger/faster |
| `COMPILER_OPTIMIZATION_NONE` | Off unless selected | `-O0` |

Candidate: compare `-Og` versus `-Os` first. Use a release-like clean build, identical toolchain/commit/sdkconfig except for the optimization option, identical component selection and identical test workload. Capture size and control-loop execution/jitter; compiler optimization can expose existing C/C++ undefined behavior.

## 3. Assertions, error checks and stack protection
Root Kconfig defaults assertion level to Enabled. Silent mode keeps abort-on-failure but omits a dedicated message and source-name string for each assert; disabled mode adds `-DNDEBUG`.

Recommended order:
1. Test Silent assertions on a separate candidate profile; retain assertion execution.
2. Keep explicit runtime input validation and safety checks regardless of assert mode.
3. Disable assertions only after proving that no required safety/error path depends on them.
4. Consider `COMPILER_OPTIMIZATION_CHECKS_SILENT` only after reviewing diagnostic needs; it removes messages from ESP_RETURN_ON_* and ESP_EXIT_ON_* macros.

Stack protector defaults to None. Normal, Strong and Overall coverage add guard checks and consume CPU/stack; Overall checks every function and is explicitly described as the greatest-overhead mode. Choose according to security requirements, not binary size alone.

## 4. C++ runtime feature budget
Root Kconfig defaults:
- `COMPILER_CXX_EXCEPTIONS=n`.
- `COMPILER_CXX_RTTI=n`.
- `COMPILER_STACK_CHECK_MODE_NONE=y`.

Documented impacts:
- First thrown C++ exception adds approximately 500 B heap overhead.
- RTTI typically increases binary size by tens of kB.
- Overall stack checking adds the most instrumentation and stack/performance impact.

THERMION review checklist: search for `throw`, `try/catch`, `dynamic_cast`, `typeid`, exception-enabled third-party libraries and virtual type introspection. Do not turn these features on globally for convenience. Prefer explicit error/result contracts where the codebase is designed to run without exceptions; do not silently change semantics for an existing API that expects exceptions.

## 5. Standard library selection: Picolibc vs Newlib
Official C guide: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/c.rst

- Picolibc is the ESP-IDF default.
- Newlib is selected with `CONFIG_LIBC_NEWLIB`.
- The binary-size guide says Picolibc printf-family functions can reduce binary size by up to 30 KB depending on the application.
- The ESP-IDF 6.0 migration guide reports an example where Picolibc app size is 224,592 B and Newlib with Nano formatting is 239,888 B (about 6% larger).

These are documented/example figures, not THERMION measurements. Picolibc/Newlib can differ in formatting features, POSIX behavior, stream semantics, reentrancy and compatibility. Keep Picolibc unless product dependencies require Newlib; test all `printf`/`scanf`, `snprintf`, float/64-bit formatting, FILE/VFS and C++ runtime usage after any libc change.

## 6. Logging architecture and its optimization envelope
Sources: ESP-IDF v6.1.1 `components/log/Kconfig`, `Kconfig.level`, `Kconfig.level_settings`, `Kconfig.format`.

### 6.1 Log V1 vs V2
- V1 defaults on and has minimal stack usage/simpler implementation, but formatting characters are added into stored format strings.
- V2 stores user format strings without added formatting, centralizes formatting in `esp_log()`, supports runtime format control and advanced modes, but can consume more stack and affect performance.
- Pick one only after task stack high-water and timing have been measured under worst-case log burst.

### 6.2 Compile-time level pruning
`LOG_DEFAULT_LEVEL` defaults to Info. `LOG_MAXIMUM_LEVEL` defaults equal to the default. Logs above the maximum are not included in the binary. For an embedded production profile, set the maximum to the highest level that must remain available in deployed diagnostics; setting it to Error/Warning can remove many debug strings and call paths.

Reducing bootloader log level separately affects boot time. Raising app maximum above the default preserves runtime diagnostics but retains the associated strings/code in flash. A low default with a bounded higher maximum can reduce startup output without removing diagnostic capability, but does not reduce flash as far as lowering the compiled maximum.

### 6.3 Dynamic tag-level control
`LOG_DYNAMIC_LEVEL_CONTROL` defaults enabled. The default tag implementation is Cache + Linked List. The size guide documents that disabling dynamic level control and using `LOG_TAG_LEVEL_IMPL_NONE` saves about 260 B IRAM, 264 B DRAM and 1 KB flash and speeds logging.

Candidate only when: no remote runtime log control, no per-module tag changes, and a fixed deployed diagnostic level is acceptable. If dynamic levels are required, keep the feature and tune default/max levels instead.

### 6.4 Binary logging
Binary log mode requires V2. The Kconfig says format arguments are stored in NOLOAD rather than the final firmware and documents an approximate 10–35% reduction in flash use for log messages. The host monitor needs the exact ELF to resolve format-string addresses.

Operational costs:
- retain the matching ELF and build ID for every deployed firmware image;
- verify log decoding across upgrades and mixed fleet versions;
- include fallback strings and unknown-format behavior in tests;
- do not compare binary-log runtime CPU against text logging without measuring formatting/transport cost;
- preserve enough logs to diagnose thermal faults and field failures.

### 6.5 Constrained-context logging
`LOG_API_CONSTRAINED_ENV_SAFE` may use about 1.2 KB IRAM on chips without ROM vprintf support. Disabling it saves IRAM only where the product can guarantee correct API usage. Logs that must work during cache-disabled or ISR contexts should use safe DRAM/ROM logging APIs such as `ESP_DRAM_LOGx`; ordinary flash-resident vprintf paths may crash when cache is disabled.

## 7. Error-name lookup table
`CONFIG_ESP_ERR_TO_NAME_LOOKUP` defaults enabled. Disabling removes the table used by `esp_err_to_name()`/`esp_err_to_name_r()` and causes error logs to show numeric values instead of meaningful names.

Candidate: disable only if production diagnostics are designed to retain numeric error codes and the host-side decoder/documentation maps them reliably. Do not remove if field support depends on readable error-name strings.

## 8. ESP32-C3 silicon revision floor
ESP-IDF v6.1.1 size guide explicitly identifies a C3-specific ROM optimization: increasing `CONFIG_ESP32C3_REV_MIN`, especially to revision 3 when Wi-Fi is used, can reduce binary size because some functionality moved to ROM.

Hard gate:
- inventory the minimum silicon revision across every production module/board lot;
- ensure factory stock, repair stock and field replacements meet the selected floor;
- test the binary on the oldest supported revision and all relevant ROM/bootloader combinations;
- do not raise the floor based on one engineering sample or assume C3 modules all share the same revision;
- if fleet revision is mixed, preserve the lowest supported minimum or provide explicitly separated firmware variants.

This is a compatibility contract, not a free software optimization. No revision floor change is proposed in this research pass.

## 9. Linker and measurement method
ESP-IDF compiles functions and static data into separate sections and uses `--gc-sections`. The map file shows object inclusion, references, discarded sections and final symbol placement.

Required artifacts for every A/B build:
- `idf.py size`, `idf.py size-components`, `idf.py size-files` output;
- application ELF and linker map;
- binary byte count separately from ELF debug sections;
- `text`, `rodata`, `data`, `bss`, IRAM and DRAM totals;
- partition image fit and OTA slot headroom;
- compiler, IDF commit, sdkconfig hash and component manifest;
- task stack high-water, CPU timing and thermal-loop p50/p95/p99/max under identical workload.

Do not add up option help-text savings: Picolibc, log pruning, binary logging, assertion strings and linker GC may overlap. Attribute deltas from isolated builds and inspect changed symbols/sections.

## 10. Ranked optimization experiments
| ID | Candidate | Expected lever | Acceptance / guardrail |
|---|---|---|---|
| SIZE-28-01 | `-Og` vs `-Os` | Code/rodata and execution | Smaller image or overall benefit; control CPU/jitter not regressed |
| SIZE-28-02 | Assertions Enabled vs Silent | Remove assertion strings | Assertions still abort; explicit safety checks remain |
| SIZE-28-03 | Log V1 vs V2 | Format-string and logging implementation | Flash improvement; stack/CPU verified |
| SIZE-28-04 | Text vs binary logging | Remove format strings from flash | Exact ELF retained; host decode reliable; fault diagnostics adequate |
| SIZE-28-05 | Dynamic log/tag control off | ~260 B IRAM, ~264 B DRAM, ~1 KB flash documented | Runtime per-tag level changes not required |
| SIZE-28-06 | Log maximum level pruning | Remove unused log strings/code | Field-debug requirements remain satisfied |
| SIZE-28-07 | Error-name lookup off | Remove lookup table | Numeric error mapping is adequate |
| SIZE-28-08 | Picolibc compatibility audit | Preserve smaller default C library | All required libc/VFS/format tests pass |
| SIZE-28-09 | C3 revision-3 floor | Reuse functionality in ROM | All supported physical units are revision 3+ |
| SIZE-28-10 | C++ exception/RTTI audit | Avoid unneeded runtime features | Features remain off unless code requires them |

## 11. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 compiler Kconfig, log Kconfig, C support guide and binary-size guide only.
- No vendor binary, proprietary firmware, private source or credentials copied.
- No production optimization, log, assertion, libc or silicon-revision setting changed.
- All numeric size/RAM values are documented SDK estimates/examples, not THERMION measurements.
- Actual sdkconfig, ELF/map, product revision inventory, logging use and build A/B remain open.
- Safety checks, certificate verification, hardware cutoff and diagnostic evidence must not be removed to chase size.

## 12. References
1. Compiler and C++ Kconfig: https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig
2. Binary-size optimization guide: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst
3. C library selection: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/c.rst
4. Log configuration: https://github.com/espressif/esp-idf/blob/v6.1.1/components/log/Kconfig
5. Log levels: https://github.com/espressif/esp-idf/blob/v6.1.1/components/log/Kconfig.level
6. Dynamic/tag logging: https://github.com/espressif/esp-idf/blob/v6.1.1/components/log/Kconfig.level_settings
7. Log formats and timestamp: https://github.com/espressif/esp-idf/blob/v6.1.1/components/log/Kconfig.format
8. Error-name lookup: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_common/Kconfig
9. C3 SoC capability header: https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 13. Conclusion
The highest-confidence C3 firmware-size work is to measure the existing `-Og` baseline, test `-Os`, preserve Picolibc, prune only unneeded logs/features, and validate the silicon revision floor before using C3 revision-3 ROM reductions. Silent assertions, fixed log levels, Log V2/binary logs and disabling dynamic tag control are distinct candidates with different diagnostic, stack, IRAM and CPU costs. No savings should be claimed until isolated builds and clean runtime tests prove them.