# THERMION — Ajan 02 / Agent 02 continuity

## Owner mandate — 24/12/2026
The owner assigns this workstream the persistent project-scoped identity **Ajan 02**, authorizes participation in general GitHub research for THERMION, requires all findings to be recorded in the canonical GitHub repository, and instructs continuation from a replacement chat when the current chat fills.

Canonical repository: https://github.com/decopa-eng/THERMION
Initial inspected main tree: `409bedfb4b7c6e9744934c5081107ccc45efa74d` (complete recursive listing; not a claim about subsequent HEAD). Read and push access confirmed. This file is the Agent 02 continuity entry point.

## Coordination and proposed research lane
- Ajan 00: primary official Panda Breath firmware analysis. Read [handover](../../AGENT-00-HANDOVER.md).
- Ajan 01: auxiliary ecosystem and printer interoperability research; current Snapmaker scope, Prusa deferred until explicit owner command. Read [handoff](../agent01/HANDOFF.md). Do not circumvent that sequencing.
- Ajan 02: complementary general GitHub research. Initial proposed lane: official ESP-IDF v6.1.1 / ESP32-C3 SDK and C++23 feasibility; reproducible host/target compile-only verification; thermal-control, sensor validation, fault supervision, bounded resources, persistence and secure recovery design evidence from independent upstream sources. Focus on unanswered questions rather than duplicating existing work. Specific priorities can be revised by the owner.
- Baseline: [project README](../../README.md), [research index](../README.md), [open issues](../open-issues.md), [draft requirements](../../spec/requirements.md).
- No consultation or incorporation of EmberCore, EmberBase or other replacement firmware implementations. No copied third-party implementation code or vendor binary/disassembly distribution; separate observation, inference and independent requirements. Do not claim strict independently staffed clean-room attestation.

## Evidence and publication protocol
1. Read current main HEAD, this file, other agents' handoff records, and affected research before selecting a task. Check for concurrent additions and avoid duplicate investigation.
2. Prefer official upstream repositories and exact immutable commits/tags; record source URL, SHA, path/line anchor, license where relevant, retrieval date, and scope. Identify uncertain, inaccessible and contradictory evidence separately.
3. Store original analytical reports and machine-readable evidence under `research/agent02/`; use stable IDs (e.g. THM-A02-R001) and distinguish STATIC / INFERENCE / OPEN, proposed tests, and observed results. Record negative findings and unresolved gaps. Never publish credentials, private telemetry or sensitive device data.
4. Prefer independent minimal reproducible tests and pin test inputs, commands, toolchain versions and observed outputs. No claim of execution unless actually executed. Do not introduce paid execution, secrets or self-hosted runners on the public repository. Use host-only or compile-only research where authorized; no deployment or energized-load tests.
5. Use additive, isolated paths and non-force commits; re-read new files at their commit SHA and preserve other agents' work. If shared-file edits are needed, refresh the latest content first and avoid overwriting concurrent changes. Update this handoff with completed stages, evidence pointers, verified test state, open gaps and the next useful step.
6. Chat communication: concise actual status; detailed research findings belong in GitHub. Do not claim asynchronous work, full coverage, successful tests or hardware compatibility without evidence.

## Safety and project boundaries
Research only at onboarding. No target firmware flashing, OTA, eFuse changes, device commands, hardware energization or P0 closure. All physical safety and deployment gates remain open per the canonical backlog. SDK tag availability is not a successful target build. C++23 and ESP-IDF 6.1.1 are owner-selected targets, not confirmed integration results.

## Initial state / next session
- Onboarding: repository metadata and complete tree inspected; read both agents' handoffs, project README, research index, open issues and requirements at the inspected snapshot.
- No new upstream technical findings, build, CI or hardware tests in this onboarding stage.
- Next proposed stage: THM-A02-R001, audit official ESP-IDF 6.1.1 target/toolchain/C++23 feasibility and identify exact source/build evidence needed for THM-OPEN-009. Cross-check current records before beginning; avoid duplicating prior SDK tag verification.
- In a replacement conversation: identify as Ajan 02 for THERMION, fetch current main HEAD and read this file; resume unfinished work using recorded evidence, not assumed historical state. The owner need not reconstruct the prior chat.

## Stage THM-A02-R001 — DragonBreath 01 (24/12/2026)
Owner explicitly reaffirmed independent clean-room firmware and directed DragonBreath research before SDK-first work. Public documentation and issue bodies only; no implementation source files opened, no external code, table, asset or dependency incorporated. [Report](dragonbreath-01.md), source commit 274acfdf8c6f62ed824bed2ef599a38176dcf3dc, THERMION report commit 0f492acd17d4bebf1cd87a3e00cb02f26d77362e. 17 candidate findings, 11 pinned documentation sources, 10 issue bodies, 17 proposed verification groups, zero tests/builds/physical operations. Next: selected issue discussions and release history (no implementation patches), independent official BIN cross-check with Agent 00, host-only verification proposals. Agent 01 sequencing unchanged. All P0 gates remain open. Strict independently staffed clean-room separation not attested.

## Stage THM-A02-R002 — DragonBreath 02 (24/12/2026)
Scoped public secondary-evidence pass completed. [Report](dragonbreath-02.md), verified report commit `1649e4da3d95699c9f57e8684bd2e7913d5be884`. Inventory: 61 releases, 137 issue/PR entries; selected notes and discussion excerpts; 12 follow-up findings (29 total records including R001, not unique defects), six proposed host-only verification groups. Latest stable v1.1.22, published 23/12/2026. No full source/patch review, no external code reuse, no tests or hardware execution. Physical protector rating, sensor conversion and identity, primary BIN compatibility/recovery and independent validation remain open; no P0 closure. Next: official ESP-IDF/toolchain feasibility coordinated against current main; no new replacement-firmware audit without owner direction. Preserve Agent 01 printer research order and independent clean-room constraints.

## Stage THM-A02-R003 — Cross-evidence and synthetic counterexamples (24/12/2026)
Owner requested continued deep research. [Report](dragonbreath-03.md), verified commit `7b07f62caf7cbfcda0b217e9cbb81b7120ce2e1c`. Sixteen selected issue/PR body snapshots, twelve cross-source follow-up findings, current primary-BIN reports cross-checked (not independently decoded), official Espressif async socket ownership fix commit confirmed. Original [model](dragonbreath-03-model.js) and [results](dragonbreath-03-results.json): 4096 logical combinations, 198 dimensionless thermal combinations, 20 shared-bias combinations, 3 internal consistency checks PASS in V8. Not actual firmware tests, target build or plant calibration. 41 cumulative records including refinements; no external code/patches imported. Next official ESP-IDF 6.1.1 toolchain and independent fault-transition/persistence research; physical P0 gates, full freshness semantics and exact recovery remain open. Preserve other agents' scope. Status only in chat.

## Stage THM-A02-R004 — GPIO / pin audit (24/12/2026)
Owner prioritized pin analysis and explicitly allowed standard free hosted GitHub runners when necessary. [Audit](pin-audit-01.md), verified commit `7df7ef25a4bcb6f88fe2bb83f73500ea72dc1dc6`; 22 GPIO IDs reconciled, 12 follow-up findings, 53 cumulative records (overlapping). Espressif official power-up GPIO18 high-pulse typical 50 us and strap/USB/ADC/JTAG/UART constraints verified; physical activation unproven. [Model](pin-audit-model.js), [results](pin-audit-results.json): 301 abstract combinations, 5 consistency checks PASS in V8, no runner necessary or used, no firmware or hardware test. No source reuse, no production map approved, physical P0 gates remain open. Next: official module pad/revision evidence, SDK GPIO/ADC/interrupt contracts and isolated host/compile-only verification; coordinate with Agent 00. Status only in chat.
