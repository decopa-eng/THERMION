# 04.x BLE provisioning transport and lifecycle

Ajan 00, 2026-12-24. Pinned official Panda_Breath 2b9596864c24d57048f6ae2f8554dceb617c3241, image 04.00.00.02, Git blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](ble-provisioning-evidence.json). Actual official BIN reread; no other firmware implementation or proprietary binary/source/disassembly published. SDK submodule resolved from ESP-IDF v5.3.3 to [esp-nimble fc098022e7965ddbabb33cfdf38f1f9235b71538](https://github.com/espressif/esp-nimble/tree/fc098022e7965ddbabb33cfdf38f1f9235b71538); checked GATT, UUID, GAP and ATT headers at that exact commit. Local API names not symbol recovery from ELF.

## THM-BLE-001 — GATT layout directly decoded

Primary service table at 0x3c100ed8, type=1, UUID16 FFF0, characteristic pointer 0x3fc90740, all-zero service terminator. Two 28-byte characteristic entries and all-zero terminator at 0x3fc90778. UUID type=16 for each. Flags follow pinned [GATT header](https://github.com/espressif/esp-nimble/blob/fc098022e7965ddbabb33cfdf38f1f9235b71538/nimble/host/include/host/ble_gatt.h).

| UUID | Flags | Observed permissions | Callback |
|---|---|---|---|
| FFF1 | 0x0210 | NOTIFY, READ_ENC | 0x42022db6 |
| FFF2 | 0x100c | WRITE_NO_RSP, WRITE, WRITE_ENC | 0x42022c9c |

Both min_key_size fields are zero; this is not a measurement of negotiated key size. FFF1 lacks plain READ flag, so READ_ENC cannot alone establish read accessibility or encryption of every notification. FFF2 declares encrypted write permission; no assertion of MITM protection or runtime security configuration. Registration candidate at 0x42022df2 passes service table to count/add candidates at 0x42022e24/34 with result check. The SDK submodule also confirms UUID type 16 and ATT error enums.

## THM-BLE-002 — bounded inbound and outbound handling

FFF2 access callback reserves 544 stack bytes, checks access op WRITE_CHR (1), attribute and connection handles, a state byte and non-null dispatch pointer. The packet length is read as a halfword and compared using unsigned (length-1) <=511, corresponding to 1..512 bytes. Calls flatten candidate with 512 capacity and output length pointer; checks success and equality with original length before indirect callback dispatch. Error 13 maps to INVALID_ATTR_VALUE_LEN, 14 to UNLIKELY, 15 to INSUFFICIENT_ENC; the observed connection mismatch error is not proof that encryption itself is tested at that branch. See anchors in JSON.

Outbound candidate 0x42023006 accepts length 1..256, checks connection handle and readiness. Selected paths copy data into 0x3fc99c90, store length and mark pending. A helper calls an MTU getter candidate and returns MTU minus three if MTU>3, otherwise zero. Notify helper compares requested length with that capacity, constructs mbuf candidate and calls notify candidate. Pending helper retries when ready and clears pending on success. This establishes a bounded pending-buffer path, not a guarantee of delivery, retransmission, multi-message queueing, application-layer framing, or exhaustive fragmentation behavior. ATT write bounds are local callback bounds, not guaranteed negotiated maximum message size.

## THM-BLE-003 — GAP lifecycle, event dispatch and readiness

Advertising candidate at 0x42022a7c receives callback pointer 0x42022a98. The dispatcher compares the following seven event constants, resolved against pinned [GAP header](https://github.com/espressif/esp-nimble/blob/fc098022e7965ddbabb33cfdf38f1f9235b71538/nimble/host/include/host/ble_gap.h): CONNECT 0, DISCONNECT 1, ADV_COMPLETE 9, ENC_CHANGE 10, NOTIFY_TX 13, SUBSCRIBE 14, MTU 15. Selected connection-success branch saves a connection handle and clears state bytes. Disconnect path sets handle to 0xffff, clears selected state/length/pending fields and returns toward advertising candidate; ADV_COMPLETE path also returns toward that helper. ENC_CHANGE path inspects event status and connection info; updates a state byte and selected failure path calls termination candidate. SUBSCRIBE path verifies connection and characteristic handle, updates separate bit/byte state; readiness predicate requires active connection and two nonzero state fields, corroborated by these handlers. MTU path conditionally triggers pending-send helper. These are bounded local control paths; no live pairing, proof of radio stop, guaranteed reconnection, bond storage or session security.

## THM-BLE-004 — host/provisioning separation and integration limits

Two task-name and task-creation call sequences were observed: nimble_host at 0x42022658 (stack argument 4096, priority 5) and provisioning at 0x4200a18e (stack argument 3072, priority 4). Prior task creation ABI evidence supports byte stack arguments; not measured usage. Application-side command-name references include cmd, get_sn, set_host, set_wifi, hmac and timestamp. Their existence and local comparisons indicate provisioning-related processing, not a proof of the full indirect GATT-to-application command chain or authentication correctness. No secret values, registration request reconstruction, credential extraction or external service interaction performed. No need to emulate proprietary cloud authentication in independent THERMION; local owner-authorized provisioning is a proposed independent design option, not a policy change. The relationship between BLE sessions, radio lifetime, Wi-Fi transition and thermal control still needs evidence.

## Independent validation targets

Use synthetic host fixtures for zero/oversize lengths, malformed data, partial writes, queue occupancy, disconnect during pending notification, changed MTU, invalid handle and stale session. Require platform-supported authenticated owner setup and explicit permission boundaries. Measure coexistence with Wi-Fi and deterministic thermal safety on an isolated safe bench. Do not assume BLE availability means it is needed or can safely be disabled before provisioning completes. No physical device interaction, build, flash, runtime or P0 closure. GNU C++23 and ESP-IDF 6.1.1 unchanged.
