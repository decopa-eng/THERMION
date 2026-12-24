# THERMION — Agent 98 R023 | Completed official SDK C/C++ ABI comparison

**Date:** 2026-12-24  
**Executed revision:** [0030461303b891dcbc5f292661d68d96384d7a42](https://github.com/decopa-eng/THERMION/tree/0030461303b891dcbc5f292661d68d96384d7a42)  
**Status:** OFFICIAL ESP32-C3 COMPILE-ONLY CI PASS / PRODUCT ACCEPTANCE OPEN

## 1. Evidence admission

[Run 51513668150, job 159200831298](https://github.com/decopa-eng/THERMION/actions/runs/51513668150/job/159200831298) completed successfully. Full log and JSON were read; six profile markers and final PASS, exact revision and two source identities were verified. The pinned ESP-IDF 6.1.1 container selects Picolibc and ESP32-C3. Six actual GNU C23/C++23 generated-command compilations, six ELF32 RISC-V ET_REL header checks, twelve section dumps and thirty member-value assertions passed. No SDK application link, cross-language target link, firmware or device execution. The prior [host study](R023-mixed-language-abi.md) and launch snapshot are retained.

## 2. Matched language and host layouts

| Mode | Object size B | Alignment B | Enum width B | Valid offset | Stamp offset | Count offset |
|---|---:|---:|---:|---:|---:|---:|
| base | 32 | 8 | 4 | 8 | 16 | 24 |
| short_enum | 24 | 8 | 1 | 2 | 8 | 16 |
| packed | 18 | 1 | 4 | 5 | 6 | 14 |

All six descriptor and initializer-byte comparisons against the actual x86_64 GCC host profiles match. Within each mode, the C and C++ objects also have identical observed accessor instruction encodings and operand offsets. This is evidence for one original aggregate and a selected value vector, not a general C/C++ ABI qualification. All six object SHA256 values and disassembly are preserved in the receipt; no binary was downloaded independently for rehashing.

The actual C command explicitly contains -std=gnu23 and -fzero-init-padding-bits=all. The C++ command contains the earlier SDK -std=gnu++26 followed by -std=gnu++23, with no explicit corresponding padding flag in the printed outer command. Both use -Os. The SDK [build.cmake](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/cmake/build.cmake#L207-L208) corroborates its default dialect selection. The unexpanded toolchain response files prevent a complete flag audit; observed equal static padding does not prove runtime padding determinism or permission to serialize native objects.

## 3. Actual official access code

| Mode (both languages) | Stamp function bytes | Static instructions | Word loads | Valid function bytes |
|---|---:|---:|---:|---:|
| base | 6 | 3 | 2 | 6 |
| short_enum | 6 | 3 | 2 | 6 |
| packed | 10 | 3 | 2 | 6 |

For baseline and short-enum modes the two stamp loads use compressed instruction encodings. Under packing, the emitted function still has two word loads and a return, but the loads are 32-bit encodings at offsets 6 and 10, producing ten instead of six bytes. The record declares alignment one. Thus neither offset guarantees word alignment without a known base address.

| Base address modulo 4 | Offset 6 address modulo 4 | Offset 10 address modulo 4 | Both word aligned |
|---:|---:|---:|---|
| 0 | 2 | 2 | false |
| 1 | 3 | 3 | false |
| 2 | 0 | 0 | true |
| 3 | 1 | 1 | false |

Only one of the four abstract base residues makes both addresses word-aligned. This is arithmetic, not a claim about actual placement, probability, supported bus or memory regions, misalignment handling, atomicity or timing. No misaligned load was executed. The previous R022 generic Clang fixture emitted byte loads for a packed timestamp; the official GCC fixture here emits word loads. The two studies use different original layouts and effective flags, so this is not an isolated compiler-only comparison. It does demonstrate that a generic Clang access-cost result cannot be transferred to the official SDK without matched evidence.

## 4. Independent implications

- The matched modes agree in this fixture, while the separate real host linker experiment accepts all six incompatible mixed-mode combinations; linkage success and exact C++ source declarations are not sufficient proof of per-TU ABI agreement.
- Review actual target flags, including alignment-related response-file options, and memory-region contracts before any packed access decision. The selected SDK toolchain files and SoC capability header were screened for explicit alignment-option names; no conclusive alignment guarantee was established.
- Preserve representation, semantics, compiler assumptions and physical validity as separate gates. An actual target read, complete final image or independent physical qualification has not been established.
- No product ABI, packing option, schema, calibration, firmware, deployment or physical safety gate changed. No new OEM decompilation or standards/certification survey. Independent Clean-Room Firmware remains mandatory.

[Full completed official evidence](R023-sdk-result.json).
