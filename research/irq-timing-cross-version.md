# GPIO7 event timing, configuration initialization and ISR allocation

Date 2026-12-24. Official Panda_Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. Companion to [IRQ/persistence cross-version report](irq-persistence-cross-version.md) and prior bounded CFG research. [Machine-readable evidence](irq-timing-evidence.json). Six actual BINs reread; no vendor code, binaries or disassembly published.

## THM-IRQ-004 — GPIO7 input ABI and edge selection (6/6)

Public GPIO layout and enum definitions were checked in [v5.1.4 driver header](https://github.com/espressif/esp-idf/blob/v5.1.4/components/driver/gpio/include/driver/gpio.h), [v5.3.3 driver header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_driver_gpio/include/driver/gpio.h), [v5.1.4 gpio_types](https://github.com/espressif/esp-idf/blob/v5.1.4/components/hal/include/hal/gpio_types.h) and [v5.3.3 gpio_types](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/include/hal/gpio_types.h).

All six configuration sequences prepare a GPIO7 mask, input mode, pull-up enabled, rising-edge interrupt and null ISR callback argument. The observed stack structure starts at sp+8. The 1.x sequences explicitly store words at sp+8/12/16/20/28 but not sp+24 (pull_down_en); 04.x stores zero at sp+24. This is static evidence of a possible incompletely initialized field in 1.x; actual stack contents, compiler/build-specific ABI and hardware effect not proven. The official driver implementation tests pull_down_en to select enable/disable ([v5.1.4 gpio.c](https://github.com/espressif/esp-idf/blob/v5.1.4/components/driver/gpio/gpio.c), [v5.3.3 gpio.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_driver_gpio/src/gpio.c)). Do not treat this as a confirmed device failure or assume pull-down state in 1.x.

| Firmware | Config setup anchor | Config call | ISR service call | Registration |
|---|---|---|---|---|
| 1.0.1 | 0x4200bb1a | 0x4200bb32 | 0x4200bb38 | 0x4200bb48 |
| 1.0.2 | 0x4200bb56 | 0x4200bb6e | 0x4200bb74 | 0x4200bb84 |
| 1.0.3 | 0x4200c94c | 0x4200c964 | 0x4200c96a | 0x4200c97a |
| 1.0.4 | 0x4200d04e | 0x4200d066 | 0x4200d06c | 0x4200d07c |
| 1.0.5 | 0x4200d05c | 0x4200d074 | 0x4200d07a | 0x4200d08a |
| 04.00.00.02 | 0x42015248 | 0x4201525e | 0x42015266 | 0x42015282 |

## THM-IRQ-005 — timer identification and period classification

The callback calls a small IRAM time getter. Its code shape matches the two public SDK versions' esp_timer_impl_get_time alias esp_timer_get_time: get SYSTIMER counter through HAL, then indirect ticks_to_us conversion. Both SDK sources reviewed: [v5.1.4 timer](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_timer/src/esp_timer_impl_systimer.c), [v5.3.3 timer](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_timer/src/esp_timer_impl_systimer.c), [v5.1.4 HAL](https://github.com/espressif/esp-idf/blob/v5.1.4/components/hal/systimer_hal.c), [v5.3.3 HAL](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/systimer_hal.c). HAL candidate shows counter snapshot and repeated value-read pattern. Unit microseconds is strongly corroborated by API/source shape, not measured or recovered from an ELF symbol table. 1.x uses a compressed indirect call; 04.x tail-jumps to the conversion pointer.

| Firmware family | Time getter | Counter candidate | Conversion instruction |
|---|---|---|---|
| 1.0.1/2 | 0x40381dc6 | 0x4038a496 | 0x40381de0 |
| 1.0.3/4/5 | 0x40381e36 | 0x4038a4dc | 0x40381e50 |
| 04.x | 0x40381710 | 0x4038cbe4 | 0x40381732 |

Callback compares successive 64-bit timestamp pairs and excludes zero previous timestamp / non-increasing timestamps from classification. Reconstructed numeric split: 16384 + 1796 = 18180 (nominal microseconds); positive interval at or below threshold selects numeric pair 220/60, above threshold selects 110/50. Counter path checks repeated candidate classification, increments an 8-bit count and publishes pair after count exceeds two. Candidate changes reset counter; no immediate publication on the candidate-change path. Exact runtime behavior under initial data state, missed events, concurrency and overflow remains unverified. Direct reread of six threshold LUI/ADDI and unsigned branch anchors passed 6/6; anchors and publish stores in JSON. No complete ISR emulator or vendor implementation distributed.

Nominal 18.180 ms split corresponds to about 55.006 events/s. A 60 Hz full-cycle event would be about 16.667 ms, a 50 Hz full-cycle event 20 ms, consistent with the two observed numeric pairs. This strongly supports a full-cycle line-frequency-classification hypothesis. It does not establish that the input is mains, that the events occur once per AC cycle, that voltage is sensed, or that 110/220 are actual measured volts. Half-cycle signals (100/120 Hz) would not distinguish 50/60 by this split alone. Physical isolation/waveform/source and board wiring remain P0 open.

## THM-IRQ-006 — ISR installation flags and failure-path differences

In all five 1.x versions the local service installation call carries literal a0=0; the candidate target contains its own gpio_install_isr_service name reference. Local configuration, service installation and callback registration return values are not checked before the setup routine returns in the examined sequence. In 04.x the config return is checked; zero a0 is forwarded to the service-install candidate on the success path. The service return is checked against zero and 259 (0x103, ESP_ERR_INVALID_STATE in the public SDK), then registration return is tested. The 04.x installer symbol name was not found in its inspected window; argument/order evidence supports the identification. This is a local callsite analysis, not proof of global recovery behavior.

The source driver forwards interrupt allocation flags; zero does not explicitly request ESP_INTR_FLAG_IRAM. Even if the callback is placed in IRAM, previously identified output calls enter IROM. Therefore the observed setup does not establish cache-disabled execution or a bounded shutoff latency during flash operations. Other registration paths, actual interrupt flags, interrupt masking and runtime behavior remain open. [Espressif flash concurrency guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/spi_flash/spi_flash_concurrency.html).

## Independent THERMION verification requirements (proposed, not production settings)

- Explicitly initialize every configuration field; verify error handling on every initialization call.
- Validate event source and input electrical behavior on an isolated safe bench; distinguish full-cycle and half-cycle signals, absent/extra/noisy events, jitter and stale observations.
- Test request-to-actuator safe shutdown when the external event is absent, interrupts are masked, or flash cache is unavailable. Do not depend on a future interrupt as the only way to remove heating permission.
- Require verified safe reset, brownout, watchdog, physical independent cutout and single-fault behavior, including a stuck switch.
- Measure worst-case end-to-end shutdown latency on isolated load-safe hardware; no thresholds or control values from the vendor binary approved as THERMION defaults.

No hardware accessed, flashed or energized. No other firmware project consulted in this analysis. No P0 closure, no verified physical pin-to-load mapping, no proof of zero-crossing, no PID/control-law completion. Results reflect static evidence from pinned images only.
