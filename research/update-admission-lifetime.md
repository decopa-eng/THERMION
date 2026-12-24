# Stage 59 — Update coordination state lifetime and operation admission

Ajan 00 / 2026-12-24. Official 04.00.00.02 BIN, pinned 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](update-admission-lifetime-evidence.json). Local static observations only. No vendor implementation, disassembly or executable bytes distributed.

## THM-FAULT-005 — operation lifetime accounting

Stage 58's mode setter guard inputs are part of a larger update coordination domain previously observed in THM-OTA-001/002. Selected admission entry 0x4200890a checks four state bytes under a critical section and increments a separate 32-bit operation count if admitted. Three bounded direct transfers were observed. A second admission candidate at 0x42008a6a checks a composite busy predicate and increments the same count if clear. The selected release helper at 0x42008aa4 decrements only when the count is nonzero, also under a critical section. This corroborates local lifetime accounting, not complete acquire/release pairing, overflow safety or ownership. No new production admission rule selected.

## THM-FAULT-006 — separate busy mask and generation

The selected 0x42008984 helper operates on a different word than the Stage 58 thermal notification destination. Its clear path applies the complement of the input mask; its set path checks intersection with existing bits and increments a separate generation word when the intersection is zero, before updating the mask. Six direct transfers to the selected helper were found in a bounded scan. The getter returns the generation word; another predicate checks the busy mask and four guard bytes. Generation semantics beyond the local update, wrap handling, caller ownership and concurrency are unresolved. The busy mask must not be mislabeled as the thermal notification word.

## THM-FAULT-007 — update guard acknowledgement lifetime

Selected app-loop code under a critical section checks the primary and secondary guard bytes before clearing both acknowledgement and internal latched-guard bytes when both guards are clear. A separate acknowledgement path checks primary guard, internal guard state, operation count zero, another helper result and the previously identified readiness predicate. The selected internal-guard assertion path also checks the secondary guard, internal guard, operation count and helper result; then clears three mode enable bytes and requests deferred persistence on the selected changed-state route. The primary/secondary guard setters wake the app via the existing Event Group path. This corroborates selected update interlock coordination, not physical load-off or a thermal fault re-arm policy. No assertion that clearing a guard alone enables a heater.

## THM-FAULT-008 — distinct notification lifetime remains open

A bounded nearby-LUI/ADDI screen located the previously identified thermal notification address materialization. It did not resolve a consumer or a clearing path. Indirect pointers, other base offsets and wider dataflow remain outside the screen. Do not infer that notifications never clear or that they are a persistent fault latch. Independent acceptance requires complete ownership and lifetime tracing, explicit validated re-arm conditions, coherent input validity and independent physical protection. No production implementation, device execution, deployment or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged. Host static verifier and CI execution results are separate from physical acceptance.

**CI execution follow-up:** [run 51505079890](https://github.com/decopa-eng/THERMION/actions/runs/51505079890), job 159172745058, exact commit a5cbebef7ad66d63b288d487f77a39531a123381. Completed success; 12/12 new static admission checks and all prior regression checks passed. [CI result](agent00-stage59-ci-result.json). No physical safety acceptance.

**Stage 60 follow-up:** [THM-FAULT-009–012](notification-producer-inventory.md) inventories seven notification producers and 17 direct transfers; a wider bounded address search did not resolve consumer/clear. No proof of absence or physical fault-latch closure.

**Stage 88 follow-up:** [Restart and output admission](restart-output-admission.md) resolves the selected restart-coordination getter and distinct status labels, and cross-links the additional output intent to the readiness boundary. No physical off or actual restart proof.
