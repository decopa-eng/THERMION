# THERMION — Agent 98 RP01 | Cross-version architecture and control-flow coverage

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** CLOSED-EVIDENCED for Agent 98's bounded coverage-matrix deliverable; primary reverse-engineering unknowns explicitly remain open with their existing workstream owner.

## Distinct question and execution

The older Stage 09 direct walk, Stage 11 pair-resolving walk and later button/startup/ownership observations have different scopes. The residual question is whether the earlier observations are retained, where unresolved indirect edges concentrate, and whether a short entry walk conceals delegated behavior. The actual executed reconciliation used five pinned structured receipts, [evidence](RP01-flow-coverage-evidence.json) blob 5f1e7cd26abc3a0cac2c3c37c1c8e50535134798. Ten assertion groups passed. No raw OEM binary was downloaded, decoded or executed in this round. No original primary counts are inflated.

- [research/stage-09-control-flow.json](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/stage-09-control-flow.json) — 8deb2a9878877580a7395a16df5cd1017d5c8287
- [research/stage-11-resolved-cfg.json](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/stage-11-resolved-cfg.json) — 32c2abd922874a2ab36bfc21170c00873d39910e
- [research/stage-11-button-callees.json](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/stage-11-button-callees.json) — 85826348929e3aca58ad507a42e9daeaecc86ddf
- [research/button-mode-evidence.json](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/button-mode-evidence.json) — 411c8fb2210f8e89c535fefbaf91ca5911ed2241
- [research/button-event-lifetime-evidence.json](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/button-event-lifetime-evidence.json) — 1481d95f4f5211abc13c38948fc5b8d29e72bee5

## Cross-version walk matrix

Each entry reports resolved call candidates / unresolved indirect call candidates / outside-window successor observations. These are per-walk counts, not unique global edges or dynamic execution.

| Version | Temperature | Policy | Button | IRQ |
|---|---|---|---|---|
| 1.0.1 | 7/0/0 | 13/0/0 | 45/4/0 | 3/0/0 |
| 1.0.2 | 7/0/0 | 11/0/0 | 47/4/0 | 3/0/0 |
| 1.0.3 | 7/0/0 | 11/0/0 | 47/4/0 | 3/0/0 |
| 1.0.4 | 7/0/0 | 11/0/0 | 47/4/0 | 3/0/0 |
| 1.0.5 | 7/0/0 | 11/0/0 | 4/0/0 | 3/0/0 |
| 04.00.00.02 | 34/0/0 | 30/0/1 | 27/4/0 | 3/0/0 |

All twelve overlapping temperature/policy entries match. All 113 older direct callsite/target pairs are retained by the newer walk; 43 additional resolved calls occur in those twelve walks. Window and decoder differences prevent attribution of every addition to pair resolution alone. All 20 unresolved indirect calls in the 24 Stage 11 entry walks occur in button roles. The 1.0.5 entry has zero unresolved indirect calls, but its delegated dispatch walk separately contains four. The three non-delay entry-call targets match all three recorded delegated entry candidates. Thus zero at the entry cannot be generalized to zero indirect edges in the subsystem. Do not sum delegated walk counts into globally unique counts. The single outside successor is in the 04.x policy walk. No exhaustive CFG or complete callee extent is proved.

Across the six versions, 40 of the 48 initialization anchors have exact callsite/target matches in the entry walk records. The eight remaining 1.0.5 anchors lie within the recorded delegated initializer window; its aggregate summary does not expose the eight individual calls, so these are window-consistent candidates, not eight independently revalidated callsites. The 04.x event reader identity agrees across the two later receipts.

## Cross-module ownership and unresolved-edge register

| Boundary | Established bounded evidence | Remaining uncertainty / responsible scope |
|---|---|---|
| Registered task to initialized worker | Stage 62 selected creation/startup order and Stage 94 selected allocation rollback | Creation does not prove completed initialization, publication ordering or coherent sample readiness. Agent 00 primary / RP02, RP05 for independent contracts. |
| Sensor validity to policy to output | Stage 58 selected fault paths and logical request clearing; startup readiness separate | All-path dominance, independent supervision, electrical state, fault persistence and re-arm remain open. Agent 00 primary / RP03–04 for neutral acceptance. |
| Button acquisition to dispatch | Stage 17 read/clear and Stage 65 pending/published distinction; delegated 1.0.5 dispatch identified | Remaining indirect target attribution and actual producer/consumer lifetime unresolved. Agent 00 owns primary target recovery; RP06 handles independent interaction gap. |
| Policy to IRQ | Stage 11 bounded entry counts, single outside successor in 04.x policy | Unresolved successor not proof of missing path; callback occurrence, event loss, physical shutdown and deadlines unmeasured. Agent 00 primary / RP05. |
| Local action production to consumption | Stage 71 bounded insertion and Stage 72 broader address-provenance search | Consumer/clear not recovered by the recorded bounded screen. A new pointer or indirect-target hypothesis is required; do not infer dead code or lost event. Agent 00 primary. |
| Update admission vs local events | Stage 65 corrects the suppression attribution to update busy generation | Return/clear ordering and delivery under actual concurrency remain unverified; RP06/08 for distinct independent evidence. |

Additional reviewed pinned sources:
- [control-startup-order.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/control-startup-order.md) — 9acabb3fc02cb55953f9858846542155944f438a
- [button-event-lifetime.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/button-event-lifetime.md) — 27ccbf6b80cd2e2859960017d7a516c7243f2125
- [button-mode-cross-version.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/button-mode-cross-version.md) — 88eae3c685098f5f878f40e2dc5c4f1789417c95
- [local-action-record-ownership.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/local-action-record-ownership.md) — 3a7421e06d80807197527cc782bf9557beaa2e5c
- [local-action-address-provenance.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/local-action-address-provenance.md) — 5a294c29927b5c5d36d5cb44cb21da10730c1ac7
- [task-creation-rollback-ownership.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/task-creation-rollback-ownership.md) — b5ee86539f4e247c9b42dcd5b799466047a1198d
- [thermal-fault-routing.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/thermal-fault-routing.md) — adcfd935556bce3f10a9dc4668c4d0e615e8e3ff

## Conclusion

The residual coverage question is answered within the Agent 98 package: the walk scope, version changes, indirect-call concentration, delegation and cross-module uncertainty are now explicit. This does not close the underlying primary unknowns, THM-OPEN-006, physical safety, or product acceptance. The primary analysis owner should resolve concrete missing targets using a distinct justified hypothesis rather than repeating the existing walker. No design constants, source code, vendor schema or implementation transfer. RP02 is next in the ordered plan.
