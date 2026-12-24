# THERMION — Agent 98 R049 | Bounded full-width counter formatting and diagnostic payload accounting

**Date:** 2026-12-24  
**Status:** ACTUAL HOST AND INDEPENDENT COUNTING EVIDENCE COMPLETE / TARGET ACCEPTANCE OPEN

## Scope and contracts

[R048](R048-runtime-stats-cost.md) established effective C3 U32/U64 statistics configurations and isolated object costs. This follow-up separates raw counter width, textual conversion correctness, caller buffer capacity and diagnostic payload volume. It does not choose a product wire format or alter logging.

Pinned SDK references:
- [components/freertos/FreeRTOS-Kernel/tasks.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/tasks.c) — blob ee5b800eabd136efded02fdcfb179f6a07ef4495, lines 5552–5663
- [components/esp_libc/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/Kconfig) — blob 4ebdf757a4be31f867593d51ed4002d32b1decfe, lines 107–131
- [docs/en/api-guides/performance/size.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/size.rst) — blob 88156f6cbda98a8934279ad167eeed8ecb778098, lines 163–191

The convenience FreeRTOS formatter uses sprintf and, in the selected conditional source branch, casts raw counters to unsigned int. R048 measured an eight-byte raw field in the U64 profile. Narrow formatting can lose information above UINT32_MAX; the experiment below demonstrates the conversion boundary, not a reproduced target formatter defect. Newlib nano documentation warns about lack of 64-bit formatting support. This is a Newlib-specific option, not a Picolibc restriction or an authorization to change libc. The size guide's conditional library savings are not a measured THERMION delta.

## Actual host experiment

[Original C++23 fixture](R049-counter-format.cpp), [machine-readable evidence](R049-evidence.json). Four successful local GCC14.2/Clang17 builds and executions, Os and nonrecovering UBSan; identical stdout and no observed diagnostic. Exact source blob matches local git hash-object. Each profile tests all unsigned 16-bit values, three neighbors at each positive power-of-two boundary up to 2^63, three neighbors at decimal powers 10 through 10^19, two maximum-boundary values, and 10,000 deterministic xorshift samples. Repeated values are included and disclosed. Each value is tested at all 22 capacities from 0 through 21 using snprintf with PRIu64 and std::to_chars. Both are checked against an independent local decimal digit construction, guard bytes and full successful round-trip parsing. For snprintf, the return is required length excluding NUL and positive capacity produces a terminated prefix. For to_chars, success does not require a NUL; failure is checked by error code and end pointer, not assumed unchanged output.

| Quantity | Count |
|---|---:|
| Values per profile (repeated) | 75784 |
| Distinct values across the common domain | 75726 |
| Values exceeding UINT32_MAX per profile | 10127 |
| Value/capacity evaluations across profiles | 6668992 |
| Formatting calls across profiles | 13337984 |

The executed host witness confirms all 10127 wide values mismatch after conversion to uint32_t. Capacity 20 accepts every tested value with to_chars but only 71200 with snprintf; 21 is sufficient for all tested values with both. A successful to_chars payload is not a C string unless the caller provides and writes a terminator. A nonnegative snprintf result is not by itself proof that the full output fits. Host libraries only, no claim of separate C++ library implementations across compilers.

## Independently executed BigInt count and nominal diagnostic payload

Independent JavaScript enumeration of the same exact unsigned 64-bit xorshift and boundary domain matched every observed cumulative capacity count and the total digits. All 22 capacity rows and group counts retained.

| Domain | Values | Decimal digit bytes | Decimal + one separator per value B | Hypothetical fixed eight-byte fields B |
|---|---:|---:|---:|---:|
| small | 65536 | 316570 | 382106 | 524288 |
| power2 | 189 | 1917 | 2106 | 1512 |
| power10 | 57 | 608 | 665 | 456 |
| max | 2 | 40 | 42 | 16 |
| generated | 10000 | 193985 | 203985 | 80000 |
| All | 75784 | 513120 | 588904 | 606272 |

The sample mixture favors small integers; aggregate decimal-plus-separator payload is smaller than eight-byte fixed fields in this particular mixed sample, while the wide generated subset has the opposite relation. This is a useful counterexample to universal binary-size or text-size claims. These are nominal field bytes, not measured transport bytes, heap or actual Wi-Fi utilization. No record schema, framing, endianness, security overhead, compression or retransmission chosen.

## Acceptance

Measure actual Picolibc/target C++ formatting provider retention, stack, heap and timing before claiming firmware/RAM/CPU gains; compare equivalent diagnostic information and actual workload distribution, include frame and transport costs for Wi-Fi. Preserve counter width, error status, record boundaries and fault observability. No production format, new OEM decoding, target build/run, actual resource savings, deployment or physical P0 closure. Fixed optimization index remains 8/16 (50%); no qualifying linked/runtime checkpoint closed. Independent Clean-Room Firmware mandatory.
