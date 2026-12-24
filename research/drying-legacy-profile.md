# Stage 76 — Legacy profile branch attribution and neutral time-accounting examples

Ajan 00 / 2026-12-24. Pinned official application inputs at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](drying-legacy-profile-evidence.json). Follow-up to [Stage 74](drying-cross-version.md), [Stage 75](drying-material-cancellation.md) and [Stage 13](mode-ota-cross-version.md). Static evidence and independent arithmetic only.

## THM-MODE-016 — Five legacy profile dispatch paths

The selected public field name filament_drying_mode is materialized before the lookup in all five images. Each selected path reads a numeric candidate and tests ordinals 1, 2 and 3. Ordinal 1 reaches the local temperature-like literal 55 and 12 hours; ordinal 2 reaches 60 and 12 hours; ordinal 3 reads two configured bytes and stores them into the same working words. Both literal paths and the custom path converge on a common duration load and hours setter. The non-3 branch also reaches that join without the selected custom loads. This is local branch evidence, not complete input validation or a supported wire contract.

| Version | Profile 1 site | Profile 2 site | Common hours call |
|---|---|---|---|
| 1.0.1 | 0x42009dfc | 0x42009e3e | 0x42009e0e |
| 1.0.2 | 0x42009dfc | 0x42009e3e | 0x42009e0e |
| 1.0.3 | 0x4200aa3a | 0x4200aa7c | 0x4200aa4c |
| 1.0.4 | 0x4200aae6 | 0x4200ab28 | 0x4200aaf8 |
| 1.0.5 | 0x4200aafc | 0x4200ab3e | 0x4200ab0e |

## THM-MODE-017 — Cross-family identity and ownership

Earlier direct UI evidence in 1.0.3 and 1.0.4 associates PLA, PETG and custom with 1, 2 and 3. The five selected legacy firmware branches agree on the numeric preset values; do not extrapolate unexamined UI labels to the other legacy versions. 04.x selected canonical tokens PLA, PETG_ABS and CUSTOM match the numeric preset behavior, but its explicit start path separately supplies exact seconds and temperature (Stage 75). The selected legacy direct duration edit and startup restore also call the common hours conversion setter, distinct from selecting the preset. The observed temperature-like values are not recommendations, validated safety limits or independently adopted settings. No runtime compatibility inferred.

## THM-MODE-018 — Independent time-accounting examples

Compare the previously observed local whole-second/rebase behavior with a reference floor of total monotonic elapsed microseconds. The following finite artificial sample schedules use a zero initial baseline and no completion clamp. They demonstrate arithmetic sensitivity, not measured firmware drift or a proposed production algorithm.

| Synthetic schedule | Elapsed seconds | Rebased credited seconds | Reference whole seconds | Deficit seconds |
|---|---:|---:|---:|---:|
| exact-second | 100 | 100 | 100 | 0 |
| subsecond-divides | 100 | 100 | 100 | 0 |
| irregular-just-over-second | 110 | 100 | 110 | 10 |
| nondividing-subsecond | 333 | 250 | 333 | 83 |
| mixed | 305 | 200 | 305 | 105 |

The reference is independent of partitioning of the elapsed interval. Explicit cancellation, clock anomalies, overflow, reset and fresh permission require separate acceptance; no automatic restart or heater authorization follows from a countdown. The examples establish no device latency or thermal behavior.

Host-only verification checks four selected static groups on each legacy image and five arithmetic scenarios. No proprietary implementation, firmware bytes or disassembly distributed; no physical P0 closure, deployment or production settings. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51528749414](https://github.com/decopa-eng/THERMION/actions/runs/51528749414), job 159249733252, exact commit 3ebbaadd531e5c1f6214cf7958b6f2c7c689eafc. Completed successfully; 20/20 legacy profile groups, 5/5 synthetic timing examples and all previous regression groups passed. [CI result](agent00-stage76-ci-result.json). No physical acceptance.
