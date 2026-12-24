# Agent 98 — ESP32-C3 Flash Cache Critical Window and Write Chunking 09
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Status: pinned source-contract analysis complete; hardware timing, flash-part identity and final IRAM map remain open

## 1. Findings

This pass resolves a direct RAM/latency/throughput trade in the official flash driver.

- CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE defaults to 8192 bytes and is configurable from 256 through 8192 bytes. Espressif explicitly documents that a smaller value shortens the period for which cache and non-IRAM-resident interrupts remain disabled.
- The driver splits direct writes into chunks, calls its OS yield hook between chunks, and restores the cache/guard state between operations. Smaller chunks therefore reduce the uninterrupted critical window but add program/guard/yield overhead.
- If the source buffer is neither internal DRAM nor directly writable by the host, the driver copies through a 32-byte stack staging buffer (uint32_t temp_buf[8]). It may then program the payload in 32-byte slices. A flash-mapped/PSRAM source is not an equivalent benchmark to a DRAM source.
- The flash guard table is DRAM-resident; its callbacks disable/restore cache and non-IRAM interrupts. Any transitive code/data used while cache is disabled must be accessible without flash.
- ESP32-C3 advertises hardware auto-suspend, auto-resume, software suspend and suspend-status checking capability. But CONFIG_SPI_FLASH_AUTO_SUSPEND defaults off, requires the non-ROM driver path, a compatible flash chip and OTA-capable bootloader support.
- CONFIG_SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM is default-enabled. Disabling it may save almost 10 KB IRAM depending on the used functions, but moves functions into flash and can violate cache-disabled execution requirements. Keep it enabled as the baseline.

## 2. Write chunk configuration and implementation

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig

CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE:
- Default: 8192 bytes.
- Range: 256–8192 bytes.
- Purpose: split a flash write into smaller write operations.
- Espressif explicitly says smaller values ensure cache and non-IRAM-resident interrupts remain disabled for a shorter duration.

Pinned implementation:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/esp_flash_api.c

The write path:
1. Checks whether the source buffer is internal DRAM or the host supports direct writing from that buffer.
2. For a direct buffer, caps each iteration at MAX_WRITE_CHUNK.
3. Otherwise copies up to 32 bytes into a local eight-word temporary buffer.
4. Calls the OS yield hook between chunks when a chip driver provides it.
5. Starts the guarded flash operation, programs the chunk, ends the operation between chunks, advances address and source pointer, then performs the final cache flush/restore.

This gives two independent variables: chunk size and source-buffer path.

### 2.1 Candidate sweep

Use matched diagnostic builds for:
- 8192 B (baseline)
- 4096 B
- 2048 B
- 1024 B
- 512 B
- 256 B (minimum-range stress bound, not a presumed production optimum)

Measure cache-disabled duration per chunk, total write latency, throughput, number of yield/guard transitions, flash bus contention, thermal sample age, control jitter, watchdog/fault response and packet loss during OTA.

A smaller chunk is not automatically better. It can reduce the longest uninterrupted blackout while increasing total update time and command overhead.

## 3. Source buffer matters

Pinned source: components/spi_flash/esp_flash_api.c.

The direct-write path is selected when esp_ptr_in_dram(buffer) is true or the host driver reports supports_direct_write(). Otherwise the driver copies at most 32 bytes per loop through a stack temporary.

Consequences:
- A large internal-DRAM buffer can be written in chunks up to 8192 bytes.
- A non-DRAM, non-direct-write input may be copied/programmed in 32-byte slices.
- A throughput comparison that does not record buffer region and direct-write eligibility is invalid.
- The public esp_flash_write API recommends DRAM and word-aligned buffers for better performance, although it has no API-level alignment requirement.

Benchmark each source region separately and record whether direct-write or staging was actually taken.

## 4. Cache-disabled execution and IRAM/DRAM closure

Pinned guard interface:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/include/esp_private/spi_flash_os.h

The guard contract states that start disables flash cache and non-IRAM interrupts, and end restores them. The guard structure and callbacks must not reside in flash; the documented pattern is a DRAM table and IRAM functions.

Pinned default guard definitions:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/flash_ops.c

The default guard table is marked DRAM_ATTR and points to cache/interrupt disable and restore functions.

Pinned linker placement:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/linker.lf

The SPI-flash component has an explicit noflash placement list for flash operations, chip drivers, host driver, OS arbitration routines, and required read/write/cache-flush helpers.

THERMION admission rules:
- Audit the full transitive call graph used during cache-disabled intervals.
- Audit function pointers, callbacks, constant tables, strings and context data, not only the top-level IRAM_ATTR function.
- Confirm every required code/data object is in internal memory and retained in the final linker map.
- Do not call normal printf/logging, heap-walk, flash-resident trace code or arbitrary callbacks in the critical region.
- Re-run noflash closure after LTO, section changes, IRAM changes or compiler upgrades.

A smaller IRAM total is not an improvement if flash erase/write can no longer execute safely.

## 5. IRAM option trade-off

The v6.1.1 SPI-flash Kconfig documents CONFIG_SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM as default-enabled. Disabling it moves selected driver functions from IRAM to flash and may save almost 10 KB of IRAM depending on use.

Decision:
- Retain y as the product baseline.
- A diagnostic experiment may disable it only if the exact operation path proves cache remains enabled or all called code remains safe.
- Compare final ELF/map, actual IRAM/DRAM/BSS, and cache-disabled function reachability.
- Do not treat the Kconfig help estimate as an achieved THERMION saving.

## 6. Auto-suspend feasibility on ESP32-C3

Pinned C3 SoC capability:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

ESP32-C3 defines:
- SOC_SPI_MEM_SUPPORT_AUTO_SUSPEND
- SOC_SPI_MEM_SUPPORT_AUTO_RESUME
- SOC_SPI_MEM_SUPPORT_SW_SUSPEND
- SOC_SPI_MEM_SUPPORT_CHECK_SUS

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig

CONFIG_SPI_FLASH_AUTO_SUSPEND:
- Default: n.
- Depends on SOC_SPI_MEM_SUPPORT_AUTO_SUSPEND and !SPI_FLASH_ROM_IMPL.
- Supported only for specific flash chips and specific Espressif chips.
- OTA to an app with this feature requires a bootloader that supports it.
- Exact module flash part and datasheet timing must be checked.

The same Kconfig defines:
- tSUS default 50 us, range 20–100 us.
- tRES default 50 us, range 20–200 us when the separate-counter capability/target condition applies.
- XMC-C is explicitly discouraged for new suspend deployments because its tRS constraint is at least 1 ms.

Do not enable or tune suspend from SoC capability alone. Verify the exact flash chip, revision, datasheet, bootloader, ROM-driver setting and physical suspend/resume reliability.

Chunking and auto-suspend are different:
- Chunking completes a program operation, yields between separate operations and is the safer first A/B.
- Auto-suspend interrupts a long erase/program operation and resumes it later; it relies on chip-specific suspend semantics.

Recommended order: chunk sweep first; investigate auto-suspend only if a measured erase/write blackout remains unacceptable and the exact flash chip/bootloader qualify.

## 7. Additional correctness constraints

The official driver also performs chip-operation validation, write-region protection, source validation, cache flush/restore, bus/OS arbitration, encrypted-write handling and optional write verification. Do not bypass it with raw ROM calls to remove wrappers.

CONFIG_SPI_FLASH_VERIFY_WRITE is unavailable when SPI_FLASH_ROM_IMPL is enabled and carries a performance cost when enabled. Maintain separate diagnostic and release profiles; do not remove the only corruption-detection witness.

## 8. Ranked experiment matrix

| Rank | ID | Experiment | Required evidence |
|---:|---|---|---|
| 1 | FLASH-WR-CHUNK-01 | 8192→256 B chunk sweep | Cache-off window, throughput, control jitter, total latency |
| 2 | FLASH-WR-BUF-02 | DRAM vs staged/direct buffer | Source region, direct-write flag, 32 B staging use |
| 3 | FLASH-IRAM-03 | Final noflash closure | Transitive code/data placement in ELF/map |
| 4 | FLASH-ERASE-04 | Existing erase-yield timing | Erase command duration, yield cadence, watchdog/control latency |
| 5 | FLASH-SUSPEND-05 | Auto-suspend feasibility | Exact flash datasheet, tSUS/tRES, bootloader, physical resume and power-cut tests |
| 6 | FLASH-ROM-06 | ROM driver eligibility | Exact C3 target config, ROM aliases and preserved driver guarantees |

## 9. Measurement contract

Every trial must record:
- Exact C3 module/silicon revision and external flash manufacturer/model/density/datasheet revision.
- ESP-IDF commit, compiler, sdkconfig hash and SPI_FLASH_ROM_IMPL state.
- Write chunk, erase-yield, auto-suspend, tSUS/tRES and IRAM placement settings.
- Address/length, buffer region/alignment/direct-write eligibility, chunks and yield count.
- Cache-disabled interval per operation; distinguish chip busy time from guard/restore and arbitration.
- esp_timer_get_time wall time and, where practical, GPIO/logic-analyzer timing.
- Thermal sample age, output jitter, watchdog/fault response and network loss during OTA.
- OTA/NVS journal recovery across power interruption.
- Final ELF/map IRAM/no-flash sections, DRAM/BSS and total flash.

Use matched workloads for small/bulk writes, sector/block erase, OTA staging, NVS commit, simultaneous telemetry, reconnect, safe fault injection and repeated recovery.

## 10. Clean-room and safety boundary

- Uses public ESP-IDF v6.1.1 source, Kconfig, SoC capability definitions and linker-fragment rules.
- No private ROM implementation or OEM firmware code is copied.
- No flash chunk, auto-suspend, ROM driver, IRAM placement or security setting is changed.
- No numeric THERMION latency, flash-size or RAM saving is claimed.
- Board flash identity, supported suspend behavior, final ELF/map and physical timing remain open.
- Independent clean-room staffing/review attestation and applicable P0 safety gates remain open.

## 11. References

1. SPI Flash Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig
2. Flash write implementation:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/esp_flash_api.c
3. Flash guard implementation:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/flash_ops.c
4. Flash guard contract:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/include/esp_private/spi_flash_os.h
5. No-flash linker fragment:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/linker.lf
6. SPI-flash OS arbitration/yield:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/spi_flash_os_func_app.c
7. ESP32-C3 SPI memory capabilities:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
8. Public flash API:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/include/esp_flash.h

## 12. Conclusion

The best next flash optimization experiment is a bounded write-chunk sweep, not a raw ROM call or blind IRAM reduction. It trades cache/interrupt blackout duration against throughput through an official Kconfig range. Preserve noflash closure, classify the source-buffer path and keep auto-suspend as a separately qualified flash-part/bootloader feature. No product setting should change until exact hardware and physical timing are measured.
