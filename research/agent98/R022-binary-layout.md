# THERMION — Agent 98 R022 | Binary layout and equal-length compatibility witnesses

**Date:** 2026-12-24  
**Baseline:** [99b6959150a43dda268980b81028c6d873275e81](https://github.com/decopa-eng/THERMION/tree/99b6959150a43dda268980b81028c6d873275e81)  
**Status:** ACTUAL LOCAL COMPILE-ONLY EXPERIMENT COMPLETE / OFFICIAL SDK AND PRODUCT ACCEPTANCE OPEN

## 1. Scope and prior evidence

R018 covers rollback and persistent-record compatibility as separate semantic domains; Agent 99 R006 covers mixed generations and readback; Agent 01 traceability addresses field semantics and provenance. R022 isolates compiler/ABI object layout as a separate compatibility dimension. No external or private record schema, vendor values, device configuration or implementation adopted. The public [RISC-V ABI type details](https://docs.riscv.org/reference/abi/riscv-cc-c-cpp-type-details.html) describe ILP32/LP64 size and alignment conventions; the [C++23 draft basic types clauses](https://timsong-cpp.github.io/cppwp/std23/basic) distinguish object/value representations and copying bytes of trivially copyable objects. Neither establishes a portable persistent format from native memory layout.

## 2. Actual experiment

[Original fixture](R022-layout.cpp) and [reproducer](R022-run.py) executed locally with GCC 14.2.0 and Clang 17.0.0. Three compiler/architecture selections (x86_64 GCC, x86_64 Clang, generic RV32IMC Clang ILP32) each use default, short enum and packed structure options, with common GNU C++23, -Os, freestanding, no exceptions/RTTI, function/data sections. Nine ET_REL objects passed header checks, 36 section dumps, 162 member-value assertions and nine equal-length mismatch witnesses. No link or executable execution. Source identities match exact committed blobs.

The original fixture has a native-width record, a fixed-width record and a record with two byte fields swapped. These are invented examples only. Every record contains the same semantic member values. A compiler-generated constant descriptor records sizes, alignments and field offsets. The reproducer extracts these descriptors and static initializer bytes from object sections using llvm-objcopy, validates expected values as little-endian integers, and captures disassembly of a typed timestamp read. No undefined reinterpretation of mismatched bytes as C++ objects is performed.

| Profile | Native size / align | Fixed size / align | Native enum width | Native valid offset | Native stamp offset |
|---|---:|---:|---:|---:|---:|
| host_gcc_default | 40 / 8 | 32 / 8 | 4 | 20 | 24 |
| host_gcc_short_enum | 40 / 8 | 32 / 8 | 1 | 17 | 24 |
| host_gcc_packed | 24 / 1 | 17 / 1 | 4 | 13 | 14 |
| host_clang_default | 40 / 8 | 32 / 8 | 4 | 20 | 24 |
| host_clang_short_enum | 40 / 8 | 32 / 8 | 1 | 17 | 24 |
| host_clang_packed | 24 / 1 | 17 / 1 | 4 | 13 | 14 |
| rv32_clang_default | 32 / 8 | 32 / 8 | 4 | 12 | 16 |
| rv32_clang_short_enum | 32 / 8 | 32 / 8 | 1 | 9 | 16 |
| rv32_clang_packed | 20 / 1 | 17 / 1 | 4 | 9 | 10 |

All nine profiles and observed bytes/hashes are preserved in [R022-evidence.json](R022-evidence.json). The host is LP64 and generic RV32 is ILP32; pointer and unsigned long widths differ (8 versus 4). The two host compilers agree on the measured layouts in this sample, not necessarily every type or ABI. The fixed record has 17 semantic bytes but 32 object bytes in default profiles. Observed padding is zero in these particular static initializers; no claim that arbitrary runtime padding is zero, deterministic, safe to transmit or equal across compilers.

## 3. Equal-length counterexamples

Default RV32 Native is 32 bytes; short-enum Native remains 32 bytes but moves valid from offset 12 to 9. Default host Native similarly stays 40 bytes while valid moves from offset 20 to 17. A length-only check cannot establish either enum width or field meaning. Even fixed-width fields alone do not establish a portable format: Fixed and Reordered have identical lengths in every profile, but decoding Fixed bytes with Reordered offsets changes raw mode 2 to 1 and raw validity 1 to 2. Neither raw value is converted to a C++ bool or enum in the mismatch test.

A second actual JS arithmetic analysis uses the 27 measured record byte strings and descriptors as ordered writer/reader pairs. It admits a pair only if lengths match, then reads integer fields at reader offsets with reader widths. This is not a production parser or network test.

| Derived result | Count |
|---|---:|
| Ordered pairs | 729 |
| Length mismatch | 476 |
| Equal length | 253 |
| Equal length and all six sampled values match | 117 |
| Equal length but at least one sampled value differs | 136 |

All 27 self-pairs match. Wrong-field counts: tag 0, count 0, mode 125, valid 136, stamp 0, code 0. These are overlapping counts from selected repeated profiles and a single invented value vector, not probabilities or comprehensive compatibility proofs. Matching sampled values do not prove compatibility for all other values.

## 4. Resource and access consequences

The RV32 typed 64-bit stamp read in the default and short-enum profiles is four static instructions, eight bytes: two aligned word loads, move and return. The packed profile has stamp at offset 10, alignment 1; the emitted function is 22 instructions, 62 bytes, including eight byte loads and shift/OR reconstruction. Host x86_64 emits a single 64-bit load and return in both ordinary and packed profiles, changing only the offset. This is a measured compiler code-generation difference, not a CPU cycle measurement, a guarantee of atomicity or a recommendation to pack structures. It illustrates why smaller native records can increase access code and why a host result cannot predict embedded access behavior. No final linking, actual memory alignment fault or timing tested.

## 5. Candidate independent evidence objectives

- Define persistent and wire layouts independently of native C++ object representation: explicit member widths, byte order, version, length, valid domains and integrity evidence.
- Distinguish internal ABI, serialized representation and semantic compatibility. Verify effective target flags and dependency ABI, including enum widths and packing; never infer compatibility from record length alone.
- Do not copy arbitrary native padding or pointer representations into persistent/public records. Test truncation, unknown versions, invalid field encodings and equal-length semantic conflicts without destructive recovery.
- Measure actual target memory footprint, codegen and alignment behavior before considering packed representations; preserve independent data validity, freshness and safety gates.
- Actual ESP-IDF/Picolibc compiler layout, final link, runtime device, migration, wire interoperability and physical evidence remain open. No production schema or compiler flag selected.

No new OEM decompilation, target firmware, device operation, deployment, standards/certification survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
