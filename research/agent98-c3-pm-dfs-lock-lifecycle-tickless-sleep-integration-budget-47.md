# Agent 98 — ESP32-C3 PM/DFS Lock Lifecycles, Tickless Light-Sleep and Peripheral Integration Budget 47
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned PM Kconfig/public API/implementation, C3 CPU-frequency and RTC sleep paths, ESP Timer implementation, target capability header and official power-management/sleep documentation.
Status: source-level PM state machine and lock semantics verified; final generated sdkconfig, actual PM lock dump, measured frequency transitions, sleep duty cycle, current draw and wake-latency remain open.

## 1. Executive findings
1. ESP32-C3 advertises both `SOC_PM_SUPPORTED` and `SOC_LIGHT_SLEEP_SUPPORTED`, but ESP-IDF power management is opt-in: `CONFIG_PM_ENABLE` defaults off. Dynamic frequency scaling startup (`CONFIG_PM_DFS_INIT_AUTO`) also defaults off. Do not claim the product uses DFS or automatic light-sleep merely because the silicon supports them.
2. Enabling PM has explicit real-time costs called out in Kconfig: increased interrupt latency, longer idle-entry latency and reduced accuracy of RTOS ticks/timekeeping timers. The PM subsystem is therefore a whole-system timing policy, not a free battery-saver switch.
3. When auto DFS startup is selected, the PM module configures max CPU frequency from `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ` and minimum frequency at the XTAL frequency. If startup auto-DFS is disabled, DFS remains inactive until the application calls `esp_pm_configure()`.
4. The implementation models CPU/APB/light-sleep modes as a hierarchy. `ESP_PM_CPU_FREQ_MAX` forces CPU_MAX; `ESP_PM_APB_FREQ_MAX` forces APB_MAX; `ESP_PM_NO_LIGHT_SLEEP` forces the minimum active APB mode (prevents light-sleep but does not require CPU_MAX).
5. `ESP_PM_CPU_FREQ_MAX` is stronger than `ESP_PM_APB_FREQ_MAX`: it prevents CPU frequency scaling below the configured maximum mode. `ESP_PM_APB_FREQ_MAX` keeps the APB domain at its maximum compatible mode; the exact CPU frequency can be lower or equal depending on the target and configured range. `ESP_PM_NO_LIGHT_SLEEP` only prevents entering light-sleep; DFS can still select the minimum active frequency.
6. PM locks are reference-counted and recursive. Every acquire increments the lock's held count; every release decrements it. One release does not cancel multiple acquires. The PM mode mask is set on the transition from count 0→1 and cleared on 1→0. A leaked or unbalanced acquire therefore persistently blocks a power-saving mode.
7. PM mode transitions are serialized using critical sections/spinlocks, and frequency transitions update the CPU clock, synchronize MSPI speed before/after the change, update timekeeping tick conversions and protect time-counter state. These operations add latency around the transition; they are not equivalent to a plain integer variable change.
8. The internal PM implementation creates an `ESP_PM_CPU_FREQ_MAX` lock named `rtos0` and acquires it during PM initialization. When FreeRTOS scheduler starts, PM uses idle/tickless integration to release/reacquire this lock as appropriate. If the idle optimization/tickless integration is altered or the RTOS/PM lifecycle is misconfigured, the CPU may remain at max frequency.
9. Peripheral PM lock behavior must be grouped by lifetime, not just by API call count. Some drivers hold a lock only during a transaction (I2C/SPI master); others hold it while enabled (GPTimer, Wi-Fi, SPI slave, MCPWM). A peripheral that is initialized/enabled once can constrain the entire system for minutes or hours.
10. The official PM documentation lists I2C and SPI master as transaction-scoped `ESP_PM_APB_FREQ_MAX` users; GPTimer holds `ESP_PM_APB_FREQ_MAX` between `gptimer_enable()` and `gptimer_disable()`; Wi-Fi holds the lock between `esp_wifi_start()` and `esp_wifi_stop()`, with modem-sleep releasing the lock during radio-off intervals; MCPWM holds the lock while its timer/capture timer is enabled.
11. This lifecycle map explains why `gptimer_stop()` alone may not release the APB lock: the GPTimer driver contract ties the lock to enable/disable, not start/stop. A configured-but-stopped timer that remains enabled may continue to prevent the lowest-power mode. The same audit must distinguish Wi-Fi started/stopped state from actual radio modem-sleep state.
12. C3 is a modem-capable target whose PM implementation may preserve a higher minimum APB frequency when Wi-Fi/Bluetooth/802.15.4 PHY components are enabled. The implementation computes APB mode using the modem-required minimum where the target does not have an independent modem APB clock. Thus enabling the Wi-Fi component can change the DFS floor even before one considers active radio traffic.
13. Automatic light-sleep is not the same as deep-sleep. In the PM tickless path, when the scheduler expects a sufficiently long idle interval, the implementation checks every registered peripheral skip-light-sleep callback, compares the next ESP Timer alarm with the RTOS idle window, programs a timer wake-up and enters light-sleep. The RTOS tick count is stepped on wake based on elapsed sleep time.
14. A held `ESP_PM_NO_LIGHT_SLEEP` lock prevents the light-sleep mode from being selected. Peripherals may also veto sleep through registered skip-light-sleep callbacks even when no PM lock is held. Therefore a clean PM lock dump is necessary but not sufficient to prove that sleep is actually entering.
15. `CONFIG_FREERTOS_USE_TICKLESS_IDLE` is a separate FreeRTOS option. Automatic light-sleep requires the PM light-sleep configuration and tickless integration; enabling only CPU DFS does not automatically put the chip into light-sleep. Likewise a tickless setting alone does not prove the PM sleep path is enabled.
16. The PM path chooses sleep duration as the smaller of the expected FreeRTOS idle window and time until the next ESP Timer wake-up alarm. It subtracts PM callback execution time and an early-wakeup margin before programming the RTC timer. Short idle gaps may be rejected if they are below `CONFIG_FREERTOS_IDLE_TIME_BEFORE_SLEEP` plus transition overhead.
17. Timekeeping has two clocks to reconcile: `esp_timer` microsecond time and the FreeRTOS tick count. On wake, the PM module calculates slept ticks and calls `vTaskStepTick()`, then requests a yield/tick update. A sleep overshoot or slow RTC clock calibration can create tick drift or tick-step assertions.
18. The PM Kconfig specifically documents a light-sleep tick overflow-protection option. It is disabled by default because it can make FreeRTOS tick time lag behind real time; enabling it caps compensation when oversleep is within tolerance, trading a possible assertion/crash for slightly less accurate RTOS tick time. Keep disabled unless a reproducible assertion justifies the trade.
19. ESP Timer's profiling is disabled by default. Enabling it adds timer storage and performance overhead. PM profiling is likewise disabled by default; it can quantify PM lock acquisition count and total held time, but profiling results should be kept separate from production CPU/power measurements.
20. `CONFIG_PM_SLP_IRAM_OPT` and `CONFIG_PM_RTOS_IDLE_OPT` move light-sleep/idle code to IRAM and can extend time spent asleep by reducing entry/exit overhead. The Kconfig describes approximately 2.1 KiB IRAM and ~310 μs longer sleep at 160 MHz for the light-sleep optimization, plus about 180 bytes IRAM and ~20 μs for the RTOS idle optimization. These are generic Kconfig estimates, not C3-specific measured savings; verify target applicability/map before claiming the benefit.
21. Light-sleep on C3 can power down CPU, Wi-Fi, Bluetooth, MAC/BB, RC_FAST, VDDSDIO and other domains according to enabled wake sources and selected sleep flags. The C3 RTC sleep implementation derives these power-down flags and programs regulator/bias behavior; a wake source can force a domain to stay up.
22. A wake source that works when the digital peripheral domain remains powered may fail or need a different API when `CONFIG_PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP` is enabled. The sleep guide explicitly distinguishes normal GPIO light-sleep wake from GPIO wake through the high-performance-peripheral power-down path. The exact C3 wake-capable pin set and API must be used rather than assuming any GPIO can wake after peripheral power-down.
23. ESP32-C3's GPIO wakeup sampling requires a sufficiently long signal. The guide states a GPIO wake level/edge must persist for at least three RTC slow-clock cycles. At the approximate RC_SLOW rate (~136 kHz) this is around 22 μs; with a 32.768 kHz XTAL32K clock it is around 91.6 μs. These are derived approximations; use the actual configured RTC slow clock and a margin in external signal design.
24. A UART console is also involved in sleep entry. The sleep implementation prepares the console UART so APB clock changes or peripheral power-down do not corrupt output; it may wait for the current UART frame and suspend/resume output. Console activity can therefore increase sleep entry latency and should not be used as a high-frequency real-time trace during power measurements.
25. LEDC on C3 does not acquire a general PM lock and its PWM output sleep behavior depends on channel `sleep_mode` and clock compatibility. A system entering light-sleep may stop the PWM output by default; KEEP_ALIVE requires a light-sleep-compatible clock such as RC_FAST and preserves the LEDC power domain. This creates an actuator-specific power-state contract even if the rest of the system sleeps successfully.
26. C3 I2C source selection and lock details should be measured at runtime. The generic driver has PM lock logic and official docs distinguish XTAL/REF_TICK from APB-clock users. The target's default source is XTAL; do not infer actual lock duration without inspecting final driver configuration and `esp_pm_dump_locks()` output.
27. Wi-Fi modem-sleep can release its APB lock during radio-off periods, but that does not imply the whole chip enters light-sleep: other locks, skip callbacks, GPIO/peripheral activity, next ESP Timer alarm and FreeRTOS idle predictions still decide admission.
28. The strongest optimization opportunity is a measured lock-lifecycle audit: create a table of every PM lock, lock type, owner, acquisition count and held duration; identify long-lived locks whose peripheral is not actively needed; then shorten lifecycle or move to a clock source independent of APB only when supported and measured.
29. Never release a lock merely to improve a power graph if the peripheral's timing assumptions require it. For GPTimer APB timing, changing APB/CPU frequency without an appropriate lock or clock-source change alters timer rate. For Wi-Fi and DMA paths, clock and modem constraints must remain satisfied.
30. For a thermal controller, keep heater regulation timing independent of automatic sleep unless an explicit sleep state is part of the safety design. If the output must remain active, verify PWM continuity and sensor wake/refresh behavior across actual light-sleep; if not, put the actuator into a hardware-defined safe state before allowing sleep.

## 2. C3 capability and default PM policy
| Item | ESP-IDF v6.1.1 / C3 fact |
|---|---|
| SoC PM support | `SOC_PM_SUPPORTED=1` |
| Light-sleep support | `SOC_LIGHT_SLEEP_SUPPORTED=1` |
| CPU cores | 1 |
| `CONFIG_PM_ENABLE` | Default off |
| `CONFIG_PM_DFS_INIT_AUTO` | Default off |
| PM profiling | Default off |
| PM lock tracing | Default off |
| `CONFIG_FREERTOS_USE_TICKLESS_IDLE` | Separate FreeRTOS option; actual value must be checked |
| PM light-sleep | Must be enabled through PM configuration; not implied by DFS alone |

Target support is not proof that PM features are active in the product. The generated `sdkconfig` is the source of truth.

## 3. PM lock hierarchy and reference-count semantics
| Lock | Prevents | Does not necessarily prevent |
|---|---|---|
| `ESP_PM_CPU_FREQ_MAX` | Scaling CPU below configured maximum | It is not a generic peripheral power-domain lock |
| `ESP_PM_APB_FREQ_MAX` | Scaling APB below the maximum APB mode required by the configured system | It does not always force CPU to the absolute maximum if target clock relationships allow otherwise |
| `ESP_PM_NO_LIGHT_SLEEP` | Automatic light-sleep entry | CPU DFS to a lower active frequency |

Locks are recursive/reference counted. The lock's mode is asserted only on the first acquisition and released only after the final matching release. Treat each successful acquire as an ownership token that must be balanced exactly once.

Audit checklist per lock:
- Unique name and owning component/task.
- Lock type and supported clock/sleep modes.
- Acquisition callsite and error-return path.
- Release callsite and all early-return/cancel/deinit paths.
- Runtime acquisition count and current held state.
- Total/max hold time under realistic load.
- Whether the driver holds it across transaction or enable lifetime.

## 4. Peripheral lifecycle map
| Peripheral / driver | Documented lock | Typical lifetime |
|---|---|---|
| I2C master | APB max (when APB clock is selected) | Transaction |
| SPI master | APB max | Transaction |
| GPTimer | APB max | `gptimer_enable()` → `gptimer_disable()` |
| Wi-Fi | APB max | `esp_wifi_start()` → `esp_wifi_stop()`; modem-sleep can release during radio-off |
| SPI slave | APB max | Initialize → free |
| MCPWM timer/capture | APB max | Timer enable → disable |
| Bluetooth | APB/no-light-sleep depending configuration | Controller enable → disable; modem-sleep may release APB but may retain no-light-sleep |

Other drivers may register skip-light-sleep callbacks or have different clock behavior. The table is a measured-worklist, not a complete guarantee for every ESP-IDF component or custom driver.

## 5. DFS and timebase behavior
DFS changes the CPU clock and potentially APB clock. The PM implementation performs a protected clock switch, coordinates MSPI speed mode, updates the FreeRTOS tick/cycle conversion and serializes timekeeping state.

Implications:
- Timer Group counters driven from APB change rate when APB changes; the power-management guide explicitly calls this out.
- Peripheral sources such as XTAL/RC_FAST/REF_TICK avoid dependence on APB frequency if that peripheral supports the source.
- GPTimer APB clock remains stable only while the appropriate lock holds; if using another supported source, verify resolution/accuracy and low-power behavior.
- Do not use CPU cycle count as a wall-clock timebase across DFS without the IDF conversion/clock update path.
- RTOS tick accuracy and esp_timer accuracy are distinct from task scheduling latency.

## 6. Automatic light-sleep admission and tick compensation
PM tickless flow:
1. FreeRTOS predicts an idle interval (`xExpectedIdleTime`).
2. PM checks current mode and all registered peripheral skip-sleep callbacks.
3. PM obtains next ESP Timer alarm and current time.
4. Requested sleep duration is bounded by the next ESP Timer alarm and RTOS idle window.
5. PM invokes sleep-entry callbacks and subtracts their execution time.
6. If duration exceeds the configured minimum sleep threshold, PM sets RTC timer wake-up with an early-wake margin and enters light-sleep.
7. After wake, PM measures elapsed microseconds, compensates the FreeRTOS tick count, and yields/updates the scheduler.
8. PM invokes exit callbacks.

Any nonzero-duration high-resolution ESP Timer event can shorten the sleep window. High-frequency periodic timers can therefore prevent meaningful sleep even if CPU tasks are mostly idle.

## 7. C3 GPIO wake duration and peripheral power-down
C3 supports light-sleep wake by GPIO and other sources, but exact API availability depends on whether the high-performance peripheral domain stays powered. The official sleep guide states the wake signal must be sampled for at least three RTC slow-clock cycles.

Derived minimum pulse approximations:
- RC_SLOW ~136 kHz: 3 cycles ≈ 22.1 μs.
- XTAL32K 32.768 kHz: 3 cycles ≈ 91.6 μs.

These are approximate lower bounds. Use more margin to account for oscillator tolerance, board edge quality and wake synchronizer behavior. For critical alarms, latch the event in external hardware until the MCU acknowledges it.

## 8. Peripheral-specific integration risks
### GPTimer
PM lock is held over enable/disable lifetime. `stop()` does not end the enabled lifetime. Review the clock source: APB gives high-resolution behavior but is frequency-sensitive; alternate sources require measured resolution and compatibility.

### Wi-Fi
Wi-Fi can hold APB max from start to stop. Modem-sleep releases that lock for radio-off intervals but other PM locks and callbacks still govern sleep. Network connectivity does not guarantee immediate downlink reception during sleep/modem-sleep.

### LEDC
LEDC has no general PM lock. PWM sleep behavior is channel-mode and clock-source dependent. C3 KEEP_ALIVE requires RC_FAST and costs sleep current; default channel mode stops PWM signal output during sleep.

### I2C
I2C PM behavior depends on selected clock source and transaction lifetime. Runtime PM lock dump is required before claiming the controller holds or does not hold APB max on the final C3 build.

### ESP Timer
Task-dispatch timers run through the ESP Timer task; ISR-dispatch timers execute a callback in ISR context. Profiling is off by default and adds overhead when enabled. A frequent periodic ESP Timer can continuously shorten idle sleep windows.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| PM-47-01 | Generated config audit | Read final C3 sdkconfig for PM/DFS/tickless/sleep options | Active PM policy is unambiguous |
| PM-47-02 | Lock lifecycle dump | `esp_pm_dump_locks()` at boot, Wi-Fi idle/active, GPTimer enabled/stopped, OTA and sleep | Every held lock has a named owner and justified lifetime |
| PM-47-03 | Lock profiling | Enable `CONFIG_PM_PROFILING` in diagnostic build; collect counts/held time | Longest and leaked lock identified; profiling overhead excluded from production |
| PM-47-04 | DFS frequency trace | Capture CPU/APB clock before/during/after Wi-Fi, I2C, GPTimer and idle | No timer rate changes outside explicit budgets |
| PM-47-05 | Sleep admission trace | Capture PM skip reason, next ESP Timer alarm, sleep rejects/entries | Expected idle windows yield real sleep; veto owners identified |
| PM-47-06 | Tick compensation | Compare esp_timer elapsed time with RTOS ticks after repeated sleep cycles | Tick drift and oversleep within approved tolerance |
| PM-47-07 | PWM sleep continuity | Scope LEDC output across automatic light-sleep with NO_ALIVE and KEEP_ALIVE | Actuator enters defined safe state or remains controlled exactly as designed |
| PM-47-08 | Sensor freshness | ADC/I2C sensor sampling across sleep entry/wake | No stale sample is treated as current; control resumes only after valid sample |
| PM-47-09 | GPIO wake pulse | Sweep pulse duration around 3 slow-clock cycles and actual configured clock | Critical wake event reliably latched with margin |
| PM-47-10 | Console sleep interference | UART output active vs quiescent during sleep entry | UART flush delay and power impact bounded |
| PM-47-11 | Wi-Fi modem-sleep interaction | Radio-on/off periods with other PM locks | APB lock release does not get mistaken for whole-chip sleep admission |

## 10. Measurement contract
Record C3 revision, IDF commit, generated sdkconfig, CPU max/min frequencies, APB frequency, PM enable/DFS/light-sleep configuration, tickless-idle settings, all PM lock names/types/acquire counts, lock profiling duration, all skip-light-sleep callbacks, enabled ESP Timer periods/dispatch modes, GPTimer and LEDC clock/sleep modes, Wi-Fi modem-sleep state, I2C/SPI transaction windows, GPIO wake pins and RTC slow-clock source.

Measure CPU/APB frequency transitions, clock-switch latency, lock acquisition/release count, longest held duration, light-sleep request/accept/reject count, sleep residency, sleep entry/exit overhead, current draw, wake cause, GPIO pulse width, ESP Timer next-alarm distance, FreeRTOS tick drift, PWM waveform continuity and sensor sample age at first post-wake control iteration.

Run idle, Wi-Fi active/modem-sleep, TLS, OTA erase/write, NVS compaction, GPTimer enabled/stopped, I2C burst, LEDC load, UART logging, wake storms and all safety inputs. Use a dedicated diagnostic build for PM profiling and a clean production build for final current/latency measurements.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 PM implementation/Kconfig/API, C3 RTC clock/sleep paths, ESP Timer and official PM/sleep documentation only.
- No proprietary firmware, private device dump, calibration secret or credentials copied.
- No PM config, lock type, DFS frequency, sleep mode, wake pin or peripheral clock changed.
- No THERMION current reduction, wake latency, sleep residency or control timing improvement claimed.
- Actual board wake pin topology, final sdkconfig, lock dump and current/time traces remain open.
- Thermal control must not depend on automatic idle/sleep scheduling; hardware cutoff and actuator inhibit remain independent.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/pm_impl.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_pm/include/esp_pm.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/port/soc/esp32c3/clk.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hw_support/port/esp32c3/rtc_sleep.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hw_support/port/esp32c3/rtc_clk.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_timer/src/esp_timer.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/power_management.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/sleep_modes.rst

## 13. Conclusion
On ESP32-C3, PM hardware support exists but ESP-IDF keeps PM/DFS opt-in by default. Once enabled, three different lock classes govern CPU frequency, APB frequency and light-sleep eligibility; their recursive reference counts and lifecycle boundaries matter more than the number of peripherals. GPTimer and Wi-Fi can hold long-lived APB constraints, while transaction-oriented I2C/SPI locks are shorter. Automatic light-sleep is a tickless-idle admission algorithm bounded by PM locks, skip callbacks and the next ESP Timer alarm. The next evidence step is an actual lock dump plus scope/current/tick measurements—never a speculative PM setting change.