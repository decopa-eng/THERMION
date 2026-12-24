# Stage 123 — OTA journal schema, ESP32-C3 ROM fingerprint, and recovery control flow

Agent 00 / 2026-12-24. Firmware snapshot: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241. Manifest reports ESP-IDF 5.3.3-dirty and entry point 0x403802d8. Source baseline: signed upstream ESP-IDF v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. [Structured evidence](ota-journal-schema-integrity-evidence.json).

## 1. SoC identification: ESP32-C3

Two independent ROM call targets match the pinned ESP32-C3 ROM linker maps:
- 0x40000354 is the ESP32-C3 ROM `memset` entry. Firmware calls it with the signature-shaped tuple (destination, 0, 2,288) on the missing-key and recovery-reset paths.
- 0x40000628 is ESP32-C3 ROM `crc32_le`. Firmware calls it with (seed=0, data=journal buffer, length=2,280) on the validated journal path.

The ESP-IDF v5.3.3 ESP32-C3 ROM linker files define these exact addresses, and the ESP32-C3 CRC header declares `uint32_t crc32_le(uint32_t crc, uint8_t const *buf, uint32_t len)`. The matching function addresses, call signatures, and the firmware's 0x4038 IRAM mapping make ESP32-C3 a high-confidence identification. This is a static ROM-map fingerprint, not chip-ID readout from a physical board.

## 2. Journal binary layout

The application reads `ota_journal_v2` as an exact 2,288-byte NVS BLOB. Static control flow establishes:
- 32-bit magic at offset 0: `0x4f544131` (integer literal; do not infer byte-string spelling).
- 32-bit format version at offset 4: `2`.
- Four fixed records, stride 568 bytes: offsets 0, 568, 1,136 and 1,704.
- Each slot's state byte is read at offset +564; progress byte at +565.
- Four slots occupy 2,272 bytes. The parser's CRC coverage is 2,280 bytes, so the next 8 bytes are integrity-covered but their semantics were not identified.
- Expected CRC32 is read at journal offset 2,280. The ROM CRC routine computes CRC32-LE with seed zero over bytes [0, 2280); the computed result is compared with the stored value.
- Four trailing bytes at offsets 2,284–2,287 remain unexplained by this pass.

This gives a binary-grounded schema skeleton, not a complete C struct declaration. Conditional field-clearing ranges inside a slot are observed at +8/129 bytes, +137/12 bytes, +149/64 bytes, and +229/256 bytes. Their field names/purpose are not recovered.

## 3. Read, missing-key, corruption and CRC paths are distinct

The loader calls the previously resolved NVS reader for `ota_journal_v2` with a requested capacity of 2,288 bytes. The reader enforces the length; a stored-length mismatch returns an error to the caller.

- NVS NOT_FOUND (0x1102): zero-fill the complete 2,288-byte destination and proceed to slot scanning. This is the fresh/no-key path.
- Other nonzero read error: zero-fill the destination, clear a validation flag, then continue into slot scanning.
- Read success: require magic 0x4f544131 and version 2; mismatch zero-fills and clears the validation flag.
- Header success: compute CRC32-LE over the first 2,280 bytes and compare against the word at offset 2,280; mismatch takes the same zero/reset path.

Thus a missing key is not handled identically to a malformed or unreadable record. The distinction is present in branch ordering and the write to a separate validation flag. The flag's semantic name is not yet established.

## 4. Per-slot admission checks

Each of the four slots is scanned in 568-byte steps:
- State byte at +564 equal to zero skips that slot.
- Nonzero state values are admitted through an upper-bound check of 7; larger values take the invalid-slot path.
- Progress byte at +565 is checked against 100; values greater than 100 take the invalid-slot path.
- States 1–5 increment a per-journal counter. States 6–7 take the alternate path and do not increment it.
- The counter is compared against 1 and changes the subsequent validation-flag path when it exceeds 1. This is consistent with limiting a class of in-flight states, but the counter's semantic name and exact product-level invariant remain unresolved.

The sequence key `ota_status_seq` is independently read as an 8-byte BLOB. Its local output buffer is initialized to the 64-bit value {low=1, high=0}; a missing key is accepted only when the scan-derived s6 register is zero. The meaning of s6 and the full 64-bit range policy are reserved for Stage 124.

## 5. Independent CI

[Stage 123 CI run 51597394655](https://github.com/decopa-eng/THERMION/actions/runs/51597394655), job 159477418159, checker commit 0228e0265058d684996d4dd59e39ac14efcc8eed, succeeded:
- 3/3 ESP32-C3 ROM function/address fingerprints;
- 5/5 missing-key, read-error and CRC cut points;
- 6/6 magic, version, CRC range and slot-layout assertions;
- 3/3 fixed-slot journal and status-sequence structure checks;
- 8/8 per-slot status, progress and active-state counting checks.

This is static firmware/ROM-map correlation and host CI. It does not execute the OTA loader, reconstruct the exact dirty SDK, inspect a live persisted journal, or test real flash failure/power loss. The final four journal bytes and several per-slot subfields remain unresolved. Independent Clean-Room Firmware remains mandatory.

**Stage 124 sequence extension:** `ota_status_seq` is an 8-byte persisted exclusive high-water boundary. The allocator reserves the next 64 IDs at a time, then increments its RAM cursor for each returned ID. After reboot, the unused portion of the previous block is skipped. The 64-ID block size, carry path, 2^53 exclusive ceiling and three direct OTA caller sites are statically checked; no physical power-cut guarantee. See [Stage 124](ota-sequence-reservation.md).

**Stage 125 cross-layer implication:** the journal-backed `ota_status_seq` block allocator feeds the JSON event `ota_device_status` as numeric `sequence`. The 2^53 ceiling keeps all allowed values exactly representable after uint64-to-double conversion. See [Stage 125](ota-sequence-event-trace.md).
