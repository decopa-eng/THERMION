# THERMION — Agent 98 R033 | Signed rounding and cumulative quantization

**Date:** 2026-12-24  
**Baseline:** [51f4b14b70d496e9be58decbe84bda23de3053b8](https://github.com/decopa-eng/THERMION/tree/51f4b14b70d496e9be58decbe84bda23de3053b8)  
**Status:** ACTUAL HOST AND GENERIC RV32 OBJECT EXPERIMENTS COMPLETE / OFFICIAL TARGET AND PRODUCT ACCEPTANCE OPEN

## 1. Distinct scope

Agent 00 Stages 54 and 56 trace selected OEM filtering and calibration arithmetic. R019 examines tick conversion and R032 premature narrowing and range predicates. R033 isolates rounding semantics for signed integer ratios and noncommutativity of rounding and summation. Four prior project records were screened; no OEM coefficients, filters, control law, private schema or executable code transferred. No new OEM decoding.

The public C++23 draft [expr.mul](https://timsong-cpp.github.io/cppwp/std23/expr.mul) specifies truncation toward zero for integral division and the quotient/remainder relation when representable. Zero denominators and nonrepresentable signed quotients are outside this study. A rounding mode is a semantic decision distinct from machine representability, and a correctly implemented rounding mode is not necessarily appropriate for every consumer.

## 2. Actual host C++23 experiment

[Original scalar witnesses](R033-rounding.cpp), [host oracle](R033-host.cpp). GCC 14.2 and Clang 17, each -Os and -O1 with nonrecovering UndefinedBehaviorSanitizer. Four actual compile/run profiles returned zero with identical stdout and no reported sanitizer diagnostic. Source Git blobs and SHA256 verified against local files; executable hashes retained.

Four candidates: truncation, floor, nearest with ties away from zero, nearest with ties to even. All accept a positive denominator as a precondition. The witness avoids doubling a 32-bit remainder; the independent host oracle uses widened arithmetic and a magnitude-based quotient. Exhaustive within the bounded grid of numerators -4096 through 4096 and denominators 1 through 256, plus 187 selected full-width boundary pairs. All four candidates match their separate mathematical oracles for every tested input. The grid is exhaustive only within those bounds.

| Domain | Pairs/profile | Nonintegral | Exact half ties | Away vs even differ | Trunc vs floor differ | Trunc vs even differ |
|---|---:|---:|---:|---:|---:|---:|
| grid | 2097408 | 2047208 | 22272 | 11196 | 1023604 | 1015576 |
| edges | 187 | 130 | 11 | 6 | 67 | 35 |

Total 8,390,380 repeated host input evaluations and 33,561,520 candidate-to-oracle checks. Different outcomes across rounding policies are expected mathematical differences, not failed assertions. Selected edge values include INT32_MIN and INT32_MAX with positive divisors, never the invalid minimum/-1 case. A symmetric input grid yields zero aggregate signed error numerators for truncation and both nearest modes, but individual errors remain; floor has a negative aggregate. The error numerator is q*d-n, so summation over varying denominators is not a normalized mean quotient error or physical bias. The asymmetric edge set has different totals.

## 3. Actual RV32 object evidence

Generic Clang 17, RV32IMC/ILP32, GNU C++23, freestanding, exceptions/RTTI disabled, function/data sections, -Os and -O2. Two ELF32 RISC-V ET_REL objects with zero entry and no program headers; identical SHA256 and empty undefined symbol sets. Eight function observations.

| Function | Bytes | Static instruction count |
|---|---:|---:|
| trunc_q | 6 | 2 |
| floor_q | 16 | 6 |
| nearest_away_q | 40 | 14 |
| nearest_even_q | 52 | 16 |

Each function has one DIV instruction. The latter three reconstruct remainder using multiplication and subtraction in the observed code. Nearest-even has three local branch relocations, so raw branch immediates in ET_REL are not resolved final branch targets. These are static instruction counts, not execution-path counts or CPU cycles. No external helper was observed in these two objects; no extrapolation to other architectures, 64-bit division or official SDK cost. The exact instruction encodings are in the receipt.

## 4. Executed independent sequence model

[Original JavaScript model](R033-quantization.js). Enumerate 5^6 sequences of six dimensionless increments in {-2,-1,0,1,2} for each positive divisor in {2,3,4,5,8}. Compare sum of per-step truncations, sum of per-step nearest-even results, truncation of the exact sum, and nearest-even of the exact sum. No feedback, filtering, saturation, controller or physical time modeled. Reference is the exact rational sum. Report error numerator e = integer_result*d - exact_numerator. Across 78,125 sequence/divisor combinations, 312,500 policy evaluations. A separate actual distribution-convolution calculation checks exact/nonzero counts, error signs and maximum absolute numerator error independently of the original enumeration.

| Policy | Exact | Nonzero error | Maximum absolute error numerator |
|---|---:|---:|---:|
| each_trunc | 10993 | 67132 | 12 |
| each_nearest_even | 12083 | 66042 | 12 |
| end_trunc | 22057 | 56068 | 7 |
| end_nearest_even | 22057 | 56068 | 4 |

The aggregate signed error numerator is zero in all four symmetric enumerations, which does not imply absence of individual error. With divisor 3 and six increments of -2, per-step truncation produces zero although the exact sum/divisor is -4. With divisor 4 and six increments of -2, ties-to-even per step also produces zero although the exact ratio is -3. These are invented scalar counterexamples, not control parameters.

End-only truncation has absolute numerator error less than the divisor; end-only nearest has twice the absolute numerator error at most the divisor. Both bounds were checked on every modeled sequence. Aggregated maxima across different divisors are numerator magnitudes, not directly comparable physical errors. Retaining an exact intermediate total may require a different width, lifetime or resource budget; that is an independent range proof and measurement question, not a selected design.

## 5. Reproduction and acceptance boundaries

Host:
```sh
for c in g++ clang++; do
  "$c" -std=c++23 -Wall -Wextra -Werror -Os R033-rounding.cpp R033-host.cpp -o host-os && ./host-os || exit 1
  "$c" -std=c++23 -Wall -Wextra -Werror -O1 -fsanitize=undefined -fno-sanitize-recover=all R033-rounding.cpp R033-host.cpp -o host-ubsan && ./host-ubsan || exit 1
done
node R033-quantization.js
```
RV32 compile-only:
```sh
for opt in Os O2; do
  clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -"$opt" -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -c R033-rounding.cpp -o "rv-$opt.o" || exit 1
  readelf -h -Ws "rv-$opt.o"
  nm -u "rv-$opt.o"
  llvm-objdump -dr "rv-$opt.o"
done
```

Define independent numeric units, range, rounding ties, saturation and error bounds before any future design selection. Compare equivalent semantics in official target resource measurements. Do not assume per-step rounding is interchangeable with end-only rounding, or that symmetric aggregate error establishes individual validity. No firmware, actual control algorithm, physical threshold, production rounding policy, new OEM decompilation, target execution, deployment, standards/certification survey or P0 closure. [Machine-readable measured receipt](R033-evidence.json). Independent Clean-Room Firmware remains mandatory.
