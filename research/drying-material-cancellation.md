# Stage 75 — Material identity, explicit duration and cancellation boundary

Ajan 00 / 2026-12-24. Pinned official 04.00.00.02 application at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](drying-material-cancellation-evidence.json). Follow-up to Stages 13, 73 and 74. Static public field names, selected operands and call relations only; no proprietary code, disassembly or binary bytes distributed.

## THM-MODE-012 — Canonical profile mapping and internal aliases

The selected ordinal getter distinguishes PETG_ABS (2) and CUSTOM (3), with fallback ordinal 1. The selected internal setter compares PLA/pla, PETG_ABS/petg, CUSTOM/custom and canonicalizes accepted input before invoking the preset helper. The preset helper checks CUSTOM first (loads the two configured byte fields), then PETG_ABS, otherwise copies the PLA token and follows the default literal route. The corresponding local temperature-like literals are 60 for PETG_ABS and 55 for PLA, with 12 hours on both selected defaults. This resolves the 04.x attribution left open in Stage 74. These observations are not safe material-processing recommendations or an approved product policy. Earlier 1.x UI ordinal evidence is consistent with the numeric mapping but does not establish equivalent legacy presets or protocol contracts.

## THM-MODE-013 — Explicit start overrides preset values

The selected material_drying command branch validates the three uppercase canonical labels, the temperature field and seconds duration (Stage 13). It then invokes the internal profile setter. After that call, the selected path computes ceil(duration_sec/3600) by adding 3599 and dividing unsigned by 3600. For CUSTOM only, it writes requested temperature and rounded hours to the selected byte fields and submits dirty mask 8. The working temperature and rounded-hour words are written on the common path for all three accepted tokens, followed by the direct exact-seconds setter and fresh timer baseline. The selected request-status words separately retain the explicit temperature and seconds arguments. Consequently a default profile helper is not sufficient evidence of the actual session parameters; explicit command values supersede the selected preset in this path. The exact live countdown is not rounded to hours at start. No claim of exhaustive writers, numeric coercion security or runtime transaction atomicity.

## THM-MODE-014 — Explicit stop is distinct from expiry

The selected breath_stop comparison reaches a helper which first invokes a selected-mode disable helper. That helper reads current mode and its enable getter; when enabled, it tail-transfers to the guarded mode setter with enable zero. The caller then reads configured rounded hours, invokes the hours conversion setter and tail-transfers to the mask-8 notification helper. There is no local check of the disable result before reloading the countdown. The outer selected stop route subsequently submits dirty mask 8. This differs from the selected expiry path (Stage 73), which clamps remaining time to zero. Do not infer pause/resume, guaranteed disable, successful durable write or physical off. The selected helper can invoke guarded state changes; actual rejection, concurrency and notification timing are unmeasured.

## THM-MODE-015 — Separate reset and independent acceptance

The selected breath_reset_params branch calls the same stop/reload helper and additional cleanup, then calls the guarded mode setter with mode 1 and enable zero, invokes the profile setter for the PLA token and submits dirty mask 8. This is evidence of a separate configuration reset route, not a complete factory erase or physical safety action. Independently specify preset identity, exact requested duration, explicit stop/cancel, display semantics, reset and fresh re-arm. Verify that cancellation and safety inhibition do not depend on a successful UI notification or persistence operation. Preserve the distinction between accepted logical changes and physical actuator state. No vendor settings adopted, no target execution, no P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host-only verifier checks twelve selected static groups. CI evidence recorded separately.

**CI execution follow-up:** [run 51527263846](https://github.com/decopa-eng/THERMION/actions/runs/51527263846), job 159244881234, exact commit 0f336b522c7a0f044b808832cf2aa407269194e9. Completed successfully; 12/12 selected material and cancellation groups and all prior regression groups passed. [CI result](agent00-stage75-ci-result.json). No runtime or physical product acceptance.

**Stage 76 follow-up:** [THM-MODE-016–018](drying-legacy-profile.md) corroborates five legacy numeric branches and duration ownership; legacy material labels limited to two previously examined UIs. Synthetic time examples are not measured drift.
