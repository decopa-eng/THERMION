# Stage 74 — Cross-version drying countdown and disabled-state boundary

Ajan 00 / 2026-12-24. Five legacy primary images at 2b9596864c24d57048f6ae2f8554dceb617c3241; 04.x compared with [Stage 73](drying-session-lifetime.md). [Structured evidence](drying-cross-version-evidence.json). Static observation only; no vendor implementation, firmware bytes or disassembly distributed.

## THM-MODE-008 — Legacy duration ownership

All five selected legacy hours setters multiply by 3600 and store to the same word read by the nearby remaining-time getter. A separate setter writes both words of the time baseline. The selected RAM addresses differ by image; this is structural continuity, not a persisted/wire ABI claim.

| Version | Remaining word | Baseline low/high | Hours setter |
|---|---|---|---|
| 1.0.1 | 0x3fc96764 | 0x3fc96758 / 0x3fc9675c | 0x4200d108 |
| 1.0.2 | 0x3fc96774 | 0x3fc96768 / 0x3fc9676c | 0x4200d01e |
| 1.0.3 | 0x3fc9bcec | 0x3fc9bce0 / 0x3fc9bce4 | 0x4200de7a |
| 1.0.4 | 0x3fc9cadc | 0x3fc9cad0 / 0x3fc9cad4 | 0x4200e600 |
| 1.0.5 | 0x3fc9cb94 | 0x3fc9cb88 / 0x3fc9cb8c | 0x4200e5f0 |

## THM-MODE-009 — Six-image elapsed-time comparison

All five legacy countdown paths sample a timer, subtract the saved two-word baseline with borrow, compare against the one-second boundary, divide elapsed microseconds by 1,000,000, subtract whole seconds from the remaining word and store the current sample as the next baseline. The same local accounting pattern was independently observed in 04.x. Fractional elapsed remainder is not retained on these selected paths. This establishes a common potential for elapsed undercount under irregular sampling, not observed drift, timing guarantees or proof of identical complete state machines.

## THM-MODE-010 — Terminal and disabled-state behavior

In all five legacy images the selected nonpositive result is clamped to zero, an active-state candidate is cleared, a level-zero command is sent through the selected GPIO wrapper, a separate enable candidate is cleared, and a further routine is called. The selected disabled-state path instead reloads configured hours times 3600, clears the active candidate and commands level zero. This is not a proven pause-and-resume mechanism. The 04.x selected expiry path differs: its reporting helper precedes local enable/policy clear (Stage 73). No actual load deenergization, fan run-on, persistence, restart policy or complete stop semantics established.

## THM-MODE-011 — Selected preset evidence and independent acceptance

The selected 1.0.4 path writes a temperature-like value 55 and hours value 12, then calls the hours setter. The selected 04.x preset helper has temperature-like values 55 and 60 converging on the same store, and the 12-hour value flows through the hours conversion path. Exact legacy material attribution and exhaustive profile table remain open; the 04.x labels were previously identified in the mode parser. These are not independent drying recommendations, thermal safety limits or production settings. Future independent acceptance must distinguish configured duration, remaining display time, monotonic elapsed time, cancellation, completion, explicit re-arm and actual safe physical state.

Host-only checker verifies selected local groups on all five legacy images and two profile anchor groups. No real elapsed time or hardware measured, no deployment, implementation or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51525415954](https://github.com/decopa-eng/THERMION/actions/runs/51525415954), job 159238873669, exact commit 483369871d1f13c3a7233a3f8466de6af86dfbe9. Completed successfully; 20/20 legacy drying anchor groups, 2/2 selected profile groups and all prior regressions passed. [CI result](agent00-stage74-ci-result.json). No measured timing or physical product acceptance.

**Stage 75 follow-up:** [THM-MODE-012–015](drying-material-cancellation.md) resolves 04.x selected material attribution, explicit parameter override, rounded/exact duration separation and distinct stop/reset paths. No physical off or legacy full profile proof.

**Stage 81 correction:** Historical `dirty_call` / `dirty_target` refer to the first reporting flag setter, not NVS dirty setter. Keys preserved for replay. See [Stage 81](legacy-dirty-producers.md).
