# THERMION / Ajan 02 — THM-A02-R001: DragonBreath review 01

24/12/2026. Owner explicitly directed DragonBreath research and reaffirmed independent clean-room firmware. This changes research priority, not the prohibition on external implementation reuse. Analyst-side secondary evidence, not independent-team clean-room attestation.

Source: https://github.com/plastikman/DragonBreath/tree/274acfdf8c6f62ed824bed2ef599a38176dcf3dc
Tree b48964c1f32e00e0c0520e376295302f3f087eb9, complete recursive inventory, not truncated. THERMION review base 90301dbc23123d05f1169abe725386e737d0e63d. Reviewed public documentation and issue bodies only; no implementation files opened, no code, curves, assets or dependency imports. Documentation contains reverse-engineering examples: excluded from implementation inputs. No independent hardware tests, builds or CI. No Prusa or Snapmaker source research; preserve Agent 01 scope.

## 17 findings: third-party observations → independent candidate requirements and tests

| ID | Priority / THM-OPEN | Reported evidence | Independent candidate / proposed verification |
|---|---|---|---|
| DB01-01 | P0 / 001 | HW: resistor-population variants, shared UART/LED and USB/actuator pins; load and ADC pins inferred; button map previously corrected | Verify each board revision, straps, pin ownership, polarity and actual reset/ROM/partial-power state using isolated bench and compile-time conflict checks. Do not adopt upstream map. |
| DB01-02 | P0 / 003 | NTC, #132: wrong rail interpretation disproved on hardware; historical segment-header/table-origin error produced +2°C at shared entries | Independently derive divider and units from primary images and measured references; test file/address arithmetic, range, monotonicity, endpoint indexing and uncertainty. No upstream LUT imported. |
| DB01-03 | P0 / 003 | NTC, SAFE, #132: corrected telemetry/regulation vs historical protection conversion diverge | Verify physical trip boundary and calibration error budget independently; sweep raw inputs, offset extremes, invalid config, discontinuities. No numeric threshold adoption. |
| DB01-04 | P0 / 001,003 | #116, #129: apparent swapped sensors; one report describes physically reversed connectors, another unverified and non-simultaneous readings | Commission physical roles before heat permission; diagnostic plausibility is not proof. Test swapped/stuck/equal/sluggish channels and ambiguous mapping; no live auto-swap. |
| DB01-05 | P0 / 002,003 | #128, #63, SAFE: reported post-cut overshoot and possible single-sample trip while output off; smoothed display obscures raw protection input | Retain immediate independent hazard protection, record raw trip inputs and sample timestamps, verify residual heat/hot-intake envelope; do not increase threshold or mask trips. Model true fast rise, spikes, missing samples and heat inertia. |
| DB01-06 | P0 / 001,003,004 | #122: idle PTC oscillation on mains vs different USB-only readings; cause unresolved | Distinguish ADC/supply/ground, mapping and actual unintended heat with independent observation. Unexplained signal inhibits heat. Model mode-dependent measurement shift and stuck-output contradictions. |
| DB01-07 | P1 / 002,003 | #95: near-target cap below equilibrium demand produced reported limit cycle, ~2°C error | Evaluate independent thermal plant models for achievable equilibrium, saturation, anti-windup, disturbance rejection, settling and overshoot; do not copy gains or caps. |
| DB01-08 | P0 / 002,008 | CTRL, API L180–241, #120: competing control actors, stale writes, browser suspension and lease expiry | Define authenticated exclusive authority, bounded freshness and explicit takeover; old sessions cannot restore heat; stale revision cannot block legitimate stop. Test race, replay, duplicates, expiry and suspension. |
| DB01-09 | P0 / 002,008 | #131: external spool change left prior AMS material active in reported case | Invalidate intent on material/source change, unknown or stale observations; test spool change, missing data, delayed packets, reconnect. Secondary lead for Agent 01, not new printer-protocol research. |
| DB01-10 | P0 / 002,005 | SAFE, PAR: persistent hazard latch separate from non-restored active heating | Distinguish fault record and intent; power loss, torn writes, read errors, failed clear and reset cannot silently authorize heat. Test interruption at each persistence boundary; verify erase and OTA semantics. |
| DB01-11 | P0 / 002,004 | SAFE, PAR: upstream session-gated fan purge does not resume on hot reboot; fault airflow differs | Independently assess residual heat, sensor loss and unintended airflow at reboot. Model hot reset, fan failure, unknown sensor and cooling hysteresis; physical requirement open. |
| DB01-12 | P0 / 001,002,004 | HW, SAFE: mains fan on/off; claimed independent bonded thermal cutoff and PTC self-limiting; fuse not thermal protection | Verify actual topology, independent cutoff rating/placement, stuck switch, fan capability and feedback. Model zero-cross loss and contradictory state. No phase-control adoption; no safety certification. |
| DB01-13 | P0 / 005,008 | API L306–331, PAR, REC: inactive-slot OTA, image identity/checksum, rollback, removable token | Require independently verified provenance and authorization; checksum/project ID not cryptographic authenticity. Test malformed/truncated image, interrupted update, incompatible rollback, boot health, active/armed/cooldown/fault state admission. No flashing. |
| DB01-14 | P0 / 001,002,005 | HIL L9–74: reported devboard physical backend exclusion, UART smoke, nonresponsive native USB app endpoint; runner confirmation not protocol authentication | Use isolated host model and independent compile/link exclusion audits; product test interfaces absent; separate host, compile, isolated bench and energized evidence. Test forbidden symbols, target identity and transport timeout. |
| DB01-15 | P1 / 007,008 | FEATURE, PAR, API: modes, timers, LEDs, filtration and diagnostics; explicit OEM parity divergences | Independent feature/acceptance matrix from owner needs and official evidence. Expose sample age, requested/effective output, constraint, boot/session and fault cause. Test read-only side effects, mode exclusion and timer bounds. |
| DB01-16 | P1 / 008 | #109: user-reported long-idle Wi-Fi disconnect | Bounded reconnect resource use, safe local operation, remote authority expiry. Simulate multi-day clock progression, allocation failure, link loss/reconnect and stale data. |
| DB01-17 | P1 / 010 | LIC, PROV: root MIT license, shared dragon-core/OpenVent lineage | No external implementation reuse even if license allows it. Record provenance and independent review before publishing code; analyst/implementer separation not attested. |

All 17 proposed verification groups NOT RUN. All P0 deployment gates remain open. No numeric constants, thresholds, GPIO polarities, timers or gains approved for implementation. Closed issues do not establish verified repairs.

## Pinned documentation provenance

Each path is under https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/ ; blob SHA:
- HW: docs/HARDWARE.md — 2f885f0a8b3c8900145bb036a610bc883c2730f3
- SAFE: docs/SAFETY.md — 5e8a6537a8a3bb834a0129795da6453fbbd619a1
- NTC: docs/NTC_CONVERSION.md — 2145bb35f24ab4d4392934d74c447882bfd3c56d (especially L3–12, 38–45, 77–111)
- CTRL: docs/control-source.md — 998d4308bb8b0ab539e78988a0633e212111f900
- API: docs/api-v2.md — 28a7b5be182bb960f8670a5c8e994e81e703c1c7
- HIL: docs/HIL.md — e931698c0f462fdb634e1e3150d1f78b69ba1a17
- PAR: docs/OEM_PARITY.md — 80d9f2c2f3a724210b7d5709efbd468e9fbe1940
- FEATURE: docs/FEATURES.md — 467de2d959cc85b33838dd94c526109295186b40
- REC: docs/WINDOWS_RECOVERY.md — a1276943cbf272d3053092469f24863e998121be
- LIC: LICENSE — 317a33f6940f4599034795cd3e42250609831865
- PROV: VENDORING.md — df26fae0506a02f56de84389d0e3b2ad0b8b4ac1

Issue body snapshots read 24/12/2026 (mutable secondary evidence): [#63](https://github.com/plastikman/DragonBreath/issues/63), [#95](https://github.com/plastikman/DragonBreath/issues/95), [#109](https://github.com/plastikman/DragonBreath/issues/109), [#116](https://github.com/plastikman/DragonBreath/issues/116), [#120](https://github.com/plastikman/DragonBreath/issues/120), [#122](https://github.com/plastikman/DragonBreath/issues/122), [#128](https://github.com/plastikman/DragonBreath/issues/128), [#129](https://github.com/plastikman/DragonBreath/issues/129), [#131](https://github.com/plastikman/DragonBreath/issues/131), [#132](https://github.com/plastikman/DragonBreath/issues/132). No independent reproduction, no issue comments read yet.

## Continuation
Cross-check NTC indexing/physical role evidence with Agent 00 primary-image research; investigate selected issue discussions and release history (not implementation patches); prioritize thermal regressions, recovery, power-state hazards and field uncertainty. Propose independent host-only fixtures. Agent 01's Snapmaker/Prusa sequencing unchanged. No source code adoption, device commands or gate closure.
