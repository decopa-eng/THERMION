# Agent 98 — ESP32-C3 GPTimer, GPIO ISR, IRAM and Cache-Off Control-Loop Budget 41
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core RISC-V)
Method: pinned GPTimer driver/Kconfig/API, GPIO ISR service implementation/API, C3 SoC/clock capability declarations, interrupt allocator and official GPTimer/GPIO/interrupt documentation.
Status: source-level execution and memory contracts verified; actual firmware timer topology, GPIO assignments, generated sdkconfig, ISR call graph and physical latency traces remain open.

## 1. Executive findings
1. ESP32-C3 has one CPU core and 32 external asynchronous CPU interrupt inputs, plus three CLINT local interrupt sources, according to the target-specific interrupt guide. All external ISR work therefore competes on CPU0; there is no second core to isolate the control interrupt from Wi-Fi/TCP/IP or application load.
2. C3 exposes GPTimer support and its clock-tree header declares APB and XTAL as supported GPTimer sources. `GPTIMER_CLK_SRC_DEFAULT` is APB. The clock-tree source explicitly describes APB as dependent on CPU clock, while XTAL is the fixed external crystal source. An APB-based GPTimer therefore needs a stable PM/DFS policy; a source selection must not be inferred from the requested `resolution_hz` alone.
3. GPTimer allocates each timer object from `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`, regardless of general heap preference. The timer object contains atomics and is deliberately kept in internal memory. Cache-safe mode further requires the driver object/context to stay in internal storage.
4. GPTimer's interrupt service is installed lazily when the callback is registered. The callback is always executed in ISR context. The ISR reads/captures the count, clears the alarm interrupt status, re-enables the alarm for auto-reload, then calls the user callback synchronously before returning.
5. Auto-reload is not a purely opaque hardware callback. The C3 GPTimer ISR manually re-enables the alarm after clearing the interrupt. The callback's `count_value` is captured when the ISR runs and may differ from `alarm_value` because of interrupt latency; after hardware or driver reload it is not a perfect measure of the original alarm edge.
6. For periodic control scheduling, hardware auto-reload avoids task-level re-arming jitter, but the software callback still has interrupt latency and execution-time cost. Do not use callback arrival time as the sole ground truth for a high-precision period; record the hardware count and deadline-miss/jitter counters.
7. GPTimer hardware/driver supports updating the next alarm from within an ISR callback through `gptimer_set_alarm_action()`. This is explicitly documented as ISR-safe. The API uses a critical section and writes timer registers; it is useful for a monotonic alarm list, but each callback must bound the reprogramming work and account for setting an alarm too close to the current counter.
8. ESP-IDF documents that GPTimer periods below 5 microseconds are not recommended. This is a driver-level practical warning, not proof that a 5-us period is guaranteed or suitable for a thermal controller. Thermal sampling/control normally has a far slower physical plant bandwidth.
9. `CONFIG_GPTIMER_ISR_HANDLER_IN_IRAM` defaults enabled. This places the driver's interrupt handler in IRAM to reduce cache-miss latency, but does not automatically move the user callback or its `user_ctx` into internal memory. It is not equivalent to cache-off safety.
10. `CONFIG_GPTIMER_ISR_CACHE_SAFE` defaults disabled. Without it, GPTimer callbacks are delayed while flash cache is disabled; only the driver ISR's IRAM placement does not guarantee operation through erase/write. With cache-safe enabled, the callback must be in IRAM, its context in internal RAM, the GPTimer object/cache-safe data in internal memory, and all transitive callees/data must obey the IRAM/DRAM rules.
11. `CONFIG_GPTIMER_CTRL_FUNC_IN_IRAM` defaults disabled. Some GPTimer APIs are documented as callable in ISR context, but that does not mean they remain callable during flash cache-off. For cache-off callback code that calls `gptimer_set_alarm_action`, `gptimer_start`, `gptimer_stop` or count APIs, the control-function IRAM option and the full data/call graph must be checked.
12. A configured `allow_pd` option would save timer peripheral power by backing up and restoring register context, but the driver returns `ESP_ERR_NOT_SUPPORTED` on SoCs lacking `SOC_TIMER_SUPPORT_SLEEP_RETENTION`. The inspected C3 capability header does not define that retention capability; do not design C3 around GPTimer register retention in light-sleep.
13. With PM enabled, GPTimer takes its internal PM lock at `gptimer_enable()` and releases it at `gptimer_disable()`. The lock exists to prevent clock changes/sleep from invalidating timer accuracy. Keeping a GPTimer enabled indefinitely can therefore block light-sleep even if the counter is stopped; `gptimer_stop()` is not equivalent to `gptimer_disable()`.
14. The default GPIO ISR service creates one global interrupt handler and a per-pin callback table. The callback table has one function pointer and one argument pointer per GPIO number and is allocated at installation. C3 has 22 GPIO numbers; this is a small fixed metadata allocation, separate from interrupt stack and driver allocations.
15. With `ESP_INTR_FLAG_IRAM`, GPIO ISR service allocates the callback table from internal memory and registers the global handler as IRAM. Without the flag, the table is allocated from default memory and the callbacks do not have a cache-off guarantee. The per-pin callbacks must be `IRAM_ATTR` and all functions/data they reach must be internal if IRAM mode is selected.
16. GPIO's global ISR iterates each asserted pin bit and directly invokes the registered per-pin callback before clearing or acknowledging the interrupt status. Multiple GPIO edges that arrive together are serviced serially in this loop. A slow callback on one pin delays every subsequent asserted pin in that same GPIO interrupt.
17. The public GPIO header warns per-pin handlers have less ISR stack available than a single global handler because of the extra indirection. Use a tiny per-pin callback; capture the edge/state and notify a task. Do not put I2C reads, ADC conversion, logging, heap allocation or a complete PID step into the GPIO ISR.
18. `GPIO_CTRL_FUNC_IN_IRAM` defaults off. This controls placement of GPIO control APIs such as `gpio_intr_disable` and `gpio_set_level` into IRAM. A GPIO ISR can be IRAM-safe while a call from that ISR into `gpio_set_level()` is not cache-off safe unless the control-function option and all called functions/data are in IRAM/DRAM.
19. Interrupt allocation is a finite resource. C3 has 32 external asynchronous interrupt inputs. Shared interrupts are level-triggered only; the ISR must inspect its peripheral's status and clear the correct source. Edge-triggered shared interrupts can lose an edge that arrives while the shared ISR is executing and clearing another source.
20. Shared interrupt allocation defaults to priority level 1 unless the caller explicitly allows levels 2/3 with `ESP_INTR_FLAG_LOWMED`. Higher-priority C3 interrupt levels 4–7 are not ordinary C ISR targets; the official guide states they require assembly handlers. Do not assume priority numbers can be raised arbitrarily to solve jitter.
21. An ISR is IRAM-safe only if its entire transitive call graph and every accessed constant/data object reside in internal memory. An `IRAM_ATTR` annotation on the first function alone is insufficient; flash-resident literals, jump tables, helper functions or PSRAM context references still violate cache-off safety.
22. C3 GPIO pins 0–21 are available in the target capability mask, but not every pin is necessarily usable for every board function once flash/boot-strapping/UART/USB or module-level wiring is accounted for. The target header also indicates only GPIO0–GPIO5 are wake-capable through the high-performance-peripheral power-down sleep path. Do not assume any GPIO interrupt can wake the relevant sleep mode.
23. The recommended control topology is GPTimer hardware alarm → minimal ISR timestamp/counter + task notification → high-priority control task; GPIO fault/zero-cross/edge inputs → minimal ISR latch/notification → control/safety state machine; hardware output inhibit and thermal fuse remain independent of all software callbacks.

## 2. C3 GPTimer hardware and clock contract
Sources:
- `components/soc/esp32c3/include/soc/soc_caps.h`
- `components/soc/esp32c3/include/soc/clk_tree_defs.h`
- `components/esp_driver_gptimer/include/driver/gptimer.h`

Verified C3 facts:
- GPTimer driver supported (`SOC_GPTIMER_SUPPORTED=1`).
- GPTimer supported clock sources are APB and XTAL.
- GPTimer default clock source is APB.
- APB clock is dependent on CPU clock; XTAL is the fixed external crystal source.
- C3 is single-core (`SOC_CPU_CORES_NUM=1`).
- C3 GPIO count is 22 (GPIO0–GPIO21).
- C3 header does not declare `SOC_TIMER_SUPPORT_SLEEP_RETENTION`.

Clock implications:
- APB is the default and is useful when the timer needs a high-resolution clock, but DFS/PM must be managed. The GPTimer driver internally obtains a PM lock while enabled.
- XTAL is a possible alternative when its resolution is sufficient; compare its clock accuracy and divider range against the required timer resolution.
- `resolution_hz` describes the desired counter tick frequency; the source/prescaler must be capable of generating it. Record the actual selected source and actual resolution from `gptimer_get_resolution()`.
- Do not call `gptimer_stop()` and expect the PM lock to be released. Use `gptimer_disable()` when the timer no longer needs its clock/PM guarantee.

## 3. GPTimer allocation and state machine
At `gptimer_new_timer()`, the driver:
1. validates nonzero `resolution_hz` and the requested interrupt priority;
2. rejects `allow_pd=true` when the target lacks timer sleep-retention capability;
3. allocates the GPTimer driver object in internal 8-bit RAM;
4. registers it with a timer group and initializes the HAL/clock/counter;
5. disables and clears the selected alarm interrupt until callback setup.

State transitions:
- `INIT` → `ENABLE` via `gptimer_enable()`; this acquires the internal PM lock and enables the ISR service.
- `ENABLE` → `RUN` via `gptimer_start()`; counter/alarm begin.
- `RUN` → `ENABLE` via `gptimer_stop()`; counter/alarm stop, but timer remains enabled and the PM lock remains held.
- `ENABLE` → `INIT` via `gptimer_disable()`; interrupt service is disabled and the PM lock released.
- Delete is valid only from `INIT`.

Create/register/start order:
1. `gptimer_new_timer()`.
2. `gptimer_set_alarm_action()`.
3. `gptimer_register_event_callbacks()` before enable.
4. `gptimer_enable()`.
5. `gptimer_start()`.

The documentation explicitly warns that callbacks should be registered before `gptimer_enable()`, otherwise the event may not trigger the expected interrupt.

## 4. GPTimer callback, auto-reload and dynamic alarms
The C3 ISR path:
1. reads the interrupt status;
2. captures `count_value` and the configured `alarm_value`;
3. enters the timer-group critical section;
4. clears the alarm interrupt status;
5. re-enables the alarm manually when auto-reload is active;
6. exits the critical section;
7. invokes the user callback synchronously;
8. performs an ISR yield if the callback reports a higher-priority task was woken.

Callback requirements:
- ISR context: no blocking, mutexes, ordinary queue waits, allocation or long logging.
- `user_ctx` must remain valid for the lifetime of the registered callback.
- When `GPTIMER_ISR_CACHE_SAFE=y`, callback must be in IRAM and context in internal RAM; all transitive functions/data must also be safe.
- If callback changes alarm parameters, use `gptimer_set_alarm_action()` only within the documented ISR-safe contract and keep the update bounded.
- Ensure the next alarm is sufficiently ahead of the current counter; the driver warns periods below 5 us are not recommended.

Auto-reload and dynamic update trade:
- Hardware/driver auto-reload is preferable for a fixed period because the next alarm is armed without a task wake/re-arm round trip.
- A dynamic alarm list can call `gptimer_set_alarm_action()` in the callback to update the next deadline, but then the callback becomes part of the deadline computation path.
- Never compute the next periodic time by adding a period to late ISR-entry `count_value` if accumulated ISR jitter must not drift the schedule. Use an absolute deadline sequence or hardware auto-reload and count missed deadlines.

## 5. GPTimer IRAM and cache-off matrix
| Option | Default | What it guarantees |
|---|---:|---|
| `GPTIMER_ISR_HANDLER_IN_IRAM` | y | Driver ISR handler in IRAM; reduced cache-miss latency |
| `GPTIMER_ISR_CACHE_SAFE` | n | When enabled, ISR can execute while cache is disabled; requires IRAM callback/internal context |
| `GPTIMER_CTRL_FUNC_IN_IRAM` | n | Moves selected control functions into IRAM; required if those APIs must run during cache-off |
| `GPTIMER_OBJ_CACHE_SAFE` | n unless selected | Keeps GPTimer objects in internal memory for cache safety |

Do not infer cache-off service from the first row. The driver handler being in IRAM reduces ordinary cache-miss latency, but the callback may still be in flash and the ISR may be deferred during flash erase/write. The dedicated cache-safe option changes the full object/callback requirements.

GPTimer APIs documented as ISR-callable include start, stop, get/set raw count, get captured count and set alarm action. Whether they are callable while cache is disabled additionally depends on `GPTIMER_CTRL_FUNC_IN_IRAM`, data placement and the ISR-safe configuration.

## 6. GPIO ISR service ownership and latency
With `gpio_install_isr_service(flags)`, the driver allocates an array indexed by GPIO number. Each entry stores a callback function and argument pointer. The global GPIO ISR obtains pending low/high status registers and iterates set bits; the per-pin callback runs inline on the ISR stack.

RAM/call graph consequences:
- If `ESP_INTR_FLAG_IRAM` is passed, callback table allocation uses `MALLOC_CAP_INTERNAL` and the global GPIO ISR is allocated as an IRAM interrupt.
- Without IRAM flag, callback-table allocation uses default heap and cache-off operation is not guaranteed.
- In IRAM mode, each per-pin callback, helper, literal and referenced state must be safe during cache-off.
- `GPIO_CTRL_FUNC_IN_IRAM` defaults off; GPIO control calls from ISR should be audited separately.
- Per-pin handlers have less stack headroom than a direct global handler; stack use should be measured under worst-case nesting.

The callback table is allocated for all `GPIO_NUM_MAX` entries at install, not allocated per pin at every interrupt. Re-registering a handler only changes its function/argument slots; avoid installing/uninstalling the global service dynamically during normal control operation.

## 7. Interrupt allocator constraints on C3
C3 interrupt guide facts:
- one core;
- 32 external asynchronous interrupts;
- three CLINT local interrupt sources;
- priority level 1 is the default shared-interrupt level;
- shared C ISR allocation can include levels 2 and 3 using `ESP_INTR_FLAG_LOWMED`;
- levels 4–7 require assembly handlers, not ordinary C ISR handlers;
- shared interrupts are level-triggered only.

Interrupt planning:
- Initialize timer/GPIO/peripheral drivers deterministically and inspect `esp_intr_dump()` in diagnostic builds.
- Avoid allocating a new interrupt from a task that is not pinned if the target has multiple cores; C3 is single-core but keeping initialization deterministic still improves reproducibility.
- Use dedicated non-shared interrupts for hard-deadline sources when available.
- Share only sources that tolerate extra dispatch latency and can independently check/clear their own interrupt status.
- Do not use a shared edge-triggered design for pulse/fault inputs.

## 8. GPIO wake and deep/light sleep boundary
C3 capability header lists GPIO0–GPIO5 as wake-capable for the high-performance-peripheral power-down sleep path. This is a narrower guarantee than 'all GPIOs support interrupts'. Board pin choice for wake/fault inputs must consider that mask and the exact sleep mode.

GPIO interrupts are not a replacement for hardware fault latching during cache-off or MCU reset. A physical over-temperature/over-current path should directly inhibit the actuator or latch a fault independently of CPU scheduling.

## 9. Recommended thermal-control execution topology
Recommended architecture for future clean-room firmware evaluation:
1. GPTimer uses a fixed periodic hardware alarm and a clock source whose DFS/PM behavior is explicit.
2. The ISR records only timestamp/count/deadline status and wakes the control task with an ISR-safe notification.
3. The control task reads the newest valid sensor sample; it checks sample age and does bounded control computation.
4. GPIO fault/zero-cross input ISR only latches edge/time/status and notifies the safety/control task.
5. LEDC or external hardware maintains the programmed actuator waveform; emergency shutdown is an independent hardware gate.
6. Flash/NVS/OTA operations either pause noncritical software sampling with an explicit stale-data/fail-safe policy or prove all required ISR paths are cache-safe.

Do not execute PID math, filtering, sensor bus transactions or log formatting in GPTimer/GPIO ISR callbacks.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| TIMER-41-01 | Clock source/DFS | APB vs XTAL; sweep PM min/max CPU | Actual tick frequency remains within the timer error budget |
| TIMER-41-02 | Periodic jitter | GPIO marker at hardware alarm, ISR entry, callback exit, task start/finish | p50/p95/p99/max and missed-deadline count measured |
| TIMER-41-03 | ISR workload bound | Minimal notify vs callback work variants | ISR WCET stays inside budget; no watchdog/latency regression |
| TIMER-41-04 | Auto-reload drift | Compare hardware auto-reload against callback re-arm | Absolute phase error and accumulated drift quantified |
| TIMER-41-05 | Alarm update edge | Set next alarm near/current/past counter | Immediate-trigger behavior is understood; no interrupt storm |
| TIMER-41-06 | Cache-off timer | Flash erase/write while GPTimer ISR cache-safe off/on | Callback delivery and maximum delay proven; full IRAM call graph validated |
| GPIO-41-07 | GPIO simultaneous edges | Trigger multiple pins together | Per-pin service order/WCET and lost-edge behavior measured |
| GPIO-41-08 | GPIO ISR stack | Maximum nesting/handler variants with high-water | Safe ISR stack margin remains |
| GPIO-41-09 | GPIO cache-off | GPIO event while flash operation active | IRAM callback/data/control API path proven or fault is latched externally |
| IRQ-41-10 | Interrupt exhaustion | Initialize all intended drivers and `esp_intr_dump()` | No unexpected `ESP_ERR_NOT_FOUND`; priority map documented |
| GPIO-41-11 | Wake-capability audit | Validate board pin choices against GPIO0–5 and sleep mode | Every required wake signal actually wakes target |

## 11. Measurement contract
Record exact IDF commit/sdkconfig, C3 silicon revision, GPTimer count/group inventory, clock source, requested/actual resolution, prescaler, alarm/reload values, auto-reload mode, interrupt priority/shared flag, PM lock lifetime, ISR/CTRL IRAM options, timer object location, callback/context section, GPIO ISR service flags, callback-table allocation capability, per-pin callback code/data placement, GPIO pin mux and wake capability, interrupt allocator map and ISR stack configuration.

Measure timer hardware alarm edge, ISR entry/exit, task notification wake, task start/finish, absolute period error, phase drift, count_value-vs-alarm_value difference, lost/coalesced alarms, GPIO edge-to-callback latency, simultaneous-pin service delay, cache-off delay, interrupt status backlog, ISR stack high-water, internal heap delta and `esp_intr_dump()` before/after peripheral initialization.

Test Wi-Fi/TCP/TLS load, ADC continuous callbacks, I2C transactions, flash erase/write, NVS compaction, OTA, light-sleep admission, brownout/reset and simultaneous GPIO faults. Compare diagnostics-off production timing against instrumented builds.

## 12. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 GPTimer/GPIO/interrupt allocator sources, headers, C3 clock/SoC capabilities and official API documentation only.
- No proprietary firmware, private binary, hardware secret or device protocol copied.
- No GPTimer clock, ISR priority, cache-safe setting, GPIO interrupt type or output behavior changed.
- No THERMION ISR latency, control-loop jitter, RAM saving or timer accuracy claimed without board measurements.
- Actual board pins, timer allocation, generated config, full ISR call graph and physical cache-off timing remain open.
- Hardware thermal cutoff, external actuator inhibit and reset-safe GPIO levels remain mandatory; software interrupts do not replace them.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gptimer/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gptimer/src/gptimer.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gptimer/include/driver/gptimer.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gpio/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gpio/src/gpio.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_gpio/include/driver/gpio.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hw_support/include/esp_intr_alloc.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hw_support/intr_alloc.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/clk_tree_defs.h
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/gptimer.rst
12. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/gpio.rst
13. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/intr_alloc.rst

## 14. Conclusion
GPTimer and GPIO provide suitable hardware-triggered building blocks for a deterministic C3 controller, but their default cache-safety settings are not interchangeable. GPTimer's driver ISR is in IRAM by default while cache-off callback execution is not; GPIO control functions are not in IRAM by default. Keep ISR work to timestamps/latches/notifications, choose APB versus XTAL with PM behavior measured, avoid shared edge interrupts and keep actuator shutdown independent of all firmware callbacks.