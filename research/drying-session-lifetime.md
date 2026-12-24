# Stage 73 — Drying session timebase and completion boundary

Ajan 00 / 2026-12-24. Official 04.00.00.02 application image at pinned 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](drying-session-lifetime-evidence.json). Static primary observations only; no proprietary implementation, raw firmware or disassembly distributed.

## THM-MODE-004 — Duration unit and initialization ownership

The selected parser validates a seconds argument (Stage 13 mode evidence), calls the direct remaining-time setter, samples the microsecond timer and calls a separate baseline setter. The selected local profile path instead multiplies an hours value by 3600 before storing to the same remaining-time word. Mode admission separately stores the mode-specific enable and selected active byte; a changed enabled drying selection can sample and store a new baseline. These multiple writers distinguish configured duration, live remaining time, baseline and activation. No claim of exhaustive writers, atomic session start, complete legacy parity or persistence across restart.

## THM-MODE-005 — Elapsed seconds and fractional-time boundary

The enabled mode-3 path samples a 64-bit microsecond clock. An all-zero selected baseline is initialized to that sample. The subsequent two-word subtraction includes a borrow; the local signed comparison admits positive elapsed intervals of at least 1,000,000 microseconds, then calls the signed 64-bit division candidate with that divisor. The low quotient word is subtracted from remaining time. The selected path stores the new remaining value and replaces both baseline words with the current sample. Thus the local calculation consumes whole elapsed seconds without carrying the fractional remainder to the next baseline. This can create accumulated undercount of elapsed time in a mathematical model with irregular invocation intervals; no actual timing error or maximum drift measured. Negative elapsed and short intervals do not enter this selected decrement path. Clock wrap, extreme interval handling, concurrent writers and actual scheduler timing remain unproven.

## THM-MODE-006 — Completion ordering and reporting

When the selected remaining value is no longer positive, the path clamps it to zero, calls a completion helper, then clears the active byte, mode-3 enable and both intermediate policy requests. The completion helper calls a separate routine and tail-transfers with numeric state 2 to the state reporting wrapper. The wrapper stores that state, passes the public field labels dryer and dryer_state_change to a reporting candidate, then clears the state word if it still equals the supplied value. A selected status-projection caller reads remaining time and the state word separately; on the numeric state-2 branch the projected remaining value is forced to zero. A later call on the completion route sets notification mask 8 (Stage 60). These are local software request and projection operations, not a measured physical shutdown, guaranteed event delivery or independently safe terminal state. Reporting precedes the local request clears; blocking and return behavior are unmeasured.

## THM-MODE-007 — Independent timing acceptance

Distinguish monotonic elapsed time, requested duration, display countdown, logical run enable, actual actuator state and completion acknowledgment. Independently verify irregular scheduling, fractional elapsed accounting, pause/restart semantics, clock anomalies, cancellation and completion reporting that cannot delay safety inhibition. Do not copy vendor time constants, layout or state machine as production policy. Host checker verifies selected operands and transfers only; no runtime clock, actuator, flash or physical tests. GNU C++23 / ESP-IDF 6.1.1 unchanged. All physical P0 gates open.

**CI execution follow-up:** [run 51523764195](https://github.com/decopa-eng/THERMION/actions/runs/51523764195), job 159233455287, exact commit b37090e3345087291527f56569d96e862004c6a4. Completed successfully; 12/12 selected drying session anchor groups and all prior regressions passed. [CI result](agent00-stage73-ci-result.json). No actual elapsed timing, physical off or product acceptance.

**Stage 74 follow-up:** [THM-MODE-008–011](drying-cross-version.md) compares all five legacy countdowns, selected terminal/disabled routes and preset anchors. No actual timing or physical off proof.
