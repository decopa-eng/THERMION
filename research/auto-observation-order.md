# Stage 111 — Observation order, partial-field supersession and session retirement

Agent 00 / 2026-12-24. Baseline ad04b44cea3c390427251bd9b21d20ee29362070. Extends [Stage 110](auto-observation-acceptance.md), [Stage 86](source-field-freshness.md), Stages 108–109. [Structured evidence](auto-observation-order-evidence.json). No new OEM binary scan or copied implementation.

## Nonduplication and verified previous result

Agent 98 R024 already covers sequence-counter wrap, two-slot reuse and memory-snapshot interleavings. Agent 02 AC12 covers coherent source observations. This model instead isolates the semantic ordering of independently delivered partial observations, without shared-memory reads or transport implementation. Stage 110 [run 51576666298](https://github.com/decopa-eng/THERMION/actions/runs/51576666298), job 159408247279, exact head ad04b44cea3c390427251bd9b21d20ee29362070, SUCCESS, 256+10+64=330 abstract cases. [Receipt](agent00-stage110-ci-result.json). Primary suite 7,489 remains separate.

## Bounded model and oracle

Four invented observations within epoch 1: one with both fields at sequence 1, one actual-only at sequence 2, one target-only at sequence 3, and a duplicate of the actual-only observation. A second family adds an authoritative switch to epoch 2 and an epoch-2 target observation with sequence 1. Enumerate all permutations (24 and 720). Observations with an epoch not currently active are discarded; no future-epoch buffering is modeled. At a switch clear the abstract field ledger. Compare final field sequence labels with the independent offline oracle: maximum eligible sequence *for each field* in the active interval, or absence. Identical duplicates have identical content by assumption. Each step is indivisible; no actual timestamp, payload, printer protocol or shared memory semantics.

Three abstract policies: last arrival per supplied field, a single global observation watermark, and a separate monotonic watermark per supplied field. These are test alternatives, not production algorithms.

| Family | Schedules | Policy | Final mismatch schedules | Schedules with at least one field regression |
|---|---:|---|---:|---:|
| same_epoch | 24 | arrival | 14 | 18 |
| same_epoch | 24 | global | 8 | 0 |
| same_epoch | 24 | field | 0 | 0 |
| epoch_transition | 720 | arrival | 0 | 216 |
| epoch_transition | 720 | global | 0 | 0 |
| epoch_transition | 720 | field | 0 | 0 |

Executed connector-side 744 unique within-family schedules, 2232 policy evaluations; the latter repeats each schedule for each policy, not independent tests or probabilities. Last-arrival may regress a field; a single global watermark can discard a useful older observation of a *different* field. The separate-field abstract policy matches the max-per-field oracle in this limited universe. This does not establish that distinct generations form a coherent snapshot or that a field is fresh/valid/authorized. A sequence label alone cannot authorize output.

## Remaining contract

A real source may lack an authenticated monotonic sequence, reuse identifiers, wrap, deliver conflicting equal-sequence values or change source identity. None is assumed resolved. If required fields must derive from one coherent observation, independent per-field maxima alone are insufficient. Coherence, actual sample age, ordering, source authority and local safety must each have reviewed contracts. No vendor sequence field or timeout inferred, no production selection, no runtime defect or performance gain claimed. [Replay](../tools/verify_agent00_observation_order.py) and [standard free runner](../.github/workflows/agent00-stage111-order.yml) registered; result pending. No physical tests or P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 111 CI closure:** run 51577335720 SUCCESS, 744/744 schedules and 2232 policy evaluations. [Receipt](agent00-stage111-ci-result.json).
