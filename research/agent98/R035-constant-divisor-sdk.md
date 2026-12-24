# THERMION — Agent 98 R035 | Official constant-divisor optimization and wide-domain rounding boundaries

**Date:** 2026-12-24  
**Baseline:** ba14829896861f825a496e5f3a426ff2680e3af6  
**Status:** OFFICIAL SDK COMPILE-ONLY AND HOST BOUNDARY EXPERIMENT COMPLETE / TARGET RUNTIME ACCEPTANCE OPEN

## 1. Scope and provenance

R033 established bounded signed rounding semantics, R034 verified the unchanged variable-divisor functions in the official SDK and constant specialization under generic Clang. This round closes R034's official constant-divisor compile-only gap and adds a distinct full-width boundary sampling study. No OEM algorithm, coefficient, production configuration or control implementation adopted.

[Official run 51535481308](https://github.com/decopa-eng/THERMION/actions/runs/51535481308), job 159271612001, completed success. Full log retrieved, normalized 70,306 characters, JSON 23,864 characters, both profile markers and completion marker checked. Exact head 699822fc7398301e84f08a57f1f48fa190762243, SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, pinned container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91. Source and harness blob/SHA256 markers corroborate unchanged R033 and R034 inputs. GCC 15.2.0 (Espressif crosstool-NG esp-15.2.0_20251204), GNU objdump 2.45. Config Picolibc, GCCLIB float library, FreeRTOS unicore. Generated outer command contains size optimization and ends its language selections with GNU C++23; O2 appended for the second profile. Response files not expanded.

[Workflow](../../.github/workflows/agent98-r035-constant-codegen.yml), [harness](R035-sdk-constant.py), [complete SDK evidence](R035-sdk-evidence.json) blob 1213696bff6703d9fb75c988e85811e172dc4012. Two actual compiles, two ELF32 RISC-V ET_REL header checks, 28 function observations, no program headers or executable. Both undefined sets empty and no reported CALL relocation lines. All 28 sums of instruction-encoding lengths match symbol sizes. The raw disassembly and filtered call-relocation records are preserved; absence of CALL records does not imply absence of other relocations.

## 2. Official constant-divisor comparison

The same translation unit includes four variable-divisor functions and ten constant-divisor functions (two rounding methods for five invented divisors). All eight variable-function instruction streams match their corresponding R034 official profiles exactly, encoding by encoding. The retained local generic Clang object was rechecked against the R034 recorded SHA256; generic figures below are from that prior experiment, not additional R035 target builds. Generic and SDK compilation flags differ; comparison is not a compiler-only experiment.

| Function | Generic Clang Os/O2 (B) | SDK GCC Os (B) | SDK GCC O2 (B) | SDK Os DIV+REM | SDK O2 DIV+REM |
|---|---:|---:|---:|---:|---:|
| trunc_d2 | 10 | 8 | 10 | 1 | 0 |
| even_d2 | 44 | 50 | 64 | 2 | 0 |
| trunc_d3 | 20 | 8 | 20 | 1 | 0 |
| even_d3 | 60 | 42 | 60 | 2 | 0 |
| trunc_d8 | 12 | 8 | 12 | 1 | 0 |
| even_d8 | 60 | 56 | 68 | 2 | 0 |
| trunc_d10 | 22 | 8 | 22 | 1 | 0 |
| even_d10 | 70 | 56 | 76 | 2 | 0 |
| trunc_d256 | 12 | 10 | 14 | 1 | 0 |
| even_d256 | 62 | 58 | 74 | 2 | 0 |
| Ten-function sum | 372 | 304 | 420 | 15 | 0 |

At GCC Os, all ten constant functions retain DIV; the five nearest-even functions additionally retain REM. At GCC O2, all ten omit both instructions. O2 uses shift/correction sequences for powers of two and multiply-high for divisors 3 and 10. All ten constant functions increase in symbol size from Os to O2. Total increases 116 B (38.16% relative to Os). Four unchanged variable-divisor functions sum to 114 B in both profiles, making all fourteen symbol sizes 418 B and 534 B. These are isolated static function sizes, not final linked Flash consumption. No statement about actual cycle cost, pipeline latency, energy, or superiority of either optimization level is justified. The Os result directly refutes extrapolating the generic Clang constant DIV removal to all official SDK profiles.

## 3. Additional actual host boundary execution

[Original boundary fixture](R035-boundary-host.cpp), [measured host receipt](R035-boundary-evidence.json) blob d8d6e61b5f1a9bfb5768b279ea18bf6d38e3d921. Local x86_64 GCC 14.2 and Clang 17, each -Os and -O1 with nonrecovering UBSan. Four actual builds/runs exit zero and produce identical stdout. The exact R034 constant functions and R033 runtime functions are used. No sanitizer report observed.

For each positive divisor d in {2,3,8,10,256}, select 1,025 quotient positions q=floor(floor(INT_MAX/d)*i/1024), i=0..1024. For both signs, test the six offsets {-1,0,1,floor(d/2)-1,floor(d/2),floor(d/2)+1} relative to q*d, excluding values outside int32. The intended coverage includes integer quotient and half-integer neighborhoods spread across the int32 magnitude range; offsets and signs may repeat. For each accepted input compare four functions (constant/runtime truncation, constant/runtime nearest-even) against an independent 64-bit magnitude oracle. Also verify nearest-even translation n -> n+2*d whenever representable: an even integer shift preserves the parity of tied candidate quotients and moves the nearest-even result by two. This checks only the selected domain.

| Divisor | Input evaluations per profile | Shift checks per profile | Distinct input values per divisor |
|---:|---:|---:|---:|
| 2 | 12299 | 12294 | 8196 |
| 3 | 12299 | 12294 | 8196 |
| 8 | 12300 | 12294 | 12297 |
| 10 | 12300 | 12294 | 12297 |
| 256 | 12300 | 12294 | 12297 |
| Total | 61498 | 61470 | 53283 |

Across four profiles: 245,992 repeated input evaluations, 983,968 oracle comparisons and 245,880 translation checks, all matching the expected relation. Independent BigInt enumeration confirms domain, exclusion, duplicate and representable-shift counts. This is not exhaustive int32 and does not execute generated RISC-V code. No invalid divisor tested.

Reproduce from this directory:
```sh
for c in g++ clang++; do
  "$c" -std=c++23 -Wall -Wextra -Werror -Os R034-constant.cpp R035-boundary-host.cpp -o /tmp/r035-os && /tmp/r035-os || exit 1
  "$c" -std=c++23 -Wall -Wextra -Werror -O1 -fsanitize=undefined -fno-sanitize-recover=all R034-constant.cpp R035-boundary-host.cpp -o /tmp/r035-ubsan && /tmp/r035-ubsan || exit 1
done
```

## 4. Acceptance boundary

Official SDK constant-specialization compile-only gap closed for these exact profiles. Actual final-link retention, execution timing and energy remain open; do not select a production flag from these isolated byte counts. Host semantic results are not actual target execution evidence. No new OEM decompilation, product coefficients, PID, firmware build, target executable, device operation, deployment, standards/certification survey or physical P0 closure. Independent Clean-Room Firmware remains mandatory.
