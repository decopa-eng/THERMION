# THERMION — Post-Rev724 step-by-step completion plan (01)

**Status: PLANNED_NOT_STARTED — PAUSED_BY_OWNER.** This is the current execution overlay for owner-authorized in-scope software; not another firmware revision. Canonical [machine-readable plan](spec/POST-REV724-EXECUTION-PLAN.json) and [three-round review receipt](spec/review/POST-REV724-EXECUTION-PLAN-REVIEW.json). The original [firmware plan](spec/PRODUCT-FIRMWARE-ROADMAP.json) and [acceptance matrix](spec/PRODUCT-FIRMWARE-ACCEPTANCE-MATRIX.md) remain intact.

## 1. Verified starting point

- Live input main `4ee05e43d983c202032c5af4dc7bb3a1f6ad4227`, tree `516ae6f28d6841f149bb02afb6ff7d574edd05e1`. Verified Rev724 source `2ddaf1e47bf49770b60e4da6041013fc611ddf94` and [receipt](spec/review/CANDIDATE-PRODUCT-SERVICE-DEADLINE-REV724-VERIFIED.json).
- Rev724 source 6/6 workflows, 8/8 exact jobs, record 4/4. API 37/37 including five deadline cases; native 11,030/11,030, SDK TLS 9/9. Selected C3 link-only 695120 B, remaining generated slot 353456 B, 10/10 clean outputs; asset 16340/7631 B. No device runtime, actual product or independent acceptance.
- Main CI observation at plan review: 11/12 completed exact successful jobs across main automatic rerun and prior record CI; 1 pending. Recheck current CI as S01 before firmware execution.
- 342 original tasks, 89 NR, 14 SAF, 25 AC, 33 modules, 62 port records, 18 features, 17 decisions, 24 workflow phases, 11 journeys; formal product acceptance 0/342, optimization 8/16, scoped offline 25/25, 249 historical independent dispositions pending. None of these denominators are changed by the plan.

## 2. Scope, ordering and user checkpoint

The owner removed separate routine approval for PF-08–PF-15 **in-scope original software implementation, self-review and evidence preparation**. This plan applies that instruction without creating physical/device/external/flash/OTA/eFuse, actual product build/acceptance, independent-review or release authority. USB Flasher remains excluded. The 13 original substantive gates remain OPEN.

- 24 SOFTWARE steps are eligible for autonomous software work after explicit resume, subject to their dependencies. No qualified gate blocks safe preparation. Not every step consumes a revision; reuse unaffected exact evidence, execute only substantive gaps, and record justified retained evidence.
- 8 QUALIFIED checkpoints are evidence/decision intake and closure routes only. They are not physical procedures, operational instructions or executable authorizations. No agent self-acceptance.
- X01 is a trace-only scope exclusion, never an implementation task.
- First proposed real revision after explicit continuation: **S06 / Rev725**, after S01–S05 and S24. Because the owner requested a plan, Rev725 has NOT been started.

## 3. Ordered actions and acceptance criteria

### S01 — Reconcile live baseline and exact CI

**Packet / lane:** PF-00 / SOFTWARE

**Prerequisites:** None (live baseline).

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Fetch main and compare its active index, Rev724 source receipt, record commit, workflow run heads and current worktree. Capture failed/pending versus verified results without creating a revision.

**Acceptance criteria:**

- All 3 identities (main, verified source and receipt) match live Git objects and content hashes.
- Each required source/record/main run is inventoried with job ID, exact checkout and actual conclusion; no pending run described as passed. Before first real revision, all previous required automatic main runs must be successful or explicitly resolved.

**Required evidence:** Baseline/CI manifest, immutable source links and status inventory.

**Stop / correct if:** Concurrent main change, missing receipt, unresolved failed or pending previous required main CI before a real revision, or dirty unrelated worktree.

### S02 — Make scope and feature applicability explicit

**Packet / lane:** PF-00 / SOFTWARE

**Prerequisites:** S01

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Create a proposed composition and applicability register for 18 features; split required, optional and excluded scope; identity of mock, isolated SDK, non-actuating C3 and proposed actual product profiles. Do not select real hardware or credentials.

**Acceptance criteria:**

- 18/18 features retain original condition and proposed disposition; CORE/RADIO/WEB are not silently dropped.
- Each optional item has an evidence/decision route and unavailable presentation; no actual selection invented.

**Required evidence:** Feature applicability + profile proposal, linked D07/D09/D13/D16/D17.

**Stop / correct if:** Unowned required capability, assumed actual provider or scope expansion.

### S03 — Prepare independent evidence and decision intake

**Packet / lane:** PF-15 / SOFTWARE

**Prerequisites:** S01, S02

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Normalize exact evidence intake for 17 decisions, 249 independent dispositions, 14 SAF, 5 P0 and legal/source-exposure matters; keep author verification separate from independent reviewer. Prepare missing-evidence requests as records, not physical test steps.

**Acceptance criteria:**

- 17/17 decision records have owner, scope, evidence requirement and OPEN or independently evidenced disposition.
- 249/249 historical independent dispositions remain traceable; no ungrounded closure.
- Every submitted evidence item binds source identity, scope, issuer, reviewer, validity and limitations.

**Required evidence:** Decision/independent evidence queue and missing-evidence ledger.

**Stop / correct if:** Ambiguous provenance, false independence, missing decision, secret or unqualified acceptance.

### S04 — Provenance, security and privacy inventory

**Packet / lane:** PF-15 / SOFTWARE

**Prerequisites:** S01, S03

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Refresh scoped threat/credential-flow/role boundaries and dependency/license inventory from exact selected assets, code and generated records; identify unresolved LOAD/link attribution and notices; no reference binaries or credentials.

**Acceptance criteria:**

- All retained dependency inputs and observed notices mapped to source/lock; unresolved attribution explicitly listed.
- Threat register includes stale identity, expiry, unauthorized request, secret leakage, unavailable provider, replay and downgrade; each risk has a mitigation and negative test route.

**Required evidence:** Threat/risk register, partial SPDX/notice ledger, unresolved legal queue.

**Stop / correct if:** Secret/sensitive data exposure or legal ambiguity silently treated as resolved.

### S05 — Retain verified PF-01–PF-07 and Rev724 regression floor

**Packet / lane:** PF-03 / SOFTWARE; related: PF-01, PF-02, PF-04, PF-05, PF-06, PF-07

**Prerequisites:** S01

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Select exact affected regression suite and retained proof; use current candidate SDK/native/Chromium/target evidence rather than repeating unrelated work. Preserve original asset and bounded runtime guards.

**Acceptance criteria:**

- Retain native 5515/5515 per ON/OFF, SDK TLS 9/9, API 37/37 and Moonraker 3/3, plus browser 32/20/23/50/19/26/12 and SDK preference/Wi-Fi/printer/diagnostic/maintenance evidence as applicable.
- For selected C3 changes verify actual image/slot and 10/10 clean outputs; unchanged lineage only if allowed by guard.

**Required evidence:** Exact regression matrix and applicability reasons.

**Stop / correct if:** Missing baseline, silent test removal, incorrect source lineage or target/runtime claim.

### S24 — Per-revision execution, regression and continuity guard

**Packet / lane:** PF-00 / SOFTWARE

**Prerequisites:** S01, S05

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Prepare a repeatable exact candidate/record/main CI and state-update procedure. Validate evidence before promotion; keep pending auto main reruns explicit. No revision consumed by planning-only records.

**Acceptance criteria:**

- Every candidate has exact input/main tree, diff/task IDs, source exposure, scope, tests, job/run IDs and checkout identity; no success from old or pending runs.
- All required candidate CI and record checks pass before non-force main update; verify live main receipt and explicitly log new automatic CI status.
- Only a material verified change consumes a revision, with owner stop/resume marker; failures remain same revision.

**Required evidence:** Revision execution checklist and machine-checkable result/stop template.

**Stop / correct if:** Source drift, required CI failure/pending, concurrent main, false completion, or silent revision increment.

### S06 — Rev725 candidate: prove accept-time deadline across exact SDK boundaries

**Packet / lane:** PF-08 / SOFTWARE

**Prerequisites:** S05, S04, S24

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

First proposed real software revision after explicit resume: extend deterministic isolated mTLS/SDK coverage for handshake consuming the connection budget, clock invalidity, owner expiry and late-response discard. Inspect race/partial-write behavior; implement bounded fail-closed corrections only if evidenced.

**Acceptance criteria:**

- Acceptance-time deadline is never renewed by TLS or private handoff; expired admission cannot publish success.
- Exercise at least 4 new named negative witnesses (handshake budget, invalid clock, private owner/sink expiry, late/partial response retirement) and all 37 previous API checks; each witness checks owner counts/response and retirement.
- No hard real-world latency claim; transport semantics explicitly cover already-sent partial bytes and no retry with renewed deadline.
- Test-only delay/clock faults are isolated, deterministic or bounded with a documented flake policy; assert new case markers and owner handoff/dispatch/retirement, not just absence of client bytes.

**Required evidence:** Exact source changes or targeted regression, SDK owner/mTLS case logs and source receipt.

**Stop / correct if:** Unexpected dispatch/late success, silent clock fallback, new endpoint/credential or flaky timing evidence.

### S07 — Strengthen synthetic trust and boundary lifecycle

**Packet / lane:** PF-08 / SOFTWARE

**Prerequisites:** S06, S04

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review read-only authorization and generated credential identity in existing isolated fixture; test revocation/loss, wrong scope, wrong boot, duplicate/late request and privacy. Only synthetic credentials; no network beyond test localhost/internal network.

**Acceptance criteria:**

- Each named negative scenario denies or explicitly retires and preserves inhibited owner.
- No public credential, secret, peer address or stale success in logs/response; no new mutation route.

**Required evidence:** Generated fixture test vectors, negative logs and threat trace.

**Stop / correct if:** Real credentials, external endpoint, mutation or unbounded retention.

### S08 — Prepare resilient setup and reconnect service state

**Packet / lane:** PF-04 / SOFTWARE

**Prerequisites:** S07

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Use existing SDK network owner and Wi-Fi first-run fixture for invalid generation, cancellation, loss, reconnect, stale lease and interrupted persistence. Exercise local read-only status while isolated network unavailable; avoid RF operation.

**Acceptance criteria:**

- All existing 16 SDK and 23 browser Wi-Fi cases remain; extra named fault witnesses distinguish association/IP/trust/application readiness.
- Local read-only status remains truthful; old session and interrupted commit cannot restore operational intent.

**Required evidence:** SDK/Chromium state and persistence regression report.

**Stop / correct if:** RF/device operation or fabricated connected state.

### S09 — Close provider-neutral advisory readiness gaps

**Packet / lane:** PF-05 / SOFTWARE

**Prerequisites:** S07, S08

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Audit four fixture provider families against declared identity/dialect/field semantics; test missing, malformed, stale, duplicate and reordered inputs and no provider. Keep conditional actual printer selection separate.

**Acceptance criteria:**

- 4 fixture families retain 12 projection, 41 SDK and 50 browser checks, plus targeted regressions if gaps found.
- Unavailable/unsupported fields not rendered as zero; advisory never drives control; actual compatibility remains open.

**Required evidence:** Provider fixture compatibility and negative witness matrix.

**Stop / correct if:** Actual printer/endpoint/credentials, unsupported field treated as live or thermal authority.

### S10 — Board, sensor and identity evidence contract

**Packet / lane:** PF-09 / SOFTWARE

**Prerequisites:** S03, S05

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review existing non-actuating board/HAL and sensor identities and validity interfaces. Add missing metadata-only refusal/regression checks for unknown, inconsistent and stale identities without designing a physical circuit or provider.

**Acceptance criteria:**

- Unknown/mismatched board or missing sensor identity and validity remains unavailable; no mock labeled actual.
- Evidence schema requires qualified board/variant, calibration scope, uncertainty and independent source, never guessed values.

**Required evidence:** Host/SDK identity refusal tests and board evidence intake contract.

**Stop / correct if:** New pins, circuit details, real measurements, physical provider activation or guessed limits.

### S11 — Boot, recovery and local evidence prerequisites

**Packet / lane:** PF-09 / SOFTWARE

**Prerequisites:** S10

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review existing startup, reset/identity and maintenance verification paths; improve offline evidence binding for exact image, partition, boot/security state and local read-only identity. Reuse current safe fixture.

**Acceptance criteria:**

- Wrong image, partition, board identity or missing boot/security evidence rejected/unavailable; no installed state inferred.
- No actual write/flash/OTA/eFuse; prior verified maintenance fixture invariants retained.

**Required evidence:** Offline verifier tests, exact image identity and G-P0-05 evidence checklist.

**Stop / correct if:** Real write or invented qualified device/boot state.

### S12 — Prepare non-actuating local safety and ownership regression

**Packet / lane:** PF-10 / SOFTWARE

**Prerequisites:** S10, S11, S03

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Inventory existing host/SDK simulated protections, local STOP and ownership assertions; test missing/stale/invalidated read-only evidence, denied outputs and terminal retirement within current mock profile. No actuation design, tuning or procedure.

**Acceptance criteria:**

- 14/14 SAF trace to explicit independent evidence requirements; mock assertions remain mock.
- Unknown or unqualified provider never produces valid operational claim; local STOP witness and no automatic rearm retained in existing non-actuating tests.

**Required evidence:** Safety trace, existing mock regression and negative result inventory.

**Stop / correct if:** Actual output activation, thermal tuning, bypass or claim of board safety.

### S13 — Diagnostics, resource and unavailable-state hygiene

**Packet / lane:** PF-06 / SOFTWARE

**Prerequisites:** S08, S09, S12

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review bounded event history, reset provenance, age, privacy and resource projection. Keep exact static target resource comparison distinct from measurements; add targeted tests for over-capacity, expiry and ambiguous reset.

**Acceptance criteria:**

- Prior 10 SDK/19 browser diagnostic cases remain; bounded history and invalidation tested, no invented CPU/RAM/RF values.
- Resource evidence carries source/profile/toolchain/units/availability and static-versus-measured designation.

**Required evidence:** Scoped SDK/Chromium report and static build/measurement ledger.

**Stop / correct if:** Secret or unbounded logging, unmeasured numbers shown as measurements.

### S14 — Persistence and schema compatibility regression

**Packet / lane:** PF-02 / SOFTWARE

**Prerequisites:** S05, S08, S13

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Inspect existing typed passive preferences and interrupted persistence behavior; strengthen schema/version and restart/identity mismatch tests using isolated NVS fixture only.

**Acceptance criteria:**

- Valid preference outcome distinguishes accepted, durable and notified; invalid/partial/restart never restores transient operational intent.
- All applicable prior preference cases (20 browser) remain; no real device NVS/write claim.

**Required evidence:** NVS fixture and browser parity evidence, migration/restart refusal cases.

**Stop / correct if:** Real writes, operational config, fabricated saved state.

### S15 — UI state truth and accessibility end-to-end

**Packet / lane:** PF-01 / SOFTWARE

**Prerequisites:** S09, S13, S14

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review selected embedded original-brand UI against current closed schema and unavailable capabilities; improve actual fixture display only where a concrete gap exists. Preserve approved logo and no active operational controls.

**Acceptance criteria:**

- Exact asset remains within 16384 raw / 8192 gzip bytes unless separately reviewed change; existing 32 status, 20 preference and 12 layout checks plus applicable Wi-Fi/printer/diagnostic/maintenance suites remain.
- Desktop/mobile, keyboard, stale/unknown/failure and local-owner outcome verified in Chromium; no fake numeric value or active unadmitted control.

**Required evidence:** Exact browser regression/visual evidence and target asset hash/size.

**Stop / correct if:** Brand drift, silent budget increase, false physical state or unsafe control.

### S16 — Proposed composition graph and profile exclusions

**Packet / lane:** PF-11 / SOFTWARE

**Prerequisites:** S02, S10, S11, S12, S15

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Prepare machine-checkable proposed module/port/provider manifest, not product link. Validate required providers, profile identity, acyclic ownership, explicit unavailable states and development/test code exclusion; use static analysis/negative synthetic manifests.

**Acceptance criteria:**

- 33/33 modules and 62/62 port records (stable record numbers) accounted for; graph and provider ownership checked.
- Reject missing required provider, mock-as-production, duplicate owner, leaked test hooks, unauthorized route and unreviewed optional capability.
- No admitted build, device execution or production registration.

**Required evidence:** Proposed composition, static dependency check and negative fixtures.

**Stop / correct if:** Required provider invented, product profile admitted or operational code activated.

### S17 — Offline integrated journey matrix and exact-scope contract

**Packet / lane:** PF-11 / SOFTWARE

**Prerequisites:** S16

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Bind 11 original user journeys to non-actuating fixture outcomes and remaining actual product evidence; test supported fixture transitions only, with unknown/denied states visible.

**Acceptance criteria:**

- 11/11 journeys retain original positive and negative criteria; each actual-product claim is separately OPEN.
- Fixture-supported actions have real owner result and exact source; no simulated operational success.

**Required evidence:** Journey-to-requirement matrix and isolated end-to-end regression scope.

**Stop / correct if:** Fixture treated as product, missing journey or unsupported action.

### S18 — Prepare four-lane acceptance and optimization evidence

**Packet / lane:** PF-12 / SOFTWARE

**Prerequisites:** S13, S16, S17

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Build an exact-scope intake rubric for remaining FW-03/04, RAM-03/04, CPU-03/04, WIFI-03/04 using existing checkers and 25 AC domains. Prepare comparable metadata and review routing, not physical measurement procedure or numerical limits.

**Acceptance criteria:**

- All 8 open optimization IDs retain obligations, comparison requirements and OPEN status; existing 8/16 preserved.
- All 25 AC domains account for applicable original tasks/NR/SAF and exact profile; fixtures cannot pass measured obligations.

**Required evidence:** Four-lane evidence intake schema, workload identity and acceptance matrix.

**Stop / correct if:** Unmatched workloads, guessed thresholds, unqualified metric or changed denominator.

### S19 — Offline recovery, archive verification and loss handling

**Packet / lane:** PF-07 / SOFTWARE

**Prerequisites:** S11, S14

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review source-bound verifier, quarantine package and read-only maintenance flow; strengthen wrong-scope, corrupt/missing constituent, stale receipt and interrupted/repeated recovery cases with no device operations.

**Acceptance criteria:**

- Existing 17 SDK/26 browser maintenance and offline recovery proof retained; mismatch/corruption rejects; exact offline archive recovery and 10/10 clean output equality when target affected.
- No installed image, actual rollback or security-state assertion; no binary upload.

**Required evidence:** Verifier regression, offline recovery receipt and artifact hashes.

**Stop / correct if:** Real write, binary publication, accepting wrong-source package.

### S20 — Prepare reproducible evidence/hand-over package

**Packet / lane:** PF-13 / SOFTWARE

**Prerequisites:** S04, S18, S19

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Build local quarantine evidence manifest for current non-actuating source, source/lock/toolchain, legal notices, unresolved attribution, user/support and recovery documentation. Retain actual product package as future gated deliverable.

**Acceptance criteria:**

- Hashes bind exact source/tree/ELF/MAP/BIN and notice evidence; local recovery verifies exact bytes.
- Partial SPDX/notice observations explicitly incomplete until actual legal disposition; no release or artifact upload.

**Required evidence:** Local-only manifest, reproducibility and support documentation.

**Stop / correct if:** Unreviewed legal claim, prior receipt reused for different bytes, publication or device write.

### S21 — Conditional capability applicability triage

**Packet / lane:** PF-16 / SOFTWARE

**Prerequisites:** S02, S04

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Review the original conditional feature list and optional provider choices only for justified selected requirements; record unavailable or not selected without claiming pass; no implementation of unselected extension.

**Acceptance criteria:**

- Every original conditional feature and PF-16 task has disposition, decision route and cost/risk rationale; scope remains unselected until required decision/evidence.
- No post-print heating, hardware redesign, development-board operation or external helper admitted.

**Required evidence:** Conditional feature/task decision ledger.

**Stop / correct if:** Unrequested scope expansion or optional feature counted accepted.

### S22 — Exact gate evidence intake and fail-closed applicability

**Packet / lane:** PF-15 / SOFTWARE

**Prerequisites:** S03, S04, S10, S11, S12, S21

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Prepare receipt validation and state-transition policy for all 13 gate IDs including the five P0, independent, external, product, acceptance execution, write and release. Intake previously provided evidence only; no gate closure or field action.

**Acceptance criteria:**

- 13/13 gate records remain OPEN unless actual separately authorized admissible receipts exist; reject missing issuer/scope/source/hash, expiry/revocation, contradictory evidence and circular self-approval.
- Same-agent technical review cannot satisfy G-INDEPENDENT; physical/external/write/release actions not scheduled or authorized.

**Required evidence:** Gate evidence schema, negative acceptance matrix and distinct entry-versus-exit checklist.

**Stop / correct if:** False gate closure, secret, missing proof, circular authorization or actual operation.

### X01 — Owner-excluded USB Flasher trace ledger

**Packet / lane:** PF-17 / EXCLUDED

**Prerequisites:** S01

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Retain all original USB Flasher task IDs and owner exclusion; no tool development, testing, device actions, installer or packaging. Shared firmware identity remains PF-07/PF-13 only.

**Acceptance criteria:**

- 10/10 original PF-17 tasks preserved and OWNER_EXCLUDED_NOT_PASS.
- No USB Flasher files, code, CI, release or device action in this plan.

**Required evidence:** Read-only excluded-task trace register.

**Stop / correct if:** Any USB work included or exclusion counted as PASS.

### S23 — Software readiness checkpoint before qualified composition

**Packet / lane:** PF-11 / SOFTWARE

**Prerequisites:** S06, S07, S08, S09, S10, S11, S12, S13, S14, S15, S16, S17, S18, S19, S20, S21, S22, S24

**Gate evidence required:** None for this in-scope software or trace preparation; no operation authority.

Check completed scoped work and applicable retained evidence across PF-00–PF-07 and software preparation PF-08–PF-16. Reuse exact proven unaffected evidence where admissible; keep all actual qualification open.

**Acceptance criteria:**

- Every software step has PASS_SCOPED, justified retained exact evidence, or explicit open/blocker; required open software work prevents declaring software-readiness checkpoint complete.
- All 18 packet dispositions explicit including PF-17 exclusion and PF-16 conditional; zero actual qualification credited by this checkpoint.

**Required evidence:** Scoped readiness evidence matrix, source/receipt chain and residual blockers.

**Stop / correct if:** Any required open software gap presented as complete or unauthorized claim.

### Q01 — Independent review and scope disposition

**Packet / lane:** PF-15 / QUALIFIED

**Prerequisites:** S03, S04, S21, S22

**Gate evidence required:** G-INDEPENDENT

Receive actual independent reviewer decisions and admissible evidence for applicable scope, provenance, legal and original decision records. This is an evidence intake/closure checkpoint, not self-review.

**Acceptance criteria:**

- Actual independent reviewer identity, competence/scope, exact evidence and decision for each applicable item; 249 historical dispositions explicitly accounted for.
- 17 decisions and legal/source items are closed only with admissible evidence or remain OPEN.

**Required evidence:** Independent review records and exact applicability decision register.

**Stop / correct if:** Missing G-INDEPENDENT, unresolved applicable provenance or self-attestation.

### Q02 — Qualified board, metrology, local input and recovery evidence

**Packet / lane:** PF-09 / QUALIFIED

**Prerequisites:** S10, S11, Q01

**Gate evidence required:** G-PHYSICAL, G-INDEPENDENT, G-P0-01, G-P0-03, G-P0-04, G-P0-05

Receive separately authorized qualified specialist board/variant and identity, measurement/metrology, independent protection and recovery evidence. Only evidence disposition; no physical procedure in plan.

**Acceptance criteria:**

- All PF-09 required applicable original NR/task/SAF/decision evidence binds actual board, scope and independent qualified records; five P0 ledger entries retain actual open/closed evidence.
- Unknown identity or missing required provider evidence blocks admission.

**Required evidence:** Qualified board/metrology/recovery and gate receipts.

**Stop / correct if:** Any applicable PF-09 gate open or mismatch; no substitute mock.

### Q03 — Qualified actual radio/service/provider evidence

**Packet / lane:** PF-08 / QUALIFIED

**Prerequisites:** S06, S07, S08, S09, Q02, Q01

**Gate evidence required:** G-EXTERNAL, G-PHYSICAL, G-INDEPENDENT

Receive explicitly admitted exact radio/service/credential scope and actual qualified provider/network evidence from authorized parties. Optional printer conditional; no external connection initiated by this plan.

**Acceptance criteria:**

- Applicable actual service identity, privacy/trust, availability/loss/recovery and local independence evidence meets original PF-08 acceptance; no credentials in records.
- For optional printer, exact selected model/dialect evidence or reviewed nonapplicability, never parser compatibility.

**Required evidence:** Qualified external/radio and provider admission record.

**Stop / correct if:** Any required gate open, absent exact actual evidence, unauthorized connection.

### Q04 — Qualified thermal/core and local safety disposition

**Packet / lane:** PF-10 / QUALIFIED

**Prerequisites:** S12, Q02, Q01

**Gate evidence required:** G-PHYSICAL, G-INDEPENDENT, G-P0-01, G-P0-02, G-P0-03, G-P0-04

Receive authorized qualified specialist and independent assessment of actual core/control modes and protection evidence. No activation instructions, limits, tuning or hazardous test procedures.

**Acceptance criteria:**

- All applicable PF-10 NR/tasks, 14 SAF and mode/decision obligations tied to actual evidence and independent approval; failures remain open.
- No inferred output capability, protection, local STOP or automatic rearm acceptance.

**Required evidence:** Qualified independent thermal/local protection acceptance records.

**Stop / correct if:** Any PF-10 gate open or failure; no mock/compile substitution.

### Q05 — Exact admitted product composition and journey candidate

**Packet / lane:** PF-11 / QUALIFIED

**Prerequisites:** S16, S17, Q01, Q02, Q03, Q04, S23

**Gate evidence required:** G-PRODUCT-BUILD, G-PHYSICAL, G-INDEPENDENT, G-EXTERNAL, G-P0-01, G-P0-02, G-P0-03, G-P0-04, G-P0-05

After applicable original gates close, receive admitted exact composition/build evidence, source/tree, SDK/lock/toolchain and actual selected provider manifest. Freeze the pre-acceptance product candidate; no unapproved execution in this plan.

**Acceptance criteria:**

- Applicable true product manifest and linked/retained/entry-reachable provider identities prove required selected modules and actual profile; test-exclusion evidence.
- 11/11 journeys dispositioned with exact applicable integrated case records; no fallback to mock success.
- Freeze exact candidate before PF-12; changes invalidate affected evidence.

**Required evidence:** Admitted exact composition and pre-acceptance candidate identity.

**Stop / correct if:** Missing gate or required provider, actual composition not exact, test hook retained.

### Q06 — Formal integrated product/resource acceptance

**Packet / lane:** PF-12 / QUALIFIED

**Prerequisites:** S18, Q05, Q01

**Gate evidence required:** G-PHYSICAL, G-INDEPENDENT, G-ACCEPTANCE-EXECUTION

Receive separately authorized exact integrated acceptance evidence on the frozen candidate; route failures back to affected software or qualified review and repeat only affected plus required regression. Do not run physical tests in this plan.

**Acceptance criteria:**

- 25 AC, 89 NR, 342 tasks, 14 SAF and 8 residual optimization obligations each have exact applicable reviewed disposition; excluded/conditional never PASS.
- All required selected journeys, functional/safety/trust and matched four-lane resource evidence pass; no unexplained critical defect.
- Independent acceptance binds candidate bytes; a mismatch invalidates it.
- Acceptance execution gate is entry; G-PRODUCT-ACCEPTANCE is the independent exit, never a circular entry requirement. Failure/rework invalidates affected receipt and prevents Q07.

**Required evidence:** Formal independent integrated acceptance, residual defect/optimization ledger.

**Stop / correct if:** G-ACCEPTANCE-EXECUTION or any packet gate open, failed required evidence, actual mismatched metrics.

### Q07 — Freeze actual accepted compatible recovery package

**Packet / lane:** PF-13 / QUALIFIED

**Prerequisites:** S20, Q05, Q06, Q01

**Gate evidence required:** G-PRODUCT-ACCEPTANCE, G-INDEPENDENT, G-P0-05

After formal acceptance, receive final package and actual compatible local recovery evidence, exact source/artifact/notice identity. Prepare local quarantine, not publication.

**Acceptance criteria:**

- Exact accepted bytes and scope bind package; compatibility, legal and recovery evidence independently disposed; identical hashes and approved documentation.
- No flash/write/OTA/eFuse; any content change invalidates acceptance and routes back.

**Required evidence:** Accepted final local quarantine manifest and compatible recovery proof.

**Stop / correct if:** G-PRODUCT-ACCEPTANCE/P0-05/independent open or package changes; no release.

### Q08 — Controlled release decision and handover

**Packet / lane:** PF-14 / QUALIFIED

**Prerequisites:** Q07

**Gate evidence required:** G-RELEASE, G-PRODUCT-ACCEPTANCE, G-INDEPENDENT

Record actual separate authorized release decision, exact approved scope, provenance and support; absent G-RELEASE retain quarantine. No release action executed by this plan.

**Acceptance criteria:**

- Actual owner release authorization and independent exact acceptance bind identical packaged bytes, compatible scope, legal notices and handover.
- If authorization is absent, no release creation/upload; remain blocked.

**Required evidence:** Release decision and approved handover evidence (future only).

**Stop / correct if:** G-RELEASE or product/independent acceptance open; package differs.

## 4. Complete individual acceptance trace

The [JSON trace register](spec/POST-REV724-EXECUTION-PLAN.json) contains all original IDs, task-specific acceptance text, verification IDs, requirement/safety/module relationships, original evidence route, per-task preparation and final evidence checkpoint, gate IDs and nonacceptance state. It does not replace the original specifications. Use each original task objective **and** its relevant step criteria; a scoped step PASS never means actual task/product PASS.

| Register | Rows | Route |
|---|---:|---|
| tasks | 342 | Exact individual objective + verification and final product gate |
| requirements | 89 | Original acceptance/evidence + final checkpoint |
| modules | 33 | Proposed composition, S16 |
| features | 18 | S02/S21 scope applicability |
| decisions | 17 | S03 preparation, Q01 independently reviewed |
| safety | 14 | S12 mock/preparation, Q04 independently qualified |
| ports | 62 | S16 stable port record numbers |
| workflow | 24 | S17 original task crosswalk |
| journeys | 11 | S17 fixture + Q05/Q06/Q07/Q08 actual routes |
| optimization | 8 | S18 intake, Q06 actual matching evidence |
| acceptance_domains | 25 | S18 intake, Q06 independent exact formal acceptance |

## 5. Per-revision development and quality loop

1. Read live main and verify current automatic CI and exact receipts.
2. Select the next unblocked scoped engineering step; identify material gap, exact changed paths, original task and acceptance checks.
3. Develop/test/fix; record real local and hosted exact source evidence, no independent claim.
4. Require explicit applicable regression floor and exact target/resource evidence or checker-permitted unchanged lineage.
5. Create a commit-bound verified receipt and live index updates; run record CI; compare current main and fast-forward non-force.
6. Read back exact live main and receipt; record automatic CI rerun as pending until proven. Stop at owner-authorized revision boundary.

**Failure / rework:** Fail closed, record defect and scope, preserve known-good main, fix within same revision, repeat affected + required regressions, record failed attempts; no force push or silent weakening.

**Evidence invalidation:** Any source/tree/profile/board/dependency/toolchain/asset/scope or evidence-validity change invalidates affected claims and downstream admission until exact reproving. Unaffected carried evidence needs explicit checker-permitted lineage.

**Resume/stop:** Re-evaluate open dependencies and CI on each resume. Plan order allows independent software preparation even while all qualified gates are open. Actual qualified scope cannot be started merely from this plan; absent evidence record blocker and continue other safe software. Stop when owner-authorized revision limit is reached; do not auto-start Rev725 from a planning update.

**Result record fields:** `step_id`, `revision_or_planning_only`, `input_main_commit`, `tested_source_commit`, `tested_tree`, `scope`, `changed_paths`, `source_exposure`, `original_task_ids`, `acceptance_check_results`, `evidence_sha256_and_paths`, `run_and_job_ids`, `exact_checkout_verified`, `limitations`, `failure_attempts`, `blocked_dependencies`, `next_action`, `owner_stop_state`.

## 6. Three technical reviews and corrections

### Round 1 — Completeness and original trace

**Findings:**
- Draft packet coverage omitted the owner-excluded PF-17 ledger: ['PF-17'].
- Packet-level steps alone did not preserve individual original task, verification and outcome criteria.
- Original AC, journey, port, decision and optimization identities needed exact rows rather than implied coverage.

**Corrections:**
- Added X01 as trace-only exclusion, not execution.
- Added all original task-specific completion, final evidence packet and separate operation gates; linked all remaining original registries.
- Preserved original denominators and NOT_ACCEPTED/Open states.

Validation: PASS; 30 steps; input/output SHA-256 `95d8464a9f458a8b435a3abbfd3f0457ccda8d7caec60effd62ce9e10c332754` → `9f73bba61314becdf8d5d79422b94419c8532bd94c4cf4dc5453dca20a259306`.

### Round 2 — Dependency, qualified gates and failure modes

**Findings:**
- Prior draft had no dedicated 13-gate evidence validator/intake step; collecting existing evidence and actual gate closure were too easy to conflate.
- Q05 dependencies did not name a single all-software readiness checkpoint; qualified integration could be misread as permission to omit unaffected regression lineage.
- Q06 entry versus exit and stale evidence/rework semantics needed explicit non-circular treatment.
- Deadline negative tests needed deterministic fault and owner-count evidence, not only client timeout.

**Corrections:**
- Added S22 gate intake and S23 scoped readiness checkpoint; Q01/Q05 explicitly depend on them.
- Added independent exit and source/evidence invalidation rules, failure and non-force route; test boundary fault criteria strengthened.
- Kept original 13 gates open and made G-WRITE unscheduled.

Validation: PASS; 32 steps; input/output SHA-256 `9f73bba61314becdf8d5d79422b94419c8532bd94c4cf4dc5453dca20a259306` → `b588971fb0d948ac00300d685fe8f0a4f3a35b6f139915dda1c5ca67e4b7b429`.

### Round 3 — Execution quality, resumability and exact evidence contract

**Findings:**
- The prior draft did not define a separate pre-implementation candidate/record/main promotion checklist and result schema.
- Requirement rows did not carry an explicit final evidence checkpoint.
- Topological order needed a deterministic first real revision and explicit owner stop semantics.

**Corrections:**
- Added S24 execution guard before S06; ordered 33 stable steps with no automatic revision.
- Added complete exact receipt fields, promotion protocol, resume and stop policy.
- Added requirement final evidence routes; defined mutation checker and durable review receipt.

Validation: PASS; 33 steps; input/output SHA-256 `b588971fb0d948ac00300d685fe8f0a4f3a35b6f139915dda1c5ca67e4b7b429` → `3790383e2432301efccab76468ab219177f40dccd7cdebc57e7e9ae7f3388a00`.

**Final automated plan checker:** positive plan PASS; 26/26 invalid mutations rejected (trace removal/drift, bypassed gates and dependencies, false acceptance, premature revision, missing criteria and incomplete receipt). The same check runs in development workflow CI. These are planning and self-review checks, not original product acceptance.

Run locally: `python3 -B tools/check_post_rev724_execution_plan.py --negative`.

## 7. Owner handoff

The plan is durable in GitHub and the live index; keep the existing Rev724 pause. Next explicit firmware continuation rechecks S01 and preparation requirements, then selects S06 / Rev725. Do not automatically execute Q01–Q08 or claim qualification. If actual evidence is unavailable, record the blocker and continue eligible safe preparation only.
