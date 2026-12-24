# Stage 135 — PUBACK admission flag is cleared by OTA sequence-reservation failure fallback

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. The previous-result flag reaches the sequence allocator

The OTA coordinator reads the byte at `0x3fc9de2e`:
- `0x42012568`: `lbu x15, -466(x19)`.
- `0x42012570`: compressed `c.beqz x15, 0x42012588`; zero skips the guarded path.
- When nonzero, control reaches the allocator call at `0x42012574`.
- `0x42012574`: direct call to `0x4200ff08`, the Stage 124 64-ID `ota_status_seq` high-water allocator.
- `0x42012578`: compressed `c.beqz a0, 0x42012588`; the caller branches on the allocator's success result.

Stage 124 and Stage 125 independently identify this as the third of three OTA coordinator allocation sites. The 64-bit ID output is supplied through the caller's local output pair and joins the common OTA status-report construction path. The business meaning of every downstream status call remains bounded by its own evidence.

## 2. Exact clear condition inside the allocator

The Stage 124 allocator has two failure-to-reserve routes that converge on `0x4200ff66`:
1. **High-water ceiling:** `0x4200ff48` loads candidate high word ceiling `0x00200000`; unsigned comparison at `0x4200ff50` branches to `0x4200ff66` when the candidate reaches/exceeds the exclusive `2^53` representability ceiling.
2. **NVS write failure:** the 8-byte `ota_status_seq` BLOB writer is called at `0x4200ff60`; if its result is nonzero, the `c.beqz` at `0x4200ff64` is not taken, so execution falls through to `0x4200ff66`.

At the common failure label:
- `0x4200ff6e`: `sb x0, -466(x15)` clears `0x3fc9de2e`, the byte whose nonzero state selects the `previous_result_puback` guard.
- `0x4200ff78`: stores 1 to a separate byte at `0x3fc9de20` (`-480` from the same global base), a distinct failure/status marker.
- `0x4200ff7c`: returns 0.

By contrast, on successful NVS write, branch `0x4200ff64 → 0x4200ff8c` updates the persisted high-water mirror at `0x4200ff94/0x4200ff98`, advances the volatile cursor, writes the allocated ID to the output pointer, and returns 1 at `0x4200ffa4`. That success path does **not** execute the `0x3fc9de2e` clear.

The ceiling branch and NVS-failure fallback are both independently represented in the existing Stage 124 verifier. This stage adds the direct previous-PUBACK-guard caller edge and checks the byte clear at the common allocator-failure label.

## 3. Reconciliation with the PUBLISHED message-ID path

Stage 134 proved that the OTA worker and second MQTT callback share client slot `0x3fc962e0`; the worker stores the publish return message ID at global-pointer offset `-1640`, and the `MQTT_EVENT_PUBLISHED` callback compares the event's `msg_id` with that same pending ID. On a match, it copies a staged context word from `0x3fc9dd80` to `0x3fc9dd7c`.

This stage shows a separate, precise condition for clearing `0x3fc9de2e`: the OTA sequence allocator's inability to reserve/persist a new ID. The PUBLISHED callback's equality path does not directly clear that byte. The nearby `0x3fc9dd7c` completion token is consumed by a separate record-pointer comparison helper at `0x4200c96c`; it is not the PUBACK admission flag.

**Do not collapse these states:** pending publish message ID (`gp-1640`), callback completion token (`0x3fc9dd7c`), staged context (`0x3fc9dd80`), and `previous_result_puback` byte (`0x3fc9de2e`) are distinct fields with distinct observed access paths.

## 4. Bounded interpretation

Confirmed statically:
- the nonzero previous-result PUBACK guard leads to the OTA sequence allocator;
- allocator failure/representability-ceiling handling clears that guard and sets a separate status byte;
- allocator success persists the next exclusive high-water boundary and returns an ID without clearing the guard;
- PUBLISHED message-ID equality updates a different context/completion field and is not the direct writer of the guard.

Not confirmed:
- why this particular coordinator invokes the sequence allocator when the guard is set;
- whether a separate later state consumer interprets the PUBLISHED completion token and then clears the guard through a different setter;
- what exact semantic status the separate `0x3fc9de20` marker represents;
- broker acceptance, actual PUBACK arrival, or server-side application acknowledgement.

No firmware implementation, device execution, physical safety acceptance or resource saving is claimed. Independent Clean-Room Firmware remains mandatory.

## 5. Reproducibility

The Stage 135 verifier checks the guard read/branch, call to the pinned Stage 124 allocator, caller return branch, high-word ceiling branch, NVS-write success branch, failure-path clear, separate status-byte set, and success-path mirror/output/return cut-points. It uses the immutable firmware SHA and a free standard Linux GitHub runner.
