# Stage 60 — Notification producer inventory and address-resolution boundary

Ajan 00 / 2026-12-24. Official 04.00.00.02 BIN at pinned snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](notification-producer-inventory-evidence.json). Static primary evidence only; no proprietary code, disassembly or firmware bytes distributed.

## THM-FAULT-009 — bounded producer inventory

Seven fixed-mask wrappers tail-transfer to the selected notification helper. A mixed-width linear direct-target screen of IROM/IRAM found 17 transfers to these seven entry addresses, excluding their seven internal tail transfers and the adjacent unrelated setter. The selected counts are:

| Mask | Direct transfer count |
|---:|---:|
| 1 | 1 |
| 2 | 2 |
| 4 | 3 |
| 8 | 7 |
| 512 | 1 |
| 1024 | 1 |
| 2048 | 2 |

The selected sensor and supervision paths from Stage 58 are included. Other caller meanings remain unassigned; these are not asserted user-visible error codes, runtime frequencies or a complete indirect producer inventory.

## THM-FAULT-010 — selected atomic OR contract

The common wrapper materializes the notification word address, supplies the mask and an additional literal argument 5, then tail-transfers to the selected atomic helper. The helper enters a critical section, reads the old 32-bit value, ORs the mask, stores the updated value, exits the critical section and returns the old value. One direct transfer to this selected helper was found. This is a selected fetch-OR-like contract; the memory-order argument's full semantics and other callers' use of the returned value are not proven. Repeated setting of the same bit alone does not preserve occurrence multiplicity. Do not equate the word with the separate update busy mask or application Event Group.

## THM-FAULT-011 — wider bounded address search

The startup AUIPC/ADDI pair establishes the selected GP value 0x3fc90a00, not the page used by the notification wrapper. The target difference is outside a signed 12-bit direct GP-relative displacement. A bytewise search across all parsed mapped image segments yielded no exact literal pointer to the notification word. A separate bounded straight-line register constant screen (with GP held at its selected value, resets at branches/transfers and selected compressed forms) reproduced the known materialization and did not identify another overlapping memory access. Nearby words were independently observed and must not be mistaken for the target. This screen does not track pointer values loaded from memory, across calls, through all instructions or along a complete CFG. The negative result cannot prove absence of a consumer or clear path. The atomic helper itself accesses the target through its passed pointer, outside the straight-line screen.

## THM-FAULT-012 — verification boundary and next evidence

The independent host verifier repeats the mixed-width direct transfer inventory, bytewise literal search and selected startup/atomic/mask anchors on the hash-verified image. It does not independently repeat the analyst-side constant propagation. Persistent fault behavior, notification ownership, clearing and explicit re-arm conditions remain OPEN; the adjacent guard state is update coordination, not proven thermal fault persistence. Prioritize hardware-safe independent requirements for coherent validity and explicit validated re-arm, and evidence of actual physical isolation and cutoff before deployment. No production firmware behavior, target execution, measured timing or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged. CI result recorded separately.

**CI execution follow-up:** [run 51505811354](https://github.com/decopa-eng/THERMION/actions/runs/51505811354), job 159175121607, exact commit 4742fb562d655d7bf810b0a802d5a4f02345e737. Completed successfully; all eight new static inventory checks and prior regressions passed. [CI result](agent00-stage60-ci-result.json). No complete dataflow or physical safety acceptance.
