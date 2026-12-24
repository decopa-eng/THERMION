# Stage 88 — Restart coordination and additional output intent boundary

Agent 00 / 2026-12-24. Official 04.00.00.02 image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](restart-output-admission-evidence.json). Cross-links Stages 23–24, 59, 67, 77 and 87. No vendor implementation, executable bytes or disassembly distributed.

## THM-CTL-008 — Additional output intent is distinct from applied-state evidence

The selected app loop first calls the thermal bridge, then tests three update coordination bytes and the selected mode enable. The local rejected routes select zero for the additional GPIO21 level request. The common path writes the requested value as a word at 0x3fc9dcd0 before calling the GPIO level wrapper. That wrapper tail-transfers to the previously identified driver. On return the app rereads the same word, compares it with the earlier saved value and can set the existing mode-change reporting flag. The selected local path does not branch on the GPIO driver return or read the pad. The app then writes its progress timestamp, whose producer was already resolved in Stage 24; this stage refines the ordering, not a new timestamp discovery.

The four-byte logical idle predicate studied in Stage 87 checks the two IRQ requests and two public mirrors, not the additional GPIO21 intent word in its selected local region. This is a scope distinction, not evidence of an unsafe output or a missing check elsewhere. Physical function, electrical state and full application-wide dominance remain unknown.

## THM-FAULT-023 — Restart coordination byte provenance and consumers

The previously unspecified helper in the update guard checks reads byte 0x3fc9dd40 with ordering barriers. The Stage 67 dirty-request setter sets that same byte to one when the input intersects mask 112 (the marker/delay/restart work domain). A bounded direct-transfer scan of selected IROM/IRAM resolves four callers of the getter: two application guard routes and two update status checks. The app uses a nonzero result to bypass the selected guard-latch or acknowledgement routes. The getter is distinct from the active-operation count, busy generation, update guard and thermal notification word. It is a selected restart-coordination indication, not a completed reboot, durable record, proof of NVS success or independent fault latch. No comprehensive clear/lifetime or concurrency proof.

## THM-FAULT-024 — Distinct selected update status outcomes

The selected update status branch reads another availability-like byte before the restart getter. The first zero-availability route selects the label `nvs_unavailable`; the first nonzero restart route selects `restart_requested`. A second local sequence rechecks both before invoking acknowledgement and the composite readiness helper. Its selected rejection routes converge on `device_not_safe`. Exact NUL-terminated labels and branch destinations were verified. This strengthens attribution of the previous unspecified guard helper, without equating a label with a verified runtime NVS condition or proving every OTA write is gated.

Independent review criteria: keep logical intent, driver acceptance, physical confirmation, persistent-state availability and restart coordination separate. Validate all required outputs independently before disruptive operations, and require a reviewed physical inhibit and deliberate re-arm contract. No vendor settings or implementation adopted. No measured timing, runtime failure, hardware operation, deployment or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host-only replay verifies eight selected groups; CI result recorded separately.

**CI execution follow-up:** [run 51552509647](https://github.com/decopa-eng/THERMION/actions/runs/51552509647), job 159327751159, exact commit 9dc6e58f18c13109eb02bc6f9175426d9097512f. Success; 8/8 new selected static groups and all 44 prior PASS summary lines verified. [CI result](agent00-stage88-ci-result.json). No actual physical output or OTA behavior measured.
