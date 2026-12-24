# Agent 98 — ESP32-C3 NVS Append Atomicity, Power-Loss Recovery, Wear, and Flash-Yield Budget 49
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned NVS page/storage/page-manager/API implementation, NVS and SPI-flash Kconfig, C3-compatible public storage/flash documentation, and flash operation implementation.
Status: source-level write ordering, power-loss recovery, GC, encryption and flash scheduling contracts verified; actual THERMION partition table, write workload, flash component/silicon timings and power-cut results remain open.

## 1. Executive findings
1. NVS is an append-oriented log over fixed 4 KiB pages, not an in-place key/value database. Updating a primitive value writes a new entry at the current page tail, then marks the prior entry erased. Old data is not overwritten in place, which is the basis of its wear reduction and power-loss recovery behavior.
2. A page has a fixed 4 KiB size and 32-byte entries. The page format reserves 126 entries; the two-bit entry state table distinguishes Empty (`11`), Written (`10`) and Erased (`00`). A torn or partially completed write can therefore be recognized through entry state and CRC validation rather than treating every non-FF byte as a valid value.
3. NVS documents a strong but deliberately bounded power-loss guarantee: power may be removed at any time and the partition should reinitialize; the only value allowed to be lost is the new key/value pair being written at the instant of power loss. This is not a guarantee that a multi-key application transaction is atomic.
4. Primitive value updates follow write-new-before-erase-old ordering. If power fails after the new entry is fully committed but before the old entry is erased, boot-time duplicate detection resolves the duplicate and retains the newest valid value. If power fails during the new entry write, the old entry remains the recoverable value and the incomplete entry is rejected.
5. The low-level NVS `nvs_commit()` implementation is currently a no-op (`// no-op for now, to be used when intermediate cache is added`). The actual write occurs synchronously inside `nvs_set_*()` / `nvs_erase_*()` calls. Do not interpret `nvs_commit()` as a transaction barrier or as the operation that first flushes staged writes in this ESP-IDF version.
6. Because `nvs_set_*()` writes directly to flash and `nvs_commit()` is a no-op, a sequence such as `set(A); set(B); commit()` is not an all-or-nothing multi-key transaction. Power loss between A and B can leave A updated and B old. Applications needing cross-key consistency must encode the related state into one logical record/blob or implement an explicit generation/slot protocol.
7. NVS's per-entry CRC and variable-data CRC provide corruption detection, not authentication. Without NVS encryption, a person with physical flash access can read, modify, erase or add entries. NVS encryption authenticates recognition of key/value entries using XTS-AES/eFuse-derived or encrypted-partition keys, but does not prevent erase-based denial of service.
8. Blob writes use a more sophisticated dual-version protocol. New multi-page blob chunks are written using an alternate chunk-start generation, then a new blob-index entry is written. Only after the new index is in place is the prior blob version erased. This is the mechanism that keeps a prior blob recoverable if power fails while writing the replacement.
9. During boot, NVS rebuilds blob-index state, removes indexes whose metadata/chunk counts do not match, and erases orphan data chunks. This is deliberate crash-recovery work, not an application-level consistency fix. Large or frequently rewritten blobs increase boot-time scan/recovery work and should not be used as a high-frequency telemetry journal.
10. Page garbage collection is a move-then-erase protocol. A page is marked `FREEING`, its still-valid entries are copied to a new page, and only then is the old page erased. If power fails during this transition, boot-time recovery detects the `FREEING` state and completes or rolls back the relocation according to which page reached ACTIVE.
11. NVS page wear levelling is built in. For values fitting one entry, the documentation states the append/invalidate organization reduces erase frequency relative to writes by a factor of 126. This is a structural ratio for primitive-entry traffic, not a guaranteed device lifetime multiplier for arbitrary blob sizes or workloads.
12. A write of the same value is compared against the current value and deliberately skipped. This is an important write-amplification optimization: callers should not add random timestamps/counters to an otherwise unchanged configuration record unless that change is genuinely needed.
13. NVS is optimized for many small values. The official guide recommends FAT over the wear-levelling layer for large blobs/strings. Long settings documents, frequently updated logs, waveform captures and high-rate sensor histories should not be written as repeated large NVS blobs.
14. A writable NVS partition needs at least 12 KiB (three 4 KiB pages), including at least one Empty page. A read-only partition can be as small as 4 KiB. A partition that becomes exhausted during initialization can return `ESP_ERR_NVS_NO_FREE_PAGES`; simply increasing the namespace count does not solve exhausted physical pages.
15. The page manager selects a page with the greatest number of erased entries as a reclaim candidate. Reclaim copies live entries into the new active page and erases the victim. Near-full operation can therefore have a write-latency spike and a temporary internal-RAM/flash activity peak during page movement.
16. If flash erase fails silently or the source's physical page state diverges from NVS's expected metadata, `ESP_ERR_NVS_NO_FREE_PAGES` can occur. The NVS guide explicitly discusses weak/unstable energy environments and recommends verifying erase operations or retaining immutable factory defaults in a separate read-only partition.
17. `CONFIG_NVS_FLASH_VERIFY_ERASE` defaults off. When enabled, NVS reads erased flash back and verifies it; on mismatch it retries up to `CONFIG_NVS_FLASH_ERASE_ATTEMPTS` (default 2, configurable 1–10). This detects some incomplete erase operations but adds erase/read latency and does not make the flash immune to an actual supply collapse.
18. The default NVS page cache/hash-list metadata consumes extra RAM per page. The documented hash list is at least 128 bytes and can reach 640 bytes per page. Large NVS partitions increase page-level metadata/cache RAM; internal RAM budgeting must include the actual page count rather than only the on-flash partition size.
19. `CONFIG_NVS_ALLOCATE_CACHE_IN_SPIRAM` defaults off and requires PSRAM. It can move NVS page cache/hash structures to external RAM to save internal heap, but the documentation warns it slows NVS because cache accesses pass through SPI. C3 must not assume this option is available without a supported PSRAM configuration.
20. NVS encryption and hardware flash encryption are different layers. NVS encryption uses XTS-AES and encrypts the NVS data entries while leaving page headers unencrypted. The key must be stored in an encrypted partition (flash encryption required) or derived using an eFuse HMAC key. Do not set the NVS partition's generic `encrypted` flag as a substitute for NVS encryption; compatibility Kconfig exists only for legacy pre-v4.3 behavior.
21. SPI flash API operations are not globally atomic with respect to overlapping reads. The official guide says a concurrent overlapping read may observe a mixture of old and newly written data. Application code must serialize access to shared persistent records and avoid assuming a reader sees a transactional snapshot during writes.
22. On a single-core C3, flash operations require the SDK to disable interrupts or suspend scheduler activity while cache is disabled. Any interrupt that remains enabled must execute entirely from IRAM and use DRAM-only data. Non-IRAM interrupts are deferred/disabled; tasks cannot continue normal flash-resident code during the cache-off phase.
23. The flash erase yield option defaults enabled. The default Kconfig values are 20 ms erase-operation duration before yielding and 1 RTOS tick release time. Yield occurs between erase commands, not in the middle of a single indivisible flash erase command. Actual worst-case non-preemptible duration depends on flash chip erase timing and the selected erase size.
24. Flash write is split into chunks; the default `CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE` is 8192 bytes. Smaller chunks can shorten each cache-disabled interval but increase overhead. The appropriate value is a measured latency/throughput trade, not an assumed RAM-saving setting.
25. The SPI flash guide warns that large erases can starve the idle task and trigger TWDT when the panic-on-timeout option is selected. The remedy is not simply to increase the watchdog timeout; use erase yielding, keep each indivisible erase within the timing budget, and preserve a deliberate watchdog policy.
26. ESP32-C3 supports SPI flash auto-suspend at the SoC capability level, but `CONFIG_SPI_FLASH_AUTO_SUSPEND` defaults off and the Kconfig says support is limited to selected targets/conditions. Do not assume cache remains available during every C3 flash operation; confirm the final build option and flash chip feature.
27. The dangerous-write policy defaults to aborting attempts to erase/write bootloader, partition-table or running-app regions. Keep this protection enabled. The documented check does not cover direct ROM flash functions, so application code must not bypass the ESP-IDF flash APIs.
28. `CONFIG_SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM` defaults enabled. Disabling it may recover IRAM in supported configurations, but flash operations may execute more slowly and the Kconfig/documentation warns about critical crash risk if it is disabled without the required auto-suspend support. Treat any IRAM saving as target- and mode-dependent.
29. NVS encryption protects entry authenticity/confidentiality against offline modification, but flash encryption alone and partition encryption flags are not interchangeable with NVS XTS encryption. Also, encrypted NVS does not prevent erase, rollback of an old valid image, or physical denial of service.
30. The recommended THERMION persistence model is: immutable calibration/factory defaults in a separate read-only partition; small mutable configuration in NVS; multi-field consistency via one versioned record or dual-slot generation; high-volume telemetry in a wear-levelled filesystem/ring log; bounded writes scheduled outside critical control deadlines; and reset-safe recovery before actuator enable.

## 2. NVS physical format and page accounting
| Item | ESP-IDF v6.1.1 behavior |
|---|---|
| Page size | 4096 bytes |
| Entry size | 32 bytes |
| Entries per page | 126 |
| Entry state bits | 2 per entry |
| States | Empty `11`, Written `10`, Erased `00` |
| Primitive item | One entry for 1–8 byte value |
| String/blob | Multiple 32-byte entries |
| Key name | ASCII, maximum 15 characters plus NUL |
| Namespaces | Up to 254 per partition |
| Minimum writable partition | 12 KiB / 3 pages |
| Minimum read-only partition | 4 KiB / 1 page |

The NVS page header has sequence/state/CRC fields; entry state is tracked separately in a bitmap. The item entry includes namespace, type, span, chunk index, CRC32, key and data/metadata. Variable-length data uses an additional data CRC32. These checks establish structural validity; they do not replace application schema/version checks.

## 3. Primitive update and power-cut ordering
Primitive set path:
1. Find the previous entry for `(namespace, key)`.
2. Compare the existing value; if identical, return without a flash write.
3. Append the new complete entry to the active page.
4. Mark the new entry Written in the entry-state bitmap.
5. Only after the new entry succeeds, mark the prior entry Erased.

Power-cut implications:
- Before the new entry is fully valid: the previous value remains the last valid value; the torn entry is ignored through state/CRC validation.
- After new entry success but before old-entry invalidation: both physical records may exist; duplicate-detection on initialization removes the earlier record.
- After old-entry invalidation: the new value is the sole active value.

That is atomic replacement for one logical primitive key, not a transaction across multiple keys or namespaces.

## 4. Blob update: alternating generation/index protocol
Multi-page blob path:
1. If an old blob exists, compare data first and skip an identical write.
2. Select the opposite version offset (`VER_0_OFFSET` / `VER_1_OFFSET`) from the current blob-index generation.
3. Write new blob data chunks on pages using that alternate chunk-index range.
4. Write the new BLOB_INDEX metadata entry last, referencing the new chunks.
5. Erase the prior index/data generation only after the new index is valid.

Boot recovery scans blob indexes, removes mismatched index records and erases orphan BLOB_DATA chunks. This avoids selecting an incomplete new blob when power is cut before its new index is committed.

For application-level records, use a single blob only when its size/write frequency is reasonable; very large or frequent blobs increase page count, flash writes, GC work and initialization scan cost.

## 5. Page reclamation and wear
Page states include ACTIVE, FULL, FREEING, EMPTY, INVALID and CORRUPT. The page manager chooses an erased-entry-rich victim, marks it FREEING, copies active entries to another page, erases the original and returns it to the free list.

On reboot, a FREEING page means a previous move/erase was interrupted. Recovery inspects the new page state: if the replacement page is ACTIVE, the old page can be erased; if relocation did not finish, the incomplete destination can be removed and the source remains authoritative.

NVS wear reduction:
- Append-only writes distribute primitive updates across free entries.
- Old values are marked erased without immediate sector erase.
- One page holds 126 entries, which explains the documented 126× reduction in erase frequency for one-entry values relative to immediate erase-per-update.
- Strings/blobs span multiple entries/pages and do not inherit the same simple 126× workload ratio.
- Unchanged-value writes are skipped after comparison.

## 6. NVS commit and application transactions
`nvs_commit()` is implemented as a no-op in the inspected v6.1.1 source. Every set/erase operation has already performed its storage operation before returning.

Consequences:
- `nvs_commit()` is not a flush boundary in this implementation.
- Multiple `nvs_set_*` calls are not atomic together.
- If a configuration has interdependent fields, serialize them as one versioned record/blob or use explicit dual-slot records with generation, length and CRC.
- Boot should validate the complete record and select the newest valid generation; do not combine values from partially updated generations.
- Do not write high-frequency counters/timestamps into NVS every control cycle; aggregate and rate-limit.

## 7. Power-loss recovery limits and immutable defaults
The NVS guide says it can recover from arbitrary power interruption and random initial flash data, except the new key/value being written at the instant of loss. It also warns that unstable supply can make erase operations fail without being detected and cause partition page exhaustion.

Recommended partition policy:
- `nvs` mutable configuration partition: small values, versioned records, controlled update rate.
- `factory` or dedicated read-only partition: immutable calibration/default safety limits, never modified by NVS recovery/GC.
- `coredump`: separate from NVS and application OTA slots.
- telemetry/log partition: wear-levelled filesystem or bounded ring log, not repeated large NVS blobs.

On `ESP_ERR_NVS_NO_FREE_PAGES`, do not automatically erase the only configuration partition unless a safe factory recovery path exists. Preserve evidence, classify the error and restore only from a validated immutable defaults partition.

## 8. Erase verification, flash yielding and cache-off
Default flash/NVS-related values:
| Option | Default |
|---|---:|
| `CONFIG_NVS_FLASH_VERIFY_ERASE` | Disabled |
| `CONFIG_NVS_FLASH_ERASE_ATTEMPTS` | 2 when verification is enabled |
| `CONFIG_SPI_FLASH_YIELD_DURING_ERASE` | Enabled |
| `CONFIG_SPI_FLASH_ERASE_YIELD_DURATION_MS` | 20 ms |
| `CONFIG_SPI_FLASH_ERASE_YIELD_TICKS` | 1 tick |
| `CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE` | 8192 bytes |
| `CONFIG_SPI_FLASH_AUTO_SUSPEND` | Disabled |
| `CONFIG_SPI_FLASH_PLACE_FUNCTIONS_IN_IRAM` | Enabled |
| Dangerous flash writes | Abort by default |

Erase yield occurs between commands; it cannot shorten a single erase command's indivisible busy time. The flash guide explicitly connects long erase operations with idle-task starvation/TWDT.

On C3 single-core, flash erase/write cache-off means normal task execution and non-IRAM interrupt service are constrained. GPTimer/ADC/I2C/LEDC callbacks must follow their individual IRAM/DRAM contracts; do not assume a driver is cache-safe because its top-level ISR function is marked IRAM.

Flash API atomicity caveat: overlapping flash reads and writes are not globally atomic. A reader may observe a mixture of old and new bytes if it races with a write to the same range. Use application-level locking/snapshot protocols for shared records.

## 9. NVS encryption and tamper model
NVS encryption is XTS-AES, encrypting the NVS data entries while page headers remain unencrypted. Required XTS keys are stored in an encrypted partition (which requires flash encryption) or derived from an eFuse HMAC key.

Security properties:
- Without NVS encryption, physical flash access permits reading, altering, deleting and injecting key/value entries.
- With NVS encryption, an attacker without the NVS keys cannot create a modified entry that validates as an authentic key/value record.
- Erasure remains possible; NVS encryption is not tamper-resistant against denial of service.
- Flash encryption and NVS encryption are distinct; follow the dedicated NVS encryption scheme and partition/key provisioning path.
- Full-RAM core dumps and crash telemetry can expose decrypted settings; keep crash artifacts access-controlled.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| NVS-49-01 | Primitive power-cut matrix | Cut power at each append/state/old-erase boundary | Old or new complete value recovered; never malformed hybrid |
| NVS-49-02 | Multi-key generation protocol | Cut power between each set for a multi-field config | Boot selects one complete valid generation only |
| NVS-49-03 | Blob dual-version recovery | Cut power during chunk writes/index write/old erase | Prior or new blob valid; no hybrid selected |
| NVS-49-04 | Page GC interruption | Cut power during FREEING/copy/erase phases | Initialization completes recovery and preserves live entries |
| NVS-49-05 | Weak-supply erase | Sweep slow/fast supply collapse during erase and restart | Erase mismatch detected/retried or explicit no-free-pages recovery |
| NVS-49-06 | NVS erase verification | Compare verify off/on and attempt counts | False-success erase reduced without violating latency budget |
| NVS-49-07 | Write amplification | Count entry writes/sector erases for primitive/string/blob workloads | Lifetime model based on real workload rather than 126× blanket claim |
| NVS-49-08 | Metadata RAM | Sweep partition size/page count | Page-cache/hash-list RAM measured per capability |
| NVS-49-09 | Flash yield/TWDT | Large erase with different duration/tick settings | Idle/WDT behavior bounded; per-command worst-case accepted |
| NVS-49-10 | Cache-off sensor timing | ADC/GPTimer/GPIO while NVS/OTA erase-write active | Callback delay/loss understood; control enters defined safe behavior |
| NVS-49-11 | NVS encryption/tamper | Attempt offline entry modification and erase | Modified entries rejected; erase limitation documented |
| NVS-49-12 | Concurrent reader/writer | Overlapping flash read/write in test partition | Application serializes or detects mixed snapshot |

## 11. Measurement contract
Record exact C3 revision/IDF commit, generated sdkconfig, partition CSV and offsets, NVS page count, read-only/factory partition status, NVS encryption mode/key provisioning type, flash encryption state, page cache placement, erase verification/retry values, flash yield/chunk settings, auto-suspend/IRAM settings, NVS handles/namespaces, write sizes/frequencies and all keys changed per logical transaction.

Measure entry writes per logical update, page erases, bytes programmed/erased, GC victim selection, `FREEING` recovery behavior, initialization scan time, NVS heap delta per partition page, largest internal free block, write latency p50/p95/p99/max, longest cache-off interval, idle starvation, TWDT events and power-cut recovery results for every injection point.

Repeat with primitive values, strings, small blobs, maximum supported blobs, unchanged values, namespace churn, OTA/NVS overlap, encrypted NVS, low voltage and repeated reset cycles. Separate instrumentation builds from production timing measurements.

## 12. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 NVS page/storage/page-manager/API, SPI flash implementation/Kconfig and official storage/flash documentation only.
- No proprietary firmware, encryption keys, eFuse secret material, credentials or private device data copied.
- No NVS partition, encryption, erase verification, flash-yield, write-chunk or cache setting changed.
- No THERMION write-amplification, data-retention, brownout recovery or timing result claimed.
- Actual product partition table, mutable-state schema, supply transient and physical power-cut validation remain open.
- Factory calibration/safety defaults must not be stored only in a writable NVS partition; output safety remains independent of persistence and software recovery.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_page.cpp
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_storage.cpp
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_pagemanager.cpp
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_partition.cpp
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_handle_simple.cpp
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_api.cpp
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/Kconfig
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/Kconfig
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/spi_flash/flash_ops.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/storage/nvs_flash.rst
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/spi_flash/index.rst

## 14. Conclusion
NVS v6.1.1 is an append-only, CRC-checked, power-loss-recovering small-value store. Single-key primitive replacement is ordered new-before-old; multi-page blobs use alternating generations and an index-last commit; page reclamation uses a recoverable FREEING/copy/erase state. `nvs_commit()` is currently a no-op, so multiple set calls are not a transaction. The most important product design decision is to make multi-field state self-consistent with a versioned single record or dual-slot generation, keep factory safety defaults read-only, and schedule NVS/flash maintenance outside control deadlines while respecting C3's single-core cache-off behavior.