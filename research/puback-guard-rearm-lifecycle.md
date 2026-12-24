# Stage 136 — Two-byte PUBACK admission and sequence-reservation inhibit lifecycle

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. Two distinct state bytes

The prior stages established:
- `0x3fc9de2e` (`global base -466`) is tested as the `previous_result_puback` admission flag.
- `0x4200ff08` is the 64-ID `ota_status_seq` high-water reservation allocator.
- On allocator failure/2^53 ceiling, the allocator clears `0x3fc9de2e`, sets a separate byte at `0x3fc9de20` (`global base -480`) to 1 and returns 0.

This stage resolves the second byte's full observed access set: there are exactly two stores and one load in the selected image's executable segments:
- `0x4200ff78`: set `0x3fc9de20 = 1` on allocator failure.
- `0x4200ff90`: clear `0x3fc9de20 = 0` after the allocator's NVS write reports success and before the persisted/current mirrors are updated and the ID is returned.
- `0x42012118`: load `0x3fc9de20` in the OTA control loop.

No second setter or additional clear site for this exact byte was found in the decoded executable segments.

## 2. Re-arm gate for previous_result_puback

The OTA control flow around `0x42012080–0x4201213a` conditionally sets the PUBACK guard:
1. `0x420120c8` reads `0x3fc9de2e`; if nonzero, `0x420120d0` branches to `0x4201213a`, skipping this re-arm path.
2. If the PUBACK guard is zero, the path checks other global state bytes at `0x3fc9de22` (`-478`) and `0x3fc9de38` (`-456`), and runs the adjacent time/eligibility checks.
3. At `0x42012118`, it reads the sequence-reservation inhibit byte `0x3fc9de20`.
4. If that byte is nonzero, `0x4201211c` branches to `0x420123e0`, bypassing the set operation.
5. Only when the inhibit byte is zero does the path execute `0x42012124–0x4201212e`: set `0x3fc9de2e = 1` and set a separate global-pointer-relative byte at `-1632` to 1.

Thus a failed sequence reservation does more than clear the prior-result PUBACK guard: it latches the separate inhibit byte, and the observed re-arm path will not set the PUBACK guard again while that inhibit remains nonzero. A subsequent successful sequence reservation clears the inhibit byte, allowing the re-arm conditions to be evaluated again.

## 3. Combined state transition table

| Trigger / condition | `previous_result_puback` (`de2e`) | Sequence inhibit (`de20`) | Allocator result |
|---|---:|---:|---:|
| High-water ceiling or NVS write failure | cleared to 0 | set to 1 | 0 |
| Successful NVS high-water write | unchanged by allocator | cleared to 0 | 1 |
| OTA re-arm path: existing guard nonzero | stays nonzero | unchanged | not reached |
| OTA re-arm path: guard zero, inhibit nonzero | stays zero | remains 1 | not reached |
| OTA re-arm path: guard zero, inhibit zero, other checks permit | set to 1 | remains 0 | not called here |

This table describes the observed software writes/branches; it is not a complete product state machine. The meaning of the second marker is inferred from its only observed writer, reader and gating effect; it has no recovered string label.

## 4. Reconciliation with MQTT PUBLISHED evidence

Stage 134 proves a separate message-correlated completion path: the OTA worker's publish return ID is stored, the same client's `MQTT_EVENT_PUBLISHED` callback compares event `msg_id` against it, and the equality branch copies a context token from `0x3fc9dd80` to `0x3fc9dd7c`.

Neither `0x3fc9dd7c` nor `0x3fc9dd80` is either state byte in this stage. The PUBLISHED match does not directly write `de2e` or `de20`. Stage 136 therefore establishes the admission/re-arm interaction, not a callback-to-flag-clear edge.

The literal `ota_result_pending` at `0x3c0f4e10` is referenced by an adjacent OTA-manager error branch (`0x42011a44–0x42011a4c`). This corroborates that the manager has a distinct named pending-result path, but it does not by itself assign the two state bytes a higher-level business meaning.

## 5. Limits and independent acceptance

The exact caller that supplies the boolean to the separate writer at `0x42011afe` remains unresolved. The control-flow reason for re-arming the PUBACK guard after the inhibit byte clears is not fully assigned. No live PUBACK, broker acceptance, server-side acknowledgement, power-loss durability, physical safety closure or resource saving is claimed.

The verifier pins the firmware SHA and checks all references to `0x3fc9de20` in the executable image plus the state-transition cut-points. Independent Clean-Room Firmware remains mandatory; no vendor code is reused.
