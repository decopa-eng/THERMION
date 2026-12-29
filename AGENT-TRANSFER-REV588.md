# THERMION — Complete Agent Transfer Package (Rev588 baseline)

**Snapshot date:** 2026-12-29  
**Repository:** https://github.com/decopa-eng/THERMION  
**Branch:** `main`  
**Snapshot HEAD before this transfer commit:** `66a10a6d96b9f6b2abe68d7caf081bde0a922c09`  
**Last verified firmware revision:** Rev588  
**Exact firmware source/test commit:** `0acb3a999b883420c7e1e6c6c7c3be9ca5bf9368`  
**Canonical live status:** [CURRENT-PROJECT.json](CURRENT-PROJECT.json) → `active_software_first.current_execution` and root `next`.

This file is the current, agent-neutral takeover entry. It supersedes the *current-status portions* of older handovers and conversation-specific notes. Historical research, decisions, tests, receipts, commit history and prior agents' records are preserved; they are not silently rewritten. Always inspect the actual live `main` HEAD before acting. This package is a snapshot, not permission to skip that check.

## 1. Mission and complete scope

Take over the whole THERMION repository and its ongoing work: original firmware engineering, module integration, host/native testing, SDK and non-actuating target builds, CI, resource analysis, requirements and architecture traceability, research provenance, project governance, evidence receipts, backlog/state maintenance, and eventual product-preflight/release preparation within the owner's actual authorization.

THERMION is original firmware/software for the BIGTREETECH / BIQU Panda Breath chamber-heater and filter ecosystem. The design target is ESP32-C3/RISC-V, ESP-IDF 6.1.1 and GNU C++23. The repository contains a modular architecture and 342 fixed work items across 24 workflow phases. It is not a completed or accepted product.

The repository—not a previous chat, the former agent, or a narrative status message—is the durable source of truth. The owner may transfer work at any time. No former-agent approval, second-agent dependency or exclusive ownership applies.

## 2. Incoming agent role, source exposure and full project authority — read first

## Owner directive — sole-agent end-to-end project authority (2026-12-29)

The incoming agent is the **single accountable end-to-end THERMION project agent**. It has full authority to plan, decide, prioritize, implement, refactor, integrate, test, manage the repository and CI, optimize, maintain requirements/evidence/documentation, and prepare all in-scope software deliverables. Routine engineering decisions require no repeated owner confirmation. No second agent, previous-agent approval or separate coding/QA/integration/documentation agent is required.

The successor must be self-sufficient: discover remaining work, select the highest-value task, carry it through implementation and verification, fix failures, update canonical records and continue until all feasible in-scope work is complete. Same-agent reviews are permitted and must be labelled as technical self-review, never independent review.

This authority does not waive genuine safety, legal, security, licensing or independent-certification requirements. The agent must not self-assert third-party acceptance. Physical device operation, heater/fan/actuator energization, firmware flashing, eFuse writes, live external-printer/peer admission, product acceptance and release remain subject to their existing explicit authorization and safety gates. Complete all unrelated software work without waiting on those gates.

**Explicit exclusion:** THERMION USB Flasher / Windows USB Flasher is outside THERMION scope by owner direction. Do not develop, test, maintain, package, publish, release or include it in THERMION deliverables. Existing repository files remain untouched.

The owner authorizes original software development under **THM-POL-001** and software-first execution under **THM-POL-002**. For this full-repository takeover, the incoming agent is to act as an **owner-authorized original software developer / integrator with source exposure** once it reads the repository and historical research. Record that exposure honestly.

This is **not**:
- an independently staffed clean-room implementation lane;
- an independent third-party review or acceptance;
- proof that the incoming agent is unexposed;
- permission to copy or adapt Panda Breath, EmberCore, EmberBase, DragonBreath, other replacement-firmware source, vendor firmware, disassembly, private schemas, calibration tables, binaries or vendor UI/assets.

THM-POL-001 removes the separate-agent staffing requirement as a blocker for the active original-software lane only. Same-agent review is technical self-review, not independent review. The historical 249-decision inventory and old WF-02 review records remain intact and are not converted to approvals. If the owner later asks for a genuinely independent reviewer or unexposed implementer, stop this full-repository reading route for that role and use a separately approved, exact, neutral package and public contracts. A new chat, new model or new agent name does not create independence.

Maintain original authorship, source provenance, third-party license review, confidentiality and a clear boundary between implementation-neutral research, public language/SDK contracts, licensed general-purpose dependencies and THERMION's original implementation. Never re-label copied reference implementation as a dependency.

## 3. Binding owner policies and authority

### THM-POL-001 — owner-authorized original development / role switching
- Original software development is authorized; no agent is exclusive.
- Source-exposed original development is allowed; independent acceptance is not self-issued.
- No reference implementation copying/adaptation.
- Historical independent review decisions remain pending; policy does not rewrite historical evidence.
- Physical operation, product acceptance and full product admission are **not** authorized.

### THM-POL-002 — software-first execution
- Prioritize feasible original software, integration, automated tests, host/native fixtures and non-actuating target links.
- Put actual device/field tests at the end, only when feasible, applicable, separately scoped and authorized.
- Do not create impossible or owner-excluded acceptance criteria. Do not repeatedly ask for calibrated temperature measurements or physical modifications that were explicitly excluded.
- Unavailable hardware providers must be represented honestly as unavailable; never claim them functional.
- A software-only task can be closed on its relevant software evidence; that does not close product acceptance, physical gates or the entire 342-item product backlog.
- Use only standard/free GitHub-hosted runners and available free tooling. Do not add paid infrastructure or services.

### Non-negotiable safety, release and evidence boundaries
- `physical_operation_authorized=false`
- `product_acceptance=false`
- `full_product_admission=false`
- `independent_acceptance=false`
- `release_authorized=false`
- `artifact_uploaded=false`, `write_authorized=false`, `ota_admitted=false` for the selected quarantined image.
- No firmware flashing, heating, actuator operation, eFuse writes, physical modification or external producer/peer admission based on software CI alone.
- Do not infer board identity, GPIO polarity, thermal limits, sensor calibration, fan behavior, partition geometry or hardware protection from mock/link evidence.
- Preserve five physical P0 gates, 14 SAF requirements, 25 acceptance domains and their historical receipts. An owner-reported task disposition is not independent physical proof.
- Do not expose credentials, private logs, personal data, manufacturer binaries, secrets or proprietary vendor artefacts in public commits/issues.

### Owner-directed P0 scope disposition (2026-12-27)
- THM-OPEN-001: owner reports board/GPIO work complete; active repetition closed by owner direction, but physical acceptance remains unverified and no pin/polarity/reset facts may be invented.
- THM-OPEN-002: retain software control logic, fail-safe inhibition, fault latch, synthetic interlock and STOP regression.
- THM-OPEN-003: actual calibrated temperature accuracy/reference measurements removed from active plan as unavailable; retain mathematical conversion, documented-input boundaries, synthetic faults/freshness/filtering.
- THM-OPEN-004: physical modification, thermal cutout/stuck-on hardware intervention and PE/isolation measurements removed from active work; retain software fail-safe, simulated contradictory/stuck-on feedback, protective-evidence denial, STOP and fault-latch regressions.
- THM-OPEN-005: retain existing recovery-evidence reconciliation, offline image/partition analysis and synthetic update/rollback regressions.
Removed/deferred physical work is not passed. All five physical acceptance gates remain unverified.

## 4. Live project state at snapshot HEAD

### Fixed project inventory
| Item | Current recorded value |
|---|---:|
| Master research revision | 10 |
| Modular architecture revision | 02.4 |
| Workflow revision | 04 |
| Backlog revision | 01 |
| Evidence contract revision | 03 |
| Research application revision | 03 |
| Content index revision | 01 |
| Fixed original work items | 342 |
| Workflow phases | 24 |
| Workflow dependency edges | 43 |
| Logical modules | 33 |
| Runtime binding records | 62 |
| Project packages | 27 |
| Source packages | 98 |
| Acceptance domains | 25 |
| Safety requirements | 14 |
| Open issue IDs in project index | 11 |
| Optimization evidence checkpoints | 8/16 completed |
| Product tasks formally closed | 0/342 |
| Physical gates still unverified | 5 |

These are different denominators and evidence types. Do not combine them into a fabricated total progress percentage. The 33 logical modules are a catalogue, not a claim that all 33 are selected/linked/accepted.

### Live workflow position
- Primary phase: **WF-15 — selected composition / first complete mock integration**.
- Parallel active phases: **WF-10** network/trust, **WF-11** printer adapters/advisory, **WF-12** local/web/API presentation.
- Live priority: continue **INT-344-B** with concrete remaining provider lifecycle gaps and exact non-actuating integration.
- Current next action from the index: preserve security, authority and resource boundaries; do not repeat station-clock test variants without new evidence; no physical operation, external producer, flash, upload or release.
- Remaining order:
  1. WF-10/WF-11/WF-15: scheduled network runtime, explicit event/STOP wake and selected integration; do not claim unsupported providers.
  2. WF-12/WF-15: selected local/web presentation and truthful unavailable-provider behavior.
  3. WF-13/WF-19: resource instrumentation and feasible matched software optimization; actual device metrics remain deferred.
  4. WF-20: exact non-actuating build/artifact/package preparation only within existing authority; not flash or publication.
  5. WF-05/WF-16–18/WF-21–22: separately scoped device/physical/final acceptance and release only after their own approvals.

### INT-344 sub-work
- **A:** `VERIFIED_SCOPED`; isolated target link only. Receipt: [CANDIDATE-TARGET-LINK-REV344-VERIFIED.json](spec/review/CANDIDATE-TARGET-LINK-REV344-VERIFIED.json).
- **B:** `IN_PROGRESS`; non-actuating SDK/runtime/transport and selected integration. Latest verified software receipt: [Rev588 verification](spec/review/CANDIDATE-STATION-TRIAL-CLOCK-REV588-VERIFIED.json).
- **C query builder:** `VERIFIED_SCOPED`; bounded documented legacy query builder, native and isolated target link. Receipt: [API target Rev345](spec/review/CANDIDATE-API-TARGET-REV345-VERIFIED.json).
- **C local transport:** `VERIFIED_SCOPED`; synthetic-token IPv4 loopback HTTP, provider isolation and target link only. No real printer authentication. Receipt: [Snapmaker local connect Rev515](spec/review/CANDIDATE-SNAPMAKER-LOCAL-CONNECT-REV515-VERIFIED.json).
- **C external transport:** `OPEN_NOT_ADMITTED`; secure credential sourcing, admitted external transport and endpoint/peer binding remain open. Legacy plaintext token is local synthetic only.
- **C field acceptance:** `DEFERRED_NOT_VERIFIED`; real printer compatibility, actual credentials/session and device/field proof require later authorized scope.
- Product acceptance, physical operation and independent acceptance all remain false.

### Current GitHub issue/PR snapshot
- Open PR search returned no open pull requests at the snapshot.
- Open issue **#2**: “WF-05/15/16: Qualified product inputs and exact-scope admission (blocked)”. It tracks qualified board inputs, reviewed feature/provider disposition, D07/D12 applicability, independent exact-scope product admission and downstream product evidence. Its body contains older Rev261 context; always use CURRENT-PROJECT.json and newer receipts for live state.
- Issue **#1** (WF-02 independent review/staffing) is closed as superseded by THM-POL-001 for the active original-software lane, **not** as proof of independent review.
- Snapshot branches known: `main` and preserved `research/agent03-biqu`. Check live branches again. Do not delete, merge or overwrite the research branch without explicit reason and review.

## 5. Last verified software candidate — Rev588

### Exact source and record identities
- Latest verified firmware revision: **Rev588**.
- Exact source/test commit: `0acb3a999b883420c7e1e6c6c7c3be9ca5bf9368`.
- Latest verified receipt: [CANDIDATE-STATION-TRIAL-CLOCK-REV588-VERIFIED.json](spec/review/CANDIDATE-STATION-TRIAL-CLOCK-REV588-VERIFIED.json).
- Latest candidate analysis receipt: [CANDIDATE-STATION-TRIAL-CLOCK-REV588.json](spec/review/CANDIDATE-STATION-TRIAL-CLOCK-REV588.json).
- Snapshot repository `main` HEAD before this transfer: `66a10a6d96b9f6b2abe68d7caf081bde0a922c09`. Commits after the firmware source commit are evidence/index/documentation lineage corrections; they do not replace the tested firmware source SHA. The incoming agent must inspect the current HEAD and diff before assuming there is no concurrent work.
- Rev588 verification record contains exact Native ON/OFF, SDK Linux and target job IDs, image/ELF/manifest identities, source inventory and limitations. Read it rather than copying values from this summary.

### Exact CI evidence
At the Rev588 source commit, six applicable workflows completed successfully:
- Native `OFF`: 4,618/4,618.
- Native `ON`: 4,618/4,618.
- Native combined checks: 9,236.
- SDK Linux selected/TLS runtime: 9/9, exact tested commit, 11 selected markers retained, healthy publication 2/2.
- Isolated target link: 84 first-party source units, fit tests 3/3.
- Documentation, neutral specification, development workflow and independent-review-preparation checks: 4/4 successful on the later evidence/index HEAD `66a10a6...`.
- Relevant source CI run IDs: 52543124029 (native/isolated), 52543123747 (SDK Linux), 52543123847, 52543123911, 52543123770, 52543123863. Exact job IDs and sub-results are in the verified receipt.
- Final record-only correction run on `66a10a6...`: 52566813513, 52566813582, 52566813472, 52566813614, all success.

Do not say “all repository workflows passed”; these are the six applicable candidate workflows and four record consistency checks. Do not rerun them merely to repeat a known result. Rerun only when a relevant source/build/workflow input changes.

### Selected non-actuating image identity and limits
- Selected BIN: **662,336 B**, SHA-256 `6755d452764ddaed834f93770e03f710b8b64ea6e3e1f9968cb8e98bd73dcb49`.
- Selected linked ELF: **13,987,116 B**, SHA-256 `e9aa1f78b72cebdf353923cb8df1b370f2c0a1590fad5e865968f931b158c5dc`.
- Selected manifest: 16,344 B, SHA-256 `16a5b250506dd47799da3540d0f1b4c18e94d2cb8df5250b7987a59759e84efb`.
- Selected app slot from generated build table: offset 65,536 B, size 1,048,576 B, reported remaining 386,240 B.
- The 2 MiB configured flash/table values and generated slot fit are **build configuration evidence only**; device flash geometry is not verified.
- Image is unsigned/unauthenticated for product purposes; image integrity/checksum checks are not authenticity, authorization or hardware compatibility. `write_authorized=false`, `ota_admitted=false`, `artifact_uploaded=false`, `runtime_executed=false`.
- SDK: ESP-IDF 6.1.1 official commit/tag `051e4c4eb20346e043cdd47bc388fde75ff8af63`; compiler GCC 15.2.0; GNU C++23; picolibc; size optimization; ESP32-C3; container digest is recorded in the verified receipt.
- Selected manifest source inventory: 87 selected first-party units; isolated target fixture inventory: 84. These counts have distinct scopes and must not be conflated.
- Selected static web preview is a DROM asset only; network transport is not admitted. Preview gzip is 1,224 B.
- The selected target link is not a firmware runtime execution or real device boot.

### What Rev588 actually fixed
StationTrialDriver now tracks a separate monotonic owner-observation tick, checks the clock before and after invoking the witness, and permanently denies evidence/finish revival after missing, backward or expired time while retaining the exact active identity and one-shot abort cleanup flags. Native deterministic fixtures cover the boundaries. This is **synthetic clock/radio evidence**, not a real station/RF or physical clock-fault test.

### Resource evidence and interpretation
- Selected image size, tracked DRAM/IRAM/text/rodata and matched entry frames were unchanged versus Rev587.
- Matched compiler frames include app_main 432 B, network dispatch 208 B, owner advance 208 B, notification dispatch 176 B and provider check 112 B. These are individual compiler frame records, **not a whole call-chain or runtime stack bound**.
- Boot heap reporting uses sequential internal 8-bit and DMA-subset samples with a shared 10,000 µs post-call budget. Pools overlap; do not add them. It is not an atomic snapshot, hard latency bound or actual device heap measurement.
- Actual device heap, task high-water, CPU, Wi-Fi throughput/latency, power, thermal behavior and hardware startup remain unmeasured.
- Do not reopen cosmetic formatting/micro-optimization experiments without a real bottleneck or a measurable, relevant benefit. Fixed optimization checkpoint inventory remains 8/16; no denominator inflation.

## 6. Architecture, requirements and evidence map

Use these canonical documents as applicable:
- Governance and entry: [AGENTS.md](AGENTS.md), this transfer, [AGENT-HANDOVER.md](AGENT-HANDOVER.md).
- Live state: [CURRENT-PROJECT.json](CURRENT-PROJECT.json), [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md).
- Workflow: [DEVELOPMENT-WORKFLOW.md](DEVELOPMENT-WORKFLOW.md), [DEVELOPMENT-WORKFLOW.json](DEVELOPMENT-WORKFLOW.json), [WORKFLOW-EVIDENCE.md](WORKFLOW-EVIDENCE.md).
- Requirements/architecture: [spec/requirements.md](spec/requirements.md), [modular architecture](spec/MODULAR-ARCHITECTURE.md), [module graph](spec/MODULE-GRAPH.json), [module ports](spec/MODULE-PORTS.md), [research crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md).
- Neutral review material (role-restricted): [behavioral specification](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk register](spec/neutral/RISK-REGISTER.md), [verification plan](spec/neutral/VERIFICATION-PLAN.md), [WF-02 packet](spec/review/README.md), [249-row decision inventory](spec/review/DECISIONS.json).
- Research/navigation (not direct implementation source): [consolidated research](research/CONSOLIDATED-RESEARCH.md), [research README](research/README.md), [open issues](research/open-issues.md), [research-to-workflow map](research/RESEARCH-TO-WORKFLOW.md), [content index](spec/RESEARCH-CONTENT-INDEX.md), [exception inventory](spec/research-index/EXCEPTIONS.json), [research application](spec/RESEARCH-APPLICATION.md).
- Product/physical preflight: [PRODUCT-PREFLIGHT.md](PRODUCT-PREFLIGHT.md), [PRODUCT-SCOPE-DOSSIER.md](PRODUCT-SCOPE-DOSSIER.md), [OPTIMIZATION-INTAKE.md](OPTIMIZATION-INTAKE.md), [WF-05 evidence intake](spec/review/WF05-EVIDENCE-INTAKE.md).
- Main technical implementation roots are beneath `firmware/`; inspect the active CMake roots and explicit composition before changing code. Host/network/printer/web/update mock trees and the selected candidate target are separate scopes. Never assume a mock provider is the actual hardware provider.

Historical records can be stale by design. Prefer the current index and exact revisioned receipts over old narrative sections inside handover/backlog files. Preserve pinned historical records and add a new dated entry rather than rewriting history.

## 7. Efficient takeover procedure

1. Fetch live `main` HEAD; inspect all branches, open PRs/issues, concurrent commits and current workflow runs. Snapshot HEAD in your own continuity note. At the last snapshot, issue #2 remained open, issue #1 was closed as superseded, there were no open PRs, and `research/agent03-biqu` was a preserved branch; recheck.
2. Read this transfer, `AGENTS.md`, `CURRENT-PROJECT.json`, `PROJECT-STATE.md`, `DEVELOPMENT-BACKLOG.md`, then the exact current next-phase docs and latest verified receipt. Do not start by replaying the entire historical chat.
3. Record your actual role/source exposure. Under the owner-approved lane, act as source-exposed original developer/integrator; never label same-agent review as independent.
4. Reconcile the current diff since `0acb3a...` and the exact verified Rev588 record. Do not assume later record commits changed firmware source; verify with Git.
5. Select the highest-value *concrete* remaining INT-344-B provider/lifecycle gap. Use the existing declared contract and mock/unavailable provider semantics. Do not admit real credentials, peers, printer endpoints or physical radio.
6. Change only the relevant component and tests. Run the narrowest required native positive/negative regression, then applicable sanitizers, SDK Linux and selected/isolated target link only when inputs require them. Preserve strict resource evidence and the existing safety gates.
7. For each candidate, record exact source commit, diff, workflow/run/job IDs, positive and negative tests, BIN/ELF/manifest hashes, source counts, measured deltas and limitations. Do not overstate link as runtime, SDK host as physical, checksum as authenticity, or generated partition fit as board qualification.
8. Update the candidate receipt, `CURRENT-PROJECT.json`, `PROJECT-STATE.md` and backlog coherently. Keep candidate vs verified state distinct. Use atomic Git tree/commit and non-force expected-head updates; inspect HEAD immediately before writing. Never force-push or overwrite another agent's work.
9. After each material checkpoint, reread the committed files and run the relevant record/documentation checkers. If a checker fails, inspect its exact job log and fix the record or source cause, not the gate.
10. Leave the next executable action explicit. No background work promises, invented progress percentages or requests for the owner to perform ordinary software tasks.

## 8. Relevant commands and workflows

Run from repository root in a prepared environment with the documented toolchain; do not assume the new agent's local environment already has ESP-IDF configured.

Governance/consistency checks:
- `node tools/check_current_execution.cjs`
- `node tools/check_documentation_consistency.cjs`
- `node tools/check_development_workflow.cjs`
- `node tools/check_workflow_evidence_policy.cjs`
- `node tools/check_neutral_specification.cjs`
- `node tools/check_review_preparation.cjs`

Architecture/design checks (design validation only, not firmware/product acceptance):
- `node tools/check_modular_architecture.cjs`
- `node tools/check_modular_ports.cjs`
- `node tools/check_modular_policy.cjs`
- `node tools/check_modular_research.cjs`
- `node tools/check_modular_selection.cjs`

Relevant current CI workflow files include `.github/workflows/software-signed-exchange.yml`, `.github/workflows/software-sdk-tls-runtime.yml`, `.github/workflows/wf10-target-objects.yml`, `.github/workflows/wf11-printer-mock.yml`, `.github/workflows/wf12-web-target.yml`, `.github/workflows/development-workflow.yml`, `.github/workflows/documentation-consistency.yml`, `.github/workflows/neutral-specification.yml` and `.github/workflows/review-preparation.yml`. There are many historical/research workflow files; choose by changed path and required evidence, not by running all workflows indiscriminately.

## 9. Known risks and do-not-repeat items

- Do not treat stale `AGENT-00-HANDOVER.md` stage proposals or early WF-04 snapshots as live status.
- Do not claim clean-room independence or independent acceptance because a different agent has taken over.
- Do not let historic WF-02 separate-staffing wording block the active THM-POL-001 original development lane; do not erase the still-pending 249 historical decisions.
- Do not close product tasks, five physical P0 gates or final acceptance because native tests, SDK Linux, target link or docs passed.
- Do not equate generated unsigned BIN integrity/fit with authentication, device geometry, flash authority or OTA admission.
- Do not treat 8/16 optimization, 0/342 formal product tasks, 0/5 physical gates and CI counts as one progress metric.
- Do not rerun WF-03 or old desk research without a concrete new requirement.
- Do not repeat station clock variants, output-format experiments or heap-report cosmetics absent a new observed gap or measured product benefit.
- Do not fabricate actual printer authentication/session, Wi-Fi radio operation, provider readiness or physical tests. The external transport remains not admitted.
- No paid runner, paid service, external producer, flash, upload, release or physical action.

## 11. Transfer quality assurance — three review rounds plus final pass

The handover was reviewed in three consecutive same-agent technical passes, followed by a final read-back. These are documented self-reviews, **not** an independent third-party audit.

| Pass | Review scope | Findings and disposition |
|---|---|---|
| 1 — Completeness and discoverability | Project inventory, fixed task/stage/module counts, current phase, INT-344 A/B/C, Rev588 source/receipt/CI/BIN/ELF identity, open issue/branch/PR snapshot, canonical links and workstreams | Confirmed the core takeover baseline and exact Rev588 evidence. Found that the separate Windows USB Flasher workstream was not explicit in the first draft; added its repository path, build workflows, licensing and physical-flash caveat. |
| 2 — Role, governance and safety | THM-POL-001/002, source exposure, clean-room language, same-agent review, historical WF-02 issue, P0/SAF/AC and physical/product/release authority | Clarified that the incoming full-repository developer is owner-authorized and source-exposed, not an independently staffed clean-room implementer or independent reviewer. Preserved all five unverified physical gates and all negative operation/product/release permissions. |
| 3 — Cross-document and reproducibility consistency | Cross-read live execution index, Rev588 verified receipt, AGENTS, AGENT-HANDOVER, README, backlog/state pointers; checked tested source commit separately from later record/document commits | Found stale README wording that said no target firmware had been built and presented the old separate-staffing gate as current. Corrected both; clarified that Rev588 is a non-actuating target link only and not device execution or product acceptance. Explicitly excluded the Windows USB Flasher from THERMION scope by owner direction. |
| Final pass — repository read-back | Live main HEAD, new transfer file, machine-readable snapshot, README, AGENTS, handover pointers, current index/evidence identities and final docs CI | Confirmed all transfer paths and key identities match the live repository snapshot. Documentation consistency workflow passed: run 52570177289, job 162659898245. |

### Final snapshot identity
- Repo HEAD after the transfer/readme commits and before this audit-only update: `b654905ba59887691a8cbd3bb18e0409a56f405c`.
- Firmware source/test identity remains Rev588 commit `0acb3a999b883420c7e1e6c6c7c3be9ca5bf9368`; documentation commits do not change the tested firmware.
- Documentation consistency: pass, run 52570177289 / job 162659898245.
- The new agent must still re-fetch the live `main` head before making changes. This recorded snapshot is never a substitute for that check.

## 11. First assignment after takeover

Start at **INT-344-B / WF-15**, with WF-10/WF-11/WF-12 as active dependencies. Review the current network/provider lifecycle and the precise remaining open ports against live source and the contract graph. Identify the highest-value concrete gap and complete all feasible work end-to-end without another agent. Implement bounded fixes, targeted regressions, exact integration evidence and durable record updates; defer only genuinely gated physical/product items. Do not restart the project from scratch or repeat already-verified Rev588 cases.

**Definition of a good handover:** the next agent can verify the snapshot, understand exactly what is authorized, identify the current next task, find source and evidence, and resume without access to the prior conversation—while preserving every unverified physical/product/release boundary.
