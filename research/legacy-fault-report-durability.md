# Stage 80 — Legacy fault report consumers and separate durability boundary

Ajan 00 / 2026-12-24. Five official legacy application images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](legacy-fault-report-durability-evidence.json). Extends Stages 78–79; no vendor source, executable bytes, disassembly or persisted values distributed.

## THM-FAULT-020 — Both selected legacy flag consumers resolved

All five selected consumers load the two bytes established in Stage 79, branch on nonzero, clear the corresponding byte, invoke a projection helper and rejoin the reporting loop. The first helper materializes the live mode record, reads offset zero and associates the resulting numeric field with the public label `work_on` in a settings projection. The second reads the current sensor record. These are two local report requests rather than two independent durable fault latches. Clear precedes projection; no actual lost notification, transport acknowledgment or end-to-end delivery measured.

| Version | Work flag read / clear | Sensor flag read / clear |
|---|---|---|
| 1.0.1 | 0x4200ab3a / 0x4200ac34 | 0x4200ab52 / 0x4200ac54 |
| 1.0.2 | 0x4200ab3a / 0x4200ac34 | 0x4200ab52 / 0x4200ac54 |
| 1.0.3 | 0x4200baae / 0x4200bbb6 | 0x4200bac6 / 0x4200bbd6 |
| 1.0.4 | 0x4200c0ce / 0x4200c21e | 0x4200c0e6 / 0x4200c23e |
| 1.0.5 | 0x4200c0dc / 0x4200c22c | 0x4200c0f4 / 0x4200c24c |

## THM-FAULT-021 — Selected sensor reporting priority

The second projection helper obtains the sensor record and checks offset 3 before offset 2. If offset 3 is nonzero the selected branch adds its value under `ptc_sensor_status` then exits; if offset 3 is zero and offset 2 nonzero the other branch adds `warehouse_sensor_status` then exits. Both zero exits without either selected addition. In this local path simultaneous nonzero status thus selects the first field. This is a serialization choice, not proof of physical sensor roles, persistent alarm loss, actual network payload or complete report behavior.

## THM-NVS-023 — Separate dirty-word worker and selected error handling

In all five images the separate dirty-word setter uses load/OR/store. The selected mode-write worker tests mask 8, clears it before the associated live-record write, and transfers to subsequent work without an immediate result-dependent branch. The selected worker loop has delay argument 1000; not a measured persistence deadline. The two fault-report flags are different addresses from this dirty word. Stage 79's selected immediate fault route invokes those two reporting setters, not the dirty setter. An indirect later coupling or additional caller remains possible; do not claim the fault is never persisted.

The common write wrapper has the selected open, set, commit and close candidate sequence and checks each of the first three results. Selected set/commit error branches return through the common epilogue without the close candidate. This is a local cleanup concern; no actual resource leak, storage error or durability measured. Candidate SDK identities corroborate the previously established wrapper interpretation, not a proof of actual commit.

Independent acceptance should separate safety inhibition, report projection, transport delivery, durable write result, retry/coalescing, and deliberate fresh authorization. No vendor layout or settings adopted; no production policy selected. Physical P0 and independent analyst/implementer separation remain open. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51534469052](https://github.com/decopa-eng/THERMION/actions/runs/51534469052), job 159268335154, exact commit 5413474d4b769a4af2ece168496d96e1a6e566b0. Completed successfully; 25/25 new selected static groups and all prior regression groups passed. [CI result](agent00-stage80-ci-result.json). No actual durable write, transport or physical acceptance.

**Stage 81 follow-up:** [bounded producer inventory](legacy-dirty-producers.md): 158 direct sites, 65 with mode bit 8; indirect coupling and durability unresolved.

**Stage 82 follow-up:** [WebSocket report ownership](legacy-websocket-lifetime.md) links selected flag projections to serialization, per-client copying, queue admission and callback release. No measured delivery or resource loss.
