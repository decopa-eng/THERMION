# Ajan 99 — R002: pinned evidence review and independent validation matrix

Date: 2026-12-24. Follow-up to [R001](R001-intake.md). Status: comparative analyst quarantine; **not implementation input**.

## Scope and evidence quality

Both private source repositories were read-only. Their default branch heads matched R001, and recursive inventory responses remained untruncated (478 and 1713 entries, including directories). This round read eight documentation/evidence files at fixed commits: three build/qualification/laboratory documents from EmberCore and five resource/recovery, historical incident, ownership, ABI and research-exit documents from EmberBase. No implementation bodies, binaries, secret material, private test fixtures or executable snippets were read or transferred in this round. Some documents were inspected through bounded excerpts; exhaustive file/line review is not claimed. Private document paths, content, internal identifiers and detailed configurations are intentionally omitted from this public record. Preserve private source provenance separately under appropriate access control if required; this public note is not a reproducible private-source receipt.

THERMION public cross-check snapshot: [b5093450fb4666183a29bd50bb389fb120c7fb3d](https://github.com/decopa-eng/THERMION/tree/b5093450fb4666183a29bd50bb389fb120c7fb3d). Read requirements, open issues, README and four independent primary-firmware research records. README and requirements still retain the original prohibition; owner assignment is interpreted only as analyst-side research exception, not a change to the implementation baseline. Ajan 99 is exposed to comparative material and cannot attest to unexposed implementer status. Do not use this record as a private-product architecture or behavior specification.

## Independently formulable questions and negative-test designs

IDs extend R001. All are OPEN / analyst hypotheses; suggested tests are original abstract specifications only, not executions. Test values, representations and mechanisms must be independently selected. No new gate is imposed.

| ID | Question / distinction | Proposed independent test oracle | Existing THERMION relation |
|---|---|---|---|
| A99-029 | Can a capture distinguish successful sampling from absent/invalid observations? | In synthetic observation streams, count attempts, success, missing, invalid, transport failure separately; no fabricated zero for absence. | SAF-007, OPEN-003 |
| A99-030 | Can boot identity and temporal ordering be established before comparing measurements? | Feed missing boot identity, changed boot identity and elapsed-time discontinuity; no cross-boot aggregate presented as one run. | OPEN-001/006 |
| A99-031 | Is evidence publication interrupted or genuinely complete? | Interrupt a mock report before and after final publication; incomplete or mismatched artifact sets must not be reported as accepted. | OPEN-009, evidence quality |
| A99-032 | Can a suite summary distinguish planned, executed, failed, skipped and unexecuted tests? | Provide a passing subset with one missing prerequisite, one skipped case and one failed case; no overall acceptance. | OPEN-009 |
| A99-033 | Does an observation-only tool remain non-actuating even when inputs or replies are malformed? | Use a local mock endpoint, reject unintended operations and ensure no heater authority is exercised. No live network or device. | SAF-011, OPEN-008 |
| A99-034 | Does an image artifact prove that the installed boot chain can recover it? | Model an app accepted by a build but a boot chain with unknown rollback capability; report recovery unverified. | SAF-012, OPEN-005 |
| A99-035 | Is a retained intent after reset distinct from current authorization? | Inject power loss during simulated user/automatic requests; test against independently approved restart policy, current valid measurements and local supervisor. No reference restart rule adopted. | SAF-009 |
| A99-036 | Are a queued data copy and its referenced object's lifetime separate obligations? | Use a pure abstract event model with two distinct owner lifetimes; require separately established validity when consuming data. No SDK implementation reproduced. | OPEN-008/009 |
| A99-037 | Is successful API return sufficient to establish disposition of a particular asynchronous event? | Simulate multiple outstanding events, cancellation and no delivery; only independently established event-specific disposition can count as proof. | OPEN-008/009 |
| A99-038 | Can apparent inactivity be distinguished from admitted work still capable of accessing resources? | Model an admitted operation that has not completed, despite empty pending list; do not infer retirement from one status flag. | OPEN-008/009 |
| A99-039 | Is public C ABI stable under actual configured C++23 target compilation? | Independently verify public headers, C/C++ link and configured target symbols; reject assumptions based on host type layout or private SDK declarations. | OPEN-009 |
| A99-040 | Are resource budgets comparable rather than derived from isolated proxies? | Compare matched build profiles and workloads; identify image footprint, memory high-water, stack and latency scope separately, reporting absent measurements as unknown. | OPEN-006/009 |
| A99-041 | Does a research roadmap or historic approval demonstrate completed validation? | Audit status evidence for each asserted completion; require the actual result, its scope and applicable authority; preserve failed or unavailable results. | OPEN-010, all gates |

## Public primary evidence cross-check (independent provenance already in THERMION)

The following are existing Ajan 00 records based on official Panda Breath observations, not private reference evidence or new reverse engineering by Ajan 99. The associations support prioritization, not validation of the proposed tests.

- [Sensor status/freshness](../sensor-status-freshness.md), THM-SENS-001–004: independently recorded distinctions between status classification, role routing and acquisition-loop progress. Supports prioritizing A99-029 and R001-002/003/006; per-channel successful sampling and physical role remain unproven.
- [Reset and recovery](../reset-recovery.md), THM-BOOT-005/006 and THM-OTA-010/011: static reset classification and application rollback invocation are distinct from proven physical recovery. Supports A99-030/034/035; no automatic restart policy inferred.
- [OTA recovery validation](../ota-recovery-validation.md), THM-OTA-007–009: static read-side validation and boot confirmation observations justify failure-state differentiation; no power-interruption or actual rollback test. Supports A99-031/034 and R001-008.
- [AUTO source freshness](../auto-source-freshness.md), THM-NET-007–009: distinguishes session and timing mechanisms from field-specific freshness and actual actuation. Supports prioritizing R001-006/010/015; asynchronous retirement and current field authorization remain unproven.

## Research order / handoff

1. Resolve the explicit analyst exception versus current public baseline through independent review (OPEN-010); do not alter policy on this agent's own authority.
2. Independently derive thermal, sensor, power-loss and OTA validation criteria from primary research and official SDK contracts; retain all physical P0s.
3. Review public SDK event ownership, public ABI and configured build evidence independently, without recreating private fixtures or relying on private representations.
4. Compare the resulting evidence to the existing R001/R002 questions; deduplicate against other agents' work. Only an independent reviewer may admit independently sourced requirements.
5. Use the exact already-pinned reference revisions for later comparative document review; restrict public outputs to sanitized questions and public-source links. Do not retry historical uncertain blocked operations merely to reproduce reference results.

## Accounting

8 private documentation/evidence files consulted (bounded where necessary); 7 public THERMION files consulted; 13 additional analyst questions (41 cumulative with R001). 4 existing independent primary-research records cross-referenced. 0 new firmware reverse-engineering findings, 0 executed tests, 0 independently validated new requirements, 0 production source imports, 0 changes to other agents' files or project policy, 0 physical actions, 0 safety gate closures. No background work implied.
