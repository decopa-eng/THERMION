# THERMION — Agent 98 RP06 | Local intent, indication and diagnostic evidence boundaries

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** CLOSED-EVIDENCED — cross-domain matrix completed from targeted prior evidence; actual event delivery, primary consumer identity and physical indication remain open.

## Residual interaction

Existing Stage 65 already records acquisition, pending/publication separation, read-clear-before-admission and update-busy suppression. Stage 66 relates a selected long action to deferred marker write and restart, with no local storage-result check before next work; Stage 71 records bounded insertion and unresolved consumer. R026 has actual finite notification loss and obsolete acknowledgement witnesses; A99 R007 has observation/identity and loss accounting. Repeating generic queue or gesture fixtures is not necessary. The distinct cross-link is that an input can be consumed before admission, a successful admission need not imply downstream action delivery, and a reporting event or restart request need not imply durable or physical effect. This is an evidence-chain review, not a newly reproduced device fault.

- [button-event-lifetime.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/button-event-lifetime.md) — 27ccbf6b80cd2e2859960017d7a516c7243f2125
- [local-action-indicator.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/local-action-indicator.md) — 513306716c02a42fbda86a25a5ad29ee3596211b
- [local-action-record-ownership.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/local-action-record-ownership.md) — 3a7421e06d80807197527cc782bf9557beaa2e5c
- [update-admission-lifetime.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/update-admission-lifetime.md) — 5ced6f52206418151bcd0d36cc0e799da8c29b0d
- [notification-producer-inventory.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/notification-producer-inventory.md) — 56f92d8e84af5e244aba9f162240c0bc4ec88a59
- [agent98/R026-notification-loss.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent98/R026-notification-loss.md) — f65093d7d5646998b756c20b1afea42b842c3c94
- [agent99/R007-consolidation-diagnostics.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent99/R007-consolidation-diagnostics.md) — 1b5cd902200db5862d36aa234d289167fe410b9b

| Boundary | Distinct result to retain | Missing evidence |
|---|---|---|
| Input acquisition | Sampled value, validity, pending gesture and published event are distinct | Actual timing, bounce, held/simultaneous controls, init failure |
| Read/clear vs admission | A consumed record may be rejected or not selected by the local dispatcher | Explicit disposition of rejected, superseded and unselected intents; no presumed delivery |
| Admission vs work completion | Update generation and active-operation accounting differ from fault notifications | Independent lifecycle, cancellation, stale completion and cleanup evidence (RP04) |
| Destructive action | Deferred request, storage result, restart, configuration restoration and user-visible success are separate | Verify authority, failure and interrupted-write outcome (RP08); do not label complete factory reset from selected path |
| Mode indication | Selected mode and output-write intent do not prove actual LED state or heater/fan permission | Actual board role, independent feedback and fault presentation (RP02) |
| Diagnostic notification | Bit publication does not preserve multiplicity or prove consumer delivery | Explicit loss/epoch and acknowledgement; unresolved primary consumer with Agent 00 |
| Physical protection | Local stop intent or displayed disabled state is not independent physical de-energization | Qualified isolated response and protection; existing P0 gates |

The bounded negative consumer search remains conditional on the method. No claim of missing code or actual loss, no vendor gesture constants, UI assets, record layout or adopted behavior. No new runtime or synthetic test count. The matrix fulfills the residual RP06 cross-domain evidence objective; physical and primary discovery questions are not closed. RP07 follows.
