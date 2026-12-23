# Stage 08 — scheduling, resource allocation and SDK pinning

Date: 2026-12-24. Only six official Panda_Breath application images at 2b9596864c24d57048f6ae2f8554dceb617c3241, and Espressif's public SDK sources/documents, were examined. No other firmware projects consulted. See [machine-readable evidence](stage-08-evidence.json).

## THM-RE-020 — exact segment maps (6/6)

Re-read all 36 segment headers directly. Address, file offset and length agree with the existing length manifest. The new evidence adds explicit segment addresses and file offsets. IRAM may be split into more than one segment; do not confuse summed file-backed IRAM with available/free RAM, or infer BSS and stack allocations from the image segments alone.

## THM-RE-021 — nominal scheduler tick rate

The two official SDK source versions use a systimer alarm period argument of 1000000 / CONFIG_FREERTOS_HZ:
- [v5.1.4 port_systick.c](https://github.com/espressif/esp-idf/blob/v5.1.4/components/freertos/FreeRTOS-Kernel/portable/port_systick.c)
- [v5.3.3 port_systick.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/port_systick.c)

The HAL implementation in [v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/hal/systimer_hal.c) and [v5.3.3](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/systimer_hal.c) converts the period from microseconds through a context function pointer before programming the alarm.

| Firmware | Period literal | Call instruction | HAL candidate | Indirect conversion call |
|---|---|---|---|---|
| 1.0.1 / 1.0.2 | 0x40387330 | 0x4038733a | 0x4038a54c | 0x4038a57c |
| 1.0.3 / 1.0.4 / 1.0.5 | 0x40387376 | 0x40387380 | 0x4038a592 | 0x4038a5c2 |
| 04.00.00.02 | 0x420e66a8 | 0x420e66b2 | 0x4038cc88 | 0x4038ccbc |

For each version, the surrounding port_systick.c assertion path, alarm initialization call ordering, a2 = 1000 literal, direct target and HAL indirect conversion call were examined. Independent targeted re-read of the literal and call target passed 6/6. This is strong static evidence for a nominal 1000 microsecond period, hence 1000 Hz configured tick and 1 ms nominal tick. It refines THM-RE-017. vTaskDelay(500) requests 500 ticks, nominally 500 ms, not a measured task period, scheduling deadline, maximum shutdown latency or guarantee under tickless idle/interrupt load. Runtime frequency and actual timing remain unmeasured.

## THM-RE-022 — task registration, resource allocation, 18 callsites

The materialized task name, entry, third argument (stack size), null task argument, priority 9 and null handle were tracked at 18 callsites across six images. Candidate creation target in evidence. ESP-IDF FreeRTOS API specifies bytes rather than vanilla FreeRTOS words (see [v5.1.4 task.h](https://github.com/espressif/esp-idf/blob/v5.1.4/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) and [v5.3.3 task.h](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/include/freertos/task.h)). 04.x uses the xTaskCreatePinnedToCore-style call; affinity was not fully resolved for all sites. Do not conflate argument observations with exhaustive symbol recovery.

| Named role | Five 1.x images | 04.x |
|---|---:|---:|
| temp_task | 8192 B | 3072 B |
| ptc_task / app_task | 4096 B | 3072 B |
| button_task | 4096 B | 2048 B |
| Sum of these three | 16384 B | 8192 B |

The sum is 8192 bytes lower (50%); this is an allocation comparison, not measured peak RAM or stack margin. app_task and ptc_task may differ in responsibility. Other system/application tasks, heap and TCB costs excluded. No vendor stack sizes or priorities adopted as production defaults.

04.x app_task registration is at 0x420077ac, entry 0x42008f6e. In the examined entry window it calls GPIO setup-related candidates and later the previously identified set-level wrapper via 0x42009162 / 0x4200917c / 0x420091ea. This narrows actuator/control reachability, but no verified heater/fan physical mapping, complete CFG, fault latch or shutdown chain yet. 1.0.4 ptc_task includes shared-state checks and a separate delay; candidate call window 0x4200d38e onward. No vendor disassembly or pseudocode is published.

## THM-RE-023 — delay call histogram

Bounded constant tracking produced direct/tail-call candidates to known vTaskDelay entries. Unknown values are retained; not all branch paths or indirect calls are resolved. See evidence JSON; the histogram is not a runtime count, frequency distribution, complete call graph or latency proof. Three 500-argument candidates per 1.x image and two in 04.x. Treat other counts as candidate-level data.

## THM-RE-024 — target SDK pin

The GitHub tag v6.1.1 in espressif/esp-idf was resolved via API to annotated tag object 28569fea03f8059256af6cf37d2651b030382c06 and commit 051e4c4eb20346e043cdd47bc388fde75ff8af63; GitHub reports the tag signature verified. [Pinned SDK commit](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63). [Official ESP32-C3 C++ guide v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/cplusplus.html) states the chip-target default is GNU C++26. THERMION's owner-selected C++23 must therefore be explicitly enforced for project-owned C++ translation units, not merely rely on defaults. SDK release existence and documentation verified, build/compiler/library ABI and compile-command enforcement not yet verified. Prefer SDK C APIs with independent C++ wrappers; exceptions/RTTI and iostream overhead need measurement before adoption. No code implementation or build authorized by this research record.

## Scope and limitations

All new evidence is observational. Custom linear RV32IMC decoding and bounded constant tracking are not a full decompiler or CFG. Direct re-read of tick anchors was executed on real connector-fetched BINs; no device or HIL test. Physical P0 gates stay open. No vendor binary, extracted source or firmware copied into THERMION.
