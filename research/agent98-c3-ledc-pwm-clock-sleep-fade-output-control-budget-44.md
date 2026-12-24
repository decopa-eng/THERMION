# Agent 98 — ESP32-C3 LEDC PWM Clocking, Sleep, Fade and Output-Control Budget 44
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned LEDC driver/Kconfig/API, C3 SoC/clock capability declarations and official LEDC target-specific documentation. Scope is the hardware PWM output path and its interaction with a time-critical thermal controller.
Status: peripheral resource, clock-sharing, duty-update, fade and sleep contracts verified; actual actuator topology, output polarity, PWM frequency, load switching behavior, generated sdkconfig and board-level waveform/fault measurements remain open.

## 1. Executive findings
1. ESP32-C3 LEDC exposes four timers, six channels and a maximum timer resolution width of 14 bits. It supports APB, RC_FAST and XTAL clock sources in the target documentation. All C3 LEDC timers/channels operate in low-speed mode; there is no high-speed mode on this target.
2. C3 does not expose the timer-specific clock mux capability. The LEDC documentation explicitly states that targets without `SOC_LEDC_HAS_TIMER_SPECIFIC_MUX` share one clock source across all timers. Consequently, the four timers can use distinct dividers/frequencies/resolutions but cannot independently select APB for one timer and RC_FAST/XTAL for another. Clock source is a shared design decision.
3. C3 clock options documented by Espressif: APB 80 MHz (not described as light-sleep compatible), RC_FAST approximately 20 MHz (DFS-compatible and light-sleep-compatible), and XTAL 40 MHz (DFS-compatible, not documented as light-sleep compatible). The SoC supports RC_FAST calibration; the driver calibrates it before calculating the LEDC divider so PWM frequency can be based on the measured clock rather than an uncalibrated theoretical value.
4. Frequency and duty resolution are coupled. Increasing PWM frequency reduces the maximum achievable duty resolution. The driver computes a divider from source-clock frequency, target frequency and `2^duty_resolution`; it rejects combinations outside hardware bounds rather than silently accepting the requested values. Record `ledc_get_freq()` and scope the actual frequency after configuration.
5. Although C3 timer resolution width is 14 bits, this does not mean every requested PWM frequency can run at 14-bit resolution. The actual feasible resolution depends on shared source clock, divider range and target PWM frequency. Use `ledc_find_suitable_duty_resolution()` as an initial candidate finder and then verify the actual configured frequency and duty steps.
6. All C3 channels are low-speed channels. Duty updates require software to trigger the low-speed update path. `ledc_update_duty()` writes the signal-output enable/duty-start sequence through the driver; the new duty takes effect on the next PWM cycle, not necessarily during the same cycle as the call. Do not treat the API return time as the physical edge-change time.
7. The public API documents `ledc_set_duty()` + `ledc_update_duty()` as non-thread-safe when the same channel is controlled from multiple tasks. `ledc_set_duty_and_update()` is the thread-safe combined alternative. Assign one owner task per actuator channel even when the combined API is used; avoid two independent control loops fighting over one duty register.
8. The `ledc_set_duty_and_update()`/`ledc_update_duty()` path changes a hardware register and activates the new duty at a PWM cycle boundary. This is suitable for periodic heater power modulation, but the application's control-loop period, PWM period and switching device response are three different time scales and must be designed separately.
9. C3 has a hardware limitation at maximum duty resolution: the duty value exactly equal to `2^duty_resolution` is not reachable. The official LEDC documentation warns that attempting it can overflow the hardware duty counter and corrupt the channel. Use the maximum valid duty reported by the driver; do not assume integer 100% is safe at the maximum resolution.
10. The LEDC driver does not acquire a power-management lock to prevent light-sleep. PWM behavior during light-sleep is controlled by the channel's `sleep_mode` and the compatibility of the shared source clock. The default `LEDC_SLEEP_MODE_NO_ALIVE_NO_PD` stops output during sleep while keeping the LEDC power domain powered.
11. `LEDC_SLEEP_MODE_KEEP_ALIVE` keeps PWM output running during light-sleep only when its bound clock source is light-sleep compatible. On C3, RC_FAST is the documented light-sleep-compatible choice. This costs sleep power because the clock source and LEDC power domain must remain powered.
12. A sleep-compatible RC_FAST choice is still a shared-source decision for all C3 LEDC timers. If one channel must continue during light-sleep, timers used by other channels also inherit the source selection; validate their frequency/resolution combinations together.
13. The register-retention sleep mode `LEDC_SLEEP_MODE_NO_ALIVE_ALLOW_PD` is not supported by the inspected C3 target capability profile. The driver explicitly returns `ESP_ERR_NOT_SUPPORTED` for this mode when the SoC lacks `SOC_LEDC_SUPPORT_SLEEP_RETENTION`. Do not budget a power-domain-off retention mode for C3 LEDC.
14. `LEDC_CTRL_FUNC_IN_IRAM` defaults off. When enabled it places the control functions `ledc_update_duty()` and `ledc_stop()` in IRAM and selects the shared peripheral-control IRAM option. This helps ISR/cache-safe use of those specific functions, but does not make all LEDC configuration APIs or arbitrary application callbacks cache-safe.
15. The PWM waveform itself is generated by peripheral hardware after configuration; CPU flash-cache-off periods do not inherently require the CPU to toggle each PWM edge. However, software changes made during cache-off require the specific control function and its data/call graph to be IRAM/internal-safe. Keep the actuator's safe-disable mechanism independent of a call into flash-resident application code.
16. `ledc_stop()` sets the channel idle level, disables signal output and triggers the low-speed channel update. This is a software-controlled stop path with defined `idle_level`; it is not an independent hardware over-temperature/over-current gate. Verify reset state, GPIO matrix state and external driver input polarity on the board.
17. C3 supports LEDC fade stop. A non-blocking fade can be aborted with `ledc_fade_stop()`, and the API guarantees duty is fixed no later than one PWM cycle after the function returns. However, a fade started with `LEDC_FADE_WAIT_DONE` cannot be stopped by that API; it continues to its target. A control loop that needs immediate duty authority must not start a blocking-wait fade.
18. LEDC fade is an autonomous hardware duty progression, which can reduce CPU updates for a cosmetic ramp. It is generally a poor fit for closed-loop thermal power control because the hardware ramp proceeds without observing new temperature/error feedback. Prefer discrete fixed-duty updates from the control task; use hardware fade only for non-safety-critical soft transitions with bounded interruption behavior.
19. Fade completion callbacks run in ISR context. The driver allocates an IRAM interrupt for the fade ISR; registered callbacks should be in IRAM and user context internal. The driver logs warnings if callback/context placement is not correct, but warns rather than making an otherwise unsafe user call graph correct.
20. Fade duration computed by `ledc_set_fade_with_time()` can vary by up to a factor of two due to integer rounding of total PWM cycles versus duty delta. If exact ramp duration matters, split the ramp into multiple steps whose cycle/duty ratio is exactly representable, or perform closed-loop updates in the application.
21. The LEDC driver has no general PM lock for output continuity. If the application permits light-sleep while an actuator PWM is active, output behavior must be explicit. Default mode stops the signal; KEEP_ALIVE requires a suitable clock and power domain. An unexpected sleep entry must never be allowed to turn heater control into an uncontrolled static GPIO level.
22. The most robust C3 heater architecture is to configure LEDC once, keep PWM generation in hardware, use one control task as the sole duty owner, update at a bounded control cadence, reject stale sensor data, and retain an independent hardware series cutoff/driver-enable gate that can force the power stage off even if CPU, flash, timer, Wi-Fi or PWM configuration code stops running.

## 2. C3 LEDC hardware inventory
| Capability | C3 value |
|---|---:|
| LEDC supported | Yes |
| LEDC timers | 4 |
| LEDC channels | 6 |
| Timer resolution width | 14 bits |
| Speed mode | Low speed only |
| Clock source choices documented | APB 80 MHz, RC_FAST ~20 MHz, XTAL 40 MHz |
| Timer-specific clock mux | Not present |
| Fade-stop hardware support | Yes |
| LEDC sleep retention | Not exposed in inspected C3 capability header |

All C3 channels share the low-speed engine. The number of channels is not the number of independent clocks: channels are bound to one of four timers and timers share a single selected source clock on this target.

## 3. Clock-source and timer-sharing implications
| Clock | Nominal frequency | DFS compatible | Light-sleep compatible |
|---|---:|---|---|
| APB | 80 MHz | Not claimed in C3 LEDC table | Not claimed |
| RC_FAST | ~20 MHz | Yes | Yes |
| XTAL | 40 MHz | Yes | Not claimed |

RC_FAST calibration is implemented by the driver before it computes the timer divider when requested and not already measured. This is important to frequency accuracy, but calibration does not remove oscillator tolerance/temperature/aging from the product acceptance envelope.

Shared source constraint:
- One source choice applies to all C3 LEDC timers.
- Every timer can still use its own divider, duty resolution and frequency subject to the shared source and hardware limits.
- Configuring one timer with a different global source while another timer has already acquired the current source can fail with a timer clock conflict.
- Plan all channel/timer frequencies as one clock-source matrix before initialization.

## 4. Frequency, resolution and duty arithmetic
Conceptual relationship:
`PWM_frequency ≈ source_clock / (divider × 2^duty_resolution)`.

The driver's divider arithmetic uses the selected clock source, target frequency and `precision = 1 << duty_resolution`; it returns an error if no divider can meet the requested pair. The exact permitted divider range and fractional representation are hardware-specific, so do not use the equation as a replacement for the driver's validation.

Acceptance procedure:
1. Choose the required PWM frequency from the switching-device, power-stage and thermal-ripple constraints.
2. Compute candidate duty resolution with `ledc_find_suitable_duty_resolution()` for the selected source clock.
3. Configure timer first, channel second, as the official guide recommends.
4. Read back frequency with `ledc_get_freq()` and confirm duty step with scope/logic capture.
5. Exercise min, nominal and max duty values; avoid the forbidden `2^resolution` edge at maximum resolution.

The documentation's generic 5 kHz/13-bit example is not an exact C3 guarantee. C3's 14-bit hardware width is a ceiling, not a promise of 14-bit at the chosen switching frequency.

## 5. Update atomicity, ownership and output timing
LEDC low-speed mode requires software-triggered updates. `ledc_update_duty()` triggers the programmed duty and the hardware applies it on the next PWM cycle. This is deterministic at the peripheral boundary but asynchronous relative to the task call.

Recommended ownership rules:
- One control task owns each channel's duty value.
- Configuration APIs run only during initialization or controlled reconfiguration.
- Avoid separate task calls to `ledc_set_duty()` and `ledc_update_duty()` on the same channel without a common lock/owner.
- Prefer `ledc_set_duty_and_update()` when a combined thread-safe transaction is needed.
- Track requested duty separately from hardware-applied duty and record the time/sequence at which the update request was issued.
- Treat `ledc_stop()` idle level as a board-level electrical state that must be measured under reset, boot, sleep and software-fault conditions.

## 6. Cache-off and IRAM behavior
`CONFIG_LEDC_CTRL_FUNC_IN_IRAM` defaults off. Enabling it places `ledc_update_duty()` and `ledc_stop()` in IRAM and selects the shared peripheral control IRAM configuration.

Important boundary:
- LEDC peripheral waveform generation continues in hardware once configured; software does not synthesize each PWM edge.
- The normal duty-update and stop APIs should not be assumed callable with cache disabled when control-function IRAM is off.
- Even with the option enabled, verify the entire application call graph, locks, context objects and constants used by the call are internal/cache-safe.
- Do not run timer/channel initialization, heap allocation or fade service installation from cache-off ISR paths.
- Maintain a separate physical power-stage enable/inhibit path for emergency shutdown.

## 7. Light-sleep and output continuity
Default C3 channel sleep mode is `LEDC_SLEEP_MODE_NO_ALIVE_NO_PD`: no PWM signal output during sleep; LEDC power domain is kept powered.

`LEDC_SLEEP_MODE_KEEP_ALIVE` is the continuity option. It requires a light-sleep-compatible clock source. C3's documented compatible source is RC_FAST; the trade is that the clock source and LEDC power domain remain powered, increasing sleep current.

`LEDC_SLEEP_MODE_NO_ALIVE_ALLOW_PD` requests register retention while LEDC power is removed, but C3 lacks the `SOC_LEDC_SUPPORT_SLEEP_RETENTION` target capability and the driver rejects this mode. Do not use an unsupported retention mode as a power optimization.

A running fade may continue during light-sleep when KEEP_ALIVE is selected, but the target duty can be slightly missed and corrected after wake-up. With a power-down retention mode on supported targets, an unfinished fade does not resume; it restores a fixed duty equal to the value at sleep entry. The C3 mode itself is not supported.

## 8. Hardware fade versus closed-loop control
LEDC hardware fade moves duty between values using hardware steps. On C3 the fade can be stopped, but only when started non-blocking; `LEDC_FADE_WAIT_DONE` cannot be interrupted by `ledc_fade_stop()`.

Use cases:
- Acceptable: bounded startup ramp for a non-safety-critical load after all sensor/safety preconditions pass.
- Avoid: autonomous fade as the normal heater PID output, because new sensor samples and error corrections cannot continuously re-plan the active fade.
- Mandatory: if a fade is used, test stop latency and final duty within one PWM period; external hardware inhibit must still override the power stage.

Fade callbacks are ISR callbacks. Keep them short and internal-memory safe. Do not use them to run PID, read sensors, write NVS or perform network work.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| LEDC-44-01 | Clock-source matrix | Configure every required timer using APB/RC_FAST/XTAL candidates | Shared-clock constraints and all requested timer rates proven |
| LEDC-44-02 | Frequency/resolution envelope | Sweep frequency and resolution; read back frequency | No rejected combinations in production config; true resolution documented |
| LEDC-44-03 | Duty endpoint | Test 0, 1, max-1 and forbidden max value under supported resolution | No overflow/corruption; electrical output states known |
| LEDC-44-04 | Duty update phase | Timestamp task call and scope next PWM edge | Worst-case update-to-effect latency bounded by one PWM cycle plus call latency |
| LEDC-44-05 | Multi-channel timer sharing | Bind six channels across four timers with common source | No hidden timer/source conflict; channels independently controlled |
| LEDC-44-06 | Cache-off PWM continuity | Run flash erase/write while PWM is active; inspect waveform | Hardware waveform remains valid; control updates only through proven IRAM path |
| LEDC-44-07 | Light-sleep modes | NO_ALIVE vs KEEP_ALIVE with each supported clock | Sleep entry never creates unintended heater-on/static level |
| LEDC-44-08 | Fade interruption | Nonblocking fade then call `ledc_fade_stop()` | Duty fixed within one PWM cycle; blocking fade behavior separately tested |
| LEDC-44-09 | Control ownership | Concurrent duty writers in test build | Race is prevented by single-owner architecture |
| LEDC-44-10 | Reset and power-stage inhibit | Brownout/reset/bootloader/OTA during PWM active | External inhibit forces the load safe independent of LEDC software |

## 10. Measurement contract
Record C3 silicon revision, board/driver polarity, GPIO pin mux, LEDC timer/channel allocation, common clock source, source calibration result, timer divider, requested/read-back frequency, duty resolution, hpoint, current/requested/applied duty, channel sleep mode, fade state, `CONFIG_LEDC_CTRL_FUNC_IN_IRAM`, GPIO output-enable and external power-stage inhibit state.

Measure actual PWM frequency and jitter, duty step linearity, duty update-to-next-cycle latency, phase relation across channels, reset idle level, light-sleep output continuity, light-sleep current, cache-off waveform continuity, fade duration/stop latency and switching-device waveform at the load. Test minimum/maximum voltage and operating temperature, APB/DFS transitions, Wi-Fi/TLS/OTA activity, NVS flash operations and watchdog/reset events.

Use oscilloscope and current probe for the physical output path; software timestamps alone cannot prove pin-level or power-stage behavior. Run production configuration without debug logging/tracing for final timing.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 LEDC driver, headers, C3 SoC capabilities, clock definitions and official LEDC documentation only.
- No proprietary controller firmware, binary, calibration data or private protocol copied.
- No PWM clock, frequency, resolution, fade, sleep or GPIO setting changed.
- No THERMION output waveform, control stability, switching loss, RAM/CPU saving or safety result claimed.
- Actual actuator topology, power device, reset-level behavior, generated sdkconfig and board-level scope/current tests remain open.
- Software PWM is not the independent thermal safety mechanism. Maintain a physical series cutoff and hardware output inhibit with safe reset bias.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/src/ledc.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/include/driver/ledc.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/clk_tree_defs.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/ledc.rst

## 13. Conclusion
LEDC is a viable hardware PWM generator for ESP32-C3, with 4 timers, 6 channels and up to 14-bit timer width, but all channels are low-speed and all timers share one source clock. Choose source/frequency/resolution as a single clock-domain design. The peripheral can continue generating a configured waveform without per-edge CPU work, while duty updates take effect on a later PWM cycle. Light-sleep defaults stop output; KEEP_ALIVE requires RC_FAST on C3 and costs power. Hardware fade is interruptible only in nonblocking mode and should not replace feedback-driven thermal control. Preserve an independent physical output inhibit.