# THERMION — Agent 98 R020 | Floating-point validity predicates and compiler assumptions

**Date:** 2026-12-24  
**Baseline:** [1dca2fe691f0766b57087f1c3add0a2bb6581f06](https://github.com/decopa-eng/THERMION/tree/1dca2fe691f0766b57087f1c3add0a2bb6581f06)  
**Status:** ACTUAL HOST EXPERIMENT COMPLETE / TARGET AND PRODUCT ACCEPTANCE OPEN

## 1. Distinct research objective

Agent 00 already investigated selected OEM ADC calibration arithmetic, filter workload and publication validity. R019 studied time and conversion boundaries. R020 adds independent numeric validity-predicate behavior under compiler optimization assumptions. No OEM formula, table, thresholds, implementation or binary was copied. No product flag changes or safety-policy decisions are made.

Public reference: [GCC 15.2.0 optimization options](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Optimize-Options.html) documents assumptions made by finite-math-only and the broader fast-math options, including changes to floating-point semantics. The [public C++ language draft, conv.fpint](https://eel.is/c++draft/conv.fpint) distinguishes truncation from representability; converting to an integer when the truncated value is not representable has undefined behavior. These references establish language/compiler contracts, not the effective SDK configuration.

## 2. Actual host experiment

The [original C++23 source](R020-numeric-probe.cpp) was compiled and executed in a local container with GCC 14.2.0, x86_64-linux-gnu. Six separate builds, all six processes returned success. The same source samples both binary32 signs, all 256 exponent fields and seven fraction patterns. There are 3,584 distinct input patterns, including 12 NaN encodings and two infinities. This is not exhaustive binary32 coverage. The fixture uses volatile integer input and an integer-only expected-value oracle, then passes the bit-cast float to five predicates. No heater, sensor, SDK or device is accessed.

The invented closed interval [-1,1] is solely a test domain, not a physical range. The fifth predicate tests mathematical int32 representability for binary32 input using widened bounds [-2^31,2^31); no float-to-int cast is performed. The oracle counts 1,780 interval-eligible and 2,213 int32-eligible patterns. All profiles compare the same input set.

| Profile | isfinite false accepts | Negated outside-range false accepts | Ordered interval false accepts | Finite + negated range false accepts | Widened int32 range false accepts |
|---|---:|---:|---:|---:|---:|
| strict_O2 | 0 | 12 | 0 | 0 | 0 |
| size_Os | 0 | 12 | 0 | 0 | 0 |
| finite_only | 14 | 0 | 0 | 0 | 0 |
| fast_math | 14 | 0 | 0 | 0 | 0 |
| fast_no_finite | 0 | 12 | 0 | 0 | 0 |
| strict_LTO | 0 | 12 | 0 | 0 | 0 |

No false rejections observed in these samples. Six host runs, 21,504 profile-input evaluations, 107,520 predicate comparisons (five per evaluation). These are not distinct product tests. File sizes and SHA256 values are recorded for the actual host binaries, not target Flash/RAM. No binaries published.

## 3. Observations and evidence limits

1. In ordinary O2, Os and LTO profiles, the negated outside-range expression incorrectly admits all 12 sampled NaNs. NaN comparisons are unordered; negating a pair of outside comparisons does not establish interval membership.
2. Under finite-math-only or fast-math, the measured isfinite predicate incorrectly returns true for all 14 nonfinite encodings. Passing these encodings violates the compiler's assumed finite domain; this is a negative contract witness, not a portable expectation for behavior outside that domain.
3. The negated range expression happens to reject all sampled NaNs in those two profiles. This is not a safety guarantee: the result differs under ordinary semantics and relies on compilation assumptions. Do not adopt these flags to make a weak predicate appear correct.
4. Ordered interval and widened int32 predicates match the oracle for this sample under all six builds. The combined finite + negated predicate also matches. These observations do not prove general correctness under relaxed math, across compiler versions, link-time transformations, target math libraries or changed inputs.
5. Adding -fno-finite-math-only after -ffast-math restores the observed finite classification in this fixture; it does not restore all ordinary floating-point semantics. No recommendation to use that combination.
6. Binary32 spacing near INT32_MAX means the upper endpoint 2^31 is exactly representable but not int32 representable. Widened explicit exclusive bounds distinguish this edge. The test never executes an invalid conversion. Numeric representability is distinct from physical validity, data freshness or authorization.
7. The fixture includes signaling and quiet NaN bit encodings, signed zero and subnormal patterns. Floating exception flags, trap behavior, denormal flushing, rounding mode, calibration error propagation, ordering under saturation and ABI representation are not verified.

## 4. Reproduction and independent evidence objectives

Compile the exact published source with common flags -std=c++23 -Wall -Wextra -Werror and each of the following: -O2; -Os; -O2 -ffinite-math-only; -O2 -ffast-math; -O2 -ffast-math -fno-finite-math-only; -O2 -flto. Execute only the host fixture. Source Git blob faddd94d31555eb0e0242bf33b5efa3cc381394e, SHA256 fe0aa2a0796f389c1f56717fca5ed933a55b759db4768a21db9a32d106887e37; exact local source identity verified against the committed Git blob. All numerical values originate from the actual local run.

- Audit effective target compile flags per translation unit, dependencies and LTO, and ensure numeric-validation preconditions cannot be invalidated by optimization assumptions.
- Independently specify handling of invalid numeric observations, with physical validity, range, freshness and output permissions as distinct evidence. No implementation or range selected by this report.
- Test conversion boundaries before narrowing, including representability after scaling, invalid inputs, signed/unsigned destination differences and failure propagation. Do not execute undefined casts in product or tests.
- Qualify actual ESP-IDF/Picolibc/GCC target numeric semantics separately. No claim of target validation, physical accuracy, real-time or safety acceptance based on host output.

[Machine-readable actual run receipt](R020-evidence.json). Independent Clean-Room Firmware remains mandatory; all physical P0 conditions preserved. No new OEM disassembly, final product build, target execution, deployment, standards/certification survey or policy change.
