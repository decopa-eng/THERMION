# WF-05 — Actual-board evidence intake (desk preparation)

No physical operation authorized. This is an evidence inventory for qualified assessment, not an electrical measurement or test procedure. All nine existing task dispositions await evidence for the actual unit. Manufacturer/reference claims and source-exposed analysis are not hardware configuration. No GPIO assignment, active level, temperature limit, calibration or physical operation admitted. Do not energize, bypass protection or attempt live measurements to fill this form. A qualified professional must establish the isolated context and separately approved assessment. Keep actual evidence tied to the exact board and reviewed applicability; preserve unknowns.

| Task | Required evidence | Open decisions |
|---|---|---|
| THM-WP-HAL-01 — Actual unit identity | Actual model, hardware revision and module marking, authenticated record tied to the specific unit; manufacturer revision history is background only. | D01 |
| THM-WP-HAL-02 — Electrical role map | Qualified revision-specific net and signal identity, namespace, direction, polarity and provenance for each applicable role; candidate pin lists cannot establish the map. | D01 |
| THM-WP-HAL-03 — Resource conflicts | Qualified actual ownership record for debug, boot, console, reserved and application resources, with mutually exclusive capability disposition. | D01 |
| THM-WP-HAL-04 — Lifecycle safe state | Independent qualified evidence for startup, reset, partial power and shutdown with isolation verified; no inference from software output state. | D01, D02 |
| THM-WP-HAL-14 — Variant applicability | Actual revision and variant compatibility matrix; unsupported or unknown combinations unavailable by default. | D01 |
| THM-WP-SNS-01 — Sensor identity | Qualified channel, physical role and reference-chain identity; distinguish swapped or duplicated sensors and common errors. | D04 |
| THM-WP-SNS-02 — Acquisition accuracy | Traceable calibrated reference and uncertainty evidence for the actual acquisition chain, separately from conversion accuracy. | D04 |
| THM-WP-SNS-04 — Calibration | Independent conversion/metrology record tied to actual sensor and board, with range, units, generation and traceable reference. | D04 |
| THM-WP-SNS-05 — Measurement uncertainty | Qualified error/uncertainty envelope and applicability, including shared errors, range and approved protection margin. | D02, D04 |

The [machine-readable intake](WF05-EVIDENCE-INTAKE.json) pins prior analyst source identities and leaves actual evidence null. Physical gates remain open. Board identity, load/feedback capability, independent protection, metrology and installed flash state cannot be established by software source comparison or the previously resolved recovery incident.
