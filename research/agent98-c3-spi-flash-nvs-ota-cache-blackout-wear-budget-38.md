# Agent 98 — ESP32-C3 SPI Flash, NVS, OTA Erase Scheduling and Cache-Blackout Budget 38
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core)
Method: pinned SPI flash Kconfig/erase implementation, NVS API/page/storage implementation, partition layer, OTA operations and official flash-concurrency/NVS documentation.
Status: source-level erase/write scheduling and NVS logging semantics verified; actual flash vendor/part, generated sdkconfig, partition geometry, cache-off duration and product write workload remain open.

## 1. Executive findings
1. ESP32-C3's default SPI1 flash read/write/erase path disables cache. During cache-disabled windows, non-IRAM-safe interrupts are disabled and other tasks are suspended; only fully IRAM-safe interrupt handlers continue. This is a direct control-continuity boundary, not merely a slower flash API.
2. C3's inspected SoC capability header does not expose `SOC_SPI_MEM_SUPPORT_AUTO_SUSPEND`; the Kconfig option is gated by that capability and defaults off in any case. Therefore the optional cache-preserving auto-suspend path is not available to assume on the C3 design studied here. ROM flash implementation also explicitly lists auto-suspend as unsupported on C3/S3.
3. The default `SPI_FLASH_YIELD_DURING_ERASE=y`, threshold `SPI_FLASH_ERASE_YIELD_DURATION_MS=20`, and release interval `SPI_FLASH_ERASE_YIELD_TICKS=1`. The SPI driver can yield between erase commands to prevent task starvation, but this does not make one individual erase command cache-on or interruptible. A single command remains a cache-off section.
4. The configured default flash write chunk size is 8,192 bytes, range 256–8,192. The Kconfig help says smaller chunks shorten the time cache and non-IRAM interrupts remain disabled. This is a real latency/throughput lever: smaller chunks add command/driver overhead but bound each write operation's blackout; no fixed blackout duration follows from chunk size alone.
5. Erase granularity and write chunking are different. C3 flash-sector erase is 4 KiB in the NVS storage model; the common flash block erase operation can cover 64 KiB. The driver may use a block erase when alignment/length allow, unless `SPI_FLASH_BYPASS_BLOCK_ERASE` forces sector erases. Kconfig warns block erase can have large maximum times on some chips; bypassing blocks improves latency to other code but is usually slower overall.
6. `esp_flash_erase_region()` walks the requested region in erase-block or sector commands and uses the chip driver's yield callback between commands. It does not hold one indivisible operation across an entire partition erase, but every individual sector/block command still has its own flash busy/cache-off interval.
7. `SPI_FLASH_VERIFY_WRITE` defaults off; enabling it reads back and verifies every SPI flash write and slightly reduces write performance. It is useful for hardware qualification, not normally a production default without a reliability requirement and measured throughput impact.
8. `SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM` defaults enabled. Disabling it can save almost 10 KB IRAM depending on use, but relocates selected flash-operation functions to flash and reduces performance. On a system whose flash operations disable cache, do not disable it without verifying the full IRAM-safe path and all call sites.
9. SPI flash ROM implementation defaults off. Enabling it increases free IRAM but can lose IDF flash features and support for newer flash chips. It is not automatically a better choice for C3; the ROM implementation explicitly lacks auto-suspend, and the flash-vendor matrix matters.
10. Default NVS is append-only log storage: new values are appended and the old value is marked erased. For primitive values fitting one NVS entry, Espressif documents an erase-frequency reduction factor of 126 versus erase-per-write behavior. This is not zero-wear: page compaction eventually relocates live values and erases a physical sector.
11. NVS page = one 4,096-byte physical sector. It contains 32-byte header, 32-byte entry-state bitmap and 126 × 32-byte entries. Integer key/value pairs use one entry; strings and blobs consume multiple entries and can cause page-full/compaction earlier.
12. Each NVS page's in-RAM hash list uses at least 128 bytes and up to 640 bytes according to the guide. This is per page, not one fixed global constant. NVS partition size and number of pages therefore affect baseline DRAM independently of stored value payload.
13. The minimum NVS partition is 12 KiB (3 pages) for writable operation, with at least one empty page; a read-only NVS partition can be 4 KiB. The third writable page is important because page compaction requires a destination page while the old page is being reclaimed.
14. `nvs_set_*()` calls flow to the NVS storage/page write path immediately. `nvs_commit()` currently validates the handle and calls a no-op placeholder (`// no-op for now, to be used when intermediate cache is added`). It must not be treated as an atomic deferred flush barrier or as a guarantee that multiple prior sets are committed together.
15. NVS compaction moves live entries to another page before erasing the old sector. The `ERASING` page state is transient and recovery completes a move-and-erase operation after power loss. This improves power-fail recoverability, but makes a write that triggers compaction much more expensive than a normal append.
16. `NVS_READWRITE_PURGE` and `nvs_purge_all()` physically purge erased/overwritten values; the NVS guide warns this adds flash write cycles. It should be used only where data-remanence requirements justify the extra latency and wear, not as a general deletion mode.
17. NVS erase verification is an explicit reliability option for weak/unstable power environments: read back a page after erase and retry a configurable number of attempts. NVS documentation warns that unstable power/repeated recovery can exhaust free pages; factory defaults should be kept in a separate read-only partition if they must survive recovery.
18. `esp_ota_begin()` with a known image size erases the target OTA partition up front, rounded to the partition erase size. `OTA_SIZE_UNKNOWN` erases the full partition. With `OTA_WITH_SEQUENTIAL_WRITES`, erase is deferred and performed for affected sectors as `esp_ota_write()` advances. These modes move erase cost to different points; neither avoids flash erase.
19. In sequential OTA mode, the first write to a sector triggers its erase before programming. The write path also handles flash-encryption 16-byte alignment by holding a partial tail in the OTA context until enough bytes arrive; final tail bytes are written at `esp_ota_end()`. Callers must not infer that every `esp_ota_write()` immediately writes all supplied bytes.
20. OTA image validation (`esp_ota_end()`) and any optional staging-to-final copy can add another long flash read/write phase after transfer. If `finalize_with_copy` is enabled, the whole final partition copy is additional work; account for it separately from network download and staging writes.
21. `esp_ota_end()` frees the OTA operation entry after finalization/verification. Boot selection metadata is updated separately by `esp_ota_set_boot_partition()` via one of the OTA data sectors; image download success is not itself equivalent to the new image becoming the boot target.
22. Brownout reset handling during flash operations defaults enabled. The SPI flash Kconfig describes sending a reset command to stop erase/write on brownout to improve stability. Do not disable this protection as a speed optimization.
23. The strongest C3 design lever is to schedule flash writes away from safety-critical sampling/control windows, keep all truly required cache-off interrupt call graphs in IRAM/DRAM, minimize write chunk size only to the point that command overhead remains acceptable, and use NVS append/compaction semantics rather than repeatedly rewriting large blobs.

## 2. C3 cache-blackout execution contract
Official source: `docs/en/api-reference/peripherals/spi_flash/spi_flash_concurrency.rst`.

SPI1 flash operations share the memory system with SPI0 cache. During flash erase/program commands, the flash device is unreadable and CPU/cache must wait until the command completes. For non-original-ESP32 targets including C3, SPI flash API reads/writes disable caches by default; other tasks are suspended and only IRAM-safe interrupt handlers are serviced.

IRAM-safe requirement:
- Register the interrupt with `ESP_INTR_FLAG_IRAM`.
- Every called function must be in IRAM.
- Every referenced constant/data object must be in internal DRAM.
- Avoid ordinary `printf`/flash-resident log strings; use DRAM-safe logging only if diagnostics are unavoidable.
- A single incorrect flash/PSRAM reference from an IRAM handler can cause an illegal instruction or corrupt data during cache-off.

Important distinction: erase yielding between commands helps other tasks run between commands; it does not allow ordinary flash code/interrupts during an individual erase command. The control system must tolerate the individual command blackout or use an independent hardware path.

## 3. Flash erase/write scheduling defaults
| Setting | Default | Implication |
|---|---:|---|
| `SPI_FLASH_YIELD_DURING_ERASE` | y | Yield between erase commands |
| `SPI_FLASH_ERASE_YIELD_DURATION_MS` | 20 ms | Erase command-duration threshold for yield callback behavior |
| `SPI_FLASH_ERASE_YIELD_TICKS` | 1 tick | Yield/release interval |
| `SPI_FLASH_WRITE_CHUNK_SIZE` | 8,192 B | Maximum write chunk size; smaller shortens cache-off intervals |
| `SPI_FLASH_BYPASS_BLOCK_ERASE` | n | Use block erase when aligned/possible |
| `SPI_FLASH_VERIFY_WRITE` | n | No automatic readback verification |
| `SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM` | y | Keep selected flash operations in IRAM |
| `SPI_FLASH_ROM_IMPL` | n | Use IDF implementation rather than ROM by default |
| `SPI_FLASH_AUTO_SUSPEND` | n / not capability-backed for inspected C3 | Do not assume cache-preserving suspend on C3 |
| Brownout reset handling | y | Abort/stop flash operation on brownout path |

An 8 KiB write chunk is not a statement that every C3 cache-off window lasts a fixed number of microseconds. It is a configured upper chunk boundary; actual blackout depends on flash timing, command segmentation, encryption, driver and chip behavior.

### 3.1 Sector vs block erase
The API checks sector alignment and length. If the flash driver supports a block erase and the address/remaining length are block-aligned, it may issue a larger block erase; otherwise it issues sector erase. `SPI_FLASH_BYPASS_BLOCK_ERASE=y` forces sector erase and typically takes longer overall but improves latency for other code because maximum block erase times may be much higher.

Do not compare erase performance using only total OTA time. Record the longest individual cache-off command and the distribution of intervening yield intervals.

## 4. NVS physical layout, update and wear model
Official NVS guide: `docs/en/api-reference/storage/nvs_flash.rst`.

Physical/logical facts:
- Sector/page size: 4,096 bytes.
- Header: 32 bytes.
- Entry-state bitmap: 32 bytes.
- Entry: 32 bytes.
- Entries per page: 126.
- NVS minimum writable partition: 12 KiB (3 pages); read-only partition: 4 KiB.
- Page hash list: 128–640 bytes RAM per page.

Update mechanics:
1. NVS finds the existing key by page hash list (with fallback flash scan if a hash collision occurs).
2. If new value matches existing value, storage can return without writing; this avoids unnecessary erase/compaction work.
3. Otherwise the new entry/chunks are appended to the active page.
4. The old item is marked erased in metadata; old value bytes remain physically present unless purge mode is selected.
5. When the destination page fills, live items are copied to another page and the old sector is erased.

For primitive values in one entry, Espressif documents a factor-126 reduction in erase frequency. Strings/blobs consume multiple entries; blobs can span multiple pages and use index/chunk metadata, making their compaction and peak-write paths more complex.

`nvs_commit()` in this IDF branch is a no-op placeholder. Treat each `nvs_set_*()` as the operation that reaches the storage layer; do not build a transactional durability assumption around a later `nvs_commit()` call.

### 4.1 Purge/security vs wear
Default erase/update marks an item as erased only in metadata; old bytes remain on flash. `NVS_READWRITE_PURGE` and `nvs_purge_all()` physically purge old values. The guide explicitly warns purge adds flash write cycles, so choose it only when physical data removal is a requirement. NVS encryption prevents forged valid key/value pairs without the keys, but does not protect against erase/tamper denial.

### 4.2 Brownout and NVS recovery
Under weak/unstable power, a page erase may fail without detection, leaving inconsistent reserved-page state. `CONFIG_NVS_FLASH_VERIFY_ERASE` can verify readback and retry. NVS initialization may attempt recovery by erasing/rewriting pages; repeated unstable power can exhaust free pages and can lead to unintended loss of data stored in the writable partition. Keep factory/default constants in a separate read-only partition.

## 5. OTA erase/write lifecycle
Source: `components/app_update/esp_ota_ops.c`.

### 5.1 `esp_ota_begin()` modes
- Known image size: erase `ALIGN_UP(image_size, partition->erase_size)` bytes starting at offset 0 before returning.
- Size 0 or `OTA_SIZE_UNKNOWN`: erase the entire partition.
- `OTA_WITH_SEQUENTIAL_WRITES`: set `need_erase=true`; defer erase to `esp_ota_write()` as each new sector is reached.

Up-front erase gives simpler subsequent writes but blocks at begin for the whole range. Sequential mode spreads erase over the transfer; each sector erase still blocks when the write crosses a sector boundary. For a thermal controller, select the policy based on worst-case control interruption and power-loss/update-resume requirements, not only the perceived progress UI.

### 5.2 `esp_ota_write()` and flash encryption
Sequential mode erases the sectors touched by each write. When flash encryption is enabled, hardware writes require 16-byte blocks; the OTA layer accumulates an incomplete trailing block in its `partial_data` buffer and writes it only when a complete block is available. `esp_ota_end()` flushes the final padded/aligned block.

Consequences:
- `esp_ota_write()` may return `ESP_OK` while holding a short incomplete encrypted block in the OTA context rather than writing those trailing bytes immediately.
- Keep the input buffer valid through the synchronous call; data not yet aligned is copied into the OTA handle's partial buffer.
- Do not call `esp_ota_write_with_offset()` with unaligned sizes under flash encryption; source rejects non-16-byte-aligned size.
- Record written logical image bytes separately from actual bytes programmed/padded.

### 5.3 End, verify, copy and boot selection
`esp_ota_end()` flushes any remaining encrypted partial block, verifies the staging partition image, optionally copies staging to final partition, then removes/frees the OTA handle. `esp_ota_set_boot_partition()` later rewrites OTA selection metadata in the OTA data partition; boot target update is a separate flash erase/write.

Do not schedule image verification/copy/boot metadata update in a safety-critical callback or event-loop handler.

## 6. NVS and OTA combined peak/blackout analysis
OTA and NVS share the same flash controller and cache-off constraints. A TLS/HTTP OTA buffer, lwIP RX retention, NVS metadata/page activity and application logging may overlap in RAM and scheduling even though only one SPI flash operation owns the driver at a time.

Recommended coordination:
- Serialize flash-heavy jobs with one flash-maintenance owner or bounded maintenance queue.
- Pause/defer nonessential NVS writes during OTA; never allow a background persistence task to unexpectedly trigger page compaction mid-control deadline.
- Keep the control task's last-valid sensor sample and age tracking in internal RAM.
- Do not promise new periodic software sensor reads while cache is disabled; the task/ISR may be suspended.
- Keep an external thermal cutoff and output inhibit effective while flash code is unavailable.
- After flash operations, revalidate sensor freshness and control state before restoring normal actuator demand.

## 7. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| FLASH-38-01 | Cache-off duration baseline | GPIO marker around sector/block erase and write chunks | p50/p95/p99/max blackout measured on actual flash chip |
| FLASH-38-02 | Write chunk A/B | 8,192 B vs smaller allowed values | Lower max blackout without unacceptable total throughput cost |
| FLASH-38-03 | Sector vs block erase | Normal block erase vs bypass-block erase | Worst single blackout and total erase time both understood |
| FLASH-38-04 | Erase yield | Confirm yield callback cadence at 20 ms/1 tick | No starvation/watchdog; one-command blackout bounded |
| FLASH-38-05 | NVS primitive update | Repeated same-value vs changed-value updates | Same-value writes avoided; erase cadence matches page model |
| FLASH-38-06 | NVS compaction | Fill active page until relocation/erase | Peak latency, free-page margin and recovery verified |
| FLASH-38-07 | NVS purge | Normal erase vs purge mode | Additional wear/latency justified by data-remanence requirement |
| FLASH-38-08 | NVS brownout | Power interruption during page erase/relocation | Recovery passes; factory read-only data preserved |
| OTA-38-09 | Begin erase policy | Known size vs OTA_WITH_SEQUENTIAL_WRITES | Maximum uninterrupted blackout and total update time acceptable |
| OTA-38-10 | OTA encryption tail | Feed chunks with all modulo-16 remainders | No lost/duplicated bytes; final aligned write verified |
| OTA-38-11 | OTA finalize phases | Verify with and without staging-to-final copy | Finalization/copy blackout measured; boot metadata distinct |
| FLASH-38-12 | IRAM safety audit | Cache-off fault injection with all critical ISR paths | No flash/PSRAM references from required ISR paths |

## 8. Measurement contract
Record flash vendor/model/revision, erase-sector/block sizes and worst-case datasheet times; IDF commit/sdkconfig; write chunk size; block erase/bypass; verify-write; ROM-vs-IDF implementation; IRAM placement; brownout reset; yield threshold/ticks; partition table/erase_size; OTA begin mode/image size; flash encryption state and partial buffer alignment; NVS page count, page states, used/free entries and hash-list RAM; NVS erase verification/retries/purge mode.

Measure cache-disabled time per individual program/erase command, maximum uninterrupted time, inter-command yield time, task scheduling gap, ISR deferral count, watchdog near-timeout margin, CPU utilization, OTA total time, NVS write/compaction time, flash operation counters, internal heap/largest block before/during/after OTA, sensor sample age and thermal control p50/p95/p99/max jitter.

Use real flash-chip worst-case timing across voltage and temperature. Run OTA with concurrent Wi-Fi/TLS, DHCP/event bursts, NVS page-full state, sensor polling, control load, power interruption and watchdog monitoring. Run clean production binaries separately from counters/trace builds.

## 9. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 SPI flash, NVS, partition and OTA sources/docs only.
- No proprietary flash ROM implementation, private firmware, keys or user data copied.
- No flash chunk, erase policy, OTA mode, NVS purge or cache/IRAM configuration changed.
- No measured THERMION blackout, wear or control-jitter benefit claimed.
- Actual C3 module flash part, generated config, physical timing and product write cadence remain open.
- Hardware thermal cutoff, safe reset output, OTA signature/secure boot and rollback protections remain mandatory.

## 10. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/flash_ops.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/esp_flash_api.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/spi_flash/spi_flash_concurrency.rst
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_api.cpp
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_page.cpp
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_storage.cpp
8. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/storage/nvs_flash.rst
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_partition/partition_target.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/esp_ota_ops.c

## 11. Conclusion
On the ESP32-C3, flash erase/program is a first-order real-time event because the default path disables cache and suspends ordinary tasks. Erase yielding helps only between commands; write chunk size bounds individual write requests; C3 auto-suspend should not be assumed. NVS amortizes erases through append-only pages but can produce a relocation/erase latency spike, while `nvs_commit()` is currently a no-op. OTA erase policy decides whether the large erase happens up front or is spread across sector writes. Measure the longest individual blackout and coordinate all flash users around the thermal safety architecture.