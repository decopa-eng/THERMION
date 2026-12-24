# Agent 98 — ESP32-C3 Silicon Revision, Release Build Profile and LTO Admission 06
Date: 2026-12-24
Target: ESP32-C3 / ESP-IDF v6.1.1
Scope: flash-size optimization, C++ toolchain compatibility, reproducible/release profile
Status: public build-contract analysis complete; board revision and candidate binary measurements remain OPEN

## 1. Executive findings

This pass resolves three important build-policy boundaries:

1. ESP-IDF v6.1.1 documents a potential ESP32-C3 binary-size reduction when CONFIG_ESP32C3_REV_MIN is raised to match supported hardware. It is particularly relevant to Wi-Fi on minimum revision 3, because some functionality moved into ROM. This is not a generic code optimization: it changes the minimum silicon revision supported by the image. It must not be enabled until the actual module/board BOM, lot variation, revision distribution and replacement policy are verified.
2. ESP-IDF v6.1.1 documents Secure Boot v2 availability on ESP32-C3 from chip revision v0.3 (ECO3) onward. Therefore, setting an ECO3 minimum may be a product security/compatibility boundary as well as a size optimization. It must be treated as an explicit security architecture decision, never as a blind Kconfig size tweak.
3. APP_BUILD_MINIMIZE_BINARY_CHANGES is a development/reflash-efficiency option, not a production size optimization. It intentionally disables constant merging for GCC, groups mutable/immutable libraries, and adds 2/4/8 KB padding. Espressif warns it can increase image size and flash use and is not recommended for production builds.

A further build-contract correction: ESP-IDF's current v6.1.1 C++ compiler test fixture contains a static assertion for __cplusplus == 202400L and identifies gnu++26 as the latest available mode in that GCC toolchain. This is framework build-test evidence, not proof that THERMION should compile as C++26. The project requirement remains GNU C++23 and must be asserted explicitly in compile commands/build tests rather than inheriting an unverified compiler default.

## 2. ESP32-C3 silicon revision and ROM code-size decision

### 2.1 Official size-guide contract

Pinned ESP-IDF v6.1.1 ESP32-C3 size guide:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html

The ESP32-C3-specific optimization states that when the application only needs to support certain chip revisions, increasing CONFIG_ESP32C3_REV_MIN to match can reduce binary size. It specifically notes a substantial effect at minimum revision 3 when using Wi-Fi because some functionality has moved to ROM.

This is a conditional opportunity, not a guaranteed fixed byte saving. Its result depends on actual target revision, selected ROM link scripts, configuration, enabled components and final linker output.

### 2.2 Actual v6.1.1 ROM linker-selection path

Pinned ESP-IDF source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/CMakeLists.txt

The target-specific ESP32-C3 ROM linker selection tests CONFIG_ESP32C3_REV_MIN_FULL:
- When minimum revision is >= 3, the build selects the ECO3 ROM linker script.
- When minimum revision is >= 101 (ECO7), it selects the ECO7 ROM linker script.

This shows that the revision setting selects which ROM symbol/linker contract is used. It is not merely a metadata string and cannot be raised without proving actual silicon compatibility.

### 2.3 Secure Boot v2 dependency

Pinned ESP-IDF v6.1.1 security documentation:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/security/secure-boot-v2.html

The release documentation states that Secure Boot v2 is available for ESP32-C3 from chip revision v0.3 (ECO3) onward. The documented Kconfig requires minimum revision >= v0.3 to expose the relevant Secure Boot v2 configuration.

Product implication:
- ECO3+ could permit both the ECO3 ROM linker path/size opportunity and Secure Boot v2.
- These are related by silicon revision but remain separate acceptance domains.
- The minimum revision must be set to the oldest physical revision the product actually intends to support, not the newest sample currently on the bench.
- A mixed-revision stock or future module replacement can invalidate an image built with an overly high minimum.
- Before adopting ECO3 as the minimum, inventory chip revision over all intended units and document a replacement/field-service policy. Verify with the actual module lot and manufacturing evidence.

### 2.4 Required revision evidence

Do not infer C3 ECO level from the board name, module family, Wi-Fi behavior or a one-off device. Collect:
- ESP32-C3 eFuse chip version/eco fields through supported read-only APIs or ROM/IDF chip revision reporting.
- Raw read-only chip revision report for each intended production module/lot.
- Module BOM and silicon revision guarantee from the supplier/manufacturer.
- A list of all supported replacement modules and known inventory.
- Build's CONFIG_ESP32C3_REV_MIN, selected ROM linker script, generated map and linked ROM symbol set.

Acceptance: the selected minimum revision is no higher than the lowest supported hardware revision, and every deployed/replacement unit is covered. If the fleet is not revision-homogeneous, retain a compatible lower minimum and forgo the revision-dependent size reduction.

No eFuse programming or irreversible action is part of this research.

## 3. Production versus development binary layout

### 3.1 APP_BUILD_MINIMIZE_BINARY_CHANGES is not a size optimization

Pinned ESP-IDF v6.1.1 top-level Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig

The option:
- classifies project component libraries as mutable and other libraries as immutable;
- places immutable input sections before mutable input sections to localize binary changes;
- selects COMPILER_NO_MERGE_CONSTANTS for GCC;
- inserts configurable padding after mutable sections (2 KB, 4 KB or 8 KB);
- explicitly warns that it can increase the overall binary size and flash usage;
- is primarily intended for development and is not recommended for production builds.

Decision:
- Keep APP_BUILD_MINIMIZE_BINARY_CHANGES disabled in the production optimization profile.
- It may be used in a separate development/reflash-speed profile if that benefit is desired.
- Never compare its image size against a production layout as an optimization result.
- Record its Kconfig value in every benchmark manifest.

### 3.2 Reproducible builds are distinct from minimal binary size

ESP-IDF v6.1.1 APP_REPRODUCIBLE_BUILD selects path hiding. CONFIG_COMPILER_HIDE_PATHS_MACROS replaces source/build directory prefixes in __FILE__/__BASE_FILE__ expansions. This is relevant to reproducibility and avoiding environment-path leakage.

However:
- Path normalization is not a guaranteed large flash reduction.
- Assertions/log strings and source file names can still be present depending on configuration.
- Binary reproducibility requires identical toolchain, source, Kconfig, environment normalization, timestamps and generated inputs.
- Do not disable diagnostic checks just to make a binary reproducible or smaller.

Keep a separate record of reproducibility status, path leakage scan and image size.

## 4. LTO build-system mechanics and exclusions

### 4.1 LTO is a two-sided build configuration

ESP-IDF v6.1.1 size guide describes:
- CONFIG_COMPILER_LTO_LINKTIME to enable link-time optimization.
- Compile-time LTO enabled for selected components or through CONFIG_COMPILER_LTO_COMPILETIME.
- LTO combined with -Os may reduce binary size.
- LTO increases build time and can increase task stack use due to cross-translation-unit inlining.
- Task high-water marks must be rechecked after enabling LTO.

Official source:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html

Do not enable link-time LTO alone and assume it has optimized all component code. The compiler must retain the intermediate representation for relevant source components, and the linker must consume it.

### 4.2 Static archive tooling is part of correctness

The ESP-IDF CMake toolchain configures compiler-compatible archive tools for LTO builds. The upstream toolchain file documents gcc-ar and gcc-ranlib wrappers because the LTO plugin must be loaded when creating/indexing static archives. Plain ar/ranlib do not preserve the LTO symbol information required for cross-static-library LTO.

Pinned source reference:
https://github.com/espressif/esp-idf/blob/v6.1.1/tools/cmake/toolchain.cmake

This matters for external components/custom build systems:
- Do not substitute host ar/ranlib for the target compiler's LTO-aware wrappers.
- Verify verbose archive commands and link commands.
- Confirm plugin/toolchain versions match.
- Preserve a clean no-LTO baseline for diagnosis.

### 4.3 Components may explicitly opt out

ESP-IDF build-system component logic includes a NO_LTO exclusion property for components whose linker-fragment placement depends on object file names/sections. The bootloader explicitly opts out of LTO because its linker script places sections by object-file name, which LTO does not preserve.

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader/subproject/CMakeLists_v2.txt

The ESP-TEE subproject also opts out for the same placement reason:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_tee/subproject/CMakeLists_v2.txt

For THERMION:
- Do not force LTO across all components with global custom flags.
- Preserve component-level exclusion metadata.
- Review any component using linker fragments, IRAM/DRAM placement, startup sections, ISR placement or symbol-name-based section rules.
- Inspect generated map and linker-fragment output after every LTO profile.
- The bootloader must remain governed by the framework's explicit exclusion.

## 5. C++23 toolchain contract

### 5.1 Framework's C++ standard test fixture

Pinned ESP-IDF v6.1.1 file:
https://github.com/espressif/esp-idf/blob/v6.1.1/tools/test_apps/system/cxx_build_test/main/test_cxx_standard.cpp

The fixture includes:
- comment: the latest available C++ standard in the current IDF GCC is gnu++26;
- compile-time assertion: __cplusplus == 202400L.

This is a framework test of its configured current standard, not a directive for THERMION. It demonstrates why the project must explicitly assert its own GNU C++23 mode instead of relying on whichever standard the framework's test happens to exercise.

### 5.2 Required THERMION assertion

For every THERMION C++ translation unit, the effective compiler command must include the agreed GNU C++23 dialect (normally -std=gnu++23 when using GCC). Add a project-owned compile-time assertion in the independent build/test target that rejects an unexpected __cplusplus value for C++23.

For GCC's standard-macro contract:
- C++23 __cplusplus value is 202100L in draft/implementation modes or 202302L for the published standard, depending on compiler release.
- GNU dialect support may report the implementation's chosen C++23 macro value.
- Therefore the build should assert the exact supported compiler's documented value, and also inspect the actual -std= argument in verbose commands.
- Do not use only a loose greater-than check: it may silently allow C++26 and future modes.
- Do not copy ESP-IDF's test fixture assertion (202400L) into THERMION because that explicitly asserts C++26.

The precise accepted macro value must be locked after the exact ESP-IDF 6.1.1 toolchain release/compiler is pinned.

### 5.3 Exceptions, RTTI and stack guard

Pinned ESP-IDF Kconfig and size guide note:
- C++ exceptions are disabled by default; enabling exception support can add heap overhead when an exception is first thrown.
- RTTI is disabled by default; enabling it increases image size, typically by tens of KB.
- ESP-IDF size documentation recommends not enabling exceptions or RTTI when not required.
- Stack protection has distinct levels; the stronger/overall option affects size. Do not reduce stack protection without an explicit safety/security decision.

THERMION policy:
- Keep exceptions and RTTI disabled only if the independently authored application architecture does not require them and the codebase is verified not to depend on them.
- Preserve the selected stack protection mode and review its runtime/size trade-off separately. No blanket protection reduction is accepted.

## 6. Ranked release-profile matrix

| Profile | Configuration | Purpose | Must not be confused with |
|---|---|---|---|
| DEV-FAST-REFLASH | APP_BUILD_MINIMIZE_BINARY_CHANGES=y | Reduce changed sectors on iterative reflashes | Production size optimization |
| PROD-COMPAT | Minimum C3 revision set to the oldest verified supported silicon; stable standard optimization | Broad hardware compatibility | Maximum ROM-based size reduction |
| PROD-ECO3 | Minimum C3 revision >= ECO3, only after all hardware lots verified; candidate Secure Boot v2 | ROM/linker size opportunity and security architecture | Safe default for unverified stock |
| SIZE-OS | -Os; feature/security manifest frozen | Release binary-size baseline | Runtime speed winner |
| SPEED-O2 | -O2; same feature manifest | CPU-latency candidate | Smaller binary or same stack |
| LTO-SELECTIVE | LTO compile+link with component opt-ins and NO_LTO exclusions preserved | Cross-TU optimization | LTO applied to every object |
| REPRODUCIBLE | Reproducible build/path normalization | Reproducibility and path-leak control | Smaller firmware guarantee |

## 7. Exact measurement protocol

For every profile save:
1. Hardware/module revision inventory and supplier BOM evidence.
2. ESP-IDF exact commit/tag and toolchain package versions.
3. Full sdkconfig, sdkconfig.defaults, generated config headers and Kconfig diff.
4. Verbose C/C++ compile and link commands, including effective -std=gnu++23, -O level, LTO and archive tools.
5. .bin, .elf, .map, partition usage, idf.py size, size-components and size-files.
6. Chosen ROM linker script and the exact ROM symbol/linker resolution.
7. Static IRAM/DRAM/BSS, task stack high-water marks after stress tests, and capability-specific runtime heap snapshots.
8. Build reproducibility hash across two clean directories/build workers.
9. Unit/host and target tests covering thermal control, invalid sensor data, network reconnect, OTA and fault handling.
10. Security profile, Secure Boot mode, flash encryption and rollback compatibility.

No feature may be silently removed or security weakened to make profiles compare favorably.

## 8. Clean-room and safety boundaries

- This report uses public ESP-IDF v6.1.1 source, Kconfig, build-system and documentation contracts.
- No OEM firmware source, private linker map, calibration table or third-party implementation is transferred.
- No silicon revision is assumed, no eFuse is modified, and no minimum revision Kconfig is changed.
- No LTO profile is applied to a THERMION build in this research stage.
- No target build, physical validation, binary saving or performance improvement is claimed.
- The independent clean-room staffing/review attestation and all applicable P0 safety gates remain open.

## 9. Public references

1. ESP-IDF v6.1.1 ESP32-C3 binary size guide:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html
2. ESP-IDF v6.1.1 Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/Kconfig
3. ESP-IDF v6.1.1 ESP32-C3 ROM linker selection:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/CMakeLists.txt
4. ESP-IDF v6.1.1 ESP32-C3 Secure Boot v2:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/security/secure-boot-v2.html
5. ESP-IDF v6.1.1 LTO-aware toolchain archive wrappers:
https://github.com/espressif/esp-idf/blob/v6.1.1/tools/cmake/toolchain.cmake
6. ESP-IDF v6.1.1 bootloader LTO exclusion:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader/subproject/CMakeLists_v2.txt
7. ESP-IDF v6.1.1 TEE LTO exclusion:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_tee/subproject/CMakeLists_v2.txt
8. ESP-IDF v6.1.1 C++ standard test:
https://github.com/espressif/esp-idf/blob/v6.1.1/tools/test_apps/system/cxx_build_test/main/test_cxx_standard.cpp

## 10. Conclusion

The strongest conditional flash opportunity now has a precise admission boundary: C3 ECO3+ minimum revision can select a different ROM linker path and may reduce Wi-Fi image size, but it simultaneously narrows compatible hardware and intersects with Secure Boot v2 availability. Do not enable it without revision inventory.

For release engineering, keep reflash-diff optimization separate from production size optimization, use LTO-aware archive tooling with component exclusions, and assert GNU C++23 explicitly rather than inheriting the framework test's C++26 mode.
