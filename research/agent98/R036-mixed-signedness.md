# THERMION — Agent 98 R036 | Mixed signedness, mathematical ordering and domain validation

**Date:** 2026-12-24  
**Baseline:** 6482b2e2ae33262270b691554bc98f3608c8427d  
**Status:** ACTUAL HOST AND GENERIC RV32 OBJECT EXPERIMENT COMPLETE / OFFICIAL TARGET ACCEPTANCE OPEN

## 1. Independent scope

R020 examined floating-point validity, R032 examined integer narrowing and sum/capacity predicates, and R035 investigated division code generation. R036 isolates a different problem: comparing a signed observation with an unsigned bound. The mathematical ordering relation and acceptance of a nonnegative quantity below a bound are deliberately distinct. No OEM threshold, private schema, filter or control algorithm is used.

Public C++23 draft references: [usual arithmetic conversions](https://timsong-cpp.github.io/cppwp/std23/expr.arith.conv), [integral promotions](https://timsong-cpp.github.io/cppwp/std23/conv.prom), [integer comparison functions](https://timsong-cpp.github.io/cppwp/std23/utility.intcmp). In the tested equal-width int/unsigned-int pair, usual arithmetic conversions convert the signed operand to unsigned. In the tested signed-char/unsigned-char pair, both operands promote to int. A mathematically correct comparison does not itself establish that the observation belongs to a nonnegative application domain.

## 2. Actual host verification

[Original scalar witnesses](R036-compare.cpp), [host oracle](R036-host.cpp), [reproducer](R036-run.py). Four actual local GCC 14.2 and Clang 17 C++23 compile/run profiles, Os and O1 with nonrecovering UBSan; all returned zero and emitted identical stdout, no diagnostic. All three source Git blob identities match the exact local files. The ordinary mixed comparison deliberately suppresses the sign-compare warning only for that witness; no product warning suppression is proposed.

The independent 64-bit signed mathematical oracle is a<b; a separate domain oracle requires a>=0 and a<b. For each large-domain input, evaluate ordinary mixed comparison, explicit unsigned conversion, sign-aware mathematical comparison, widened comparison, nonnegative-domain comparison and host std::cmp_less. The harness verifies ordinary/cast equivalence, mathematical-oracle agreement for sign-aware/widened/std::cmp_less and domain-oracle agreement for the explicit nonnegative variant. It measures discrepancies of the ordinary mixed comparison against both reference relations. The small pair experiment compares the actual promoted expression against the int oracle.

| Domain | Evaluations per profile | Mathematical false rejects of mixed comparison | Nonnegative-domain false accepts of mixed comparison |
|---|---:|---:|---:|
| All signed/unsigned 8-bit pairs (small promoted expression) | 65,536 | 0 (mathematical oracle) | Not measured |
| Signed 16-bit value grid x 16 selected unsigned 32-bit bounds | 1,048,576 | 425,990 | 98,298 |
| 21 selected signed 32-bit values x same 16 bounds | 336 | 135 | 25 |

No mathematical false accepts or nonnegative-domain false rejects of the ordinary mixed comparison were observed in either large-domain sample. The two error counts are relative to different predicates: a negative observation is always mathematically less than a nonnegative bound, but is always outside the nonnegative domain. The counts must not be added as unique failures. Some boundary inputs overlap with the grid. Across four profiles: 4,457,792 repeated input evaluations, 25,436,032 candidate function evaluations. The latter counts all six candidate function calls per large input and one per small input, not independent oracle assertions. Independent interval arithmetic and BigInt enumeration reproduce all aggregate counts. This is not exhaustive int32/uint32 coverage.

Two illustrative invented scalar cases: a=-1,b=0 is mathematically true but the ordinary mixed comparison returns false. With a=-2,b=4294967295 the ordinary mixed comparison returns true even though the nonnegative-domain predicate is false. No memory access or control decision is modeled. An unsigned conversion is defined behavior, so UBSan silence does not certify the intended relation. A library comparison such as std::cmp_less can provide mathematical ordering but does not by itself check a nonnegative-domain precondition.

## 3. Actual generic RISC-V object analysis

Two Clang 17 RV32IMC/ILP32 GNU C++23 compile-only objects, Os/O2, freestanding, exceptions/RTTI disabled, function/data sections. Both have identical SHA256 0993b5244e4ea70b2cc6a5cb11a0f58b0b61f6772a94cbb9f397dd62f972f241, ELF32 RISC-V ET_REL, zero entry and program headers, and no undefined symbols. Twelve static function observations. Instruction encodings and sizes transcribed from actual readelf and llvm-objdump output.

| Function | Bytes | Static instructions | Meaning |
|---|---:|---:|---|
| mixed_lt | 6 | 2 | Ordinary converted unsigned comparison |
| cast_lt | 6 | 2 | Explicit unsigned conversion and comparison |
| math_lt | 12 | 4 | Mathematical ordering |
| wide_lt | 18 | 6 | Mathematical ordering via int64 |
| nonnegative_lt | 16 | 5 | Explicit nonnegative domain plus bound |
| small_lt | 6 | 2 | Promoted signed comparison |

The ordinary and cast forms have identical instruction encodings (SLTU, RET); small_lt uses SLT, RET. The sign-aware mathematical witness adds a signed sign test and OR. The domain witness combines sign and unsigned tests using AND. Widened comparison includes one local R_RISCV_RVC_BRANCH relocation at offset 4 with section-local target offset 12. Its displayed immediate is not a resolved final instruction address. No external arithmetic helper is observed for the widened expression. No target std::cmp_less implementation compiled. Static counts are not cycles or final image size; equivalent semantics must be maintained when comparing costs.

## 4. Reproduction and acceptance

Run `python3 R036-run.py` in the research directory on a host with the listed compilers and ELF tools. It creates local out/ objects and host executables, emits a JSON receipt, and checks host result agreement and relocatable ELF identity. No target executable or device operation. [Measured evidence](R036-evidence.json) includes exact source, host binary and RV32 object hashes and independently verified counts.

Independent acceptance objectives: identify the intended mathematical relation, the valid domain and separate validity state at each signed/unsigned boundary; review promotions and explicit conversions; verify boundary cases including negative observations and upper unsigned bounds; measure matched semantics under the actual official SDK before selecting a formulation. No production threshold, parser, filter, control policy or compiler flag chosen. No new OEM decoding, official SDK build, final target link, physical measurement, firmware, deployment, standards/certification survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
