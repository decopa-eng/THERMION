# Stage 66 — Local reset-request chain and mode-indicator state

Ajan 00 / 2026-12-24. Official 04.00.00.02 application image, pinned 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](local-action-indicator-evidence.json). Static analysis only; no proprietary implementation, firmware bytes or disassembly distributed.

## THM-UI-009 — long-event persistence and restart linkage

The selected pin-9 event 2048 path requests deferred dirty mask 16, passes a numeric action record to a bounded local record helper and releases its admitted operation. The same dirty mask occurs in the previously identified unbind handler, but this does not prove equivalent complete behavior. The NVS worker tests and clears mask 16, writes a four-byte value to the existing sign marker key, then sets mask 32. The next selected step clears mask 32, invokes a delay wrapper with argument 2000, and sets mask 64. The subsequent selected step clears mask 64 and calls the previously corroborated application restart wrapper. The marker written on this path differs from the expected initialization marker by one. The prior startup record (THM-NVS stage 25) and direct reread show the marker mismatch selects default-write operations. This strongly supports a deferred reset-to-defaults/restart request, not proof of complete factory reset, credential erasure or successful action delivery. The write return is not tested locally before queuing the next step. No actual reset or write performed.

## THM-UI-010 — bounded local action record producer

The selected producer prepares a 76-byte local record and conditionally processes an optional bounded 64-byte field. Under a selected critical section it checks a depth field against eight. On the selected non-full route it increments a separate sequence word and copies a record to an indexed storage region with 76-byte stride and eight-way masked indexing; then it updates depth. The calculated storage span for eight records is 608 bytes, not a measured allocation. The selected full route exits without the copy. No consumer, completion acknowledgment, actual action type semantics or full concurrency proof established. This is separate from the notification bit word studied in Stage 60. No claim that every admitted gesture produces a delivered action.

## THM-UI-011 — selected mode-indicator transition

The selected mode lookup uses a bounded mode index and a 12-byte table row, returning its third word; invalid indices return the fallback GPIO21. The table matches the six-image Stage 17 record. The selected app path writes level zero for a prior mode at most 3, then level one for a current mode 1–3, and caches the current mode. Both writes tail through the GPIO level wrapper. A separate GPIO21 path remains governed by mode/enable/guard logic (THM-MODE-003). The local calls corroborate logical mode transition output commands, not physical LED color, blinking, polarity or exact load role. GPIO21 must not be assumed an indicator only.

## THM-UI-012 — independent acceptance and uncertainty

Distinguish user action, deferred durable intent, restart, default initialization, event delivery and actual physical safe state. A future independently authored design needs explicit and auditable destructive-action semantics, checked storage outcomes, bounded event handling, clear indication of selected mode versus permission/actual operation, and independently validated reset/off behavior. No vendor marker values, timings, record layout or GPIO assignments adopted as production settings. Host verifier repeats selected anchors and table/marker comparisons only; no runtime device tests, deployment or physical P0 closure. CI evidence recorded separately.

**CI execution follow-up:** [run 51510910522](https://github.com/decopa-eng/THERMION/actions/runs/51510910522), job 159191846236, exact commit 3f983015c20f97170060c613c4263695e9aa8b87. Completed successfully; ten new local action and indicator anchor groups and all earlier regression groups passed. [CI result](agent00-stage66-ci-result.json). No actual reset or physical safety acceptance.

**Stage 71 follow-up:** [THM-UI-013–015 / THM-FAULT-013](local-action-record-ownership.md) resolves selected admission bounds, ring-like insertion and static BSS containment; consumer and actual delivery remain open.
