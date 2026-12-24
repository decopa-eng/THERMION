# Agent 98 — ESP32-C3 SPI Flash/OTA Cache-Disabled Windows and Control-Latency Budget 22
Date: 2026-12-24 | ESP-IDF v6.1.1 | ESP32-C3
Status: pinned SDK contracts verified; exact flash chip, board/module revision, sdkconfig and runtime erase/write timing remain open.

## 1. Executive findings
1. ESP-IDF's performance guide states that task execution is completely suspended while writing to built-in SPI flash; only IRAM-safe interrupt handlers continue executing. This is a direct thermal-control deadline hazard during OTA, NVS, filesystem and other flash operations.
2. SPI flash writes are split into chunks. CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE defaults to 8192 bytes and ranges from 256 to 8192. Kconfig says smaller chunks keep cache and non-IRAM-resident interrupts disabled for shorter duration. This is a latency knob, not merely a throughput setting.
3. Flash erase yielding defaults enabled. Erase yield duration defaults to 20 ms and CPU release interval to 1 RTOS tick. At the 100 Hz FreeRTOS default, one tick is nominally 10 ms. SDK warns to check the actual flash datasheet to avoid watchdog timeout.
4. SPI_FLASH_AUTO_SUSPEND defaults disabled. C3 SoC capability macros advertise auto-suspend/resume, but Kconfig says support is limited to specific flash chips and Espressif chips and OTA requires bootloader support. Silicon capability alone does not qualify the fitted flash.
5. The C3 SoC header advertises auto-wait-idle, auto-suspend, auto-resume, software-suspend and suspend-state checking. The actual flash chip command set, timing limits and bootloader support remain separate requirements.
6. SPI flash operation counters default disabled. Enabling them exposes reset/dump/get counters for diagnostic attribution; it is not a production performance improvement and instrumentation overhead must be measured.
7. esp_ota_begin() can erase the aligned image-sized range immediately, or the entire OTA partition when image size is zero/unknown. Sequential-write mode defers erase and erases sectors as the write cursor advances.
8. esp_ota_write() stages partial bytes to 16-byte alignment and can erase sectors as the cursor crosses sector boundaries. Network chunk size, OTA API write size, flash driver chunk size, page program size and erase sector size are different boundaries.
9. esp_ota_end() flushes any trailing partial 16-byte unit and validates the image. Measure image validation separately from erase and write.
10. The safe optimization path is diagnostic A/B of write chunk sizes, measuring cache-disabled duration, OTA throughput, thermal jitter and watchdog behavior. Do not change erase yield, auto-suspend or production chunk defaults without chip datasheet and board tests.

## 2. Cache-disabled execution contract
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/speed.rst
The guide says task execution is completely suspended while built-in SPI flash is written; only IRAM-safe interrupt handlers continue. An interrupt remains usable only when the complete handler path and data dependencies are safe with cache disabled.
Implications:
- A normal FreeRTOS thermal task cannot be assumed to run through a built-in flash write window.
- Marking only the ISR entry in IRAM is insufficient if it calls flash-resident code or reads flash-resident constants/data.
- Do not perform flash operations from the control task or synchronous callback chain.
- Any sampling/actuation that must continue needs an appropriate hardware/peripheral or fully IRAM-safe interrupt architecture and measured worst-case behavior.
- Treat flash write as a maintenance blackout for ordinary tasks; measure worst-case duration over the fitted chip and temperature range.

## 3. Flash write chunking
Sources: components/spi_flash/Kconfig and flash_ops.c, ESP-IDF v6.1.1.
CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE defaults to 8192 bytes (range 256–8192). flash_ops.c defines MAX_WRITE_CHUNK from this setting, with 8192 fallback. The source comments say individual operations disable higher-priority tasks while executing. Kconfig explicitly states smaller chunks keep cache and non-IRAM interrupts disabled for shorter periods.
Trade-off:
- Smaller chunks shorten an individual cache-disabled write window and may permit more scheduling opportunities between chunks, but increase command/setup overhead and can extend total OTA time.
- Larger chunks may improve bulk-write throughput but lengthen each blackout interval.
- No duration in microseconds/milliseconds can be inferred from chunk bytes alone; flash program time, clock, encryption/alignment, temperature and driver path matter.
Diagnostic A/B candidates: baseline 8192 B; test 4096, 2048 and 1024 B one at a time. Measure max blackout, total OTA time, control jitter/deadlines, Wi-Fi/TCP/MQTT effects, interrupt latency and watchdog events. Do not deploy solely from Kconfig rationale.

## 4. Flash erase yielding
Defaults: SPI_FLASH_YIELD_DURING_ERASE=y; SPI_FLASH_ERASE_YIELD_DURATION_MS=20; SPI_FLASH_ERASE_YIELD_TICKS=1.
The SDK says yielding occurs between erase commands to prevent task starvation. The values must be chosen after checking flash datasheet timing to avoid watchdog timeout. At 100 Hz, one tick is nominally 10 ms.
Important: yield is between erase commands, not necessarily inside a single sector/block erase command. One command may exceed a thermal deadline. Choosing sector erase instead of block erase can improve latency to other code but is much slower overall in most cases. Do not treat the 20 ms threshold as a guaranteed maximum blackout.

## 5. Auto-suspend qualification
C3 capability source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
SPI flash Kconfig: https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig
CONFIG_SPI_FLASH_AUTO_SUSPEND defaults n, depends on SoC auto-suspend capability and non-ROM implementation. Kconfig warns it is supported only for specific chips and specific Espressif chips, and bootloader support is required for OTA. Kconfig says ROM implementation on C3 cannot support this feature.
Before enabling, identify exact flash manufacturer/model/density/revision; verify suspend/resume commands, minimum suspend latency, maximum suspend duration/count, resume time and status polling; verify bootloader; test concurrent instruction/data fetch and interrupts; power-interrupt repeated OTA cycles. Auto-suspend is not a universal mechanism that makes arbitrary tasks run during flash operations.

## 6. Flash counters
CONFIG_SPI_FLASH_ENABLE_COUNTERS defaults n. Diagnostic APIs: esp_flash_reset_counters, esp_flash_dump_counters and esp_flash_get_counters. Use an instrumented profile to attribute flash operations from OTA/NVS/filesystem/settings; pair with GPIO/cycle timing for cache-disabled windows and control jitter. Compare enabled/disabled builds to quantify instrumentation overhead.

## 7. OTA lifecycle
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/esp_ota_ops.c
esp_ota_begin(): known image size is rounded to partition erase size and erased before streaming. Zero/OTA_SIZE_UNKNOWN erases the entire target partition. This can cause a long blackout at OTA start. Provide a trustworthy image size wherever possible. Sequential-write mode defers erase and erases sectors as data advances.
esp_ota_write(): computes affected sectors, erases new sectors as required, stages partial bytes until a 16-byte unit is ready, then calls esp_partition_write(). Network buffer, OTA write size, flash write chunk, program page and erase sector are distinct.
esp_ota_end(): writes the final partial 16-byte unit when required and validates the image. Measure validation separately from erase/write.
esp_ota_abort(): removes/frees the OTA operation entry. A partially written image must never be selected as bootable. Preserve image validation, boot metadata and rollback policy.

## 8. Control-system admission rules
1. Keep thermal deadlines independent of OTA/network task progress.
2. Never run flash erase/write in the control task or synchronous control callback.
3. Define safe control behavior for cache-disabled windows; if actuation must continue, prove the ISR/peripheral call graph and data are IRAM-safe.
4. Reject OTA start unless the device is in an explicitly safe state or a qualified continuity mechanism is active.
5. Bound erase region and provide known image size; avoid OTA_SIZE_UNKNOWN when possible.
6. Measure worst-case sector/block erase and write times at temperature/voltage limits.
7. Validate watchdog with the actual flash chip and erase-yield settings.
8. Preserve independent hardware thermal cutoff and output-safe behavior; software watchdogs are not substitutes.
This audit does not claim THERMION currently violates safety during OTA; application control architecture and flash hardware were not inspected.

## 9. Ranked experiments
| ID | Experiment | Baseline | Diagnostic candidate | Acceptance |
|---|---|---|---|---|
| FLASH-WRITE-01 | Write chunk | 8192 B | 4096 / 2048 / 1024 B | Shorter max blackout without unacceptable OTA slowdown |
| FLASH-ERASE-02 | Erase yield | enabled, 20 ms, 1 tick | Keep baseline; vary only after datasheet review | No watchdog or control miss |
| FLASH-AUTO-SUSPEND-03 | Suspend/resume | disabled | Enable only with chip/bootloader qualification | No corruption; supported resume |
| FLASH-COUNTERS-04 | Counters | disabled | Diagnostic enable | Operation attribution, overhead quantified |
| OTA-SIZE-05 | Erase range | Known-size image | Compare unknown-size diagnostic | Minimum required sectors erased |
| OTA-SEQUENTIAL-06 | Sequential writes | Standard flow | Compare deferred erase | Control continuity and recovery pass |
| OTA-ABORT-07 | Abort/recovery | Existing flow | Power loss at erase/write phases | Partial image never selected |
| CONTROL-FLASH-08 | Control continuity | Existing architecture | GPIO/cycle trace through erase/write | Safety deadlines met or OTA inhibited |

## 10. Measurement contract
Record exact C3 revision, module, flash chip/datasheet revision; IDF/compiler/sdkconfig/bootloader; write chunk/yield/suspend/ROM flags; erase geometry/page size/worst-case datasheet timing; per-operation time/size/caller; max cache-disabled interval and non-IRAM interrupt blackout; IRAM-safe ISR latency; control jitter/deadline/sample age/output state; Wi-Fi/TCP/event drops; OTA throughput; IWDT/TWDT; abort/power-loss recovery and rollback.
Test cold/hot flash, rated supply corners, known/unknown image size, OTA-begin erase, sequential erase, 1–8 KiB write chunks, concurrent Wi-Fi/MQTT, maximum control load and power interruption at erase/write/validation boundaries.

## 11. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 SPI flash Kconfig/implementation, C3 SoC capabilities, OTA implementation and performance documentation only.
- No proprietary flash driver, vendor binary, firmware dump or credentials copied.
- No production write chunk, erase yield, suspend, OTA or watchdog setting changed.
- No THERMION blackout duration, OTA speed or control timing gain claimed.
- Exact flash chip, bootloader capability, generated sdkconfig and hardware timing remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/flash_ops.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/esp_flash_api.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/esp_ota_ops.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/speed.rst

## 13. Conclusion
The key OTA/control interaction is cache blackout, not just flash throughput: normal tasks are suspended during built-in flash writes, write chunk size bounds individual cache-disabled write operations, and erase yielding releases CPUs only between erase commands. Keep yielding enabled, use known image sizes, qualify auto-suspend against the exact chip/bootloader and measure control continuity across worst-case erase/write windows before production changes.