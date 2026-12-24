# Stage 58 — Thermal fault routing and notification boundary

Ajan 00 / 2026-12-24. Official 04.00.00.02 image, pinned 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Evidence](thermal-fault-routing-evidence.json). Selected static local paths; no proprietary implementation or binary bytes distributed.

## THM-FAULT-001 — sensor-status branch and request clearing

The selected bridge reads the two previously identified status bytes. Either nonzero status in this local branch reaches the common mode-disable helper, then two notification wrappers. The branch also clears selected observation-state bytes conditionally and zeroes the local policy arguments before continuing. For the selected nonzero-selector route, the zero argument follows the request-clear branch; the zero-selector route transfers to the common request store. Later independent status reads remain in the bridge. This corroborates logical request clearing on selected paths, not all-path dominance, physical heater/fan state or measured shutdown latency. No physical GPIO polarity assumed.

## THM-FAULT-002 — conditional mode-disable boundary

The helper at 0x42008d7a reads the selected mode word and invokes an enable getter whose three selected mode cases read separate bytes. If the enable getter returns zero it returns without requesting a change. Otherwise the helper tail-dispatches with a zero enable argument to the selected mode setter. The setter checks three separate admission bytes under a critical section with fences; the selected rejection paths return without applying the mode changes. On selected accepted paths it updates mode enable fields and can signal the app through the existing Event Group set path. Thus this helper is a conditional policy change request; a universal persistent fault latch or unconditional disable guarantee is not proven. Distinguish policy state from the separately observed IRQ-visible request clearing.

## THM-FAULT-003 — notification word is separate from actuator requests

Selected notification wrappers pass masks 8, 512, 1024 and 2048 to a common word-update helper. The helper enters the selected interrupt critical section, ORs the mask into a word and exits. The sensor-status fault branch invokes the 8 and 1024 wrappers; a separate pair of selected supervision paths invokes 8 and 2048. The destination word is distinct from the IRQ-visible request bytes and the application Event Group. These are static notification-mask observations, not proven user-facing error codes, fault-latch identity or delivery guarantees. Full consumer and clearing semantics remain open.

## THM-FAULT-004 — conditional supervision and acceptance boundary

The selected elapsed-time helper checks the logical request and a separate condition flag; an inactive route clears local supervision state, while the selected elapsed branch clears both IRQ-visible requests, calls the common conditional disable helper and invokes notification wrappers. The bridge has another selected dual-clear path and shared helper calls. This strengthens the earlier conditional supervision evidence without elevating vendor parameters to safety limits. Independent validation must distinguish invalid data, stale data, policy disable, logical request clearing, actuator application, reset and explicit re-arm; prove independent physical protection and fault persistence as required before deployment. No production limits, implementation or physical P0 closure.

## Evidence registry correction

Stage 57 accidentally reused THM-SENS-005–008 already assigned to Stage 24. Its canonical IDs are now THM-SENS-009–012; Stage 24 retains its original IDs. Historical Git commits and recorded CI results remain unchanged. The static verifier checks selected branches, transfer edges and request stores against the pinned image; CI execution is recorded separately.

**CI execution follow-up:** [run 51504411971](https://github.com/decopa-eng/THERMION/actions/runs/51504411971), job 159170524549, exact commit ac7b820fbf1a344b9084776b1c1eb26c0e6ee0d8. Completed success; 12/12 new static fault-routing checks and all prior regression checks passed. [CI result](agent00-stage58-ci-result.json). No physical safety acceptance.

**Stage 59 follow-up:** [THM-FAULT-005–008](update-admission-lifetime.md) separates update operation count, busy mask/generation and guard acknowledgement from the thermal notification word. Notification consumer and actual fault latch/re-arm remain OPEN.

**Stage 77 follow-up:** [THM-FAULT-015–017 / THM-MODE-019](mode-change-recovery.md) resolves selected setter return/changed-state paths and two distinct reporting flag consumers. The separate thermal notification word consumer and physical re-arm remain unresolved.
