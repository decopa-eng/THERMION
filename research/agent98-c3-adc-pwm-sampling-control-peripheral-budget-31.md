# Agent 98 — ESP32-C3 ADC Sampling, DMA Buffering and PWM Output Peripheral Budget 31
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pinned SDK driver and SoC contracts verified; THERMION sensor topology, chosen output peripheral, board pin map and measured control-loop timing remain open.

## 1. Executive findings
1. ESP32-C3 has two ADC peripherals, but its digital controller supports ADC1 only by default (`SOC_ADC_DIG_SUPPORTED_UNIT(UNIT)` returns true only for unit 0). ADC2 oneshot and continuous operation are explicitly discouraged by ESP-IDF Kconfig because the C3 ADC2 digital controller is unstable; force-enable options default off. Use ADC1 for a continuous sampling path unless a board-specific errata qualification says otherwise.
2. C3 ADC digital conversion is 12-bit, each result consumes 4 bytes, the pattern table holds at most 8 entries, and the documented sample-frequency range is 611–83,333 samples/s. Those are hardware-driver limits, not a recommendation to sample a thermal sensor near the upper bound.
3. ADC oneshot read is synchronous and takes an ADC unit lock with a try-acquire path, enters a critical section, configures the channel and performs the conversion. Contention can return `ESP_ERR_TIMEOUT`; this is not a zero-cost getter. Schedule it at the sensor's actual bandwidth and keep it out of high-priority ISR paths.
4. Continuous ADC mode allocates its context, ring-buffer storage, ring-buffer structure and DMA RX frames from internal RAM. The DMA frame buffers explicitly require `MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT`. A large `max_store_buf_size` therefore directly consumes the same scarce internal capability pool needed by Wi-Fi and other DMA users.
5. The continuous-mode ring buffer stores conversion frames until the application reads them. If the pool fills, the ISR path either flushes the old data when `flush_pool` is configured or calls the pool-overflow callback. The callback itself runs in ISR context. A slow consumer can therefore lose samples or cause the overflow path to run repeatedly.
6. Continuous ADC callbacks are ISR callbacks. When `CONFIG_ADC_CONTINUOUS_ISR_IRAM_SAFE` is enabled, the driver verifies callback function pointers are in IRAM; the header also requires callback callees and accessed variables to be in IRAM/internal RAM. Keep callbacks minimal: record a timestamp/counter and notify a task, not perform filtering, logging, allocation or control computation.
7. `CONFIG_ADC_CONTINUOUS_ISR_IRAM_SAFE` defaults off. Enabling it also selects GDMA ISR-in-IRAM where supported. This is a cache-off execution guarantee with memory-placement costs; it is not automatically required for every periodic temperature measurement. Decide only after the control continuity requirement during flash erase/write is defined.
8. C3's ADC calibration scheme is not covered by the ESP32-only eFuse calibration Kconfig block. Do not assume classic ESP32 two-point/Vref eFuse calibration behavior on C3. Use the target-supported calibration scheme and validate against a traceable external measurement over the intended temperature and voltage range.
9. LEDC is supported on C3 with 4 timers, 6 channels, APB and XTAL clock sources, and maximum 14-bit duty resolution. C3 uses low-speed LEDC mode; duty updates are software/API-driven rather than ESP32 high-speed group behavior. Frequency and resolution are interdependent.
10. `LEDC_CTRL_FUNC_IN_IRAM` defaults off. Enabling places `ledc_update_duty()` and `ledc_stop()` in IRAM and makes them callable from IRAM context; it may improve driver latency but increases IRAM pressure. Do not confuse this with `LEDC` waveform generation itself: the peripheral continues generating the programmed PWM in hardware.
11. MCPWM Kconfig is conditional on `SOC_MCPWM_SUPPORTED`; the inspected C3 SoC capability header does not define that capability. Do not design a C3 build around MCPWM timers/operators/fault-brake APIs without a positive target capability and build-time proof. For C3, LEDC is the supported PWM peripheral in the pinned SoC capability header.
12. For a heater/SSR output, PWM peripheral selection is a safety and load-interface decision, not just a CPU optimization. A hardware-generated waveform removes per-period software toggling, but a timer peripheral does not guarantee safe output during reset, brownout, cache-off, pin-mux initialization or firmware crash. External pull-down/enable gating and an independent thermal cutoff remain required.
13. The most useful memory optimization for periodic temperature acquisition is generally a bounded oneshot/ADC1 schedule or a very small continuous DMA ring buffer sized from measured consumer latency—not a large sample backlog. More queued conversions increase internal DMA memory and can deliver stale samples to the controller.

## 2. ESP32-C3 ADC hardware contract
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

| Capability | C3 value |
|---|---:|
| ADC peripherals | 2 |
| Digital-controller supported unit | ADC1 only |
| ADC channels | ADC1: 5; ADC2: 1 |
| Resolution | 12-bit |
| Digital result size | 4 bytes |
| Pattern table entries | 8 |
| Digital sample-frequency range | 611–83,333 Hz |
| ADC DMA support | Yes |
| ADC digital IIR filters | 2 |
| ADC monitors | 2 |

Kconfig `ADC_CONTINUOUS_FORCE_USE_ADC2_ON_C3_S3` and `ADC_ONESHOT_FORCE_USE_ADC2_ON_C3` both default off and explicitly warn that ADC2 digital controller on C3 is unstable. Do not force ADC2 for product sampling without a documented errata-based qualification.

## 3. Oneshot mode: CPU and critical-section behavior
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_oneshot.c

`adc_oneshot_read()` validates handle/channel, attempts to acquire the unit lock (returns `ESP_ERR_TIMEOUT` if unavailable), enters the ADC RTC spinlock critical section, configures the channel and performs conversion handling before returning raw data.

Implications:
- It is suitable for low-rate sensor polling when the sampling period is much slower than conversion and contention is absent.
- Do not call it from an ISR or a control path that cannot tolerate lock/critical-section latency.
- Do not spin-retry on `ESP_ERR_TIMEOUT`; preserve previous valid sample and record a bounded diagnostic counter.
- Sample at a rate justified by sensor response, thermal plant time constant and noise filtering—not at the ADC's maximum supported frequency.
- Calibrate/linearize outside the most timing-sensitive ISR; keep raw sample capture and control scheduling distinct.

The driver has an optional `CONFIG_ADC_ONESHOT_CTRL_FUNC_IN_IRAM`, default off. When enabled, its ISR version uses internal RAM allocation requirements. Do not enable merely to accelerate normal task-context reads.

## 4. Continuous mode: internal DMA and ring-buffer budget
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_continuous.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/include/esp_adc/adc_continuous.h

At handle creation the driver allocates:
- ADC context: internal 8-bit memory;
- ring-buffer storage: `max_store_buf_size` bytes in internal 8-bit memory;
- static ring-buffer structure: internal 8-bit memory;
- DMA RX frame storage: internal + DMA + 8-bit memory, with `INTERNAL_BUF_NUM × conv_frame_size` bytes.

The header requires `conv_frame_size` to be a multiple of `SOC_ADC_DIGI_DATA_BYTES_PER_CONV` (4 bytes on C3). The ring-buffer capacity is application-configured and should be calculated, not maximized.

### 4.1 Buffer sizing model
Minimum declared storage components:
`internal_ring_storage = max_store_buf_size + sizeof(StaticRingbuffer_t) + sizeof(adc_continuous_ctx_t) + INTERNAL_BUF_NUM * conv_frame_size + driver/interrupt metadata`.

The driver-private `INTERNAL_BUF_NUM` and exact structure sizes must be resolved from the pinned source/build; do not estimate a fixed byte total without the generated compiler ABI and actual configuration.

For a thermal sensor, choose a bounded frame that covers only the worst expected scheduling delay of the consumer. A queue that holds seconds of stale temperature data is not resilience; the control loop should consume the newest valid sample and flag stale data.

### 4.2 Pool overflow and callback semantics
The ISR checks for a completed conversion frame and places data in the ring buffer. When the ring buffer cannot accept more data, `flush_pool` controls whether older buffered data is discarded; otherwise the overflow callback is invoked if registered. This callback is an ISR callback and must remain bounded.

Recommended callback behavior: increment an internal counter, capture minimal frame metadata, notify a high-priority sampling/processing task with ISR-safe primitives, and return. Filtering, conversion-to-engineering-units, logging, NVS writes and actuator updates belong in task context.

## 5. ADC calibration and accuracy boundary
`adc_cali_raw_to_voltage()` dispatches through the selected calibration scheme. The inspected ADC Kconfig's two-point and Vref eFuse options are under `depends on IDF_TARGET_ESP32`; they do not establish those same eFuse calibration defaults for C3.

Required C3 sensor calibration protocol:
1. Record exact C3 module/chip revision, ADC1 channel, GPIO, attenuation and bit width.
2. Validate the target-supported calibration scheme and whether any eFuse calibration data exists for that target.
3. Compare raw-to-voltage against a traceable DMM/source at multiple points across the operating range.
4. Characterize nonlinearity, attenuation error, noise, source impedance, settling time and temperature drift.
5. Calibrate the complete sensor divider/amplifier/thermistor chain, not only the ADC core.
6. Store user/factory calibration as versioned immutable or protected data; do not rewrite NVS every sample.
7. Define out-of-range/open/short detection and fail-safe behavior independently of the normal measurement filter.

Do not claim a temperature accuracy from nominal 12-bit resolution alone. ADC reference tolerance, attenuation, front-end impedance, sensor transfer function and board leakage dominate actual system accuracy.

## 6. LEDC PWM on C3
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/src/ledc.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/ledc.rst

C3 capabilities:
- 4 LEDC timers;
- 6 LEDC channels;
- APB clock support;
- XTAL clock support;
- 14-bit maximum duty resolution;
- low-speed LEDC mode only on non-original-ESP32 targets.

Frequency and duty resolution are coupled: higher PWM frequency reduces available duty resolution. Source clock selection also changes the achievable range and stability across clock/power-management changes.

`LEDC_CTRL_FUNC_IN_IRAM` defaults off and places only `ledc_update_duty()`/`ledc_stop()` control functions into IRAM. Hardware PWM generation continues autonomously after a duty setting is programmed; software need not toggle the GPIO each period.

Important limitation: the LEDC duty API rejects a value at the maximum `2^resolution` edge on C3's maximum resolution; 100% duty at the maximum resolution is not reachable via that endpoint and can corrupt duty calculation. Test full-off/full-on boundary handling and use explicitly safe output gating rather than assuming a 100% duty code is available.

### 6.1 PWM control policy
- Use a single timer/channel for a single actuator waveform unless independent frequency/resolution is required.
- Update duty only when the commanded value changes by a meaningful amount; avoid high-frequency redundant register writes.
- Prefer hardware fade only for non-safety-critical gradual transitions; do not use fade to implement a thermal trip or emergency shutdown.
- Determine the clock source and power-management lock behavior so PWM frequency remains valid under DFS/light sleep.
- Define reset/default pin state and external gate so PWM is inactive when the MCU is unpowered, booting or in reset.

## 7. MCPWM applicability and safety
MCPWM driver Kconfig is guarded by `SOC_MCPWM_SUPPORTED`. The inspected ESP32-C3 `soc_caps.h` has no `SOC_MCPWM_SUPPORTED` definition. Therefore MCPWM is not a supported driver path for the pinned C3 target, despite MCPWM source files existing in ESP-IDF for other SoCs.

Do not add MCPWM APIs to the C3 product architecture or depend on hardware brake/fault mechanisms unless the actual target's SoC capability and component build prove support. For C3 safety, use an external hardware inhibit/thermal cutoff and a supported GPIO/LEDC implementation.

## 8. Cache-off and real-time continuity
Continuous ADC ISR safety defaults off; MCPWM ISR cache-safe defaults off; LEDC control functions IRAM defaults off. These settings mean no blanket guarantee exists that ADC callbacks or software control APIs remain callable during flash cache-disabled windows.

Do not assume that a peripheral's hardware counter stops when flash cache is disabled. Separate:
- autonomous waveform generation already programmed in peripheral hardware;
- ISR event handling that may need IRAM-safe call graph/data;
- software duty updates that may be suspended with ordinary tasks;
- fault input hardware behavior and external shutdown path.

For a thermal controller, output safety must not depend on an application task successfully running during flash erase/write. Qualify the exact output pin and external driver behavior through reset, brownout, OTA erase/write and watchdog reset.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| ADC-UNIT-01 | ADC unit policy | ADC1-only build; verify all channel mappings | No ADC2 digital use on C3 |
| ADC-ONESHOT-02 | Oneshot schedule | Low-rate periodic reads under Wi-Fi/TLS load | Bounded read latency; no lock-timeout loops |
| ADC-CONT-03 | Continuous ring buffer | Compute frame/store size from maximum consumer delay | Internal DMA largest block remains above margin; no overflow |
| ADC-IRAM-04 | ISR cache safety | Diagnostic flash-write/cache-off test | Call graph/data fully IRAM/internal or ADC interrupts intentionally deferred |
| ADC-CAL-05 | End-to-end calibration | DMM multi-point plus sensor-chain calibration | Declared absolute error and drift limits met |
| ADC-FAULT-06 | Sensor open/short/out-of-range | Inject open, short, drift and stuck values | Safe output and fault latch independent of filter |
| LEDC-07 | PWM frequency/resolution | Sweep supported clock/frequency/duty matrix | Stable frequency, no glitches, acceptable quantization |
| LEDC-IRAM-08 | Control API in IRAM | Compare default vs IRAM control functions | Latency benefit exceeds IRAM cost; cache-off behavior proven |
| LEDC-SLEEP-09 | Power management | DFS/light sleep and wake tests | Frequency and output state restored safely |
| OUTPUT-RESET-10 | Reset/power failure | Reset, brownout, flash operation, watchdog reset | External gate forces safe output with MCU unavailable |

## 10. Measurement contract
Record generated sdkconfig, C3 silicon revision, ADC unit/channel/pin, attenuation/bitwidth, sampling frequency, frame size, ring-buffer size, DMA buffer count, ISR IRAM options, calibration scheme and coefficients; internal/DMA heap before/after ADC initialization; pool high-water/overflow/drop counts; raw noise and calibrated voltage/temperature error; oneshot p50/p95/p99/max latency; PWM frequency/duty quantization/jitter; LEDC clock source/DFS/light-sleep transitions; output pin/reset/brownout logic; thermal-loop deadlines and OTA cache-off behavior.

Test with Wi-Fi RX/TX/TLS/OTA active, flash erase/write, CPU load, ADC consumer delay, sensor open/short, supply/temperature corners, duty boundaries and MCU reset/brownout.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 ADC, LEDC, MCPWM Kconfig/source and ESP32-C3 SoC capability definitions.
- No proprietary device firmware, vendor binary or private protocol copied.
- No ADC unit, sampling frequency, PWM timer, pin, duty, ISR or output policy changed.
- No THERMION accuracy, RAM, CPU or control-timing improvement claimed.
- Actual board pinout, sensor front-end, output driver, generated sdkconfig and hardware validation remain open.
- Independent hardware thermal cutoff, safe reset output, and applicable thermal P0 gates remain mandatory.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/Kconfig
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_oneshot.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_continuous.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_cali.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/include/esp_adc/adc_continuous.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/Kconfig
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_ledc/src/ledc.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/ledc.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_mcpwm/Kconfig

## 13. Conclusion
For ESP32-C3, the conservative acquisition path is ADC1. Oneshot is synchronous and lock/critical-section-bound; continuous mode consumes internal DMA plus internal ring-buffer memory and needs a bounded consumer/overflow policy. LEDC provides autonomous hardware PWM with 4 timers/6 channels and up to 14-bit resolution; MCPWM is not enabled by the inspected C3 SoC capability. Keep thermal trips and output-off behavior independent of ADC callbacks, PWM task updates and flash cache availability.