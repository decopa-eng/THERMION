# THERMION — Agent 98 R032 | Integer range arithmetic and premature narrowing

**Date:** 2026-12-24  
**Baseline:** [b78a533ea27ce752116854e900b1d74bf73f727c](https://github.com/decopa-eng/THERMION/tree/b78a533ea27ce752116854e900b1d74bf73f727c)  
**Status:** ACTUAL HOST EXECUTION AND GENERIC RV32 OBJECT EVIDENCE COMPLETE / OFFICIAL TARGET ACCEPTANCE OPEN

## 1. Distinct scope

Agent 00 Stage 56 studies selected ADC arithmetic and a raw-count accumulation envelope. R019 studies duration conversion overflow, R021 floating-point validity and R015 wide-division provider costs. R032 isolates a different mathematical predicate: whether the sum of two nonnegative quantities is at most a capacity. The examples are invented scalars, not a vendor record, parser, allocation size or control algorithm. No new OEM decoding.

Public references: [C++23 draft conversions](https://timsong-cpp.github.io/cppwp/std23/conv) (integral promotions and modulo-width conversion), [GCC overflow built-ins](https://gcc.gnu.org/onlinedocs/gcc/Integer-Overflow-Builtins.html), and [GCC 15.2 source documentation](https://gnu.googlesource.com/gcc/+/refs/tags/releases/gcc-15.2.0/gcc/doc/extend.texi). The built-in computes in conceptual infinite signed precision, writes the converted result and reports whether it is representable. It is a compiler extension, not an ISO C++23 API. Unsigned arithmetic and narrowing can be defined yet fail the intended mathematical predicate.

## 2. Actual host execution

[Original predicates](R032-range.cpp), [host fixture](R032-host.cpp). Four builds and executions: GCC 14.2 and Clang 17, each -Os and -O1 with nonrecovering UBSan. All exit zero with identical two-line stdout. Both source Git blob identities match the exact local sources. No sanitizer diagnostic observed. No signed overflow or invalid access intentionally executed.

For every ordered triple of 8-bit inputs a, b, cap (256^3), compare premature narrowing of a+b to the promoted sum predicate, against an exact host unsigned sum. For each of 16 selected unsigned 32-bit boundary values in each input position (16^3), compare wrapped addition, guarded subtraction, wide addition and the checked-add compiler extension against a 64-bit sum oracle. The selected values are listed in the source and receipt; this is not exhaustive 32-bit testing.

| Domain | Triples per profile | Candidate | False acceptances | False rejections |
|---|---:|---|---:|---:|
| 8-bit exhaustive | 16,777,216 | narrow8 | 5,592,320 | 0 |
| 8-bit exhaustive | 16,777,216 | promoted8 | 0 | 0 |
| 32-bit selected | 4,096 | wrapped32 | 768 | 0 |
| 32-bit selected | 4,096 | subtract32 | 0 | 0 |
| 32-bit selected | 4,096 | wide32 | 0 | 0 |
| 32-bit selected | 4,096 | builtin32 | 0 | 0 |

Actual input evaluations across four profiles: 67,125,248; candidate predicate comparisons 134,283,264 (excluding oracle computation). Same inputs repeat across profiles. Independent arithmetic verification: for 8-bit sums s from 256 through 510, there are 511-s ordered pairs and 512-s capacities that accept the wrapped result, giving 5,592,320. For the selected 32-bit set, 81 ordered operand pairs overflow; a separate BigInt count of selected caps greater than or equal to the wrapped value gives 768. These independent counts match the actual host outputs.

A boundary illustration: a=255, b=1, cap=0; premature narrowing produces zero and incorrectly accepts, whereas the promoted sum is 256. The analogous unsigned 32-bit case uses a=4294967295, b=1, cap=0. These are not memory accesses or exploit demonstrations. Sanitizers need not diagnose defined wrapping: a clean UBSan run does not establish the desired mathematical relation.

For nonnegative a,b,cap in the selected unsigned domain, if a exceeds cap then the exact sum exceeds cap; otherwise b <= cap-a is equivalent to the exact sum predicate. Widening both terms through the usual conversion to a 64-bit addition permits the full 32-bit sum without overflow; checked addition separately detects representability before comparing. No choice of implementation is made here.

## 3. Actual RV32 code generation

Two generic Clang 17 compile-only objects, RV32IMC/ILP32, GNU C++23, -Os/-O2, no exceptions or RTTI, freestanding and function/data sections. Both headers are ELF32 RISC-V ET_REL, zero entry, zero program headers. Both have empty undefined-symbol sets and identical SHA256. Actual readelf symbol sizes and llvm-objdump instruction encodings:

| Function | Bytes | Static instruction count |
|---|---:|---:|
| narrow8 | 16 | 5 |
| promoted8 | 12 | 4 |
| wrapped32 | 12 | 4 |
| subtract32 | 18 | 6 |
| wide32 | 18 | 6 |
| builtin32 | 18 | 6 |

The early narrowing adds an AND mask in the 8-bit witness. For 32-bit exact predicate variants, the guarded subtraction, widened sum, and checked addition all produce 18 bytes / six instructions in both optimization profiles, without an external arithmetic helper in these isolated objects. The widened and builtin versions use an unsigned carry comparison rather than an observed wide-add helper. Their code encodings are not identical. This is evidence for selected compiler-generated functions only, not a universal cost claim or proof of final SDK provider selection.

## 4. Reproduction

In the directory containing the two published sources, build and run the host fixture with each compiler:
```sh
for c in g++ clang++; do
  "$c" -std=c++23 -Wall -Wextra -Werror -Os R032-range.cpp R032-host.cpp -o host-os && ./host-os || exit 1
  "$c" -std=c++23 -Wall -Wextra -Werror -O1 -fsanitize=undefined -fno-sanitize-recover=all R032-range.cpp R032-host.cpp -o host-ubsan && ./host-ubsan || exit 1
done
for opt in Os O2; do
  clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -"$opt" -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -c R032-range.cpp -o "rv-$opt.o" || exit 1
  readelf -h -Ws "rv-$opt.o"
  nm -u "rv-$opt.o"
  llvm-objdump -dr "rv-$opt.o"
done
```
Exact source and observed binary hashes and instruction encodings are recorded in [R032-evidence.json](R032-evidence.json). No binaries published.

## 5. Independent acceptance objectives

- Inventory actual intermediate types, promotion, explicit narrowing and representability checks before using counts, capacities or lengths in any future independently designed interface. Mathematical intent and C++ defined behavior are separate.
- Test boundary cases and independently verify the relevant domain; do not extrapolate the 8-bit exhaustive result to a whole product parser or assume all 32-bit combinations executed.
- Compare actual official target code and linked cost with matched semantics before selecting an arithmetic formulation. No code size, latency, physical protection or application readiness claim follows from these isolated functions.
- Preserve all existing physical safety gates and the independent implementation boundary. No firmware, product flags, parser implementation, deployment, standards/certification survey, new OEM decompilation or P0 closure.

Independent Clean-Room Firmware remains mandatory.
