# Stage 139 — Compound OTA command gate and five-entry journal reconciliation

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. A second OTA command-processing routine consumes the PUBACK state

The routine beginning at `0x4201171c` is a separate OTA command/reconciliation path. It does not set or clear `previous_result_puback` in its decoded body; it reads the byte and uses it as one of several prerequisites.

The exact gate sequence is:

1. Read byte `0x3fc9de34` at `0x4201173e`. A zero value bypasses the main path and reports `ota_unavailable` from the string at `0x3c0f4e7c`.
2. Load the global synchronization/queue handle at `0x3fc9de40` (`0x4201177c`). A null value or an unsuccessful wait/result path reports `ota_busy` using `0x3c0f4364`.
3. Read the helper-state byte `0x3fc9de2c` at `0x420117aa`. Zero branches to the common `ota_unavailable` response at `0x42011a30`.
4. Read `previous_result_puback` at `0x3fc9de2e` at `0x420117ba`. Zero also branches to `ota_unavailable`.
5. Read the `ota_guard` timer handle at `0x3fc9de18` at `0x420117ca`. A null handle also branches to `ota_unavailable`.

Thus this command path requires all three state bytes/handles (the first auxiliary byte at `de34`, helper-state byte at `de2c`, PUBACK flag at `de2e`) and the timer handle at `de18), in addition to the global synchronization object. The meanings of the two auxiliary bytes and synchronization handle are not assigned by name here.

The error routing is explicit: the PUBACK flag is not a decorative status field; when it is zero, this command path returns through the `ota_unavailable` error route rather than processing the journal records.

## 2. Five-entry reconciliation: four active records plus one alternate record

Once the compound gate passes, the function constructs two record-table pointers:
- Four-entry record table base: `0x3fc98a68` (`3fc99000 - 1432`).
- Alternate fifth entry: `0x3fc98828` (`3fc99000 - 2008`).

The loop uses index `x22` from 0 through 4 (`x24=5`). For indices 0–3 it selects the current four-entry table pointer; at index 4 it selects the alternate entry. The first table pointer advances by 568 bytes per iteration. The per-entry state byte is read at offset 556; a zero state skips the entry.

For nonzero-state entries, the routine performs helper checks and compares four 32-bit words from the record against a context object at `context + 0x1000`:
- record offsets 512, 516, 520 and 524;
- context offsets 624, 628, 632 and 636.

These comparisons and state-dependent helper paths discriminate ordinary mismatch/skip cases from conflict/reporting cases. They are not the same record layout used by Stage 138's four-record state scan: this function reads state at offset 556, while the Stage 138 recovery scan reads state at offset 564. The two loops must not be conflated.

### Additional post-reconciliation gates

The command path performs additional independent checks after the five-entry reconciliation loop:

- `0x42011910` reads a word at `0x3fc9de3c`; a null value branches to the next eligibility path at `0x42011972`. The pointed-to object/handle type is not named.
- `0x4201197a` reads byte `0x3fc9de38`; if nonzero, `0x42011982` branches to an `ota_busy` reporting path.
- `0x420119a8` reads byte `0x3fc9de2d`; if nonzero, `0x420119b0` branches to that same `ota_busy` path.
- Only after these gates does the routine continue into the downstream command/time/identity processing path.

These are distinct from the primary PUBACK byte at `0x3fc9de2e`, the helper-state byte at `0x3fc9de2c`, and the `ota_guard` timer handle at `0x3fc9de18`. No semantic labels are inferred for `de3c`, `de38`, or `de2d`.

The post-loop reason path at `0x4201193e–0x4201194a` also passes the exact string address `0x3c0f4e04` (`received`) together with the reconciled record/context to the common report helper. It is a separate result from the `recorded` suffix path above.

## 3. Exact command/result reasons exposed by this path

The code materializes these image strings as reason arguments on distinct return paths:

| Image address | Literal | Observed routing |
|---|---|---|
| `0x3c0f4e7c` | `ota_unavailable` | Auxiliary state, PUBACK flag or timer-handle prerequisite fails |
| `0x3c0f4364` | `ota_busy` | Synchronization/queue handle or wait/result path is unavailable |
| `0x3c0f4e6c` | `wrong_device` | Device/context identity helper returns the failure branch |
| `0x3c0f4dd8` | `command_conflict` | Record validation/field comparison conflict path |
| `0x3c0f4dcc` | `recorded` | The code passes this exact substring address from the `already_recorded` string literal region |
| `0x3c0f4dec` | `task_identity_conflict` | Distinct task/identity comparison path |
| `0x3c0f4e10` | `ota_result_pending` | Separate pending-result branch |
| `0x3c0f4e50` | `invalid_or_expired_command` | Command validity/expiry branch |
| `0x3c0f4e38` | `downgrade_not_allowed` | Version/downgrade branch |
| `0x3c0f4e24` | `ota_history_full` | History-capacity branch |

The presence of a literal alone is not used to infer the business meaning. Each row above is tied to a specific materialization/call path in this routine. The substring `recorded` is deliberately distinguished from the full table string `already_recorded`; the code passes a pointer eight bytes into that literal.

## 4. Read-only relationship to previous_result_puback

The routine's decoded body contains a read of `0x3fc9de2e` at `0x420117ba`, and the zero branch exits to `ota_unavailable`. No direct store to offset `-466` was found within `0x4201171c–0x42011a6e`. This makes the routine a consumer of the PUBACK-related guard, not the writer that clears or sets it.

This is consistent with Stages 134–138:
- Stage 134's PUBLISHED message-ID equality path writes a different completion token (`0x3fc9dd7c`), not this flag.
- Stages 135–138 locate flag clears in the sequence-reservation fallback and OTA-journal/sequence validation paths.
- Stage 139 shows another independent OTA command path that requires the flag to be nonzero before it performs record reconciliation.

## 5. Limits

- The byte at `0x3fc9de34`, the helper-state byte at `0x3fc9de2c`, and the synchronization object at `0x3fc9de40` are not semantically named by this stage.
- The exact transport of the command/reason payload is not inferred from strings or helper names.
- The function's launch mechanism (direct call versus task/function-pointer dispatch) is unresolved; a direct JAL/C.JAL scan did not identify a caller.
- No PUBACK packet, broker acceptance, server acknowledgement, OTA installation, physical device or flash-durability test is claimed.

Independent Clean-Room Firmware remains mandatory.
