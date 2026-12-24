# THERMION — Agent 98 R006 | Link reachability, registration and optimization cost

**Date:** 2026-12-24  
**Baseline:** [b6c463ee2b858e0110900b50eb568c411a876ab3](https://github.com/decopa-eng/THERMION/tree/b6c463ee2b858e0110900b50eb568c411a876ab3)  
**Pinned SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED BUILD CONTRACT REVIEW / SEVEN HOST LINK PROFILES PASS / TARGET COMPATIBILITY OPEN

## 1. Incremental scope

Agent 02 AC22/23 and R006 already cover exact toolchain requirements, C++23 selection and isolated builds; Agent 99 has relocatable/linker isolation experiments. Agent 98 R005 demonstrates static section versus file size differences. R006 adds measured host archive-member extraction, section garbage collection and whole-archive registration interactions with link-time optimization. This is not an OEM code recovery, a firmware module, or a decision to enable flags on THERMION. No standard/certification survey.

## 2. Pinned public build contracts

- [tools/cmake/build.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/build.cmake) — blob `1def8e5690e91dee1154ecadebda8e7891131908`; selected lines 178–209.
- [tools/cmake/project.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/project.cmake) — blob `3be09b24d6edafa5d17808430a34f08037dfe591`; selected lines 929–991.
- [tools/cmake/component.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/component.cmake) — blob `cb3e0a06450e06c1d52caaa045890861022b60db`; selected lines 92, 444–446.
- [tools/cmake/toolchain_flags.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/toolchain_flags.cmake) — blob `cd273040fdb01baebc2ce5dcc93f58498d73dc62`; selected lines 95, 150.
- [Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/Kconfig) — blob `0ccdeb5cc6ef0aa9b844268467acb4d2de4a9cd3`; selected lines 399–457.
- [docs/en/api-guides/build-system.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/build-system.rst) — blob `3f10f099fc2a9c6ccea6572fedf10d3c14c91700`; selected lines 1523, 1563.

| ID | Finding and boundary |
|---|---|
| L01 | SDK chip-target default C++ dialect is GNU C++26 in this exact build.cmake; GNU C23 is the separate C default. This corroborates existing Agent 02 work, not a new language requirement. THERMION requires explicit GNU C++23 selection and actual command-line evidence. |
| L02 | Build defaults include function and data sections. Section granularity is not itself proof that unreachable sections are removed; inspect final linker invocation and roots. |
| L03 | Component WHOLE_ARCHIVE is an explicit opt-in documented as useful for registration-based components. The GNU link path wraps such libraries; test components also have special handling. Ordinary archive extraction and final section reachability are distinct. |
| L04 | SDK size optimization offers GCC -Os, performance -O2, debugging -Og and no optimization -O0. Bootloader optimization is separate. The documented choices do not prove which profile is optimal for a specific workload. |
| L05 | A successful host LTO link cannot establish SDK-wide LTO support or compatibility with mixed toolchains, prebuilt radio libraries, ROM interfaces, linker scripts or required IRAM call closure. Exact target LTO availability was not established from selected sources. |
| L06 | SDK debug symbols and file metadata are not automatically flashed. Preserve the final map and actual ELF/BIN size categories; compare like-for-like profiles. |

## 3. Original local experiment

Executed in a local x86_64 Linux container using GCC 14.2.0 and GNU ld 2.44. The actual local cross-compiler command was unavailable; no target executable was built. Four original translation units: main calls transform; transform calls helper and has an unused function with an 8192-byte volatile initialized array; a separate plugin member has a constructor that prints a registration marker and an unused function with a 16384-byte array. These arbitrary byte arrays deliberately amplify reachability effects and are not product data, LUTs, buffers or estimated THERMION savings.

Seven profiles compile all four translation units using ISO C++23, -Os, -fno-pie, -fno-exceptions and -fno-rtti; link non-PIE against one original static archive. Vary function/data sections, linker section GC, whole-archive and LTO. Use gcc-ar for the archive in all profiles. Run each executable and assert the exact output: value=10 plus registration only for whole-archive profiles. Inspect GNU size, file length, exact symbol-name membership in nm and raw ELF SHA256. The initial run failed an assertion due to substring matching an internal symbol with unused_plugin in its name; the exact-name matcher fixed the measurement harness, and all seven profiles were rerun successfully. First-attempt hashes are not retained.

| Profile | Text | Data | BSS | ELF bytes | Archive bytes | Registration | Helper symbol |
|---|---:|---:|---:|---:|---:|---|---|
| plain | 1115 | 8752 | 8 | 24240 | 29304 | absent | present |
| sections | 1115 | 8752 | 8 | 24240 | 29976 | absent | present |
| gc | 1065 | 528 | 8 | 15696 | 29976 | absent | present |
| whole | 1287 | 25152 | 8 | 40824 | 29976 | present | present |
| whole_gc | 1195 | 544 | 8 | 15840 | 29976 | present | present |
| lto_gc | 990 | 528 | 8 | 15528 | 13912 | absent | absent |
| lto_whole_gc | 1116 | 544 | 8 | 15648 | 13912 | present | absent |

### 3.1 Measured comparisons

- Plain versus sections-only: archive increases by 672 B; ELF length and raw SHA256 remain identical. Separate sections alone did not reduce the executable in this sample.
- Sections-only versus GC: text decreases by 50 B, data by 8224 B, ELF length by 8544 B. The unused core function is absent as an exact nm symbol. The 8192-byte artificial array explains most of the difference; this is not a forecast of product savings.
- Whole-archive without GC versus whole-archive with GC: text decreases by 92 B, data by 24608 B, ELF length by 24984 B. The two unused function symbols disappear, yet the constructor marker remains. Whole-archive inclusion of object files does not make all input sections immune to GC in this host link.
- Ordinary GC versus whole-archive GC: same intended arithmetic output, but registration changes. Comparing these as feature-equivalent would be invalid; the whole-GC profile adds 130 B text, 16 B data and 144 B ELF length in this sample.
- GC versus LTO+GC, matched no-registration profiles: text decreases by 75 B, data remains 528 B, ELF decreases by 168 B. Helper symbol disappears; this is consistent with optimization/internalization, not proof of a specific inlining sequence. LTO archive disk size differs substantially, but is not final linked footprint.
- Whole-GC versus LTO+whole-GC, matched registration profiles: text decreases by 79 B, data unchanged, ELF decreases by 192 B. All seven outputs matched profile-specific expectations. No CPU timing, stack high watermark or power test was performed.

Generated linker map files and binaries lived in temporary workspaces; raw map/nm listings were not retained, only exact observed symbol booleans, sizes and ELF hashes. The script is preserved for reproduction. This experiment does not assert bit-identical rebuilds across environments or validate the target SDK. It uses the ISO C++23 host dialect; the actual GNU C++23 target profile remains distinct.

## 4. Independent candidate validation objectives

| ID | Objective |
|---|---|
| A98-R006-01 | Capture actual final compiler/linker argument order; verify the effective language mode separately from a requested CMake setting. |
| A98-R006-02 | Compare only matched functionality, registration roots, dependency graph and configuration. Record missing and extra startup behavior as semantic differences, not size improvements. |
| A98-R006-03 | Audit intended roots: constructors, registration tables, required interrupt callbacks, linker-script KEEP rules and public interface contracts. A smaller link without an intended root is a regression. |
| A98-R006-04 | Check exact provider identities and reachable symbols before attributing a cost to a library. Separate archive payload, extracted members, retained sections and final output. |
| A98-R006-05 | Evaluate optimization and LTO only with a separately authorized, compatible exact target build. Validate functional negative cases, stack and latency, cache-off closure, reproducibility and actual physical requirements before product admission. |
| A98-R006-06 | Preserve independently reviewed source provenance and exact evidence. No reference-project code or target production flags are imported or approved by this experiment. |

## 5. Disposition

Six pinned public SDK source identities, seven corrected host link profiles, twenty-eight translation-unit compilations in the corrected run, and six candidate research objectives recorded. [Original probe](R006-host-link-probe.py) and [machine-readable receipt](R006-evidence.json). A98-004 gains artifact-composition evidence; A98-007 gains a semantic comparison boundary. No new OEM decompilation, actual firmware build, emulation, target execution or physical gate closure. All existing clean-room and safety conditions remain unchanged. A98-001 excluded.
