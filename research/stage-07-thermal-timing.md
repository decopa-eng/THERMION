# Stage 07 — thermal arithmetic, task separation and timing

Date: 2026-12-24. Source snapshot: bigtreetech/Panda_Breath at 2b9596864c24d57048f6ae2f8554dceb617c3241. Only official images and Espressif public SDK sources examined; no other firmware projects consulted. No target execution.

## THM-RE-016 — ROM symbol corroboration

Both [ESP-IDF v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld) and [v5.3.3](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld) were read through GitHub. Both assign integer-to-single conversion, single multiply, subtract and divide to 0x40000800, 0x40000854, 0x40000898, 0x400007bc respectively. This independently corroborates the arithmetic operations in the application images.

1.0.4 chamber path: 0x4200cc9c..0x4200cce6; PTC path: 0x4200ce1a..0x4200ce64. Both form a divider-resistance calculation using calibrated ADC voltage, a selected reference value, and a 3300 float constant at 0x3c0e681c before the previously identified lookup. 04.x chamber path 0x420086aa..0x420086e8 and PTC path 0x420087ec..0x4200882c exhibit corresponding ROM arithmetic; 3300 float at 0x3c100914. A nominal voltage-divider model is consistent with these observations. No vendor LUT or code is reproduced.

GPIO19 read affects reference selection: 1.0.4 region 0x4200caf4..0x4200cb28 and 04.x 0x420085da..0x42008606 both select numeric values 82 or 33. Their interpretation as kOhm resistors and a board/sensor configuration selector remains INFERENCE, not a verified BOM, wiring, polarity or calibration. Physical resistance/topology and reference-voltage accuracy remain OPEN. Do not use these as production settings without verification.

## THM-RE-017 — vTaskDelay identified, 6/6

| Firmware | Function entry | Function-name reference instruction | String address |
|---|---|---|---|
| 1.0.1 | 0x403883c4 | 0x40388402 | 0x3c0e3244 |
| 1.0.2 | 0x403883c4 | 0x40388402 | 0x3c0e3244 |
| 1.0.3 | 0x4038840a | 0x40388448 | 0x3c0e325c |
| 1.0.4 | 0x4038840a | 0x40388448 | 0x3c0e325c |
| 1.0.5 | 0x4038840a | 0x40388448 | 0x3c0e325c |
| 04.00.00.02 | 0x420e7566 | 0x420e7594 | 0x3c100358 |

Each function contains address materialization for its own vTaskDelay name, tasks.c and a scheduler-suspension assertion. All six previously recorded 500-argument calls resolve to these entries. The argument unit is ticks, per [FreeRTOS task API in ESP-IDF v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/freertos/FreeRTOS-Kernel/include/freertos/task.h). Actual configured tick rate and measured period remain OPEN. Relative delay is not proof of a constant sample period; execution time and scheduling also matter. This refines THM-RE-012.

## THM-RE-018 — task registration evidence

In 1.0.4 the startup call sequences materialize task-name and task-entry addresses together:

| Name | Name address | Entry candidate | Materialization anchor |
|---|---|---|---|
| temp_task | 0x3c0e5e80 | 0x4200cfc4 | 0x42008638 |
| ptc_task | 0x3c0e5e8c | 0x4200d38e | 0x4200865c |
| button_task | 0x3c0e5e98 | 0x4200e6dc | 0x42008680 |

04.x analogous sequences associate button_task (0x3c0f3cd0) with 0x4200b662 (anchor 0x42007702); temp_task (0x3c0f3cf4) with 0x420085a8 (anchor 0x42007784). The names temp_task and ptc_task are present in all five 1.x images; 04.x has temp_task and app_task string references instead. Absence of the old name is not proof that control responsibilities were merged.

1.0.4 temp-task candidate invokes chamber ADC, PTC ADC and a small RAM-flag setter in succession, then vTaskDelay(500). The small function at 0x4200c3bc writes a flag and returns; it is not itself a demonstrated heater control algorithm. The ptc-task candidate begins with GPIO configuration routines and contains conditional checks of shared bytes and a vTaskDelay(500) call at 0x4200d412. This is stronger evidence of task separation but does not establish the complete safety chain, physical outputs, fault latching or shutdown latency.

## THM-RE-019 — unresolved output reachability

A limited scan for literal pointers and nearby LUI/AUIPC+ADDI address materialization found task registration references, but did not establish callers for the GPIO3/18 wrapper candidates in 1.0.4. Compiler inlining, indirect dispatch, other code paths and imperfect linear decoding remain possible. No inference of unused outputs or safe physical state is justified.

## Next research

Resolve actual tick rate; follow task creation ABI, shared state writers/readers, control output register paths and the fault-to-actuator chain using a validated CFG. Physical P0 gates stay open. SDK 6.1.1 target/toolchain and logo asset import remain open. This is static reverse-engineering evidence, not production firmware or a strict independently staffed clean-room attestation.
