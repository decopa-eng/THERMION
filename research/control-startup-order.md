# Stage 62 — Cross-version control startup ordering and readiness boundary

Ajan 00 / 2026-12-24. Six pinned official Panda_Breath application images at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](control-startup-order-evidence.json). Selected static call and operand checks; no proprietary code, raw firmware or disassembly distributed.

## THM-BOOT-021 — legacy entry and initialization order, 5/5

The five legacy registered ptc_task entry arguments were reread at the selected creation sites. Each points to a stack-frame prologue and three consecutive direct calls: the previously identified GPIO7 IRQ setup helper, followed by two output configuration helpers. This narrows earlier uncertainty about the 1.0.1 entry candidate; full function boundaries remain unproven.

| Version | Registered control entry | IRQ setup call | Output config helper calls |
|---|---|---|---|
| 1.0.1 | 0x4200bf50 | 0x4200bf5a | 0x4200bf5e, 0x4200bf62 |
| 1.0.2 | 0x4200be96 | 0x4200bea0 | 0x4200bea4, 0x4200bea8 |
| 1.0.3 | 0x4200cc8c | 0x4200cc96 | 0x4200cc9a, 0x4200cc9e |
| 1.0.4 | 0x4200d38e | 0x4200d398 | 0x4200d39c, 0x4200d3a0 |
| 1.0.5 | 0x4200d39c | 0x4200d3a6 | 0x4200d3aa, 0x4200d3ae |

The local sequence does not check the two output configuration helper return values before continuing. Actual callback occurrence before output configuration, success of interrupt registration, electrical state and full initialization ordering across other tasks are not established.

## THM-BOOT-022 — common output configuration records, 6/6

Both selected 24-byte configuration records were mapped and compared across all six images. The records are identical: pin masks for GPIO3 and GPIO18 respectively, mode 2 (output), no requested pull-up/down and no interrupt. The five legacy helpers call the same selected configuration candidate within each image; 04.x uses its previously identified checked initialization helper. Public [GPIO types](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/include/hal/gpio_types.h) and [configuration implementation](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_driver_gpio/src/gpio.c#L338-L424) corroborate the record interpretation. This independently extends Stage 26's 04.x observation, not a new physical pin mapping. The configuration contract does not prove physical off or glitch-free transitions.

## THM-BOOT-023 — 04.x local ordering and error boundary

The 04.x selected app task creates its event object and branches to a deletion candidate if creation or GPIO initialization fails. Inside GPIO init, both output config calls and both initial level calls are checked before selected mirror-byte clears, then input config, ISR service and handler registration. This reverses the selected legacy order. The selected service result permits zero or 259; handler registration result is converted to a boolean. These local observations corroborate the [public GPIO driver](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_driver_gpio/src/gpio.c), refine THM-BOOT-004 and THM-IRQ-006, and distinguish logical startup success from physical safe-state proof. Output mode is configured before the selected initial level calls; no measured transient or unsafe output is claimed.

## THM-BOOT-024 — startup success is not sensor validity

The selected temp task creation transfer precedes app task creation in the application caller, but does not prove execution order or completion. Both task entries independently perform initialization. The app task stores a local startup-success byte after event allocation and GPIO initialization, then wakes the event group and enters its wait path. The separate acquisition task calls the ADC calibration initializer and publishes its loop timestamp later in its own path. No per-channel successful-sample prerequisite for the app startup-success store is demonstrated by these selected local paths. Do not infer absence of other validity gates, actual early heating or a reproduced race. The already established readiness helper separately tests loop progress and logical state (THM-SENS-003/004); that does not prove both channels successfully sampled.

Independent acceptance requires validated coherent input and hardware-off prerequisites before any heating permission, safe behavior despite missing external events, init failure and asynchronous reset, with actual physical verification before deployment. No production policy or electrical polarity adopted. Host CI verifies selected anchors and cross-version records; no target execution or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51507639954](https://github.com/decopa-eng/THERMION/actions/runs/51507639954), job 159181112142, exact commit be074046732bc2532687d663df29d2435f925e0c. Completed successfully; all six control startup image groups and prior regressions passed. [CI result](agent00-stage62-ci-result.json). No hardware execution or physical safety acceptance.

**Stage 63 follow-up:** [THM-BOOT-025–028](gpio-driver-service.md) corroborates the selected GPIO register boundary, ISR service allocation/rollback and conditional pending-status dispatch. No physical state or measured event delivery guarantee.
