# Stage 106 — Actual TLS relocation chain and bounded return-flow experiment

Agent 00 / 2026-12-24. Baseline fbff26241caa9bd8ad738b4a6f9680e8fd143d5f. Extends Stages 99, 102, 104 and 105. [Actual historical relocation evidence](task-tls-return-flow-evidence.json). No OEM code, generated binary, final link, or target execution.

## Reconciled real compiler evidence

Freshly reread successful job logs, not new object builds. Stage 99 run 51571791195/job 159392016720: selected .text.__tls_init relocations include TLS guard address at +0x00, guard store relocation at +0x14, seed call at +0x18 and __cxa_thread_atexit call at +0x42. The actual symbol table identifies one-byte local TLS guard and four-byte global TLS object. Relocations support the compiler-generated dependency chain, not exact dynamic ordering or how the registration return value is consumed.

Stage 102 run 51572855506/job 159395540529: actual selected archive member's registration section has calls to pthread_once (+0x24), pthread_getspecific (+0x30), nothrow allocation (+0x44), pthread_setspecific (+0x5e). The key initializer section contains pthread_key_create (+0x2a), atexit (+0x3a and +0x5e), guard release (+0x46). These corroborate the source-level relationship in findings 104-01 and 105-01. Offsets are section-relative ET_REL positions, not final firmware addresses; ordering of relocation entries alone does not establish branch reachability or ignored return values.

## New bounded verification plan

A separate standard free runner replays the 24-case Stage 105 ownership model, then uses the already pinned official SDK container **without** reconfiguration or recompilation. The checker verifies both archive SHA-256 identities from Stage 102, extracts their uniquely named provider members, checks the selected member hash and ET_REL header, and records whether the two members are byte-identical. It checks three exact public-provider call relocations and classifies the first recognized read or overwrite of the return register on the linear fallthrough after each pair, stopping at control flow, unclassified instructions or a fixed bound. This is not whole-function control-flow analysis or a guarantee for any path. Unknown outcomes remain unresolved. No raw object or assembly dump is published by the checker.

[Reproducer](../tools/verify_agent00_tls_return_flow.py) and [workflow](../.github/workflows/agent00-stage106-tls.yml). The CI is newly registered, results pending. No historical counts incremented: 7,477 prior static/source/abstract records, five target objects and one partial link. The new replay is independent of the original primary image workflow so it avoids downloading all six images for an unrelated model. No actual race, leak, memory saving or physical P0 closure. Independent Clean-Room Firmware mandatory.

## Verified Stage 106 result

[Run 51574677122](https://github.com/decopa-eng/THERMION/actions/runs/51574677122), job 159401622076, exact head 24b6dbe07467fb4b2dd0bca6235158e87b4624eb: SUCCESS. Logs confirm 24/24 abstract ownership combinations and archive inspection PASS. Both archive members have identical SHA-256 ead442a5a43a83bcf26693d157ceb60cdbda509bd2d79fc372e1364d171421ad. [Actual receipt](agent00-stage106-ci-result.json).

| Selected call | Section-relative call offset | First fallthrough overwrite offset |
|---|---:|---:|
| pthread_key_create | 0x2a | 0x32 |
| pthread_once | 0x24 | 0x2c |
| pthread_setspecific | 0x5e | 0x66 |

The three recognized immediate overwrites of a0 without an observed intervening read corroborate the selected source-level status handling concerns. This is actual compiled member evidence, not a whole-function CFG, final application provider proof, or target reproduction of either failure. Primary cumulative suite remains 7,477; count this distinct replay (24 cases) and three archive observations separately. No runtime savings or physical P0 closure.
