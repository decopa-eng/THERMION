# THERMION — Workflow evidence and handover contract

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. Current stage WF-04 starts with a host-only non-actuating foundation; no product or physical acceptance.

Revision 03 | 2026-12-25 | Plan-only governance; no independent admission or physical authorization.

## 1. Stage readiness is not task completion or action authorization

A stage is ready for its bounded deliverable when its predecessor milestones actually have linked accepted evidence and the acting role is permitted. A task may be PARTIAL or BLOCKED while a mock or planning milestone passes. Work may run in parallel across nonconflicting modules; do not reserve an entire stage indefinitely. On unexpected takeover, reconstruct from current GitHub HEAD and actual receipts. No background execution or owner-independent physical authorization implied.

Use a short evidence record in PROJECT-STATE.md or a linked receipt for each material change:

| Field | Required meaning |
|---|---|
| Date, role, agent identifier | Actual acting role, source exposure and independent review status; no permanent exclusive owner |
| Input commit / working branch / result commit | Actual immutable source identity, scoped changed files and conflicts |
| Stage and task IDs | WF identifier and original THM-WP IDs; no new denominator |
| Status / milestone result | Distinguish NOT_STARTED, IN_PROGRESS, PARTIAL, BLOCKED, DONE, DEFERRED, NOT_APPLICABLE; milestone and task states separate |
| Selected feature/profile and board | Actual declared selection, scope decisions and board identity; unknown explicitly marked |
| Research use and review | Relevant task/source IDs, pinned report/line and applicable correction, uncertainty and scope disposition; reviewed neutral requirement/test ID and independent reviewer. Analyst-only details stay outside implementation handoff. |
| Evidence tier and receipt | Actual host/model/cross/link/runtime/physical/review, test command, exact output/CI ID, failures, limitations and hashes |
| Artifact and toolchain identity | Source commit, artifact SHA-256 (if produced), toolchain/dependency lock, feature manifest and applicable contract revision |
| Measurement context | Configuration generation, board revision, workload, instrumentation and relevant environment; no fabricated data |
| Gate/approval | Specific independent reviewer, actual qualified physical scope and authority where applicable; status alone is not permission |
| Invalidation and next action | Affected contracts, consumers, gates, reason and exact next executable step; keep failures visible |

Do not record absent information as a pass; attach a blocker and continue other unblocked work. If a feature is not selected, record reviewed applicability/scope and dependencies. For product acceptance, disposition every existing task individually; no silent deferral, and no counting non-applicable items as PASS.

## 2. Evidence progression

| Evidence boundary | What is required | What it cannot establish |
|---|---|---|
| WF-02 | Actual independent reviewed neutral handoff, role and provenance | Physical qualification |
| WF-04/06–14 | Original mock/host and public SDK work, contract tests | Target performance, safe actuation |
| WF-15 | Complete linked non-actuating mock, generated CMake/include/link evidence | Product ELF/map or deployment |
| WF-16 | Full admitted candidate link, exact artifacts and qualified preflight where relevant | Permission from build success |
| WF-17 | Separately authorized isolated target evidence and physical prerequisites | Heat-on authorization or final product release |
| WF-18 | Separately authorized qualified thermal evidence after protection, fan and sensing prerequisites | Acceptance of a later changed image |
| WF-19 | Matched measured Flash/RAM/CPU/Wi-Fi evidence and impacted regression | Savings from different features/workloads |
| WF-20 | Freeze package and exact SHA-256 manifest | Approval |
| WF-21 | Independent review of exact frozen candidate, all required acceptance sets | Physical deployment authorization |
| WF-22 | Authorized release, same exact hashes | Authority to install/use beyond scope |

Perform static resource measurement and original host investigations early; do not wait for all physical receipts to improve code that can be safely evaluated offline. Qualification of a modified product is distinct. Any change in source, artifact, toolchain, feature selection, board, configuration generation, applicable contract or measurement context triggers impact review and invalidation of receipts whose evidence no longer applies. Retain historical receipts; never silently reuse them for a different artifact. Re-run only applicable tests plus necessary whole-image and safety regressions; re-freeze before final acceptance.

## 3. Final gate coverage

- Hard gates: THM-OPEN-001–005 and THM-OPEN-010 require actual reviewed closure. All 14 SAF and 25 AC individually reviewed, no required safety waiver. Eight open optimization receipts need actual qualifying evidence or explicit reviewed applicability where genuinely outside approved scope; retain fixed 16-checkpoint denominator.
- THM-OPEN-006 (function/timing), 007 (button/LED and board), 008 (persistence/network trust), 009 (effective SDK/toolchain/full link), 011 (approved logo/accessible variant) require explicit reviewed dispositions based on admitted scope. P1/P2 is priority, not permission to ignore.
- All 342 original task IDs individually dispositioned. Required release artifacts and their exact SHA-256 hashes frozen before acceptance. No source/asset/license provenance silently omitted.
- Release artifact change requires review and requalification before publication. No automatic gate closure by a checklist, graph validator, mock or prior owner-reported unrelated recovery.

This contract is a process specification. The static consistency checks verify declarations, not actual receipt authenticity, operational permission, hardware safety or final approval.

## 4. Research traceability and receipt validity (workflow Rev04)

Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Exceptions](spec/research-index/EXCEPTIONS.json) identify 36 uncertain topic routes and 15 weak artifact links; verify relevant ones, not global prerequisites. Independent implementers receive reviewed neutral obligations only.

Pin source content and actual identity, not keyword matches or mutable main links. Context-only signals and weak routes require review before use. Record non-applicability with rationale; candidate source lists are not mandatory exhaustive reading or approval. New source/correction triggers targeted impact review of tasks, requirements, contracts, tests and receipts. Preserve earlier pinned audit hashes when navigation text changes. See [CURRENT-PROJECT.json](CURRENT-PROJECT.json).


## Safety scenario evidence routing (review supplement Rev03)

[Safety trace](spec/review/SAFETY-TRACE.md) / [machine-readable route](spec/review/SAFETY-TRACE.json) maps the 14 existing SAF tasks (owner WF-07), 31 scenarios and 103 evidence obligations to the existing stages. The first evidence-producing stage is a planning route, not a new prerequisite edge, task, or operational permission. WF-07/08/09/14 provide admitted mock witnesses; WF-15 complete mock integration and build inspection; WF-16 exact admitted build inspection; WF-17 qualified non-actuating prerequisites; WF-18 separately authorized thermal evidence only after verified WF-17 prerequisites. WF-19 invalidates and requalifies affected receipts; WF-21 dispositions every applicable scenario/tier for the exact frozen candidate. Required protection and physical gates cannot be waived or substituted by mock or prior SDK evidence. Actual evidence remains absent; independent review required. No change to 24 stages, 43 edges or 342 tasks.
