# THM-A02-R005 — Module-pad reconciliation, GPIO lifecycle and ADC freshness
24/12/2026 | Ajan 02 | Research only, independent clean-room firmware.

## Provenance / scope
Baseline THERMION main ea2cc76b0d77cecfcd75d210816f4e4bfe77ebe4, tree 149e9d798e74f1058568986fda5205a93b68a550, not truncated. Agent 00 stage 24 and Agent 01 stage 06 handoffs reviewed. Follow-up to [R004](pin-audit-01.md). No primary BIN decoding repeated; no third-party replacement firmware implementation consulted or copied, no target/hardware execution. The reported MINI-1-H4X identity is a secondary hardware claim, not an independently read device marking.

Sources retrieved 24/12/2026:
- M1: [Espressif MINI-1/MINI-1U datasheet](https://documentation.espressif.com/esp32-c3-mini-1_datasheet_en.pdf), Table 3-1 p11, Tables 4-2/4-3 p13, Tables 4-4/4-5 p14. Extracted text identifies v2.3; screenshot footer identifies v2.2. Both representations agree on the cited pad and boot tables. Record version discrepancy; do not claim immutable PDF identity or hash. Table pages visually inspected.
- E1: [C3 hardware design guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html), IO MUX, power-up glitch, ADC and USB sections. GPIO18 high glitch typical 50,000 ns reconfirmed; not maximum.
- E2: [IDF 6.1.1 GPIO](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/gpio.html), IO configuration and hold API contracts.
- E3: [IDF 6.1.1 ADC oneshot](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_oneshot.html), read errors, IRAM and thread safety.
- E4: [IDF 6.1.1 ADC calibration](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_calibration.html), curve-fitting and conversion.
- E5: [IDF 6.1.1 interrupt allocation](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/intr_alloc.html), IRAM-safe interrupt restrictions.
- SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63: [GPIO public header](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_driver_gpio/include/driver/gpio.h), blob ff5d452e7c017146bb84c44807066310e6450048, lines 60,130,343,377,447,510; [ADC oneshot header](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_adc/include/esp_adc/adc_oneshot.h), blob 3148a7b4712921e6bf5ec3ef573cca57b9390af6, lines 57,72,94–96,110; [ADC calibration header](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_adc/include/esp_adc/adc_cali.h), blob 5b0ad673a931e65a1013f3e7dd38de1de85f2465, line 61.
- P1: [Agent 00 stage 24](https://github.com/decopa-eng/THERMION/blob/ea2cc76b0d77cecfcd75d210816f4e4bfe77ebe4/research/thermal-state-persistence.md), blob 6e26fb660171f85c4fa3500d622f97b9f81cdc5f, THM-SENS-005–008; cross-reference R004 primary references and DragonBreath D1. P1 is prior analysis, not direct new BIN decoding.

## Pad namespaces and reconciliation
Module pad identifiers are not chip package pins or GPIO numbers. The SoC exposes 22 logical GPIO IDs; the documented MINI module has 53 pads of which 15 are GPIOs, 22 GND, 14 NC, one supply and one enable. All 15 candidate GPIO IDs from R004 exist in this module pin table. This supports module-level plausibility, not PCB continuity, module identity on every Panda revision or permission to use a pin.

| GPIO | MINI module pad | R004 role candidate | Physical board confidence |
|---:|---:|---|---|
| 0 | 12 | ADC channel 0 | unresolved physical sensor role |
| 1 | 13 | ADC channel 1 | unresolved physical sensor role |
| 2 | 5 | mode-3 button | primary logical / secondary label |
| 3 | 6 | fan load candidate | not independently measured |
| 4 | 18 | mode-3 indicator | primary logical / secondary label |
| 5 | 19 | mode-2 indicator | primary logical / secondary label |
| 6 | 20 | mode-1 indicator | primary logical / secondary label |
| 7 | 21 | external interrupt input | source waveform unresolved |
| 8 | 22 | mode-1 button | strap/runtime distinction |
| 9 | 23 | power/disable button | strap/runtime distinction |
| 10 | 16 | mode-2 button | primary logical / secondary label |
| 18 | 26 | heater load candidate | not independently measured |
| 19 | 27 | reference identity input candidate | reference circuit unresolved |
| 20 | 30 | UART RX | secondary board claim only |
| 21 | 31 | mode-0 / UART TX candidate | physical sharing unresolved |

GPIO11–17 are not exposed as GPIOs in this module table, not spare module pads. Pad 18 is GPIO4, not GPIO18; pad 19 is GPIO5, not GPIO19. All 15 pairs have unequal GPIO and pad numbers. No deployment pin map authorized.

## 10 follow-up findings
| ID | Priority | Evidence and independent acceptance direction |
|---|---|---|
| PAD-01 | P0 | M1 confirms module namespace mapping. A GPIO ID cannot be substituted for a pad ID. Require separate typed namespaces in evidence and configuration; no claim all Panda revisions use this module. |
| PAD-02 | P0 | GPIO11–17 absent from M1 exposed GPIO table, despite SoC range. Treat as unavailable for this candidate module; no speculative spare pin allocation. |
| PAD-03 | P0 | M1 strap hold minimum 3 ms after chip enable; boot decision and later button behavior are distinct. R004 ideal Boolean result excludes analog behavior, GPIO2 glitch caveat, actual eFuses and undocumented modes. Do not convert ideal cases to physical boot guarantee. |
| PAD-04 | P0 | M1 ROM logging defaults to UART0 and USB Serial/JTAG; actual output depends on strap/eFuse state. Conflicts with GPIO21 indicator and GPIO18/19 load/identity candidates are pre-application hazards, not solved by runtime logging configuration. No eFuse changes. |
| PAD-05 | P0 | E2 configuration API may replace an existing peripheral configuration; SDK GPIO calls can return errors. Require pin ownership proof across startup, runtime, reset, maintenance and low-power transitions. No actual pin mux configuration performed. |
| PAD-06 | P0 | E2 global force-hold includes flash/UART and is canceled during ROM boot. Reject it as evidence of safe heater state across reset; hold could also preserve an unsafe prior state. Independent physical cutout remains required. |
| PAD-07 | P0 | E3 normal ADC oneshot read uses mutex and cannot be treated as ISR-safe; timeout invalidates raw result. Fresh progress is not fresh valid sensor data. Require per-channel successful acquisition and calibration status, age and mapping epoch. |
| PAD-08 | P0 | E4 distinguishes ADC voltage calibration from thermistor conversion; actual chip reference spread, divider tolerance, sensor R/T error and placement require a separate uncertainty budget. No borrowed LUT, nominal constants or protection thresholds. |
| PAD-09 | P0 | P1 reports persisted routing-associated state and separate local sample/app timestamps in original firmware. Readiness check appears in update admission, not continuous trip proof. Preserve mapping/configuration validity separately from fault latch, per-channel sample success and network freshness. |
| PAD-10 | P0 | E5 flash operations may postpone non-IRAM-safe interrupts; IRAM-safe call chain includes code and data, not only callback placement. E3 ADC API cache restrictions must be accounted for independently. Require measured bounded safe response and physical independent protection; no target timing claim. |

## Executed synthetic evidence
[Model](pin-audit-02-model.js), commit 81b09ba441f458c697e9c7e716800cf0ab96c585; [results](pin-audit-02-results.json), commit 2ec531b1a0eb64ac3c6f5d745a9f9667777950fb. Same function executed in V8 and serialized. Five checks PASS after correcting an initial mistaken assertion that 14 GPIO/pad numbers differ (all 15 differ). No source writes from the failed execution.

- 53-pad partition, 15 GPIO uniqueness and namespace comparison.
- All 4096 sequences of four events from eight synthetic types (two successful samples, two failed samples, heartbeat, tick, reset and remap). The arbitrary age limit is two synthetic ticks, not a product threshold. 2696 heartbeat-recent sequences lack the model's two-channel current/valid evidence, including 258 with a stale successful sample and 224 with a prior-epoch sample. Categories overlap and are not failure probabilities. Exact witnesses in JSON. This demonstrates why loop progress alone is insufficient; it does not establish the vendor's actual behavior or prove a production policy.
- Generic normalized resistive-divider sensitivity: for ratio R/Rref = v/(1-v), d ln(R)/dv = 1/[v(1-v)]. Seven dimensionless points, two undefined endpoints and five finite values; sensitivity rises near rails. Reciprocal topology changes sign of log derivative, not magnitude. This is analytical demonstration only, no Panda topology, ADC transfer or temperature calibration established.

No SDK compilation or target execution; no hosted runner necessary for these pure checks. Reproduce with node research/agent02/pin-audit-02-model.js (standalone Node invocation not independently run here). No CI status claimed.

## Remaining evidence
No new physical pin-to-load assignment or board revision proof. Require qualified isolated board continuity, module marking, electrical reset/ROM/partial-power behavior, independent thermal protection, sensor calibration and end-to-end response. No P0 closure, no target build, no pin configuration, flashing, mains energization or hardware modifications. Research-only additions; no external replacement source reuse. Cumulative 63 findings/follow-ups including overlapping records. Next: exact SDK toolchain compile-only feasibility, independently authored no-actuator host transition and uncertainty checks; keep Agent 00 primary decoding and Agent 01 printer scope separate.
