# Agent 98 — CPU, Flash and Measurement-Instrumentation Deep Dive 03
Date: 2026-12-24
Target: ESP32-C3 / ESP-IDF v6.1.1
Research posture: independent public-contract research and bounded reconciliation with existing analyst records
Status: desk research recorded; no THERMION target build, timing trace, hardware measurement or product acceptance

## 1. Executive findings

This pass connects the existing Stage 54 ADC/filter workload inventory to the ESP-IDF v6.1.1 speed guide, and defines a measurement stack that avoids confusing CPU cycles, elapsed time, task utilization and instrumented traces.

Highest-value new CPU candidate:
- Stage 54 counts up to 230 selected floating-helper calls per full ten-sample/two-channel batch, plus two post-loop float-to-integer conversions, excluding ADC calibration internals and synchronization.
- ESP-IDF v6.1.1 states that ESP32-C3 float and double arithmetic are software-emulated and very slow.
- Therefore, the ADC/filter/classification path is a priority profiling target. It is not yet proven to dominate CPU time. Do not replace arithmetic with fixed-point until numerical error, filter response, calibration, overflow, rounding and fault propagation are independently tested.

Highest-value measurement correction:
- Cycle-count timing, microsecond elapsed-time timing, task runtime statistics and full system tracing answer different questions.
- A CPU cycle counter is useful for a short run-to-completion code region; it is not a substitute for wall-clock time when the CPU can sleep or when task scheduling matters.
- Tracing every function entry/exit is useful for call-count and hotspot discovery but changes the program being measured. Keep it scoped, compare instrumented and uninstrumented builds, and exclude flash-cache-disabled code.

Highest-value flash finding:
- ESP-IDF already uses per-function/per-data sections and linker garbage collection. Do not add duplicate section flags as though they are new optimizations.
- The linker map is the source of truth for why archive members were included and which input sections were discarded. Cross-reference entries alone do not prove that an object or symbol contributes to the final binary.
- Picolibc is the ESP-IDF default in v6.1.1; the documented "up to 30 KB" saving compares it with Newlib and is not an additional THERMION optimization if Picolibc remains selected.
- LTO is not a universally safe binary-size switch: use selective profiles, inspect custom linker-fragment constraints, and remeasure task stack high-water marks.

## 2. Cross-reference: existing Stage 54 evidence × ESP-IDF v6.1.1 CPU contract

### 2.1 Existing primary analyst evidence

Source record: research/adc-filter-workload.md, Stage 54, THM-RES-092. It is explicitly static evidence from selected official 04.x and 1.0.4 images, not a cycle measurement.

The selected 04.x path contains:
- Two channel records, each with a five-sample rolling ring.
- A rolling mean: sample additions, count conversion and division.
- A 100-entry bounded lookup whose binary-search narrowing requires at most seven midpoint comparisons in the selected structure.
- A full two-channel populated-ring batch with ten loop samples and a selected upper count of 23 direct floating-helper calls per sample.
- Derived selected upper count: 230 floating-helper calls per ten samples, plus two post-loop float-to-integer conversions.
- ADC reads, calibration, filtering and lookup calls also exist; calibration callback internals and lock/conversion latency were excluded.
- A selected outer delay argument of 500 ticks was identified for the 04.x path; its actual cadence depends on scheduler/load and the target tick configuration.

This is a prioritization signal, not a worst-case execution time (WCET), CPU percentage, proof of a complete batch each period, or proof that floating helpers are the dominant cost.

### 2.2 ESP-IDF v6.1.1 execution-cost contract

The ESP32-C3 v6.1.1 Speed Optimization guide explicitly says:
- float arithmetic is emulated in software on ESP32-C3 and is very slow.
- double arithmetic is also software-emulated and very slow.
- Where appropriate, integer/fixed-point representations can be considered.
- Code executed from flash normally uses the flash cache; cache misses can change timing.
- IRAM placement may improve a hot path but consumes limited IRAM and may reduce available DRAM.
- -O2 improves performance for some code but may grow the image; undefined behavior can be exposed by stronger optimization.
- -fjump-tables / -ftree-switch-conversion can help large switch-heavy hot paths when those sources do not need IRAM placement.
- CONFIG_ESP_SYSTEM_HW_STACK_GUARD removal may increase performance under interrupt load, but the guide does not make that an unconditional product recommendation.

Official source:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/speed.html

### 2.3 Fixed-point experiment — strict admission requirements

Do not blanket-convert every thermal calculation to integer arithmetic. Temperature conversion, thermistor interpolation, calibration, filters and threshold comparisons have different error and range requirements.

A valid independent experiment must define, before implementation:
1. Physical quantity and units at every input/output boundary.
2. Input range, invalid/stale/saturated behavior and sensor fault semantics.
3. Fixed-point scale (e.g. milli-units or a power-of-two fractional scale), signed width and intermediate width.
4. Explicit rounding mode, negative-value behavior, overflow detection/saturation and divide-by-zero handling.
5. Quantization and accumulated error bounds for lookup/interpolation and filter outputs.
6. A reference oracle using high-precision arithmetic and independently sourced calibration data.
7. Response-time and fault behavior under the same input vectors.

Required test corpus:
- Minimum/maximum calibrated input.
- Just below/at/above every state threshold.
- Negative and out-of-range intermediate operands.
- Repeated identical values, steps, ramps and noise around thresholds.
- Missing, stale, invalid and intermittent ADC samples.
- Partial-batch failure and restart/reinitialization.
- Long-duration accumulation and wrap/overflow boundaries.

Acceptance:
- All safety-relevant state transitions agree with the independent reference model within predeclared error bounds.
- No stale or invalid sample can be transformed into a valid control input merely because fixed-point conversion is defined.
- Measured worst-case and distribution of execution time improve on the same hardware/configuration.
- Memory, flash, stack and compiler output are compared for the same feature set.
- No reduction in independent hardware cutoff or diagnostic coverage.

## 3. Measurement stack — use the right clock for the right question

### 3.1 Short, CPU-active code region: cycle counter

The v6.1.1 guide recommends cpu_hal_get_cycle_count() from hal/cpu_hal.h for very short timing measurements because its overhead is lower than wall-clock functions. Use it for short code regions that run to completion without yielding or sleeping.

Method:
- Measure the start/end read overhead using an empty measurement envelope.
- Measure the exact same function with identical input/state.
- Repeat enough times to characterize spread; never report only the best sample.
- Separate cold-cache and warm-cache runs where relevant.
- Keep logging and transport outside the timed region.
- Record CPU frequency and power-management state for every run.
- Use a wide enough accumulator and handle counter wrap explicitly.

Do not convert cycles to microseconds using a nominal clock value unless the clock is known to remain constant for the entire interval. DFS or clock changes invalidate a single fixed conversion factor.

### 3.2 End-to-end elapsed time: esp_timer_get_time() or external instrumentation

The v6.1.1 guide documents esp_timer_get_time() as a microsecond-resolution wall-clock timestamp with moderate call overhead. It is better suited to end-to-end latency, waits, task scheduling, asynchronous completion and deadline measurements.

For output or external-device response:
- Prefer a logic analyzer or oscilloscope at the actual pin/peripheral boundary where possible.
- Timestamp software request, output-register action and observed physical transition separately.
- Keep the observation channel independent from the control code.
- Include queueing, lock acquisition, scheduler delay, peripheral transaction and external load response.

A function's CPU-active cycles are not equal to the wall-clock duration of a request that waits for a task, mutex, ISR, DMA completion or radio event.

### 3.3 Task-level CPU utilization: FreeRTOS runtime stats

The v6.1.1 Speed Optimization guide identifies CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS and vTaskGetRunTimeStats() for processor time consumed by each FreeRTOS task.

Use task statistics to discover which tasks consume CPU across a workload window. They do not replace:
- per-event latency,
- deadline misses,
- worst-case execution time,
- ISR time accounting,
- lock wait time,
- task wake-up delay, or
- external physical response time.

For any runtime-stat counter, verify the configured runtime-stat clock source and resolution for the exact target/SDK build. Do not assume the count is microseconds or that the denominator is a stable wall clock.

### 3.4 SystemView / ESP Trace for scheduling and ISR causality

ESP-IDF v6.1.1 tracing supports:
- SEGGER SystemView for FreeRTOS task/ISR behavior.
- Application-level tracing (apptrace) over JTAG or UART.
- USB Serial JTAG transport, using the serial CDC path when it is not already occupied by the console.
- Gcov coverage and function tracing as separate trace consumers.

Use SystemView to identify:
- high-frequency task switches,
- repeated wake/sleep cycles,
- ISR entry/exit and ISR-to-scheduler transitions,
- timer dispatch patterns,
- task blocking and ready-state waits,
- queue/task interaction,
- periodic backlog and priority interference.

The documentation describes the tracing system as low-overhead, not zero-overhead. The trace output transport can itself become a bottleneck. JTAG apptrace is the high-throughput option; UART apptrace is lower throughput and should use a console-independent UART; USB Serial JTAG is unavailable for trace transport if already claimed by the console.

Source:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tracing/index.html

### 3.5 Compiler-instrumented function tracing: use as a diagnostic build

The v6.1.1 function tracing guide establishes:
- -finstrument-functions inserts calls at function entry and exit.
- The esp_trace function hooks forward events to the active encoder.
- Events include raw function and call-site addresses; decoding uses the matching ELF and toolchain prefix.
- Enabling trace hooks alone does not instrument application files; the relevant source files need the compiler flag.
- File/function exclusion flags can scope instrumentation.
- Do not instrument code that runs with flash cache disabled, including IRAM ISRs and SPI flash operations.

Use function tracing to rank function entry counts and discover call relationships. Do not use its measured durations as final release performance. Instrumentation inserts extra calls at each boundary and can change call timing, stack depth, cache behavior, scheduling and output bandwidth.

Use a paired evidence set:
- Release-like baseline build, uninstrumented.
- Diagnostic build, selected component/function instrumentation only.
- Instrumentation-disabled replay to confirm the same high-level workload.
- External/end-to-end timing on the uninstrumented baseline.

Source:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tracing/function-tracing.html

### 3.6 Important ESP32-C3 cycle-count caveat

The v6.1.1 esp_cpu_get_cycle_count() API documents a per-core cycle counter incrementing with CPU cycles. The public API page does not, in the retrieved section, explicitly describe the WFI idle caveat. A later/current ESP-IDF generic system API page identifies ESP32-C3 among targets where the counter stops during WFI. Treat that as a cross-version warning to verify against the pinned v6.1.1 source/header before using the counter for whole-system idle accounting.

Consequence regardless: a CPU-cycle counter is not a wall-clock time source for sleep-inclusive intervals. Use esp_timer_get_time() or a hardware timer for elapsed-time intervals; use the cycle counter for short CPU-active work. Do not derive CPU utilization from cycles elapsed across periods containing WFI.

Current cross-version reference:
https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/system/misc_system_api.html

## 4. Flash-size analysis — what the map can and cannot prove

### 4.1 Section garbage collection is already standard

ESP-IDF v6.1.1 documents that functions and data are compiled into unique sections (-ffunction-sections, -fdata-sections) and the linker uses --gc-sections to discard unreferenced input sections.

Action:
- Do not add those same flags again as a supposed optimization.
- Inspect the final linker map to find retained archive members and discarded sections.
- Verify actual final output section size rather than summing all object-file section sizes.

### 4.2 Linker-map forensic process

The official map contains:
- Archive member included to satisfy a reference (the symbol that caused the object member to be included).
- Discarded input sections.
- Memory configuration.
- Linker script and memory map, showing included symbols, addresses, sizes, archive and object origin.
- Cross-reference table.

Critical interpretation:
- A cross-reference table entry does not prove that the section was retained; that table may also show symbols from discarded sections.
- A member can be included to satisfy one symbol but contribute a different set of retained sections.
- Debug-only ELF sections such as .debug_* do not contribute to the application .bin.
- idf.py size, size-components, and size-files are derived from the linker map and should be retained with the raw map and ELF.

### 4.3 LTO — experiment selectively, never assume global win

The v6.1.1 size guide documents -Os as a size candidate and the Kconfig reference offers the LTO controls for GCC toolchains. LTO can improve cross-translation-unit dead-code elimination/inlining but has important constraints:
- It can increase task stack usage because cross-TU inlining can replace small stack frames with fewer larger frames.
- Components whose functions/data need linker-fragment placement cannot safely be treated as ordinary LTO candidates.
- Enabling LTO for all components can increase image size in some cases; selective component use is more predictable.
- It increases link time and can make debugging harder.

Proposed profiles:
A. Baseline: normal ESP-IDF C++23 target configuration, no LTO changes.
B. Link-only LTO with no broad component opt-in, to establish actual effect.
C. Selective LTO for independent THERMION components with no custom linker fragments.
D. Component compile-time LTO for only the selected candidate components, paired with link-time LTO.

For each profile record:
- Exact compiler and linker version, optimization, LTO Kconfig, component compile flags.
- .bin, partition use, ELF section totals, linker-map retained sections and archive member attribution.
- IRAM/DRAM/BSS and static SRAM.
- Task stack high-water marks and largest call-path stack depth where measurable.
- Unit/host tests and target integration tests.
- Debug symbol/source correlation impact.

A smaller .bin is not a complete win if it causes larger stacks, IRAM overflow, placement changes or worse tail latency.

### 4.4 Picolibc is not a fresh 30 KB opportunity

The v6.1.1 size guide says Picolibc is the ESP-IDF default and can reduce printf family size by up to 30 KB compared with Newlib depending on the application. THERMION's previously selected toolchain direction already specifies Picolibc. Therefore:
- Preserve Picolibc as baseline.
- Do not credit the documented Newlib-to-Picolibc delta again.
- Inspect actual retained printf/scanf features and formatting call paths in the independent ELF.
- Test 64-bit integer formatting, float formatting, C99 formatting and any required API compatibility before considering a more restrictive formatter.
- Prefer reducing unnecessary log volume at compile-time over removing diagnostic information from critical fault paths.

### 4.5 Flash mode and silicon revision are physical compatibility decisions

The v6.1.1 speed guide says QIO/QOUT may nearly double flash instruction/data load speed relative to DIO, but only where both the actual flash component and electrical connections support quad I/O. Do not change flash mode on the basis of chip-family support alone. Verify module/flash part, board routing, bootloader and flash configuration, then perform repeated cold/warm boot and read-integrity tests.

The size guide also documents potential size savings from raising ESP32-C3 minimum silicon revision, especially for Wi-Fi when minimum revision 3 moves functionality to ROM. This is permitted only after the actual silicon revision and product support policy are verified. Do not raise a minimum revision from an assumed board BOM or test sample alone.

## 5. Targeted IRAM allocation — latency versus RAM trade

ESP-IDF v6.1.1 states that frequently executed code can be placed in IRAM to avoid flash-cache miss delays, but IRAM is limited and can reduce DRAM availability.

Prioritize IRAM profiling for:
- thermal acquisition/control deadlines,
- short, frequent ISR-to-worker handoff,
- repeated hot lookup or arithmetic kernels after measurement,
- small code paths whose cache-miss variation is visible in end-to-end timing.

Do not move large general-purpose modules or entire network stacks to IRAM without evidence. Avoid duplicating code, increasing static reservations, and moving mutable/read-only data without checking data placement constraints.

IRAM admission requires:
- hot-path call graph and actual execution frequency,
- measured flash-cache miss/jitter contribution,
- linker placement proof for function and all accessed data,
- confirmation that every callee and literal/constant remains accessible during required cache-disabled phases where applicable,
- static SRAM/IRAM impact,
- before/after tail-latency, stack and flash measurements.

Flash cache disabled operations have strict IRAM/DRAM safety requirements. Non-IRAM-safe interrupts are not executed while cache is disabled; IRAM-safe handlers and every referenced function/data object must be in suitable internal memory. Do not use normal printf in those handlers.

## 6. Ranked CPU/flash experiments

| Rank | ID | Experiment | Potential benefit | Principal risk / proof |
|---:|---|---|---|---|
| 1 | CPU-FP-01 | Profile the selected ADC/filter/lookup path with cycle counter and end-to-end timer; compare fixed-point prototype only after oracle tests | Reduce repeated software-emulated FP cost | Calibration/rounding/overflow/threshold behavior; no accuracy trade |
| 2 | CPU-TRACE-01 | SystemView task/ISR trace over representative steady/reconnect/OTA workload | Identify scheduler, timer, ISR and queue bottlenecks | Trace transport and observer overhead |
| 3 | CPU-TRACE-02 | Narrow -finstrument-functions build for selected application components | Per-function call counts and hotspot ranking | Heavy instrumentation; exclude cache-disabled/IRAM ISR paths |
| 4 | FLASH-LTO-01 | Baseline vs link-only vs selective compile+link LTO | Dead-code elimination/cross-TU optimization | Stack growth, linker fragments, larger image possible |
| 5 | FLASH-MAP-01 | Archive-member and retained-section attribution audit | Find genuinely retained size contributors | Cross-reference table can include discarded sections |
| 6 | CPU-IRAM-01 | Move one proven hot path at a time to IRAM | Reduce cache-related jitter | IRAM/DRAM budget and cache-disabled closure |
| 7 | CPU-FLASH-01 | QIO/QOUT A/B only after flash-chip/board validation | Potential flash execution/read speedup | Incompatible flash can prevent correct boot or operation |
| 8 | CPU-SWITCH-01 | Per-source switch jump-table option on measured large switch paths | Faster dispatch | Size increase, IRAM constraints, code-layout changes |
| 9 | CPU-LOG-01 | Compile-time log-level and tag-cost profile | Less formatting CPU and retained flash | Loss of field diagnostics if applied too broadly |

## 7. Matched measurement and evidence protocol

For every A/B:
1. Freeze and record commit, ESP-IDF exact tag/commit, RISC-V compiler/binutils, build container/tool versions, board/module revision, flash part, silicon revision and sdkconfig hash.
2. Build a baseline and one-variable candidate with identical feature set, security policy and test data.
3. Save full .elf, .map, .bin, idf.py size, size-components, size-files outputs and toolchain/build logs.
4. Capture static IRAM, DRAM, BSS, mapped flash, partition occupancy and archive-member/retained-section differences.
5. Capture CPU cycles for bounded active code, elapsed microseconds for end-to-end events, task runtime stats for utilization, and SystemView for causality.
6. Quantify observer overhead with instrumentation disabled/enabled and retain a release-like uninstrumented timing baseline.
7. Run the same profiles: cold boot, warm boot, idle, sensor acquisition, filter steady-state, threshold transitions, invalid sensor data, printer telemetry, reconnect burst, provisioning, OTA staging and safe fault-injection.
8. Report median, p95, p99, maximum, sample count, frequency/clock state, and test variability; distinguish observed maxima from formal WCET.
9. Confirm task stack high-water marks after LTO, -O2, IRAM movement or arithmetic changes. Do not trim stack in the same experiment.
10. Re-run independent functional/fault tests and compare output traces to an independent reference oracle.

Instrumentation policy:
- Cycle counter for short CPU-active regions.
- esp_timer_get_time() / hardware timer / oscilloscope for elapsed time.
- FreeRTOS runtime stats for task-level processor time.
- SystemView for scheduler/ISR interactions.
- Function tracing only for narrow call-count/hotspot diagnosis.
- No heap-walk/printf/trace flood inside high-priority control or ISR critical regions.

## 8. Clean-room and safety boundaries

- This report uses public ESP-IDF v6.1.1 platform contracts and already indexed THERMION analyst evidence. It does not transfer Panda Breath, EmberCore or EmberBase implementation source, disassembly, data tables or private implementation.
- Stage 54 call counts remain selected static analyst observations; no new primary firmware instruction scan or runtime CPU timing is claimed.
- No fixed-point implementation, task-priority changes, stack reduction, IRAM placement, flash-mode change, LTO change or Kconfig production setting is authorized by this research note.
- The independent clean-room staffing/review attestation remains open.
- Thermal fault detection, physical independent cutoff, GPIO/load mapping, sensor topology/calibration and deployment P0 gates remain unchanged and open.

## 9. Public references — pinned ESP-IDF v6.1.1 ESP32-C3

1. Speed Optimization: timing tools, cycle counter measurement, software floating point, IRAM, jump tables, flash mode and logging.
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/speed.html
2. Minimizing Binary Size: linker map semantics, section garbage collection, -Os, log size, Picolibc, Wi-Fi/lwIP options and feature caveats.
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html
3. Tracing overview: SystemView, apptrace, UART/JTAG/USB Serial JTAG transport selection.
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tracing/index.html
4. Compiler-Instrumented Function Tracing: -finstrument-functions, scope/exclusion and ELF decoding.
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tracing/function-tracing.html
5. Miscellaneous System APIs: ESP32-C3 cycle-count API and system functions.
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/misc_system_api.html
6. Cross-version WFI counter behavior note (do not assume this latest page is the pinned v6.1.1 contract without source/header verification).
https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/system/misc_system_api.html

## 10. Conclusion

The next best CPU investigation is not a broad rewrite: profile the existing ADC/filter path, because Stage 54 already identifies a high count of floating-helper calls and ESP-IDF v6.1.1 documents software-emulated floating point on ESP32-C3. Pair cycle-level microbenchmarks with elapsed-time and scheduler traces, then evaluate fixed-point only against strict numeric and fault oracles.

For flash, inspect actual retained map sections, preserve Picolibc credit as already selected, and test selective LTO only after stack and linker-placement review. No claimed size, CPU or power gain is accepted until a matched independent build and verified hardware measurement exist.
