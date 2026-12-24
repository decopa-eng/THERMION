# THERMION — Agent 98 R021 | Completed official SDK numeric code generation

**Date:** 2026-12-24  
**Executed revision:** [bb3275192e8212d4e755ba84f3d0c69c4892dbf2](https://github.com/decopa-eng/THERMION/tree/bb3275192e8212d4e755ba84f3d0c69c4892dbf2)  
**Status:** OFFICIAL SDK COMPILE-ONLY CI PASS / NO PRODUCT ACCEPTANCE

## 1. Evidence admission

[Run 51511444711, job 159193580458](https://github.com/decopa-eng/THERMION/actions/runs/51511444711/job/159193580458) completed successfully. Full log and JSON were read, all five profile markers and final PASS checked, both source identities matched pinned files and logged SHA256. This completes the launch recorded in [R021 local report](R021-numeric-codegen.md) and its historical snapshot (blob 0cff9efed4f6bba65ce9d68be02161e9ca1219fe). Official Espressif GCC 15.2.0, ESP-IDF 6.1.1, Picolibc, ESP32-C3 soft-float ABI, GNU C++23 macro 202302L. Five generated-command compilations, five ELF header checks, five effective macro inventories and forty function-size observations. No final link, executable, device or firmware. Hashes come from CI logs, not independent binary downloads. 

## 2. Actual official macro and symbol measurements

| Profile | FINITE_MATH_ONLY | FAST_MATH macro | Function size sum (B) | CALL_PLT records |
|---|---:|---|---:|---:|
| sdk_base | 0 | absent | 422 | 13 |
| strict_O2 | 0 | absent | 462 | 13 |
| finite_only | 1 | absent | 338 | 9 |
| fast_math | 1 | 1 | 338 | 9 |
| fast_no_finite | 0 | absent | 522 | 16 |

The exact SDK base research command has finite-only = 0 and no FAST_MATH macro. This directly establishes those effective predefined macros, beyond the unexpanded previous outer command; it does not qualify all floating-point flags or all future product translation units.

| Function | SDK base (Os) | Strict O2 | Finite only | Fast math | Fast no finite |
|---|---:|---:|---:|---:|---:|
| finite_check | 76 | 92 | 4 | 4 | 34 |
| outside_negated | 62 | 68 | 74 | 74 | 118 |
| ordered_interval | 62 | 68 | 74 | 74 | 74 |
| combined_check | 122 | 128 | 74 | 74 | 184 |
| raw_finite | 14 | 14 | 14 | 14 | 14 |
| raw_interval | 18 | 18 | 18 | 18 | 18 |
| bitcast_finite | 8 | 8 | 8 | 8 | 8 |
| widened_i32 | 60 | 66 | 72 | 72 | 72 |

All values are function symbol bytes, excluding literal pools, other sections and final linker effects. Five object hashes differ; debug/metadata differences contribute to file size and may also differ when function sizes coincide.

## 3. New cross-compiler findings

- Both official finite-assumption profiles emit the exact two instruction encodings 4505 / 8082 (load true, return), confirming the Clang static witness. The SDK base check is 76 B and strict O2 is 92 B, each with two comparison-helper relocations; finite-only is 4 B with no helper. The size reduction is removal of a validation operation under a compiler assumption, not a product optimization opportunity.
- The ordinary official SDK base emits __unordsf2 and __gtsf2 in the finite check, whereas generic Clang's strict profiles use only integer instructions. Official ordinary combined_check is 122 B (base) / 128 B (O2), with four CALL_PLT records; finite-only reduces it to 74 B and two records. All five named comparison helpers, including __unordsf2 at line 105, are declared in the pinned C3 ROM libgcc script. No final ROM/ archive selection or helper execution was established.
- The official fast-no-finite variant is **not** byte- or cost-equivalent to strict O2: finite_check 34 B vs 92 B, combined_check 184 B vs 128 B, outside_negated 118 B vs 68 B; function-size sum 522 B vs 462 B, 16 vs 13 CALL_PLT records. Generic Clang matched strict bytes in its corresponding fixture, but this does not generalize. Disabling just the finite-domain assumption does not restore ordinary math semantics.
- Raw integer witnesses (14 B finite and 18 B interval) and the eight-byte bitcast wrapper have identical instruction encodings and CALL_PLT target lists across all five official profiles; the two integer witnesses have no external CALL_PLT, while the wrapper references the original raw_finite. These are controlled static representation witnesses, not approved product algorithms or evidence of valid sensor values.
- Function-size sums and CALL_PLT records are not complete image size, actual CPU cycles, unique runtime calls or measured stack use. The SDK base and strict O2 retain five undefined helper names, finite-only and fast-math retain three, fast-no-finite retains four. All remain unresolved in ET_REL until further link evidence.

## 4. Evidence boundary

The [completed machine-readable receipt](R021-sdk-result.json) preserves raw official runner output, macros, object hashes, per-function encodings and helper references. The earlier launch report remains a historical snapshot. Any future admission must audit all effective flags and LTO assumptions, demonstrate independently qualified representation/ABI, final provider and actual runtime semantics, and preserve separate physical protection and freshness/re-arm conditions. No new OEM decompilation, product code transfer, actual device test, deployment, production flag change, standards survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
