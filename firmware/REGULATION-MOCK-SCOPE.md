# WF-08 — Dimensionless numeric witness

Original host-only thm_regulation arithmetic fixture. No physical units, gains, thresholds, cadence, temperature setpoints, output scale, permit or actuator. Bounded integer input/configuration domain, explicit elapsed synthetic tick, conservative reset on denied/ineligible inputs and identity transition, bounded integral and conditional integration, no derivative or restored state. A result is a diagnostic coordinate, not a heater request. The fixture exercises counterfactual previous-request acceptance solely for arithmetic tests; the existing gate denies every request and is not wired to this module. D06 product algorithm, tuning, plant, timing and physical qualification remain open. Partial host objectives NR-09-01/02/04 and PID-03/04/06 only; no task closure. Same-agent review. Verified: [receipt](../WF08-REGULATION-REV01-RECEIPT.json), 41/41 numeric assertions per host profile. No regulation integration or physical acceptance.

## Rev02 — reference reset and consumer boundary

Reference changes reset integral and cadence baseline; negative error drains nonnegative integral even at lower saturation. The host-only MockRegulationBoundary checks fixed config/epoch, current evaluation tick, channel identity, cohort/skew/age, predecessor metadata and strict sequence/cohort/time watermarks before passing actual filtered value to the numeric witness. Structurally valid pairs are consumed even under STOP or gate denial; mode changes do not renew them. Local AUTO is the only selected synthetic label at this boundary. Actual gate result always denies, so integrated arithmetic remains zero. Pure numeric acceptance tests remain counterfactual and separate. Snapshot metadata is not authenticated and cannot by itself prove live origin; the serialized test root reads the actual provider at each call. Fixed config/epoch, no durable ownership, physical gains, cadence, concurrency or product evidence. CI pending.

## Rev03 — rejected-context isolation

[Rev02 receipt](../WF08-REGULATION-REV02-RECEIPT.json). Rejected config/reference cannot advance the inner numeric generation; reset uses only the last admitted outer generation and neutral coordinates. The boundary explicitly refuses an unexpected applied/non-inhibited gate result and unconditionally passes denial to the arithmetic witness; the current gate type has no positive result. Tests check exact inner status, both-channel watermark commit only for a complete valid pair, and every defined gate denial reason. CI pending. No live authenticated provenance, physical controller or product acceptance.

Rev03 verified: [receipt](../WF08-REGULATION-REV03-RECEIPT.json), 119/119 numeric and 90/90 mode-chain assertions per host profile. No positive permit, physical controller or target binding.

Rev04: move outer generation commitment after complete pair validation; rejected malformed or replayed samples cannot advance the generation. CI pending.

Rev04 verified: [receipt](../WF08-THERMAL-INTENT-REV01-RECEIPT.json), 122/122 numeric checks per normal and sanitizer profile. No physical binding.

Latest thermal Rev02 regression [receipt](../WF08-THERMAL-INTENT-REV02-RECEIPT.json): 122/122 numeric checks per profile.
