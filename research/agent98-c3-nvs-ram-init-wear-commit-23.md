# Agent 98 — ESP32-C3 NVS RAM, Initialization, Append-Only Wear and Erase-Recovery Audit 23
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Status: source contracts verified; THERMION partition size, key population, write frequency, encryption settings and runtime heap/latency remain unverified.

## 1. Executive findings
1. Official NVS documentation estimates approximately 22 KB RAM per 1 MB NVS partition and 5.5 KB per 1,000 keys in use. This is a material internal-RAM cost on C3-class devices. Partition size and populated key count both matter; do not size NVS independently of RAM.
2. NVS initialization is typically about 0.5 seconds per 1,000 existing keys. It grows with partition population and value-update history. A production-used device can therefore boot materially slower than a factory-empty image.
3. NVS is an append-only log: updates append a new value and mark the previous value erased. Physical sector erase is deferred. The official guide says the page/entry design reduces erase frequency relative to writes by a factor of 126 for data types fitting one entry; this is not a universal endurance multiplier for large blobs or every update pattern.
4. In the pinned v6.1.1 source, nvs_commit() explicitly says it is a no-op for now, reserved for a future intermediate cache. nvs_set_* routes directly to storage setters. Repeated nvs_commit calls therefore do not batch writes or create a transactional persistence boundary in this implementation.
5. Page-full handling can request a new page, move still-valid entries and erase a physical sector. A small logical key update can therefore experience a long-tail flash operation when page reclamation is needed.
6. Large strings/blobs are a poor NVS fit. The guide recommends NVS for many small values and a filesystem over wear levelling for large blobs/strings. Blob writes can span pages and store a final index entry.
7. NVS cache/hash structures consume heap. Documentation warns that a large partition or key population can exhaust internal RAM. NVS cache allocation in PSRAM is not a C3 optimization unless the actual module has supported external PSRAM; even on supported targets the guide estimates integer NVS operations become about 2.5x slower.
8. Erase verification defaults off. If enabled, NVS reads back erased pages and retries on failure; attempt count defaults to 2 (range 1–10). This adds latency but may detect incomplete erases under unstable power.
9. Writable-partition initialization may perform recovery. Espressif warns repeated unstable power can cause unintended loss of factory defaults if vital data shares the writable NVS partition. Keep immutable factory/safety defaults in a separate read-only partition.
10. High-rate telemetry, counters and sample history should not be written to NVS one sample at a time. Keep latest telemetry in RAM; persist bounded checkpoints, explicit configuration changes and meaningful fault/state transitions only.
11. Do not use nvs_commit as a presumed transaction. For related settings, use a versioned record or two-slot application-level protocol, validate the new record, and retain a previous known-good state until the new state is accepted.
12. NVS encryption differs from the hardware flash-encryption partition flag. Kconfig describes XTS-AES protection of NVS data except page headers, with keys in an encrypted partition or derived from an eFuse HMAC key.

## 2. RAM footprint and boot-time cost
Official guide: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/storage/nvs_flash.rst
Documented approximate figures:
- 1 MB NVS partition: 22 KB RAM.
- 1,000 keys in use: 5.5 KB RAM.
- Initialization: typically 0.5 seconds per 1,000 existing keys.
The guide says footprint depends on both partition size and number of keys. These are approximate sizing estimates, not an exact additive equation or THERMION measurement.
Inventory partition bytes, namespace/key population, update history, blob sizes, initialization duration, free internal heap and largest free block after init. Test a full-history production image, not only an empty factory partition.

## 3. Append-only log and wear behavior
New values append to free entries; old values are marked erased; physical erase is deferred until page management reclaims space. When a page fills, the storage layer requests a new page. Valid entries can be moved before the old sector is erased.
The official factor-of-126 erase-frequency reduction applies to types fitting one entry and must not be generalized to arbitrary blobs or flash endurance. Large blobs may be split into data chunks over pages and a final index entry.
Measure update latency p50/p95/p99/max, especially page-full/GC events. Avoid large frequently changing blobs in NVS.

## 4. nvs_set and nvs_commit semantics
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_api.cpp
The current public nvs_commit implementation contains the comment: no-op for now, to be used when intermediate cache is added. nvs_set_* resolves the handle and invokes set_item, set_string or set_blob directly.
Consequences:
- Do not add commit calls expecting batching or delayed persistence.
- Do not treat multiple independent set calls as one atomic transaction.
- For related settings, store one versioned record or use a two-slot commit protocol at application level.
- Verify selected data type and power-failure semantics before storing safety limits or calibration.

## 5. Initialization, boot time and watchdog
Initialization is proportional to existing keys and typically about 0.5 seconds per 1,000 keys. It grows with partition population/update history.
Test factory-empty and worst-case production-history images. Measure nvs_flash_init duration, boot watchdog behavior, ESP_ERR_NVS_NO_FREE_PAGES, version mismatch and recovery. Do not extend watchdog timeout before understanding the real partition state.

## 6. Erase verification and unstable power
Official docs describe undetected erase failures under weak/unstable power, which can leave inconsistent page layout and eventually cause ESP_ERR_NVS_NO_FREE_PAGES.
CONFIG_NVS_FLASH_VERIFY_ERASE defaults off. CONFIG_NVS_FLASH_ERASE_ATTEMPTS defaults to 2 when verification is enabled (range 1–10). Verification reads back erased data and retries if it is not all 0xFF.
This improves erase correctness detection but adds read/erase time and possible repeat flash blackout. Qualify with the actual flash chip, supply droop and power-loss profile. Keep vital factory calibration/safety limits in a separate read-only partition; writable NVS recovery must not be allowed to erase the only copy.

## 7. Encryption and PSRAM cache
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/Kconfig
CONFIG_NVS_ENCRYPTION defaults enabled when secure flash encryption is enabled. It uses XTS-AES for NVS data except page headers. Key material must be stored in an encrypted partition or derived from an eFuse HMAC key. Do not conflate NVS encryption with the partition encrypted flag.
CONFIG_NVS_ALLOCATE_CACHE_IN_SPIRAM defaults off and requires supported SPIRAM allocator configuration. It moves page cache/key-hash allocations toward external PSRAM, but documentation warns integer operations may become about 2.5x slower. Do not count this as an available C3 optimization without verified external PSRAM.

## 8. THERMION storage policy candidates
| Data class | Storage posture | Update policy |
|---|---|---|
| Factory calibration / safety limits | Separate read-only or protected partition | Provision once; no routine rewrite |
| User configuration | Small typed NVS values or versioned record | Persist only on explicit change; validate readback |
| Telemetry/sample stream | RAM ring buffer or external time-series store | Never write each sample to NVS |
| Latest noncritical status | RAM cache + coalesced checkpoint | Persist on transition or bounded interval |
| Fault/trip/reset reason | Small durable record | Persist once per transition; suppress duplicates |
| Large logs/history/blobs | Filesystem over wear levelling or dedicated storage | Append/batch with bounded retention |
| OTA metadata | ESP-IDF OTA/rollback path | Preserve SDK sequencing |
Recommended flow: maintain a RAM shadow; validate candidate config before activation; persist a versioned record on explicit changes; read back/validate; keep previous known-good state; coalesce replaceable status updates; surface write errors as degraded state. Hardware cutoff remains independent of NVS.

## 9. Ranked experiments
| ID | Experiment | Acceptance |
|---|---|---|
| NVS-RAM-01 | Compare partition bytes/key count | Internal free heap and largest-fit preserve declared margin |
| NVS-BOOT-02 | Factory-empty vs full-history init | Boot and watchdog within limits |
| NVS-WEAR-03 | Existing writes vs coalesced transitions | Fewer writes without loss of required durability |
| NVS-GC-04 | Force near-full pages/blob updates | p99/max bounded; no corruption |
| NVS-POWER-05 | Cut power during set, page move, erase, recovery | Known-good state recovered; defaults preserved |
| NVS-VERIFY-06 | Erase verification off/on | Failed erase detected; extra blackout measured |
| NVS-ENCRYPT-07 | Verify XTS key source and provisioning | Correct read/write/recovery |
| NVS-TRANSACTION-08 | Multi-key config vs versioned/two-slot record | Torn update never creates mixed active config |

## 10. Measurement contract
Record IDF/board/flash/sdkconfig hashes; NVS partition sizes; namespaces, key counts, blobs and deleted entries; init duration; internal free heap/largest block; cache/hash memory; set/erase call count, payload and duration; page states/free entries/copy/erase count; power-loss phase/recovery; boot time/watchdog; persistent write rate and flash-datasheet endurance estimate.

## 11. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 NVS API/storage/page source, Kconfig and official docs only.
- No vendor binary, private firmware, credentials or proprietary implementation copied.
- No production NVS partition, encryption, erase-verification or caller behavior changed.
- No THERMION-specific RAM, boot-time or endurance gain claimed.
- Actual key inventory, partition table, write frequency, encryption provisioning and power-fail tests remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/storage/nvs_flash.rst
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/Kconfig
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_api.cpp
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_storage.cpp
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_page.cpp
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_encrypted_partition.cpp

## 13. Conclusion
NVS is a small-value persistent configuration log, not a high-rate telemetry database. Its cache consumes scarce C3 internal RAM, boot time scales with populated history, append-only updates defer physical erase and page reclamation creates latency tails. nvs_commit is currently a no-op, so batching must be explicit at application level. Keep high-rate data volatile, persist meaningful transitions/checkpoints, isolate immutable factory safety data, and qualify power-loss recovery against the actual flash hardware.