# THERMION — Agent 98 R034 | Official SDK rounding codegen and constant divisor specialization

**Date:** 2026-12-24  
**Status:** OFFICIAL SDK COMPILE-ONLY AND LOCAL CONSTANT-DIVISOR EVIDENCE COMPLETE / RUNTIME AND PRODUCT ACCEPTANCE OPEN  
**Baseline:** 367c548ac74e2f6e0a64be98436791fd17b0c80f

## 1. Official SDK follow-up to R033

The unchanged original R033 scalar fixture (Git blob a9e3d7710e4142e4f5123c69733d525cdb8e614f, SHA256 deef795fe231f83ccda062b579f7c8f50d9f2c12a61aae011b72f3c03aa1cf21) was compiled under the generated ESP-IDF 6.1.1 ESP32-C3 command. [Public free-runner execution 51534109805](https://github.com/decopa-eng/THERMION/actions/runs/51534109805), job 159267167380, completed success. Full normalized log and both embedded JSON profiles were actually retrieved and checked. Exact workflow head c4bcd336166e63b1dc1beb8bba4996c8db6e3c48, pinned SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63, pinned container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91. Checkout and source/harness blob markers matched. SDK config selects Picolibc, GCCLIB float library and FreeRTOS unicore. GCC 15.2.0 esp-15.2.0_20251204; GNU objdump 2.45. The outer generated command and appended GNU C++23 selection were verified; response files were not expanded.

[Workflow](../../.github/workflows/agent98-r034-rounding-codegen.yml), [harness](R034-sdk-rounding.py), [complete machine-readable receipt](R034-evidence.json), blob 487118d8393772405a0bae83f0955c086c9aecc5. Two actual compilations, two ELF32 RISC-V ET_REL checks, eight function observations, zero program headers and no final executable/firmware. Both undefined-symbol sets empty. Every observed instruction encoding length was summed and matched the function symbol size. This does not establish runtime behavior, cycle cost or full linked footprint.

| Function | Generic Clang 17 Os/O2 | Official GCC base Os | Official GCC O2 |
|---|---:|---:|---:|
| trunc_q | 6 / 2 / 1 | 6 / 2 / 1 | 6 / 2 / 1 |
| floor_q | 16 / 6 / 1 | 16 / 5 / 2 | 14 / 5 / 2 |
| nearest_away_q | 40 / 14 / 1 | 40 / 15 / 2 | 40 / 14 / 2 |
| nearest_even_q | 52 / 16 / 1 | 52 / 17 / 2 | 54 / 19 / 2 |

Cells are **function bytes / static instruction count / DIV+REM count**. Generic Clang's prior objects were byte-identity checked locally against R033. The GCC base and O2 sums of these four function sizes are both 114 B, but floor and nearest-even exchange two bytes between profiles. GCC emits separate DIV and REM for floor and both nearest variants; Clang emits DIV and reconstructs remainder with MUL/SUB. The objects have different encodings and relocation context; matching size is not semantic or timing equivalence. The generic and official compile commands differ, so this is not a controlled compiler-only comparison. No dynamic execution, hardware latency or potential DIV/REM fusion assumption.

## 2. New constant-divisor witness

The independent original [constant-expression fixture](R034-constant.cpp) and [host verifier](R034-constant-host.cpp) compare literal divisors 2, 3, 8, 10 and 256 with the unchanged runtime-divisor witnesses. These are invented positive scalars, not product coefficients or control parameters. Actual local GCC 14.2 and Clang 17, each -Os and -O1 with nonrecovering UBSan, compiled and ran successfully. For every divisor each profile evaluates all signed 16-bit numerator values and four selected signed 32-bit boundary values: 65,540 each, 327,700 per profile, 1,310,800 repeated input evaluations, 5,243,200 candidate-to-oracle comparisons across profiles. Four predicate outcomes per input (constant truncation, constant nearest-even, runtime truncation, runtime nearest-even) match the independent widened oracle. No sanitizer diagnostic was observed. Not exhaustive int32, no invalid denominator tested.

Actual generic Clang 17 RV32IMC/ILP32 Os and O2 compile-only objects are byte-identical (SHA256 42f079c0e70a9cb3e1e242204b70feb7c8aa160c0b47564a5c072f8bb10eff32, 2,940 B each), with ELF32 ET_REL, no program headers, zero entry and no undefined symbols. Both include the unchanged four functions and ten constant-divisor functions.

| Divisor | Truncation bytes / static instructions | Nearest-even bytes / static instructions |
|---:|---:|---:|
| 2 | 10 / 4 | 44 / 16 |
| 3 | 20 / 6 | 60 / 20 |
| 8 | 12 / 5 | 60 / 19 |
| 10 | 22 / 7 | 70 / 22 |
| 256 | 12 / 5 | 62 / 19 |

All ten constant functions contain no DIV/REM in these two objects, compared with one DIV in each corresponding variable-divisor Clang witness. Powers of two use shifts and correction; 3 and 10 use multiply-high for quotient formation. Every constant truncation function is larger than the six-byte variable-divisor witness. Constant nearest-even is smaller for divisor 2 and larger for the other four, compared with the 52-byte runtime witness. This is a useful counterexample to equating division removal with Flash reduction or faster execution. No performance, energy, or linked-resource improvement claimed.

## 3. Reproduction of the new local experiment

Run from this research directory, with the exact R033 source present. No target link or device operations.
```sh
for c in g++ clang++; do
  "$c" -std=c++23 -Wall -Wextra -Werror -Os R034-constant.cpp R034-constant-host.cpp -o /tmp/r034-host && /tmp/r034-host || exit 1
  "$c" -std=c++23 -Wall -Wextra -Werror -O1 -fsanitize=undefined -fno-sanitize-recover=all R034-constant.cpp R034-constant-host.cpp -o /tmp/r034-ubsan && /tmp/r034-ubsan || exit 1
done
for opt in Os O2; do
  clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -"$opt" -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -c R034-constant.cpp -o "/tmp/r034-$opt.o" || exit 1
  readelf -h -Ws "/tmp/r034-$opt.o"
  nm -u "/tmp/r034-$opt.o"
  llvm-objdump -dr "/tmp/r034-$opt.o"
done
```

## 4. Acceptance boundary

The official SDK compile-only gap for the unchanged four variable-divisor functions in R033 is addressed. Official SDK constant-specialization, final-link retention, actual execution-path timing and energy remain open. Compare equivalent numeric semantics and actual workload before adopting an optimization. No production coefficients, rounding strategy, PID, clock or compiler setting chosen. No new OEM decompilation, firmware build, target executable, physical test, deployment, standards survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
