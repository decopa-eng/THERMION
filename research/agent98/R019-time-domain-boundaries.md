# THERMION — Agent 98 R019 | Time-domain and tick-conversion boundary evidence

**Date:** 2026-12-24  
**Baseline:** [2e46c1a0cdcc3b3e0212f77d2b795b27b54ef330](https://github.com/decopa-eng/THERMION/tree/2e46c1a0cdcc3b3e0212f77d2b795b27b54ef330)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED CONTRACT REVIEW / ACTUAL HOST ARITHMETIC PASS / ABSTRACT CLOCK MODEL PASS / TARGET ACCEPTANCE OPEN

## 1. Incremental scope

Agent 00 Stage 48/53 already documents selected OEM hardware timebase, wrap handling and relative wait paths; Stage 20 separates network timers from temperature freshness. Agent 98 R002 covers boot epoch and modular subtraction ambiguity. R019 does not repeat OEM timer decoding or derive product deadlines from vendor literals. It isolates two additional failure classes: narrow intermediate arithmetic in duration conversion and mutable wall-clock/receipt-age substitution for capture age.

## 2. Pinned public contracts

- [docs/en/api-reference/system/system_time.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/system_time.rst) — blob `4be74d3f8a910d94bc2151485dfb1c2edb1bc15a`, lines 93–95, 127–153, 181–195.
- [docs/en/api-reference/system/esp_timer.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/esp_timer.rst) — blob `cbbc390a3d8b33e04192d9459b6a47581c48010a`, lines 97, 149–155, 259–264.
- [components/freertos/FreeRTOS-Kernel/include/freertos/projdefs.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/projdefs.h) — blob `2ec338490583778cf0ebfdb221481b38191ae25d`, lines 45–46.
- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — blob `a52179fccd3abb2515e13a7e5e153239a7d1a181`, lines 2653–2740.
- [components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h) — blob `462fd852e6dba6f216e12fdf85b4d622b4465956`, lines 102–107, 122.
- [components/freertos/config/include/freertos/FreeRTOSConfig.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/config/include/freertos/FreeRTOSConfig.h) — blob `4634a2dec086b823e4994e2dad391ead7cc5180e`, lines 92–95.
- [components/freertos/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/Kconfig) — blob `7df72816bff068275caf7593f3f2afaf35789462`, lines 33–39.

| ID | Evidence implication |
|---|---|
| TM01 | SDK system time may be changed immediately by settimeofday; SNTP immediate mode is documented default. Smooth adjustment is also possible and falls back to immediate update for differences exceeding the documented 35-minute boundary. A wall clock is not an elapsed-time guarantee. |
| TM02 | ESP Timer has a different epoch and sleep contract: deep sleep restarts it; light sleep suspends dispatch and advances its elapsed counter on wake. Callback count and wall timestamps do not establish sample age or deadlines. |
| TM03 | ESP-IDF uses a signed 64-bit time_t from v5.0. NTP has a distinct timestamp representation and rollover convention. A wide local time type does not prove external serialization, third-party ABI or protocol compatibility. |
| TM04 | The RISC-V port defines a 32-bit TickType_t under the SDK configuration disabling 16-bit ticks. FREERTOS_HZ is configurable from 1 through 1000, default 100. The selected OEM nominal 1000 Hz is not evidence of the generated THERMION configuration. |
| TM05 | The default pdMS_TO_TICKS definition casts both operands to TickType_t before multiplication and integer division. A prior override can replace this macro. With 32-bit unsigned arithmetic the product can wrap before division even when the mathematically correct quotient fits. |
| TM06 | Positive durations can round down to zero ticks. A zero converted value, a maximum-delay sentinel, a finite request and an actual blocked duration are distinct contracts. Do not impose generic rounding semantics without reviewing the consuming API. |
| TM07 | The kernel timeout API includes tick-overflow history and remaining budget; this addresses a different issue than conversion overflow or mutable wall-clock age. Avoid substituting a restarted relative timeout for a cumulative budget. |
| TM08 | A freshly received observation can have been captured earlier. Timebase/epoch and independently known capture provenance must be distinguished from reception, processing and current wall time. Remote wall-clock values cannot be assumed comparable to a local monotonic counter. |

## 3. Actual host C++23 arithmetic experiment

The original [ticks.cpp fixture](R019-tick-probe.cpp) was compiled and run locally using GCC 14.2.0, x86_64-linux-gnu, ISO C++23, -O2, -Wall -Wextra -Werror. The exact source Git blob and SHA256 and host executable SHA256 are retained. No SDK header, target compiler or device was used in this host experiment. It models the selected default macro's **uint32_t operand arithmetic**, not its actual preprocessed expansion in a target build.

For each of 1000 allowed integer rate values, evaluate eight selected duration observations: 0, 1, 999, 1000, one below and at the largest non-overflowing product duration, one above (saturated at UINT32_MAX for rate 1), and UINT32_MAX. Some observations repeat. Compare the actual narrow multiplication/division with an independently widened masked product oracle and with the exact mathematical quotient.

| Actual observation count | Result |
|---|---:|
| Narrow vs masked product oracle | 8000/8000 match |
| Narrow vs exact quotient differ | 1998 |
| Product exceeds UINT32_MAX | 1998 |
| Positive input converts to zero | 1999 |

The last count includes ordinary downward rounding as well as overflow-related zeros; it is not a count of unique failures. All tested durations and rates are invented boundary inputs, not a measured product workload. The exact quotient fits the 32-bit unsigned range for these inputs (rate <=1000), so the mismatch is an intermediate arithmetic issue rather than a final quotient overflow.

| Rate Hz | Input ms | Narrow ticks | Exact truncated ticks |
|---:|---:|---:|---:|
| 100 | 1 | 0 | 0 |
| 100 | 42949672 | 4294967 | 4294967 |
| 100 | 42949673 | 0 | 4294967 |
| 1000 | 1 | 1 | 1 |
| 1000 | 4294967 | 4294967 | 4294967 |
| 1000 | 4294968 | 0 | 4294968 |

At 100 Hz the product threshold is 42,949,672 ms; at 1000 Hz it is 4,294,967 ms. The next millisecond wraps the product and produces zero in both selected examples. These are arithmetic thresholds, not safe timeout bounds or observed uptime. No product bug or exploit inferred, no macro override or production policy changed.

Reproduction: `g++ -std=c++23 -O2 -Wall -Wextra -Werror R019-tick-probe.cpp -o ticks && ./ticks`. The executed file was named ticks.cpp; source bytes are identical.

## 4. Executed abstract clock-domain counterexamples

An independent original JavaScript model uses an invented TTL of three units, local capture-to-receipt delay 0–8, receipt-to-review residence 0–8, wall-clock step -12–12, and same/different epoch. True age is the sum of delivery and residence. The review oracle accepts only current-epoch observations whose true age is within the invented TTL. Cross-epoch true-age arithmetic is included only as a counterexample input; it is not asserted measurable. No device, remote source, clock synchronization or production threshold modeled.

4050 combinations, 250 review-eligible according to the independent criterion. Compare four deliberately incomplete substitute policies.

| Policy | False review eligibility | False rejection |
|---|---:|---:|
| wall_delta | 264 | 210 |
| receipt_age | 650 | 0 |
| ignore_epoch | 250 | 0 |
| clamp_negative_wall | 508 | 110 |

The first witness for each nonzero category is preserved in JSON. Wall-clock changes can hide age or make a current observation appear old; replacing capture age with receipt age can accept delayed data; omitting epoch checks admits obsolete observations; clamping a negative wall-clock age can convert ambiguous timing into apparent freshness. Counts are from a uniform synthetic enumeration, not probabilities, network latency or failure rates. Eligibility means only independent review, never heater authorization.

## 5. Independent acceptance objectives

- Establish the actual generated tick rate, TickType_t, preprocessed conversion and overrides in each admitted target profile. Test maximum/zero, rounding and overflow separately from API-specific sentinel semantics.
- Use an independently specified checked duration conversion and prove its arithmetic bounds before any product decision; no code or rounding policy admitted here.
- Keep civil time for display/audit separately from qualified elapsed time and source-capture provenance. Explicitly classify unknown epoch, clock corrections, sleep and delayed dispatch.
- Exercise cumulative timeout budget, source restart/reconnect, delayed delivery, time sync and reset in separately authorized nondeployable tests. Require actual physical deadline evidence independently.
- Review local 64-bit time ABI versus serialized widths, remote timestamps and third-party dependencies. No claim of full Y2036/Y2038 compatibility.
- Actual SDK target expansion, real timers, physical latency, safety and independent clean-room staffing remain open.

[Original clock model](R019-clock-model.js), [machine-readable evidence](R019-evidence.json). No new OEM decompilation, target firmware, device operation, standards/certification survey, production configuration change or physical P0 closure. Independent Clean-Room Firmware remains mandatory.
