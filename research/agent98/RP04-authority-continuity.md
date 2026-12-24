# THERMION — Agent 98 RP04 | Authority continuity across deferred completion

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** CLOSED-EVIDENCED for the bounded non-actuating interaction question; independent runtime and physical supervision remain open.

## Distinct question

Stage 79 checks fresh re-arm in indivisible abstract events. Stage 77 distinguishes accepted mode changes, state change and reporting; Stage 88 separates additional output intent and physical feedback; Stage 73 separates completion reporting from local clearing. The residual question here is whether an old pending operation can still appear eligible after a genuine new grant following cancellation or fault. This is not another model of acknowledgement clearing or a proposed control algorithm.

- [fault-work-gate-acceptance.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/fault-work-gate-acceptance.md) — 62ff06fab5a6ac38fca5f71f3b3789b819b0e824
- [restart-output-admission.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/restart-output-admission.md) — 863e320eb9fc47a651971d539a0a34700d457cec
- [mode-change-recovery.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/mode-change-recovery.md) — 1d52583a5afb8418db9e23a438be3800958c45c5
- [drying-session-lifetime.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/drying-session-lifetime.md) — d5e7af1e17786bffc80625fd6acb6e6d4a305963
- [agent99/R003-thermal-authority.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent99/R003-thermal-authority.md) — 5c771aaf10c270280d6e4ea814ec886226623e7a

## Executed independent witness

[Original model](RP04-authority-model.js), [receipt](RP04-authority-evidence.json), blob f7bd51be9bcb767338fb15341fb15166beec4f7c. Enumerate all permutations of seven invented labels under the stated causal constraints: initial permission and old pending completion; revoke; recovery; fresh grant; old/new completions; second fault after fresh grant; old report after old completion. Recovery alone does not grant permission in the fixture. Independent positional oracle: the old completion is eligible only before first revocation; the new completion only after fresh grant and before the second fault. Actual JavaScript execution: 42 schedules, two decisions each per policy, 252 policy decisions total. The three alternatives are test-only predicates, not adopted implementation.

| Predicate | Decisions | False accepts | False rejects | Old completion accepted after fresh grant |
|---|---:|---:|---:|---:|
| unconditional | 84 | 51 | 0 | 12 |
| permissionOnly | 84 | 8 | 0 | 8 |
| identityAndPermission | 84 | 0 | 0 | 0 |

A current permission flag alone does not distinguish work authorized before revocation from genuinely new work. The witness revoke, recover, freshGrant, oldComplete, newComplete, secondFault, oldReport permits the old completion under the current-permission predicate, despite its retired identity. A predicate including identity matches the positional oracle in this finite universe only. No proof of atomicity, identifier uniqueness, cancellation latency, physical effect or general controller correctness. Prior R024/026/027 snapshot, notification and reset identity limits remain separate.

## Neutral evidence matrix

| Interaction | Required independent evidence |
|---|---|
| Invalid samples or contradictory observations | Independent current valid local safety evidence; no authorization from a recovered report or stale regulation input. |
| Mode switch, cancellation, reset or update | Revocation and retirement of outstanding authority distinguished from completion and cleanup. |
| Legitimate fresh re-arm | New authorization does not legitimize previously pending work; verify both stale completion and newly admitted completion. |
| Repeated fault during new authority | Independent supervision and actual response; no stale acknowledgement clearing a newer condition. |
| Natural completion and reporting | Safety effect, software state, delivery and durable record distinct; reporting must not be the sole protective mechanism. |

No policy constants, control gains, firmware implementation, physical operation, deployment, reproduced device fault or P0 closure. RP05 follows. Independent Clean-Room Firmware mandatory.
