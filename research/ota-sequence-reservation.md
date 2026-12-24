# Stage 124 — OTA status sequence: 64-ID persistent high-water reservation

Agent 00 / 2026-12-24. Firmware snapshot: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image 04.00.00.02. Stage 122 already bound `ota_status_seq` to an exact 8-byte NVS BLOB written through the common `nvs_set_blob` helper. This stage resolves the allocator's state machine at 0x4200ff08. [Structured evidence](ota-sequence-reservation-evidence.json).

## 1. Two 64-bit mirrors, two different jobs

The function keeps two 64-bit values in static RAM:
- Persisted high-water mirror: low word at global offset -560, high word at -556.
- Volatile next-ID cursor: low word at -552, high word at -548.

The OTA loader obtains the 8-byte `ota_status_seq` BLOB and initializes both pairs from the same stored value. Stage 123 documented the missing-key case: local default is {low=1, high=0}, and NVS_NOT_FOUND is accepted only when the loader's scan-derived in-flight-state condition permits it.

The persisted value is an exclusive boundary, not the next identifier to hand out. The volatile pair is the next identifier to return.

## 2. Allocation algorithm

The allocator compares the two 64-bit unsigned values high word first and then low word:
1. If volatile cursor < persisted boundary, the current reservation window still has an unused ID. It branches directly to the RAM-only path; no NVS write is made.
2. If cursor has reached or passed the persisted boundary, it reserves the next block: candidate = cursor + 64.
3. Addition is performed as low-word +64, carry detection with `sltu`, then high-word + carry.
4. The candidate's high word must remain below `0x00200000`. This makes the exclusive value-space ceiling `2^53`; the allocator returns failure at or beyond that boundary.
5. It serializes the candidate 64-bit boundary into the 8-byte `ota_status_seq` BLOB and calls the Stage122-resolved common NVS writer.
6. Only after the writer reports success does it publish the new persisted mirror, increment the volatile cursor by one, and return the pre-increment ID through the output pointer.
7. If persistence fails or the high-word ceiling is reached, the function returns 0 and does not hand out an identifier through the success path.

This is a persistent high-water reservation algorithm. It does not persist every ID individually.

## 3. Flash traffic and reset semantics

In the steady state, the allocator issues one logical NVS BLOB update for each 64 identifiers allocated. Relative to a hypothetical design that writes the sequence value for every ID, this is 1/64 as many `nvs_set_blob` calls, or 98.4375% fewer logical set calls. It is not a measured reduction in physical flash programs, erase cycles, energy, or latency; NVS page packing and lower-level flash amplification are separate.

On reboot, the persisted exclusive boundary is loaded into the volatile cursor. Any reserved but unused identifiers from the previous window are skipped. This avoids intentional identifier reuse at the cost of gaps:
- a reset after the boundary write succeeded but before the first ID was returned can skip up to all 64 reserved identifiers;
- after k identifiers in the window have been returned, at most 64-k unused identifiers remain to be skipped.

The write-before-return order is the critical invariant. A caller cannot receive the first ID from a new block before the block's exclusive boundary has been accepted by the NVS writer. This is code-derived ordering, not a physical brownout guarantee. A flash failure during programming, false-success behavior, or dirty SDK divergence requires separate validation.

## 4. Higher-level use sites

Three direct call sites in the OTA control/coordinator region call 0x4200ff08:
- 0x420123e2
- 0x42012422
- 0x42012574

All three inspect the allocator's success/failure return. At the third site, a successful returned identifier is passed to another helper at 0x420471c6. The precise business meaning of each use (operation ID, update attempt ID, status event ID, or another role) is not assigned yet; that requires continuing the data-flow into those consumers. The shared persistence key's name is `ota_status_seq`, but the key name alone is not enough to label its consumers.

## 5. Verification

[Stage 124 CI run 51599270920](https://github.com/decopa-eng/THERMION/actions/runs/51599270920), job 159483694702, checker commit 3ffaf3f8813fab49340283d7be67792210fc9cc2, succeeded:
- 4/4 persisted/current 64-bit mirror initialization stores;
- 3/3 unsigned high/low comparisons and RAM-only fallback branches;
- 5/5 +64 reservation arithmetic, carry propagation and high-word ceiling;
- 7/7 NVS write, high-water publication, per-ID increment and output stores;
- 3/3 direct OTA coordinator call sites.

The checker pins the exact public firmware binary SHA and decodes its RISC-V control flow on a free host runner. It does not execute the firmware or simulate power loss. ESP-IDF 5.3.3-dirty equivalence to signed upstream 5.3.3 is not proven. No flash hardware test, HIL, OTA installation, deployment or physical P0 closure. Independent Clean-Room Firmware remains mandatory.

**Stage 125 serialization closure:** the allocator's 64-bit output is converted by ESP32-C3 ROM `__floatundidf` and inserted as JSON numeric property `sequence` in the `ota_device_status` event. The exclusive 2^53 high-water bound is therefore also a JSON integer-exactness bound. See [Stage 125](ota-sequence-event-trace.md).
