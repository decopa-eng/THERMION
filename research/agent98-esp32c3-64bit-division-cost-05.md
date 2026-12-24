# Agent 98 — ESP32-C3 64-bit Division Runtime Cost and ADC Calibration Boundary 05
Date: 2026-12-24
Target: ESP32-C3 / ESP-IDF v6.1.1 ROM symbol interface
Primary-image analyst record: 04.00.00.02, pinned snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241
Status: call count and ROM symbol identity corroborated; cycle cost and operand-range proof remain open

## 1. New finding

Stage 56's existing primary-image analysis records a five-term ADC calibration callback with five unsigned 64-bit division calls on the selected nonzero calibration path. The selected two-channel acquisition batch invokes calibration ten times, yielding a derived upper count of 50 calls to the 64-bit division helper for the selected normal batch.

The existing call target is 0x400008ac. The ESP-IDF v6.1.1 ESP32-C3 ROM libgcc linker interface maps 0x400008ac to __udivdi3.

This is a materially different hotspot from Stage 54's floating-point helper inventory:
- Stage 54: up to 230 selected floating-helper calls per completed two-channel populated-ring batch, plus two conversions.
- Stage 56: up to 50 selected unsigned 64-bit division helper calls per ten calibration callbacks in the selected five-term path.
- These are static call counts of different operations. They must not be added and represented as cycles, CPU percentage, or WCET.

## 2. Evidence chain

### 2.1 Existing Stage 56 primary-image evidence

Canonical project record:
- research/adc-calibration-arithmetic.md
- research/adc-calibration-arithmetic-evidence.json

The structured evidence records:
- Target image: 04.00.00.02.
- Source blob: 5ec0b14457892932d9faf7d2a1d7c184c2e8513e.
- Calibration callback entry: 0x4206d8bc.
- First division callsite: 0x4206d968.
- Loop division callsite: 0x4206da04.
- Division target: 0x400008ac.
- Selected nonzero five-term callback division count: 5.
- Selected batch calibration calls: 10.
- Selected batch divisions: 50.

Stage 56 also identifies a conditional callback local frame and dynamic-array span. Its 160-byte selected frame-span arithmetic excludes nested callees, interrupt frames and caller stack; it is not a runtime high-water mark. The division count likewise excludes other calls and does not quantify their execution time.

### 2.2 Exact ESP32-C3 ROM symbol identity

Pinned ESP-IDF v6.1.1 linker source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld

The file assigns:
- __udivdi3 = 0x400008ac.

The GCC libgcc runtime names __udivdi3 as the unsigned 64-bit integer division helper. The mapping is an exact public ROM symbol attribution for the selected address. It does not reveal call operand values, runtime branch path, cycle count, or the exact implementation body inside mask ROM.

ESP-IDF's target-specific configuration states that ESP32-C3 is RV32IMC and has no A extension; the ROM capability header exposes software-float support and the ROM linker interface exposes the libgcc helper symbols. A 64-bit divide on this 32-bit target is a software runtime operation, not a single native 64-bit divide instruction.

References:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/esp_rom_caps.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld
- https://gcc.gnu.org/onlinedocs/gccint/Libgcc.html
- https://github.com/gcc-mirror/gcc/blob/master/libgcc/config/riscv/div.S

The public GCC source is used only to corroborate the runtime helper family and general RV32 software division context. It is not evidence that the ESP32-C3 mask-ROM implementation is byte-identical to current GCC source.

## 3. Why this matters for the optimization plan

### 3.1 Fixed-point conversion is not automatically division-free

A fixed-point representation can reduce floating-point helper calls but may still perform integer division. If the arithmetic keeps 64-bit operands or a 64-bit quotient, the compiler can continue emitting a 64-bit division helper.

Therefore:
- Do not describe fixed-point as an automatic CPU optimization.
- Do not claim that replacing float with integer eliminates the runtime cost.
- Reinspect the independent target ELF/map and compiler-generated call graph after any arithmetic rewrite.
- Count helper calls by symbol and operand width, then measure the exact target workload.

### 3.2 A possible 32-bit narrowing needs a proof, not an intuition

Stage 56's separate synthetic arithmetic check establishes that the sum of five raw 12-bit values has a maximum of 20,475 and fits in 15 unsigned bits or 16 signed bits. That result is limited to the raw-count sum.

It does NOT establish that:
- calibration numerator and denominator are both 32-bit bounded;
- intermediate products cannot overflow 32 bits;
- signedness and rounding remain equivalent;
- offsets, coefficients or error-correction terms fit the same bound;
- the full callback's division can be replaced by a 32-bit operation.

Before considering narrowing, independently prove for every input and configuration:
1. Exact numerator and denominator expressions.
2. Maximum and minimum value after each multiply, add, shift and subtract.
3. Signedness, absolute-value and sign restoration behavior.
4. Zero denominator and invalid coefficient handling.
5. Rounding/truncation behavior, including negative intermediates.
6. Full legal raw input, attenuation, calibration-version and eFuse/reference envelope.
7. Overflow behavior and every error exit.

Only if both operands and the desired quotient/remainder semantics are proven within a narrower domain can a 32-bit implementation be considered. Validate against a bit-accurate reference model and measured physical calibration data.

### 3.3 Division strength reduction may be possible only with invariant divisors

Potential independent compiler-level opportunities, subject to actual source and ELF evidence:
- Constant divisor: compiler may replace division with a multiply/shift sequence.
- Invariant divisor in a loop: compute reciprocal/preconditioned state outside the loop if exact quotient semantics can be maintained.
- Repeated same numerator/divisor: reuse only if data ownership and mutation are proven.
- Bounded small divisor: specialized exact arithmetic may be possible, but requires operand-domain proof.

No evidence currently establishes that any of the Stage 56 divisors are compile-time constants, loop-invariant, or identical between terms. Do not assume strength reduction applies to the observed sites.

## 4. Priority experiment matrix

| ID | Experiment | Required evidence | Rejection condition |
|---|---|---|---|
| DIV64-01 | Isolated target microbenchmark of __udivdi3 | Exact toolchain/ROM, operand classes, cycle distribution, overhead baseline | No stable reproducible improvement or measurement perturbs critical path |
| DIV64-02 | Operand-width proof for calibration divisions | Full dataflow, max/min range, signedness, zero/error semantics, independent raw/eFuse bounds | Any unproven intermediate or out-of-domain input |
| DIV64-03 | Compare 64-bit vs proven 32-bit candidate | Bit-exact oracle, all legal calibration configurations, compiler helper-call diff, target cycles | Any output/state mismatch or overflow risk |
| DIV64-04 | Loop invariant/constant-divisor audit | Exact divisor provenance per callsite and across all callback paths | Divisor varies or transformation changes rounding |
| DIV64-05 | End-to-end ADC batch profile | ISR/task timing, ADC lock wait, calibration and filter timestamps, sample freshness | Control deadline, freshness or fault latency regresses |
| DIV64-06 | Stack and flash impact | ELF/map, stack high-water, IRAM/DRAM/BSS and code size | Increased stack/flash violates budget or protection |

For target microbenchmarks:
- Use inputs that cannot be folded at compile time.
- Benchmark the exact ROM helper path actually selected by the target toolchain.
- Include zero, one, maximum, high-bit-set and representative numerator/denominator ratios.
- Do not divide by zero except in a separate explicitly defined ABI-semantics test.
- Measure both isolated helper latency and whole calibration callback latency.
- Capture median, p95, p99 and observed maximum with sample count and CPU clock state.
- Do not call the observed maximum a formal WCET.
- Keep instrumentation/logging outside the timing interval.

## 5. Interaction with the floating-point investigation

The C3-specific report 04 established:
- hardware F and D extensions absent;
- ROM software float capability present;
- RVfplib capability absent for ESP32-C3 under ESP-IDF v6.1.1;
- exact Stage 54 targets 0x40000770, 0x400007bc and 0x40000824 map to __addsf3, __divsf3 and __gtsf2.

The Stage 56 64-bit integer division is another separate candidate. A future arithmetic rewrite must track the whole compiler-runtime call graph:
- float add/subtract/multiply/divide/compare and conversions;
- 32-bit integer divide/modulo;
- 64-bit integer divide/modulo;
- multiply-high and widening helpers;
- memory copy/zero helpers introduced by temporary arrays or structure operations.

A successful fixed-point rewrite should be judged by its measured total helper cost and end-to-end latency, not only by removal of the three floating-point symbols.

## 6. Clean-room and safety boundaries

- Uses existing THERMION analyst evidence and public ESP-IDF/GCC runtime symbol contracts only.
- No reference firmware code, ROM implementation bytes, disassembly listing or calibration coefficients are copied.
- No claim of measured cycles, CPU savings, calibration equivalence or target WCET is made.
- No production arithmetic, calibration, sensor, task scheduling or safety setting is changed.
- Independent clean-room staffing/review attestation remains open.
- Physical sensor mapping, eFuse/reference accuracy and independent thermal cutoff remain open.

## 7. Conclusion

The Stage 56 division target is now symbol-attributed: 0x400008ac is the ESP32-C3 ROM __udivdi3 helper. The selected normal ADC calibration path carries a derived upper count of 50 calls per two-channel ten-calibration batch.

This makes 64-bit division a priority profiling target alongside software floating point. The next defensible optimization is an exact operand-range proof plus isolated target timing—not a blanket narrowing or fixed-point rewrite.
