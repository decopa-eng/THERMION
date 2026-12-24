# Agent 98 — ESP32-C3 DFS, PM Locks, Light-Sleep and Timer-Continuity Budget 32
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single core)
Status: pinned SDK PM/timer contracts verified; generated sdkconfig, runtime lock inventory, board wake sources and measured sleep/latency traces remain open.

## 1. Executive findings
1. Power management is not enabled by default: `CONFIG_PM_ENABLE=n`; automatic DFS initialization is also off (`CONFIG_PM_DFS_INIT_AUTO=n`). PM profiling and PM GPIO tracing default off. Any existing product frequency scaling/light-sleep behavior must therefore be confirmed in the generated THERMION sdkconfig and application calls, not inferred from the SDK capability.
2. Enabling PM has real-time costs. The Kconfig warns of increased interrupt latency, longer idle entry and lower RTOS tick/timer accuracy. The official guide documents additional interrupt latency ranging from 0.2 us in a no-frequency-switch case to as much as 40 us in its cited 40-to-80 MHz switch case. These are framework figures, not a THERMION C3 measurement.
3. `esp_pm_configure()` accepts max/min CPU frequency and a `light_sleep_enable` flag. Automatic light-sleep requires FreeRTOS tickless idle; without `CONFIG_FREERTOS_USE_TICKLESS_IDLE`, requesting it returns `ESP_ERR_NOT_SUPPORTED`.
4. The three lock classes are distinct: `ESP_PM_CPU_FREQ_MAX`, `ESP_PM_APB_FREQ_MAX`, and `ESP_PM_NO_LIGHT_SLEEP`. Locks are recursive reference counts. Every acquire requires a matching release; a leaked lock can pin frequency or prevent sleep indefinitely.
5. The official PM guide says Wi-Fi holds `ESP_PM_APB_FREQ_MAX` from `esp_wifi_start()` to `esp_wifi_stop()`, except modem-sleep periods when the radio is disabled. Therefore an always-on Wi-Fi station can constrain APB frequency even while CPU DFS is enabled; modem sleep changes the interval only when the radio actually sleeps.
6. GPTimer holds APB-max lock while enabled. Timer Group counters change rate with APB DFS, while REF_TICK/XTAL/RC_FAST sources are not affected by APB frequency. A timer-driven control loop must use a DFS-aware timer/peripheral driver or a clock source that remains stable across DFS.
7. ESP Timer uses SYSTIMER on non-original-ESP32 targets, has 1 us API resolution, and defaults to task-dispatch callbacks. Task callbacks are serialized and can be delayed by higher-priority work, including flash operations. A nominal high-resolution timer is not a hard real-time guarantee for task-dispatched callback execution.
8. ESP Timer ISR dispatch defaults unavailable (`CONFIG_ESP_TIMER_SUPPORTS_ISR_DISPATCH_METHOD=n`). It offers lower dispatch latency when enabled, but callbacks run in ISR context, must be very short and cannot block/yield normally. Do not place control logic, logging, allocation or floating-point-heavy work in the ISR callback.
9. During light-sleep, ESP Timer counter/callback dispatch is suspended; RTC timekeeping tracks sleep. On wake, the timer is advanced and overdue callbacks may be dispatched. A periodic timer can therefore create a burst of catch-up callbacks and overflow the callback queue.
10. `skip_unhandled_events=true` collapses one-or-more missed periodic expirations during light-sleep to one callback after wake. This is appropriate for replaceable housekeeping/telemetry but not for safety logic that must account for every elapsed interval or detect a missed control deadline.
11. Automatic light-sleep gates peripherals and prevents GPIO/internal-peripheral interrupts from being generated during sleep. Wake sources must be configured explicitly. Never assume an ADC, PWM update ISR or GPIO fault interrupt will execute while the chip is asleep.
12. C3 has PM and SYSTIMER SoC support, but capability does not imply that light-sleep is enabled or that every peripheral retains state. Validate LEDC timer clock behavior, ADC sampling, Wi-Fi wake, GPIO wake and external actuator-safe state across every sleep transition.
13. The experimental digital-peripheral power-down option defaults off; its Kconfig warns it increases static RAM/heap use, needs at least 4.55 KB free heap at sleep time to save/restore FreeRTOS hardware state, and may reset peripherals without retention support. It is not a free C3 power optimization.
14. Recommended thermal-control posture: keep PM disabled until the actual duty cycle and control deadlines are measured; if PM is enabled, use explicit short-lived locks around bounded work, retain an always-on hardware cutoff, and prohibit light-sleep whenever the control architecture requires continuous software sampling or interrupt reaction.

## 2. ESP32-C3 PM defaults
Sources: `components/esp_pm/Kconfig`, `components/soc/esp32c3/include/soc/soc_caps.h`.

| Setting/capability | v6.1.1 value | Meaning |
|---|---|---|
| `SOC_PM_SUPPORTED` | 1 | C3 PM driver is supported |
| `SOC_SYSTIMER_SUPPORTED` | 1 | SYSTIMER available |
| `CONFIG_PM_ENABLE` | n | PM disabled unless application config enables it |
| `CONFIG_PM_DFS_INIT_AUTO` | n | No automatic DFS at startup |
| `CONFIG_PM_PROFILING` | n | Lock timing profiling disabled |
| `CONFIG_PM_TRACE` | n | PM GPIO trace disabled |
| `CONFIG_PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP` | n | Experimental peripheral power-down disabled |

Do not conflate silicon capability, application `esp_pm_configure()` calls, Kconfig defaults and effective runtime PM state.

## 3. Frequency scaling, APB locks and peripheral clocks
`esp_pm_config_t` contains `max_freq_mhz`, `min_freq_mhz` and `light_sleep_enable`. With DFS enabled, CPU frequency can change according to active lock requirements.

Lock meanings:
- `ESP_PM_CPU_FREQ_MAX`: requires CPU at the configured maximum frequency.
- `ESP_PM_APB_FREQ_MAX`: requires APB at the maximum frequency supported by the chip (80 MHz for ESP32-C3 per the PM guide's target substitution).
- `ESP_PM_NO_LIGHT_SLEEP`: prevents automatic light-sleep.

PM locks are recursive. An acquire increments the lock count; only matching releases remove the restriction. The public API permits acquire/release from ISR, but lock creation/deletion must not be done in ISR and concurrent operations on the same handle are not thread-safe.

Driver-held lock implications documented by ESP-IDF:
- Wi-Fi: APB-max lock from Wi-Fi start to stop, released during modem-sleep intervals when radio is off.
- GPTimer: APB-max lock while timer is enabled.
- SPI master/I2C/SDMMC: APB-max lock around transactions.
- SPI slave: APB-max lock while initialized.

Timer Group counters scale with APB frequency. REF_TICK, XTAL and RC_FAST clock sources do not change with APB DFS. For a frequency-stable timing source, prefer a driver/peripheral mode explicitly documented as DFS-aware or a stable clock source that the specific peripheral supports.

## 4. PM lock hygiene and profiling
Lock objects track created/acquired counts; profiling can track acquisition count and total time held. `CONFIG_PM_PROFILING` defaults off and adds runtime overhead; it is a diagnostic feature, not a production performance baseline.

Audit all PM lock creation/acquire/release/delete callsites. Pair every acquire with release on normal return, error return, timeout, cancellation and task deletion. A lock leak can silently disable DFS/light-sleep and increase current. Conversely, releasing too early may let a clock change or sleep entry violate a peripheral's assumptions.

Use `esp_pm_dump_locks()`/lock statistics in a diagnostic profile to identify long-held locks. Do not leave PM profiling enabled when collecting final current/CPU baselines.

## 5. Light-sleep and RTOS tickless idle
Automatic light-sleep is implemented through FreeRTOS tickless idle. If `light_sleep_enable=true` is requested without tickless idle, `esp_pm_configure()` returns `ESP_ERR_NOT_SUPPORTED`.

While asleep:
- peripheral clocks are gated;
- GPIO/internal peripheral interrupts are not generated;
- an explicitly configured wake source is required;
- timer wakeup is managed by automatic PM; do not also manually configure the same timer wakeup source.

PM adds wake compensation overhead and interrupt latency. The Kconfig's overflow-protection option defaults off to preserve RTOS tick accuracy. Enabling it may cap tick compensation and lose ticks in rare cases; it can make `xTickCount` lag `esp_timer`. Keep it off unless a verified oversleep assertion requires it and the product accepts reduced RTOS tick accuracy.

Do not equate wall-clock elapsed time, `esp_timer` time, FreeRTOS tick count and timer-task callback completion. They have different sleep/compensation/dispatch semantics.

## 6. ESP Timer implementation and callback dispatch
Sources: `components/esp_timer/Kconfig`, `components/esp_timer/src/esp_timer_impl_systimer.c`, and the ESP Timer API guide.

Verified defaults/contracts:
- SYSTIMER implementation is selected for non-original-ESP32 targets.
- Timer API resolution is 1 microsecond.
- Task dispatch is default; the ESP Timer task stack defaults to 3584 bytes.
- ESP Timer interrupt level defaults to 1 on C3.
- ISR dispatch option defaults off.
- Timer task and ISR affinity default to CPU0; C3 has only one core.

Task dispatch callbacks are serialized. One slow callback delays subsequent callbacks. A higher-priority task or flash operation can defer dispatch even when the timer's hardware counter reached its alarm time. Keep callbacks bounded/nonblocking and defer expensive work to a worker task.

ISR dispatch can reduce task-scheduling latency but is a different execution contract: no blocking, no ordinary printf, no heap allocation, no long filtering or control computations. Use ISR-safe DRAM/ROM logging only when absolutely needed. If a context switch is needed, use `esp_timer_isr_dispatch_need_yield()` after ISR timer processing rather than `portYIELD_FROM_ISR()` in the callback.

## 7. Light-sleep timer backlog and skipped events
During light-sleep, ESP Timer is suspended and RTC timekeeping accounts for elapsed time. After wake, due callbacks are dispatched. Multiple overdue periodic callbacks can create a burst and overflow the callback queue.

`skip_unhandled_events=true` means one-or-more periods missed during sleep cause only one callback after wake. Select it by semantics:
- Suitable: telemetry refresh, noncritical housekeeping, replaceable UI/status update.
- Not suitable: per-period safety integration, pulse counting, energy accumulation or any logic that requires every elapsed interval.

For a thermal controller, use an absolute timestamp/sample-age model and explicit deadline-miss accounting. On wake, read the newest sensor state and decide safe behavior; do not replay a long queue of stale control samples as if they arrived at regular intervals.

## 8. Peripheral behavior and output safety
### ADC
ADC continuous mode requires DMA and internal RAM; a sleeping/gated peripheral cannot be assumed to keep sampling. Verify wake/restart and discard/mark samples across sleep transitions. Oneshot conversion should happen after clocks/ADC state are restored.

### LEDC
LEDC PWM generation is hardware-driven once programmed, but frequency stability depends on the selected source clock and power-domain/sleep behavior. A PWM output that is required continuously must use a qualified sleep-compatible clock/retention strategy or prevent sleep. Verify output pin levels during light-sleep, wake, reset and brownout.

### Wi-Fi
Wi-Fi power-save/modem sleep and system light-sleep are different layers. Wi-Fi holds an APB-max PM lock while started except radio-off modem-sleep intervals. Do not assume modem sleep automatically proves application control continuity or enables unrestricted chip light-sleep.

### External actuator
SSR/heater safe-off must be enforced by external pull-down/enable gating and independent thermal cutoff. Application timers, PM callbacks, ADC ISR and PWM register updates are not substitutes for a hardware safety interlock.

## 9. Experimental peripheral power-down
`CONFIG_PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP` defaults off and is experimental. Kconfig states it can significantly reduce sleep power but increases static RAM/heap, requires at least 4.55 KB free heap at sleep time to save/restore FreeRTOS hardware state, and peripherals lacking retention support behave as if reset after wake.

Do not enable without a peripheral-by-peripheral retention matrix, wake-source audit, enough heap margin and functional reinitialization tests. It must not silently reset an ADC/PWM/UART/SPI device that the control system expects to retain state.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| PM-01 | Effective PM state | Check sdkconfig, app calls and runtime `esp_pm_dump_locks` | Runtime state and lock owners proven |
| PM-02 | Lock leaks | Instrument create/acquire/release/delete across all error paths | Zero unmatched acquisitions |
| PM-03 | DFS timing | Compare min/max CPU profiles with stable workload | Control p99/max latency and jitter within budget |
| PM-04 | APB clock interaction | Wi-Fi start/stop, modem sleep and GPTimer enabled/disabled | Peripheral timebase remains correct |
| PM-05 | Light-sleep admission | Tickless idle + explicit wake sources | No missed safety events; wake latency bounded |
| TIMER-06 | Task vs ISR dispatch | Identical callback workload in each method | ISR path bounded; task path has measured dispatch latency |
| TIMER-07 | Sleep backlog | Periodic timers with/without skip_unhandled_events | No callback queue overflow; missed periods semantically handled |
| PERIPH-08 | ADC/LEDC retention | Sample and PWM across sleep/wake/reset | Output safe; sample continuity/restoration verified |
| PM-09 | Peripheral power-down | Diagnostic-only enable with retention matrix | Every required peripheral restored; heap margin preserved |

## 11. Measurement contract
Record effective sdkconfig; CPU min/max and frequency transitions; APB frequency; all PM lock handles, acquisition count and held duration; Wi-Fi radio/modem-sleep state; GPTimer/LEDC clock sources; SYSTIMER timestamp; FreeRTOS tick count; timer callback scheduled/actual/finish timestamps; callback backlog/skipped counts; interrupt latency; light-sleep entry/exit/wakeup source; sensor age; ADC DMA/ring-buffer state; PWM frequency/duty and output pin state; internal/DMA heap before/after sleep; thermal deadline misses.

Test no-Wi-Fi, Wi-Fi always-on, modem-sleep, MQTT/TLS, OTA/flash erase, ADC sampling, PWM output, simultaneous control load, GPIO wake, timer wake, AP reconnect and repeated sleep/wake. Report p50/p95/p99/max for wake latency, timer callback delay and control-loop jitter.

## 12. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 PM Kconfig/API/implementation, ESP Timer Kconfig/source/docs and C3 SoC capability header.
- No proprietary firmware, private binary, credentials or vendor protocol copied.
- No PM, DFS, light-sleep, timer-dispatch or peripheral retention setting changed.
- No THERMION current reduction or control-latency improvement claimed.
- Actual generated sdkconfig, PM lock inventory, hardware wake sources, sensor/actuator behavior and physical sleep tests remain open.
- Independent thermal cutoff, safe reset output and applicable thermal P0 gates remain mandatory.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/pm_impl.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/pm_locks.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/include/esp_pm.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/power_management.rst
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_timer/Kconfig
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_timer/src/esp_timer.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_timer/src/esp_timer_impl_systimer.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/esp_timer.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 14. Conclusion
On ESP32-C3, PM is opt-in and its benefits depend on the complete lock graph and peripheral clock sources. Wi-Fi and GPTimer can hold APB frequency high; DFS changes APB-dependent timer rates; automatic light-sleep suspends ESP Timer callbacks and gates peripheral interrupts. Use PM only after measuring the real load profile, keep timebases DFS-aware, treat skipped timer events according to their semantics, and keep actuator safety independent of software wake/dispatch.