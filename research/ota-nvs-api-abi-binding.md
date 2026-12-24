# Stage 122 — OTA journal NVS API binding, legacy-key cleanup, and lock lifetimes

Agent 00 / 2026-12-24. Firmware snapshot: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image Firmware/04.00.00.02/panda_breath_04.00.00.02.bin. Reported SDK: ESP-IDF 5.3.3-dirty. API baseline: signed upstream ESP-IDF v5.3.3, commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. [Structured address/call evidence](ota-nvs-api-abi-binding-evidence.json).

## 1. API identity is now strongly resolved

The common write helper at 0x4200a1f4 has a direct JAL destination chain and argument layout matching nvs_open → nvs_set_blob → nvs_commit → nvs_close:
- 0x4200a226 → 0x4204bdfa: default-partition open shim.
- 0x4204bdfa forwards to the open-from-partition body 0x4204bd4e, adding the literal default partition label "nvs" (0x3c0f4030).
- Namespace is "app_nvs" (0x3c0f402c); open mode is 1 / NVS_READWRITE.
- 0x4200a24e → 0x4204bfa4 dispatches NVSHandle vtable byte offset +12, matching set_blob.
- 0x4200a258 → 0x4204bf72 dispatches vtable byte offset +40, matching commit.
- 0x4200a260 → 0x4204c118 closes the handle.
- The commit call is conditionally skipped if set_blob returns nonzero; the handle close and outer guard release are still reached. The wrapper returns the set/commit status retained in its saved register.

The virtual method ordering in ESP-IDF v5.3.3 NVSHandle declaration corroborates offsets +12 for set_blob and +40 for commit. The binary's call shape and the source declaration are a much stronger identity discriminator than the former helper-name resemblance.

## 2. Exact OTA payload lengths are bound to the API arguments

The journal caller at 0x4200fed8 prepares a2 as 4096 - 1808 = 2288 before entering the common writer; the common writer passes this as the length argument to the set_blob virtual method. The status sequence caller at 0x4200ff60 sets a2 to 8 before the same helper. Therefore:
- ota_journal_v2 is written as an exact 2,288-byte NVS BLOB;
- ota_status_seq is written as an exact 8-byte NVS BLOB.

This closes the previous caveat that 2,288 was only a buffer-size assumption. The NVS page-placement/fragmentation model remains conditional on actual partition state and free-tail geometry, not on whether the payload reaches set_blob.

## 3. Read path and BLOB type bridge

The common read helper at 0x4200fe34 opens app_nvs read-only (mode 0) on the default nvs partition. It calls 0x4204c0ee, which injects immediate 65 (0x41) as the ItemType::BLOB discriminator and tail-calls 0x4204bc82. The latter dispatches NVSHandle vtable offsets +24 (get_item_size) and +52 (get_typed_item), matching upstream nvs_get_blob → nvs_get_str_or_blob behavior. Both ota_journal_v2 (0x42011b6e) and ota_status_seq (0x42011c20) use this same read helper.

## 4. Correction: legacy ota_journal is erased, not loaded

Prior Stage 118 wording described the old ota_journal key as a legacy lookup/read preceding the v2 read. That interpretation was wrong. The wrapper at 0x4204be0c dispatches NVSHandle vtable byte offset +32, which is erase_item, and matches nvs_erase_key in the upstream implementation.

Observed load order:
1. Open app_nvs read/write at 0x42011b36.
2. Call erase-key wrapper for ota_journal at 0x42011b46.
3. If erase returns ESP_OK, call commit at 0x42011b4e. If erase returns nonzero, skip commit.
4. Close handle at 0x42011b54 in either case.
5. Continue to read ota_journal_v2 at 0x42011b6e.

Thus this is best-effort removal of an old key before loading the new v2 key. No old ota_journal payload is read or migrated by this observed path. Do not confuse this application key cleanup with NVS's internal legacy BLOB-to-BLOB_INDEX format fallback documented in Stage 120; those are separate compatibility mechanisms.

In public upstream v5.3.3, NVS set/erase operations are write-through and nvs_commit is a no-op (with handle validation). The firmware still calls commit on successful erase, but the exact vendor 5.3.3-dirty implementation may differ.

## 5. Two lock layers; do not conflate them

The generic application writer enters 0x420e7094 before opening NVS and calls 0x420e6d02 after handle close (or after open failure). It therefore encloses the whole open → write → conditional commit → close transaction. The corresponding RTOS/application guard primitive and object identity remain unresolved. The read helper has no matching outer-guard call at its entry/exit.

Separately, NVS API bodies invoke wrappers 0x4204d8a0 and 0x4204d8b0 around NVS operations. Both reference the same global at 0x3fc9e0cc. ESP-IDF v5.3.3 nvs_platform.cpp defines Lock::Lock() as _lock_acquire(&mSemaphore) and Lock::~Lock() as _lock_release(&mSemaphore). This is a strong source/binary correlation for NVS's own process-wide API lock. The underlying newlib _lock implementation symbol itself is not recovered. Do not treat the application operation guard and the NVS internal Lock as the same mutex.

## 6. CI and acceptance boundary

[Stage 122 CI run 51592081577](https://github.com/decopa-eng/THERMION/actions/runs/51592081577), job 159459664069, checker commit 4e50ff41a6969ae0d88765bb58db3973190e9aee, succeeded:
- 12/12 firmware API call destinations, modes and helper callsites;
- 5/5 namespace, partition and OTA key-address bindings;
- 8/8 NVS virtual ABI checks;
- 25/25 direct JAL references to the common writer;
- exact 2,288-byte and 8-byte payload-length checks;
- upstream v5.3.3 C API and virtual method ordering corroboration.

This is static binary/source correlation and host CI, not target execution. Exact equivalence to the vendor's 5.3.3-dirty tree is not proven. No device flash, physical power-cut, OTA installation, product acceptance or P0 closure. Independent Clean-Room Firmware remains mandatory.

**Stage 124 sequence semantics:** the previously bound 8-byte `ota_status_seq` BLOB is an exclusive high-water value for a two-mirror 64-bit allocator. The firmware writes the next boundary as current+64 before returning IDs, then uses RAM-only +1 increments until the boundary is consumed. See [Stage 124](ota-sequence-reservation.md). This is logical NVS call frequency, not physical flash wear measurement.
