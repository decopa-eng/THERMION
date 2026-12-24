# Stage 79 — Legacy fault-to-work-gate linkage and independent re-arm acceptance

Ajan 00 / 2026-12-24. Official five legacy images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](fault-work-gate-acceptance-evidence.json). Extends Stages 58, 77 and 78 with a new cross-version linkage. No vendor executable bytes, source, or disassembly distributed.

## THM-FAULT-018 — Selected fault branch clears the persisted work gate

In all five legacy images, the selected control path loads two sensor-status bytes (offsets 3 and 2). Nonzero status on either selected branch reaches a byte-zero store at exactly the live mode-record base previously identified in Stage 78. The same byte is read by the previously corroborated work-dispatch gate. This resolves the earlier ambiguous separate enable-like byte: in these selected legacy paths it is the first byte of the live persistent record, not a separate identified thermal latch.

| Version | Selected clear | Live record | First / second flag setter |
|---|---|---|---|
| 1.0.1 | 0x4200bf7e | 0x3fc92494 | 0x4200ad2c / 0x4200ad44 |
| 1.0.2 | 0x4200bf5a | 0x3fc92494 | 0x4200ad2c / 0x4200ad44 |
| 1.0.3 | 0x4200cd50 | 0x3fc97a54 | 0x4200bcae / 0x4200bcc6 |
| 1.0.4 | 0x4200d452 | 0x3fc97a74 | 0x4200c374 / 0x4200c3c8 |
| 1.0.5 | 0x4200d468 | 0x3fc97b2c | 0x4200c382 / 0x4200c3d6 |

The selected zero-status route bypasses that clear. The two status checks are not an exhaustive coherent-sample validity guarantee. No claim of full control-flow dominance, immediate physical off or actual persistent disable.

## THM-FAULT-019 — Flag publication and durability boundary

Immediately after the selected clear each legacy branch calls two separate helpers. Both write literal one to distinct byte locations. This proves selected software flag publication, not the consumers, persistence success or event delivery. In particular, the live-record write observed in Stage 78 is deferred; a fault-time RAM store is not proof that the state survives interrupted power or storage failure. 04.x instead has a conditional guarded mode-disable helper and separate request clearing (Stages 58/77). Neither family establishes a persistent independent safety latch. Physical P0 remains open.

## THM-ACCEPT-001 — Independent proposed re-arm acceptance

The research-derived concern is stale authorization, not a vendor state-machine specification. Proposed neutral acceptance predicates: validated configuration, confirmed initialization, individually valid/fresh samples, absence of update inhibition, and a fresh deliberate request after fault acknowledgment. Reset, cancellation, invalid input, failed initialization and update entry revoke permission. Restored intent, recovered samples, guard release and reporting acknowledgment cannot independently grant permission. Fault acknowledgment is distinct from a new start. These are proposed review criteria, not owner-approved production policy, electrical limits or executable controller code.

The finite host-only model explores 65 reachable abstract states and all 1170 state/event edges over 18 event classes, with 12 explicitly expected traces. It checks that every reachable permission state meets all predicates, only a fresh start can newly grant permission, invalidation revokes permission, and report/persisted intent events leave state unchanged. It deliberately abstracts away concurrency, time, sensor acquisition, real actuator behavior, authorization identity and hardware failures. Model PASS is internal consistency, not validation of a firmware implementation. The existing P0 gates and independent analyst/implementer separation remain open.

GNU C++23 / ESP-IDF 6.1.1 unchanged. No deployment or hardware operation. CI result separately recorded.

**CI execution follow-up:** [run 51533255870](https://github.com/decopa-eng/THERMION/actions/runs/51533255870), job 159264392145, exact commit 8e9f563be4cd2ebd2b3f12046218c39d8660bcfd. Completed successfully; 5/5 selected legacy static groups, 1170/1170 abstract edges, 12/12 explicit traces and all prior regression groups passed. [CI result](agent00-stage79-ci-result.json). No physical acceptance or production policy approval.

**Stage 80 follow-up:** [THM-FAULT-020–021 / THM-NVS-023](legacy-fault-report-durability.md) resolves the two selected legacy reporting flag consumers and separates them from the mode dirty-write worker. No actual durable fault record or physical acceptance.
