# THERMION — Agent 98 R047 | CPU runtime measurement validity and accounting boundaries

**Date:** 2026-12-24  
**Baseline:** bfe5a30ef41b6f83793e4e26604cba2749dadc31  
**Status:** PINNED SDK CONTRACT AND EXECUTED FINITE ACCOUNTING WITNESSES COMPLETE / ACTUAL CPU MEASUREMENT OPEN

## Scope

R004 examined resource observation; R019 time domains; R025 task progress; R045 PM lock residency. R047 is distinct: validity of CPU runtime-stat instrumentation and the difference between committed scheduler counters, elapsed time and cycles. The following pinned project records were screened:

- [R004-resource-measurement.md](R004-resource-measurement.md) — c6a3155f9206b51f8ff6fdb4f8a18bfbb31383ad
- [R019-time-domain-boundaries.md](R019-time-domain-boundaries.md) — b3d0e70c1955c170f167866ee166ff6302048a57
- [R025-progress-priority.md](R025-progress-priority.md) — 1610df8a0b71f268233060ce3da295e2ba654eab
- [R045-pm-lock-residency.md](R045-pm-lock-residency.md) — c3735cd81fa734780a03efdc5967b0d9f7f19d42
- [OPTIMIZATION-PROGRESS.md](OPTIMIZATION-PROGRESS.md) — 97f16f2ed0f184f6d4c1ea17c1b6395c8605c1fb

## Pinned SDK contract and source-level findings

- [components/freertos/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/Kconfig) — 7df72816bff068275caf7593f3f2afaf35789462, lines 289–317,512–540
- [components/freertos/config/include/freertos/FreeRTOSConfig.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/config/include/freertos/FreeRTOSConfig.h) — 4634a2dec086b823e4994e2dad391ead7cc5180e, lines 160–177
- [components/freertos/FreeRTOS-Kernel/tasks.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/tasks.c) — ee5b800eabd136efded02fdcfb179f6a07ef4495, lines 2970–3045,3669–3697,4680–4697
- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — a52179fccd3abb2515e13a7e5e153239a7d1a181, lines 162–172,1654–1686
- [components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h) — 462fd852e6dba6f216e12fdf85b4d622b4465956, lines 604
- [components/freertos/FreeRTOS-Kernel/portable/riscv/port.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/port.c) — 61c02998fb700d614c0e5cc1b3a5c9acdba8500b, lines 946–957
- [docs/en/api-guides/performance/speed.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/speed.rst) — e632a3f4d3f4a224b2d1f276bed33beb6bc5fa6a, lines 71

Runtime statistics default off, select trace and formatting facilities when enabled, and expose U32/U64 counter types. The Kconfig clock help describes both sources as 32-bit and states overflow validity limits; the examined non-SMP RISC-V port returns esp_timer_get_time converted to configRUN_TIME_COUNTER_TYPE, with a zero return in its alternate branch. The CPU-clock selection is gated by FREERTOS_SYSTICK_USES_CCOUNT. Therefore the generic help is not sufficient to establish the actual C3 timer width or available clock source. An effective configuration and compiled target receipt would be required for a U64 claim. No config changed here.

The examined kernel increments the switched-out task's accumulated counter only if the newly read total is strictly greater than the saved switch-in value, then updates the saved value. It explicitly documents no overflow protection. Reading task status copies the accumulated TCB counter; the system-state API walks task lists under a kernel critical/suspend wrapper and separately reads the total counter. Its header describes debugging use and potentially extended scheduler suspension, and zero returned records when the buffer is too small. A successful array-size check does not establish a nonperturbing snapshot, a complete task lifetime identity, or an accounting boundary at the same instant for every field. Raw task handles and names alone do not establish continuity across deletion/recreation. The current uncommitted interval and instrumentation overhead must be considered. This is source inspection, not a measured overhead.

## Executed original accounting witnesses

[Original model](R047-runtime-accounting.js), [evidence](R047-evidence.json). Final published function executed and returned identical counts to the initial execution. A concurrent repository head update caused a write conflict on the first publication; refreshed and reran, exact readback verified. No SDK calls or target operation.

### Counter wrap

For each modulus M in {8,16,32}, enumerate all start values and durations 1..2M-1. Compare the strict increasing guard abstraction (zero otherwise) and a modulo delta to the exact duration. Independently check the short guard mismatches M(M-1)/2 and all M^2 duration>=M cases for modular ambiguity.

| Modulus | Pairs | Guard mismatch | Modulo mismatch | Short guard mismatch | Short modulo mismatch |
|---:|---:|---:|---:|---:|---:|
| 8 | 120 | 92 | 64 | 28 | 0 |
| 16 | 496 | 376 | 256 | 120 | 0 |
| 32 | 2016 | 1520 | 1024 | 496 | 0 |

Total 2632 input pairs. Modular subtraction can recover durations strictly below the modulus in this abstraction, but cannot restore a missing whole wrap or the kernel's already discarded interval. Do not post-process corrupted scheduler counters into a valid measurement without independent evidence. Pure U32 arithmetic at 1 MHz gives 4294.967296 seconds per wrap; hypothetical constant 80/160 MHz cycle counters wrap in 53.6870912/26.8435456 seconds. These values are arithmetic, not actual configured C3 statistics clock selections, and not a product uptime limit.

### Deferred accounting and snapshot boundaries

Enumerate every binary task identity sequence of eight slots (256 schedules), with two persistent tasks and a switch only on identity change. Snapshot at boundary t after t slots and before any switch at t. The ongoing run remains uncommitted until a switch. Compare raw committed-counter delta to exact slot ownership for all 36 positive windows per schedule. Check conservation of committed plus pending at every step and partition counts.

| Metric | Count |
|---|---:|
| schedules | 256 |
| windows | 9216 |
| exactBoth | 986 |
| mismatchEither | 8230 |
| sumUnder | 5102 |
| sumEqual | 2598 |
| sumOver | 1516 |
| maxAbsTaskError | 8 |
| maxAbsSumError | 8 |

Of 9216 windows, 8230 differ on at least one task. The sum can undercount or overcount because previously pending work may be committed inside a later window; equality of aggregate sum alone does not establish per-task validity. Maximum error 8 invented slots. This is a deliberately bounded accounting witness, not a simulation of the real kernel's same-task context switches, interrupts, sleep, task creation/deletion, or actual instrumentation. No probabilities or target errors inferred.

### Time versus cycles

For positive durations 1..8 and constant per-task frequencies chosen independently from 80/160 MHz, 256 arithmetic cases compare task A elapsed share x/(x+y) to cycle share fA*x/(fA*x+fB*y). Maximum absolute share difference is 0.17156862745098045 (17.1569 percentage points) in this invented finite grid. Equal duration at 80/160 gives 50% elapsed share each but cycle shares 1/3 and 2/3. No dynamic clock transition, energy, measured workload or C3 clock-selection claim.

## Acceptance

Before OPT-CPU-03: require effective stats configuration, time base and width, a valid no-wrap/epoch policy, task identity continuity, accounting boundaries, buffer sufficiency, measurement overhead paired against the same uninstrumented workload, actual CPU/latency metrics and thermal deadline coverage. Track missing data explicitly; do not treat zero rows or residual counter discrepancy as idle. Preserve physical safety and independent network/control isolation. No arbitrary CPU frequency, stats sampling rate, task stack reduction, firmware or deployment approved. No actual CPU measurements or new OEM decoding in this round.

## Progress

The fixed [optimization evidence index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%); the new evidence strengthens existing CPU-01/02 only. No final linked image, matched target runtime or physical acceptance checkpoint closed. Independent Clean-Room Firmware mandatory.
