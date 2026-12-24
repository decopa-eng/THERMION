# Agent 98 — ESP32-C3 ADC One-Shot, Continuous DMA, Calibration and Hardware-Monitor Budget 43
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned ESP-IDF ADC one-shot/continuous/calibration implementations, C3 SoC capability declarations and official ADC driver documentation. This stage focuses on control-sensor acquisition and the actual C3 errata boundaries, not generic ADC advice.
Status: source-level contracts and resource geometry verified; THERMION sensor front-end, pin map, generated sdkconfig, physical calibration, noise/settling and sample-jitter measurements remain open.

## 1. Executive findings
1. ESP32-C3 digital ADC continuous/DMA support is restricted to ADC1. C3 ADC2 DMA is documented as unstable and no longer supported for conversion retrieval; Kconfig defaults to rejecting it. A force-use option exists only for compatibility and is not a defensible production sensor path.
2. ESP32-C3 ADC2 one-shot is also documented as unstable and no longer supported. `CONFIG_ADC_ONESHOT_FORCE_USE_ADC2_ON_C3` defaults off. The C3 `SOC_ADC_DIG_SUPPORTED_UNIT()` macro returns true only for ADC unit 0 (ADC1), even though the SoC reports two ADC peripherals and one ADC2 channel. Do not infer that a reported ADC2 channel count makes ADC2 usable for reliable product acquisition.
3. C3 target capability facts: ADC1/ADC2 peripheral count 2; ADC1 has 5 channels and ADC2 has 1; max channels 5; digital controller supports only ADC1; one digital controller; 8 pattern slots; fixed 12-bit digital/RTC width; 4 bytes per DMA conversion result; continuous sample-frequency validation range 611–83,333 samples/s.
4. Continuous mode is a DMA producer feeding a ring-buffer pool. Driver allocation is fixed at handle creation: internal control context, internal ring-buffer storage of `max_store_buf_size`, `StaticRingbuffer_t`, five internal DMA frame buffers of `conv_frame_size` each, and internal DMA descriptors. Thus the first-order explicit payload budget is `max_store_buf_size + 5 × conv_frame_size + descriptor bytes + context/ring metadata`; the pool is not free or zero-copy application memory.
5. Every conversion result is 4 bytes on C3. `conv_frame_size` must be a multiple of 4. A frame contains several conversions; the DMA EOF event and callback cadence is determined by frame size and sample rate. Larger frames reduce callback frequency but increase per-frame latency and DMA buffer residency; smaller frames increase interrupt/callback overhead.
6. The DMA descriptor count is `ceil(conv_frame_size / DMA_DESCRIPTOR_BUFFER_MAX_SIZE_4B_ALIGNED) × 5`. Descriptor memory is allocated with explicit internal + DMA + 8-bit capabilities and an alignment requirement. Do not size only the five payload buffers and forget descriptor storage/cache-line padding.
7. The conversion frame buffer passed to `on_conv_done` is maintained by the driver. Application code must never free it. The callback runs in ISR context; it should capture status/sequence or notify a task and return. If the application needs data after the callback, use the supported ring-buffer read API or copy only the required bounded data.
8. Two different overload conditions must be distinguished: the DMA frame callback is generated when a frame completes; the software ring-buffer pool can overflow when the consumer reads more slowly than the producer. If `flush_pool` is false, new results are lost; if true, the ISR discards old pool data to keep newer data. This is a freshness-vs-history trade, not a way to increase throughput.
9. On pool overflow, `on_pool_ovf` is called from ISR context and its event data is empty; it is a notification, not a pointer to a lost frame. `adc_continuous_read()` reports `ESP_ERR_INVALID_STATE` after overflow to make the data-loss condition visible. Application logic must count this event and re-establish sensor freshness rather than silently using the last value.
10. `CONFIG_ADC_CONTINUOUS_ISR_IRAM_SAFE` defaults off. When enabled, the driver's internal ISR can continue saving results while flash cache is disabled, but the driver APIs themselves remain not IRAM-safe. User callbacks must reside in IRAM, context in internal DRAM, and all transitive callback callees/data must satisfy cache-off rules.
11. Even with ADC continuous ISR IRAM-safe enabled, the application cannot call arbitrary ADC driver APIs during flash erase/write. The feature protects the ISR data-capture path; it does not make `adc_continuous_read`, reconfiguration, allocation or the entire ADC component cache-safe.
12. Continuous mode takes an `ESP_PM_APB_FREQ_MAX` lock after `adc_continuous_start()` and releases it on `adc_continuous_stop()`. The APB lock prevents dynamic clock changes from changing sample timing while sampling. Failing to pair start/stop correctly can leave power management constrained; keeping continuous acquisition active means accepting the lock and the related light-sleep limitation.
13. One-shot mode is a polling conversion. `adc_oneshot_read()` acquires a shared ADC unit lock and enters a critical section while it sets up the channel, enables analog clock, performs the conversion, disables the clock and releases the lock. It does not block the task while waiting for another event; it occupies the caller's CPU during the conversion and should not be called from an ISR.
14. One-shot APIs are documented thread-safe across tasks, but ADC unit arbitration may return `ESP_ERR_TIMEOUT` when the hardware is busy. A timeout means the raw result is invalid. Do not reuse an earlier raw value as though a new conversion succeeded without tracking timestamp and freshness.
15. The ISR one-shot API is a separate call path (`adc_oneshot_read_isr`). Its existence does not make the normal `adc_oneshot_read()` ISR-safe. The fast read/control-function placement is controlled by `CONFIG_ADC_ONESHOT_CTRL_FUNC_IN_IRAM`, default off; cache-off use must be audited against the exact function and full call graph.
16. C3 uses the ADC curve-fitting calibration scheme, not the generic line-fitting scheme described for some other chips. Curve fitting requires valid ADC calibration eFuse encoding/version data. The driver returns `ESP_ERR_NOT_SUPPORTED` when required eFuse calibration data/version is unavailable; do not silently claim calibrated millivolts after that failure.
17. C3's default analog reference is nominally 1,100 mV, but Espressif's ADC guide states actual chip reference may vary from 1,000 to 1,200 mV. Calibration uses the on-chip eFuse reference/calibration data and a two-step transform: first linear coefficients from eFuse reference points, then attenuation-specific error correction polynomial.
18. The C3 curve-fitting coefficients are shared by ADC1 and ADC2 and differ by attenuation. Attenuations 0–2 use three polynomial terms; attenuation 3 uses five. Channel does not select a separate polynomial on C3; the `chan` field exists in the scheme config for extensibility. Preserve the exact attenuation used to generate each calibration handle.
19. ADC continuous hardware IIR filter and threshold monitor are optional peripherals, not free software abstractions. C3 exposes two IIR filters and two digital monitors. Filters allocate a context; monitors allocate internal memory and an interrupt. Monitor callbacks execute in ISR context and must be bounded/IRAM-safe when cache-safe mode is enabled.
20. ADC monitor callbacks are not a replacement for independent heater over-temperature protection. They are a firmware notification path that can be delayed by interrupt/cache conditions and should only feed a safety state machine; hardware comparator/thermal cutoff remains independent.
21. Continuous ADC driver APIs are not guaranteed thread-safe. The driver arbitrates the shared hardware unit, but application ownership must still serialize start/stop/configure/read/deinit and keep a clear single owner. One-shot public APIs have explicit thread-safety guarantees; do not transfer that guarantee to continuous mode.
22. ADC calibration conversion and physical sensor calibration are different layers. eFuse ADC calibration converts ADC raw code to pin voltage. Thermistor/divider/amplifier/RTD or other sensor conversion then maps pin voltage to physical temperature. Do not conflate the SoC's voltage calibration with the product's sensor accuracy calibration.
23. The best thermal-controller baseline is usually ADC1 one-shot for low-rate independent sensor samples or ADC1 continuous mode when multiple-channel periodic capture/filter/threshold needs are proven. Choose from measured sample cadence/noise/latency; do not enable continuous DMA by default merely because it exists.

## 2. ESP32-C3 ADC capability and errata matrix
| Capability | C3 source fact | Product interpretation |
|---|---:|---|
| ADC peripherals | 2 | ADC1 + ADC2 blocks exist |
| ADC1 channels | 5 | Preferred production ADC unit |
| ADC2 channels | 1 | Hardware exists, but documented one-shot/DMA result path is unstable |
| Digital ADC unit mask | ADC1 only | Continuous/DMA default rejects ADC2 |
| Digital controller count | 1 | One continuous digital acquisition controller |
| Pattern table | 8 entries | At most 8 configured sequence items |
| Digital bit width | 12 fixed | No selectable higher digital resolution |
| RTC one-shot bit width | 12 | Default/maximum raw width 12 bits |
| DMA result bytes | 4 per conversion | Frame sizes must be multiples of 4 |
| Continuous sample frequency | 611–83,333 Hz | Driver validation range; actual attainable accuracy still needs measurement |
| IIR filters | 2 | Hardware filtering resources are finite |
| Digital monitors | 2 | Hardware threshold-monitor resources are finite |

The key erratum is decisive: do not use ADC2 for product measurements on C3 just because the API exposes an ADC2 enum or channel map. The force-use Kconfig switches bypass driver guards for compatibility, not the physical instability described by the errata.

## 3. Continuous DMA resource geometry
At `adc_continuous_new_handle()`, the driver allocates:
| Allocation | Capability | Size |
|---|---|---:|
| ADC context | Internal + 8-bit | `sizeof(adc_continuous_ctx_t)` |
| Ring-buffer storage | Internal + 8-bit | `max_store_buf_size` |
| Static ring-buffer object | Internal + 8-bit | `sizeof(StaticRingbuffer_t)` |
| DMA RX frame storage | Internal + DMA + 8-bit | `5 × conv_frame_size` |
| DMA descriptor list | Internal + DMA + 8-bit, aligned | `5 × ceil(frame_size / descriptor_max_aligned) × sizeof(dma_descriptor_t)` |
| Pattern table | Default heap | `SOC_ADC_PATT_LEN_MAX × sizeof(adc_digi_pattern_config_t)` |
| PM lock | System resource | Created when PM enabled |

Approximate explicit payload/descriptor expression:
`ADC_continuous_RAM ≈ max_store_buf_size + 5 × conv_frame_size + 5 × ceil(conv_frame_size / DMA_DESCRIPTOR_BUFFER_MAX_SIZE_4B_ALIGNED) × sizeof(dma_descriptor_t) + context + ring metadata + pattern table + alignment/cache padding`.

This is not the total ADC footprint: GDMA channel, interrupt allocator, shared ring-buffer/TLSF bookkeeping, cache-line padding and other component state also consume resources.

### 3.1 Frame sizing and callback cadence
Given C3's 4-byte result format:
- `samples_per_frame = conv_frame_size / 4`.
- `frame_period_seconds = samples_per_frame / effective_sample_rate` for a single conversion stream; with multiple pattern channels, distinguish total conversions from per-channel sample rate.
- `callback_rate_hz ≈ effective_total_conversion_rate / samples_per_frame`.

Use a frame large enough to amortize ISR overhead but small enough that the maximum age of a sample remains within the control deadline. A 256-byte frame contains 64 raw conversion records; this is only an SDK example value, not a product recommendation.

### 3.2 DMA ownership
The DMA ISR gets the finished DMA descriptor buffer and sends its pointer/size into the ring buffer from ISR context. The conversion callback receives the driver-owned frame pointer. The ring-buffer API controls the pool item lifetime; do not free the pointer or retain it beyond the documented ownership window. `adc_continuous_read()` copies pool data into the caller-provided buffer and then returns the ring-buffer item.

## 4. Pool overflow, freshness and backpressure
Overflow chain:
1. Hardware ADC continues generating frames at the configured sampling rate.
2. DMA ISR transfers completed frame data to the software ring-buffer pool.
3. Application task reads results using `adc_continuous_read()`.
4. If consumer throughput falls behind producer throughput, the pool fills.
5. With `flush_pool=false`, new data is lost; with `flush_pool=true`, older queued data is discarded to admit newer data.
6. `on_pool_ovf` runs in ISR context and the read API reports `ESP_ERR_INVALID_STATE` to expose the overflow.

Choose overflow policy by semantics:
- Temperature measurement is usually freshness-oriented; old samples may be less valuable than a recent valid sample, so a bounded latest-data policy may be appropriate.
- Fault diagnostics/trend recording may need loss detection and sequence counters; flushing old data must not silently erase evidence.
- A safety state machine must detect overflow and stale sample age. It must not interpret no new sample as 'temperature unchanged'.

Track produced frames, consumed frames, overflows, pool high-water, maximum read gap, sample sequence, sample timestamp and age at control-loop use. Use an explicit maximum sample-age threshold and defined fail-safe behavior.

## 5. Cache-off, ISR and power-management behavior
Continuous mode defaults:
- `CONFIG_ADC_CONTINUOUS_ISR_IRAM_SAFE=n`.
- Internal DMA ISR is not cache-off-safe unless that Kconfig is enabled.
- When enabled, callback functions must be in IRAM and callback context/data must be internal DRAM.
- Driver APIs remain not IRAM-safe even when the internal ISR path is safe.
- PM lock `ESP_PM_APB_FREQ_MAX` is acquired on continuous start and released on stop.

Therefore flash erase/write/OTA can interfere with sensor acquisition unless the ADC continuous ISR is explicitly made cache-safe and its callback is audited. The documentation distinguishes keeping results in the ring pool during cache-off from allowing the application to call ADC driver APIs during cache-off. Only the former is covered by the IRAM-safe option.

One-shot behavior:
- Normal `adc_oneshot_read()` uses a unit lock and critical section; it must not be called from ISR.
- `adc_oneshot_read_isr()` is a separate ISR entry point.
- `CONFIG_ADC_ONESHOT_CTRL_FUNC_IN_IRAM=n` by default.
- Standard one-shot API docs state ADC calls are not supposed to run while flash cache is disabled; misuse can cause Illegal Instruction or Load/Store Prohibited exceptions.

## 6. C3 calibration chain
Reference and calibration:
- Nominal ADC reference: 1,100 mV.
- Documented per-chip actual reference variation: 1,000–1,200 mV.
- C3 supported scheme: curve fitting.
- Calibration scheme creation reads the ADC calibration eFuse encoding version and rejects unsupported/missing calibration data.
- A calibration context is allocated in internal 8-bit memory and stores first-step and second-step coefficients.

Two-step conversion:
1. Linear first step: convert raw code using coefficients derived from on-chip eFuse calibration reference information.
2. Attenuation error correction: subtract an attenuation-specific polynomial error term.

C3 coefficient properties:
| Attenuation index | Polynomial terms |
|---|---:|
| 0 | 3 |
| 1 | 3 |
| 2 | 3 |
| 3 | 5 |

The coefficient source states ADC1 and ADC2 share the same C3 second-step coefficient arrays. This does not make ADC2 reliable; it only describes calibration coefficient lookup.

Physical sensor calibration remains separate. After ADC raw-to-mV, apply a sensor model with its own component tolerances, divider resistor tolerance, reference/offset/gain error, self-heating, thermal lag, placement and aging. Verify with traceable points over the product's operating range.

## 7. Hardware IIR filters and threshold monitors
C3 exposes two continuous-mode IIR filter resources and two digital threshold monitors.

IIR filters:
- A filter context is dynamically allocated using the default heap.
- Hardware filter ownership is claimed per ADC unit/filter resource.
- Filter enable/disable requires continuous driver state INIT, not active sampling.
- Filter coefficients are configured for channel and unit.
- Do not create/destroy filters during the control loop; configure once before start.

Threshold monitors:
- A monitor context is allocated from internal memory.
- The shared ADC monitor ISR scans monitor status and invokes matching callbacks in ISR context.
- `CONFIG_ADC_CONTINUOUS_ISR_IRAM_SAFE` also controls monitor interrupt IRAM allocation/callback validation.
- C3 has two monitor resources; treat them as a scarce hardware feature.
- A threshold callback should set a latched flag/notify a task only. Do not perform sensor I/O, logging, allocation or control calculations inside the ISR.

These monitors can provide fast firmware threshold events, but they are not independent hardware safety cutoffs. Do not route the only emergency heater-disable decision through an ADC monitor callback.

## 8. One-shot versus continuous selection
| Criterion | One-shot ADC1 | Continuous ADC1 DMA |
|---|---|---|
| Typical use | Low-rate sensor read at control tick | Periodic/high-rate capture or multiple patterned channels |
| RAM | Small unit context and calibration context | Ring pool + five frame buffers + DMA descriptors + controller state |
| CPU | Polling conversion occupies caller during read | DMA capture with ISR per completed frame; task consumes buffered results |
| Latency | Conversion result on demand | Frame accumulation introduces frame-period latency |
| Overrun | Read can timeout if ADC unit busy | Pool can overflow if consumer lags |
| Cache-off | Normal API not cache-safe | ISR can retain samples only when explicit IRAM-safe mode is enabled |
| Thread safety | Public APIs documented thread-safe | APIs not generally guaranteed thread-safe; serialize lifecycle/ownership |
| PM/clock | Clock stable during polling conversion | APB max-frequency lock while running |

Recommended decision: begin with one-shot ADC1 for a low-rate thermistor or analog monitor when its measured conversion latency and noise satisfy the control cadence. Use continuous DMA only when sample rate, multi-channel sequencing, hardware filtering or timestamp requirements justify its significantly larger internal/DMA RAM and ISR complexity.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| ADC-43-01 | ADC2 guard proof | Confirm C3 defaults reject ADC2 oneshot and continuous paths | No ADC2 production sensor dependency |
| ADC-43-02 | One-shot latency | Measure read duration and timeout rate under Wi-Fi/flash load | p50/p95/p99/max within control sampling budget |
| ADC-43-03 | Continuous memory formula | Sweep frame size and pool size; compare heap deltas | Observed allocations match payload + descriptor budget |
| ADC-43-04 | Sample-rate fidelity | Compare requested/effective rate with external reference | Rate error and jitter within product requirements |
| ADC-43-05 | Frame-size A/B | 64/128/256/512-byte frames with same total rate | ISR overhead vs sample age trade accepted |
| ADC-43-06 | Pool overflow | Stall consumer intentionally | Overflow visible; freshness policy and fail-safe verified |
| ADC-43-07 | flush_pool policy | Compare drop-new vs flush-old behavior | No stale sample mistaken for current; loss counted |
| ADC-43-08 | Cache-off capture | Flash erase/write during continuous sampling; IRAM safe off/on | No unsafe callback; sample gap/loss measured and policy safe |
| ADC-43-09 | PM lock lifecycle | Start/stop and inspect PM state/APB frequency | Lock is released on every stop/error path |
| ADC-43-10 | Calibration eFuse | Create curve-fit handle and record scheme/version | Unsupported calibration cannot silently degrade to raw mV |
| ADC-43-11 | Physical sensor calibration | Traceable reference points over operating temperature | Residual error, hysteresis and time constant quantified |
| ADC-43-12 | Monitor ISR | Inject threshold excursions while Wi-Fi and flash load active | Callback remains bounded; independent safety path trips |

## 10. Measurement contract
Record C3 revision, generated sdkconfig, ADC unit/channel/pin map, attenuation, bit width, conversion pattern, requested and effective sample frequency, frame size, pool size, five-buffer DMA geometry, descriptor count/size/alignment, GDMA channel, ISR IRAM-safe option, callback placement/context capability, PM lock state, filter/monitor use, calibration eFuse encoding version and curve-fitting handle configuration.

Measure raw and calibrated samples, sample timestamp/age, per-channel noise/stddev, peak-to-peak noise, offset/gain/residual error, sample-period error/jitter, conversion timeout, pool overflows/dropped frames, consumer lag, read latency, DMA and ring pool allocation size, internal/DMA largest free block before/after init, CPU time per read/frame, ISR WCET, cache-off sample gap, APB lock duration and temperature step response.

Run Wi-Fi active/idle, TLS handshake, OTA/flash erase/write, NVS compaction, maximum control load, CPU load, ADC channel switching, varying source impedance, sensor cable/noise injection, supply variation and operating temperature. Separate diagnostic traces from clean production measurements.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 ADC driver/Kconfig, C3 capability declarations, curve-fitting coefficients and official ADC documentation only.
- No proprietary firmware, private binary, credentials or calibration secrets copied.
- No ADC2 force-use option, DMA frame size, sample frequency, IRAM setting, PM setting or calibration setting changed.
- No THERMION sensor accuracy, sample jitter, CPU/RAM saving or physical trip reliability claimed.
- Actual board pinout, analog front-end, sensor/divider values, eFuse scheme state, generated sdkconfig and physical temperature calibration remain open.
- Independent thermal cutoff, safe output inhibit and reset-safe actuator behavior remain mandatory; software ADC/monitor callbacks are not the sole safety channel.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_continuous.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_oneshot.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_cali_curve_fitting.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/esp32c3/curve_fitting_coefficients.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_filter.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/adc_monitor.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_adc/gdma/adc_dma.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/adc/adc_continuous.rst
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/adc/adc_oneshot.rst
12. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/adc/adc_calibration.rst

## 13. Conclusion
ESP32-C3 has a clear safe ADC boundary: use ADC1 for product measurements; ADC2 one-shot and continuous/DMA result paths are documented unstable. One-shot is the lean low-rate path, while continuous mode permanently reserves a ring pool plus five internal DMA frames and descriptors, holds an APB-frequency PM lock while running, and can overflow if the consumer lags. Use eFuse-backed C3 curve-fitting for raw-to-mV conversion, then independently calibrate the physical sensor. Keep the ADC monitor/ISR path small and never make it the only heater safety cutoff.