# Stage 77 — Mode admission, change consumption and fault recovery boundary

Ajan 00 / 2026-12-24. Official 04.00.00.02 image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](mode-change-recovery-evidence.json). Refines Stages 58–60 and 75; no vendor implementation, raw firmware or disassembly distributed.

## THM-FAULT-015 — Guarded mode change return contract

The selected mode setter checks an unsigned maximum of three, then three update-coordination bytes before selected mode/enable writes. Rejection returns zero, accepted paths return one. These checks precede the selection of enable or disable arguments; the selected conditional fault-disable helper reaches the same setter. The local start wrapper tests the return, samples a fresh baseline on success and invokes the same notification helper on either route. Another selected caller invokes the setter and then a change-wake helper and dirty request without an immediate return-value branch. This is evidence that a command submitted, a change accepted and a reporting request are distinct. No actual failed disable or unintended restart reproduced.

## THM-MODE-019 — Change detection versus accepted request

The selected setter compares the prior mode and three enable bytes before setting two separate change bytes. It writes mode/enable state even on the selected unchanged accepted route; a changed route wakes the app and can update the drying baseline. The two bytes at 0x3fc9dce5 and 0x3fc9dce4 are distinct from the active-drying byte and the previously identified thermal notification word. A bounded direct-transfer inventory finds five incoming transfers to the mode setter, including the adjacent tail wrapper. No full indirect caller coverage, race-free snapshot or durable write inferred.

## THM-FAULT-016 — Two selected change consumers

The first change byte is also set when the app's selected logical state word changes. The app reads it and on a selected state-one route invokes the previously identified logical-idle predicate before clearing the flag and calling a reporting helper. The other byte is read and cleared by a separate helper; a selected direct caller uses the returned value in a branch alongside state comparison. The selected label materializations on that caller resolve to alarm_change and dryer_state_change. These observations corroborate distinct reporting consumption, not guaranteed notification delivery or physical shutdown. The first flag may be retained on the selected non-idle branch; no universal consumption guarantee. The Stage 60 thermal notification word at 0x3fc9dc9c is a separate unresolved consumer domain.

## THM-FAULT-017 — Recovery and independent acceptance boundary

Selected sensor-status fault processing calls the conditional disable helper, then notification wrappers and zeroes local policy inputs; the selected request-clear route remains distinct. It does not check a disable success result before continuing. No persistent fault latch, unconditional logical disable, physical off, or fresh re-arm authorization can be inferred. An independent requirements review must distinguish fault detection, physical inhibition, logical state, command admission, report consumption and deliberate re-arm. Do not treat a cleared report flag or recovered sensor alone as renewed permission to energize. These are neutral acceptance recommendations, not a production design decision.

Host-only checker verifies selected static groups and the bounded direct-transfer inventory on the hash-verified image. No actual fault injection, physical test, target execution, deployment or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51530241160](https://github.com/decopa-eng/THERMION/actions/runs/51530241160), job 159254592728, exact commit 966655ff952f059a29d081830feaaf742b5942cc. Completed successfully; 10/10 selected mode change/recovery groups and all prior regression groups passed. [CI result](agent00-stage77-ci-result.json). No actual fault injection or physical acceptance.
