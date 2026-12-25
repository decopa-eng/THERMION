# THERMION — Current project state and continuity ledger

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. Current stage WF-04 starts with a host-only non-actuating foundation; no product or physical acceptance.

Last updated: 2026-12-25 | Input baseline: `637cf830e5c65ac04ff0c75e3ac3083c36d2bcfa` | Acting role: Ajan 00, source-exposed analyst/developer/technical self-review. **No exclusive agent assignment.** Always inspect live main HEAD; this field identifies the input, not the commit containing this document.

## Current phase

WF-01 draft and WF-02 review preparation Rev08 verified. Current analyst classification: 36/36 historical topic routes and 15/15 historical supporting links; independent disposition pending. See [classified source review](spec/review/TARGETED-SOURCE-REVIEW.md). No independent acceptance or product evidence. WF-03 bounded SDK feasibility complete; WF-05 desk intake prepared (0/9 qualified actual-unit observations); WF-23 conditional only. Historical next action was actual independent WF-02 reviewer disposition. THM-POL-001 now authorizes WF-04 original host development without separate staffing. No product candidate or physical admission. Earlier phase notes below are historical context.

Targeted desk research complete in bounded scopes; research master Rev10 and workflow Rev04 are current. See [current project manifest](CURRENT-PROJECT.json). Historical transition to independent implementation admission superseded by THM-POL-001. Original host-only application subset now exists; no full target link, measured product optimization or deployment. Prior owner-reported separate bootloader recovery incident closed; last reported installed firmware before closure was DragonBreath, post-recovery identity/readback not supplied. No implication of THERMION recovery gate closure or hardware authorization.

## Progress

| Track | State | Evidence |
|---|---|---|
| Agent 00 | 143 stages recorded | [Unified catalogue](research/CONSOLIDATED-RESEARCH.md) |
| Agent 01 | Targeted discovery complete; actual compatibility open | [Master](research/agent01/CONSOLIDATED-RESEARCH.md) |
| Agent 02 | R027 structural audit recorded; AC 0/25 accepted | [Master](research/agent02/CONSOLIDATED-RESEARCH.md) |
| Agent 98 | 8/8 desk, 8/16 optimization evidence | [R062](research/agent98/R062-final-receipt-verification.md) |
| Agent 99 | 12/12 bounded desk packages | [R015](research/agent99/R015-closure-delta.md) |
| Architecture design | Rev02.4; 33 modules / 62 runtime records; 5 suites / 130 negative cases | [Design receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json) |
| Workflow and research application | Rev04; 24 stages / 43 edges; 98 source packages; 4 suites / 77 negative cases | [Research receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json) |
| Development backlog | 342 enumerated outstanding entries (includes overlapping acceptance and conditional work) | [Backlog](DEVELOPMENT-BACKLOG.md) |
| Safety | 14 draft SAF; 0/5 P0 closed | [SAF](spec/requirements.md), [gates](research/open-issues.md) |

## Current blockers and next actions

| ID | State | Exact next action |
|---|---|---|
| THM-OPEN-010 / CR-01–08 | OPEN; role separation not yet attested | Obtain actual independent reviewer and unexposed implementer role/exposure attestations, disposition the existing candidate and exact approved subset; do not repeat verified analyst preparation without a material new finding. Owner may assign a different agent without notice. |
| THM-OPEN-009 / SDK | Bounded SDK-only final link, detailed audit and copied-ELF repeat verified | After admission produce exact product ELF/MAP/BIN and dependency/ABI/license receipts, raw artifact reproducibility and matched runtime evidence. Do not repeat SDK baseline. |
| THM-OPEN-001–005 | OPEN P0 deployment gates | Qualified isolated physical evidence and reviews; no heater-on testing until fan/airflow and protections verified. |
| THM-OPEN-006–008/011 | OPEN | Close relevant functional, timing, hardware and UI gaps during scoped development. |
| FW/RAM/CPU/WIFI product receipts | 8 open | Obtain matched full link, runtime and physical evidence after admitted implementation. |
| A01-GAP-01/05 | Conditional archive/provenance gaps | Reopen only with verified new evidence; do not block general development. |

## Ownership and latest decision

2026-12-25: owner clarifies that other agents may be used and work may be handed over without advance notice. Ajan 00 is not exclusive. All agents must be able to continue from GitHub alone, subject to scope and clean-room roles. This supersedes any single-agent-only interpretation of the earlier assignment, not clean-room or safety requirements. No current exclusive reservation; no new firmware work in this documentation commit.

## Current execution receipt

- Documentation synchronization: input `afa76e7bbe32b065935e6723168c1404338882b9`. No product tasks closed. Existing architecture and research snapshots retained. See [document review](DOCUMENTATION-REVIEW.md) and [current project manifest](CURRENT-PROJECT.json).
- Historical next action at that input: WF-01 neutral requirements and public SDK/desk preparation. Superseded by current phase and manifest above.

## Historical execution receipt — original backlog transcription

- Task: establish agent-neutral continuity and transcribe previously supplied full backlog.
- Input: `9d5e5a336c7b81ae13fee81f74fd60864b741969`, branch main.
- Changes: AGENTS.md, DEVELOPMENT-BACKLOG.md, PROJECT-STATE.md, README.md, AGENT-00-HANDOVER.md.
- Verification planned for commit readback: exact count and unique identifiers; root entry links and policy preserved. No compilation or physical tests claimed.
- Next: select CR-01–08 tasks and public-SDK-only non-actuating feasibility; document role admission and neutral requirements before any product implementation. No need to ask owner for routine coding or evidence collection decisions. Physical access and explicit policy changes remain separate.

## Resume record template (append or replace compact current receipt, link old commits)

Date / agent and role / input HEAD / branch or PR / task IDs / status / changed files / actual test results + links / blockers and scope / next action / artifact hashes / review and safety boundaries.

## 2026-12-25 — Latest execution receipt: portable takeover, unified research audit, modularity

- Input main: `1b6554d11a9c50ed2daf06710a7459ee06b28a08`. Owner requested standalone Markdown handover, single systematic detailed research file and fully modular firmware.
- [Portable handover](AGENT-HANDOVER.md) is the agent-neutral executable entry directive. [Research master Rev 08](research/CONSOLIDATED-RESEARCH.md) adds primary and extended Agent 98 findings and a complete pinned inventory of 909 research files (359 Markdown), 175 tools/workflows. Tree/path coverage is not a raw-content or test replay claim. Preserve original evidence.
- [Modular architecture](spec/MODULAR-ARCHITECTURE.md) is now mandatory design direction: explicit versioned contracts, private state, acyclic dependencies, output authority isolation, provider substitution and regression evidence. Names/layout proposed pending independent review. No modular code or build demonstrated.
- Backlog stays at 342 entries; modular acceptance criteria mapped into existing tasks, no denominator inflation. All existing clean-room and P0 gates remain open; no physical operations or new product test.
- Next: CR neutral handoff and actual independent lane, component contracts/dependency graph and non-actuating SDK feasibility/host tests. Preserve all current evidence and owner decisions. Any agent may continue without prior-agent approval within the established policy.

- Readback audit: 1084/1084 exact path/blob/size triples matched the pinned pre-update tree (909 research + 175 supporting files); no duplicates or missing rows. Standalone handover file matches the delivered Markdown byte-for-byte (Git blob 043fa02ddbfb7449dabf5d8df3177051c6a7272e). Compact non-report inventory paths without removing records. No new compilation, tests or firmware implementation.

## 2026-12-25 — Modular architecture iterative refinement

- Input `70e08c7680482dd46defd92b4992d80eae3a8ad5`; Rev 01 reviewed, Rev 02 design proposes 33 logical components. [Architecture](spec/MODULAR-ARCHITECTURE.md), [graph](spec/MODULE-GRAPH.json), [review](spec/MODULAR-ARCHITECTURE-REVIEW.md), [receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json).
- Actual declared graph baseline passes; 31/31 negative mutations rejected in review environment. GitHub workflow added, runner outcome not yet verified. No product source, target build or hardware operation.
- Next: independent neutral contract review and admitted implementation; verify real generated dependency/include/link graph, capability ownership, lifecycle and resource budgets. Existing 342 tasks, 8/16 optimization evidence, all P0 and clean-room gates unchanged.

- Rev 02.1 follow-up: committed graph independently rechecked using topological elimination (3/3 acyclic, exclusive raw backend). Added [runtime ports](spec/MODULE-PORTS.md) and declarative checker; 26/26 negative runtime-binding cases rejected. Total 57/57 design mutations rejected; not product tests. CI run for combined checks not yet verified. No changes to backlog counts or acceptance gates.

- Rev 02.2: graph + port CI verified at `b3f9213fbf1fba05cab09032ff414acdefc93e23`: [run 51700700905](https://github.com/decopa-eng/THERMION/actions/runs/51700700905), 57/57 rejected mutations, two passing checkers. Added exact reviewed dependency/profile policy and 17 essential port rules (20/20 additional negative cases rejected in review environment); pinned official checkout v7.0.1 Node24 action. Combined 77 declared design mutations; combined CI not yet verified. No product acceptance or new hardware/target execution.

## 2026-12-25 — Rev 02.2 final design verification

- [Final CI run 51700953136](https://github.com/decopa-eng/THERMION/actions/runs/51700953136), job 159821959931, tested commit `6631745f2f3622365fa39520fcaa51f35259e4a5`: completed SUCCESS. Verified actual checkout and log: three passing suites, 77/77 negative mutations rejected, zero warning markers (50,541 characters). Pinned checkout v7.0.1 Node24 resolved previous deprecation warning. This supersedes earlier CI-pending status.
- [Architecture receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json) records seven review/refinement passes and final CI verification. 33 logical modules, three profiles, 39 proposed runtime binding records. Three declared graphs acyclic; raw actuator backend excluded from both mocks, only output gate consumes it in candidate. No product-code or deployment claim.
- Bounded design review closed; no further concrete design-level defect found within these checks. No perfection claim; actual independent review, contract implementation, generated dependency/include/link checks, runtime timing/resource measurements and physical safety validation remain open. Preserve 342 backlog entries, 8/16 optimization checkpoints and P0/clean-room gates.
- Next action: independently reviewed implementation-neutral contract and non-actuating SDK/host feasibility, then actual admitted component implementation and measured evidence; avoid redundant design-only replay.

## 2026-12-25 — Research-aligned modular architecture Rev 02.3

- [Crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md) maps 25/25 AC domains, 10/10 provider principles, 8/8 outstanding optimization receipts; all remain open. 33 components preserved; runtime records 62 including 23 new records. [Ports](spec/MODULE-PORTS.md), [architecture](spec/MODULAR-ARCHITECTURE.md).
- 29 new negative declaration cases rejected in review environment; 106 combined cases pending actual CI. No product source, build, physical operation or independent review. Next: read actual CI, verify committed graph and crosswalk, then independent admission and implementation-specific tests.

- Rev 02.4: [selective composition](spec/MODULAR-SELECTION.md) closes design-level gap between full candidate and optional subsets. 7/7 positive, 24/24 negative cases in review environment. Combined 130 negative design fixtures; actual CI pending. No product config or acceptance. 33 modules, 62 runtime records, 342 backlog items unchanged.

## 2026-12-25 — Rev 02.4 final research-aligned design verification

- [Final CI run 51701800722](https://github.com/decopa-eng/THERMION/actions/runs/51701800722), job 159824736385, tested commit `f4ba2bead2c90a5ed9bdce53a4038a13c55fb088`: SUCCESS. Actual log verified: checkout identity, 5 passing suites, 130 rejected negative fixtures, 7 accepted subset projections, zero warning markers (78,861 characters).
- Crosswalk readback: 25/25 AC domains open, 10/10 provider principles, 8/8 open optimization receipts. Exact source snapshot and primary 12 domains, Agent99 12 package-to-AC mappings, Agent98 12 residual package IDs recorded in [receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json). This is consolidated research traceability, not full raw artifact reread or new OEM analysis.
- 33 logical modules, 62 runtime records, 115 profile/port pairs, no duplicates. Selected design projections: offline 19, radio 20, provisioning 22, single printer examples 24, web 25, full 33. No measured footprint savings or admitted feature configuration. 342 backlog entries and existing SAF, P0, AC, optimization and clean-room gates preserved.
- Bounded research-informed design review closed within tested declarations; next useful work is independent reviewed neutral handoff, actual selected SDK build/contract enforcement and measurements. No guarantee of perfection, product behavior or hardware safety. Do not repeat static checks absent a concrete gap.

## 2026-12-25 — Master execution workflow Rev 01

- Input `7bf7ab47dc265b08c9f7c5f5f94788168ad26f56`. [Workflow](DEVELOPMENT-WORKFLOW.md), [graph](DEVELOPMENT-WORKFLOW.json), [review](DEVELOPMENT-WORKFLOW-REVIEW.md), [receipt](DEVELOPMENT-WORKFLOW-RECEIPT.json): 24 stages, 342/342 existing tasks assigned once, 43 edges, acyclic; 26/26 negative fixtures rejected in planning environment. Hosted CI pending. Consolidated five-agent research and DragonBreath/DragonCore AC reviewed; no raw corpus reread or direct source reuse.
- Next ready: WF-00 continuity, WF-01 neutral specification/risk, WF-03 public SDK feasibility only on concrete gaps, WF-05 desk bench preparation, WF-23 conditional only as applicable. WF-02 actual independent admission remains OPEN before product implementation. Physical/target/release scope not authorized by this plan. All 342 task statuses unchanged, all SAF/P0/AC and eight product optimization receipts remain open.

- Workflow Rev 02: refined evidence tiers WF-15–18, early non-actuating optimization, full eleven issue dispositions and frozen artifact invalidation. [Evidence contract](WORKFLOW-EVIDENCE.md). 15/15 additional policy mutations rejected in review environment; 41 combined pending hosted CI. No product status or gate change; 24 stages, 342 tasks.

## 2026-12-25 — Workflow Rev 02 final verification

- [Run 51702894312](https://github.com/decopa-eng/THERMION/actions/runs/51702894312), job 159828302143, tested commit `e5db21afdf1b8609860cc29fc4d8804ea0d645e6`: success, actual log and checkout verified, two passing suites, 41 rejected negative fixtures, zero warning markers. [Receipt](DEVELOPMENT-WORKFLOW-RECEIPT.json) and [review](DEVELOPMENT-WORKFLOW-REVIEW.md) updated. 24 stages, 43 acyclic dependencies, 342/342 unique Markdown and JSON task IDs, eleven issues, unchanged 342 unchecked backlog entries. REL-14 remains explicitly pending WF-22 publication during WF-21 acceptance.
- Next available: WF-00 continuity, WF-01 neutral specification and risk work, WF-03 use existing SDK evidence/research only for concrete gaps, WF-05 desk bench preparation, WF-23 conditional. WF-02 independent admission remains open before product implementation. No physical authorization, new product build or acceptance. Do not repeat plan checks without relevant changes; apply the workflow to actual work.

## 2026-12-25 — R027 and workflow Rev03

[Dragon R027](research/agent02/dragon-structure-r027.md), [master Rev09](research/CONSOLIDATED-RESEARCH.md), [360 research routes](research/RESEARCH-TO-WORKFLOW.md), [workflow Rev03](DEVELOPMENT-WORKFLOW.md). 27 reference component routes, 36 pinned anchors, 14 domain reviews; existing 22 GPIO/15 pad research reconciled with direct header/docs. 19 new negative cases rejected in review environment; hosted CI pending. Title navigation is not complete content audit. 342 tasks, 24 stages, 43 edges, 33 THERMION modules unchanged; no product/physical closure. Next verify CI, then WF-01 neutral specification within permitted role.

- R027/workflow Rev03 follow-up: direct topic review for five ambiguous reports; no general triage entries remain; every referenced task's actual primary stage added and release provenance WF-22 mapped. Checker adds three negative cases (22 total research-routing; 63 total workflow); hosted CI pending. Source navigation still distinct from independent semantic admission.


## 2026-12-25 — Research-aligned workflow Rev03 verified

[R027](research/agent02/dragon-structure-r027.md) and [research register](research/RESEARCH-TO-WORKFLOW.md) are the analyst reading points. The prior R004/R005 22 GPIO/15 pad evidence was already present; now reconciled against pinned upstream board declaration and documentation. 13 Breath + 14 Core component routes, 36 pinned anchors, 14 domain findings; 360/360 research Markdown input path/blob/size records match the pinned tree. 34 catalogue navigation, 294 title-based routes requiring actual source review, 27 Agent02 topic routes and 5 directly rechecked ambiguous topics; zero unrouted entries. Every referenced task owner stage is included and all 24 stages have research routing. No full content reread, physical confirmation, new scope or independent admission.

[CI 51704645804](https://github.com/decopa-eng/THERMION/actions/runs/51704645804), exact tested commit e22dba786750c8fb38a0925f3c6bc44f282ac4e4: 3/3 passing suites, 63/63 negative cases rejected, 0 warning markers. [Receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). 342 tasks, 24 stages, 43 dependencies and 33 logical modules preserved. No product task or acceptance gate closed. Next: WF-01 neutral requirements within permitted analyst lane, then actual independent WF-02 review/admission. Do not repeatedly reopen desk research without a concrete gap.


## 2026-12-25 — Rev04 research application and content audit verified

[Task matrix](spec/RESEARCH-APPLICATION.md), [content index](spec/RESEARCH-CONTENT-INDEX.md), [receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json), [CI run 51705847176](https://github.com/decopa-eng/THERMION/actions/runs/51705847176), exact tested commit `aa8d55cb3445d5f042f51fdfcafd22d237ea325e`. Master Rev10 / workflow Rev04. 342/342 tasks, 98/98 source-package line anchors, all 25 AC and 33 modules, 24 stages and 43 dependencies unchanged. All 360 report texts scanned (29,423 lines; 3,841,595 bytes); 552 supporting-file hashes; 913 tracked research files including one navigation document. 2,984 content anchors, 1,361 per-report finding ID occurrences, 576 corroborated topic routes, 36 explicitly unconfirmed topic routes, 2,408 incidental context signals separated. 537 exact report links, 15 weaker supporting-file candidates retained for review. 4/4 passing suites, 77/77 negative cases rejected, 4/4 route fixture assertions true, zero warning markers. Verified data shards pinned to actual checked commit; do not conflate automated content navigation with full human semantic review. Independent neutral handoff and product/physical gates remain open; no task closure, new product scope, code or physical tests. Next: WF-01 review applicable actual findings/corrections and produce neutral obligations; WF-02 independent admission before implementation. Revisit only concrete relevant gaps.

## Verified documentation closeout

[Documentation CI](https://github.com/decopa-eng/THERMION/actions/runs/51707042131) tested `56dbe564d1550c6c402d06cac28eb1c41f07e877`: PASS, 13/13 negative fixtures rejected, 236 local link targets checked across 15 active documents, 912 pinned report/supporting records checked (907 unchanged, five exact recorded editorial deltas), zero errors/warnings. Architecture regression [51706817877](https://github.com/decopa-eng/THERMION/actions/runs/51706817877) and workflow regression [51706936759](https://github.com/decopa-eng/THERMION/actions/runs/51706936759) completed successfully after their respective document updates. See [receipt](DOCUMENTATION-RECEIPT.json). These checks are editorial and design/plan regressions, not independent product acceptance. Original historical snapshots are retained. Next work remains WF-01; no product task or gate closed.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.

## WF-01 verified draft submission

[CI run 51708503971](https://github.com/decopa-eng/THERMION/actions/runs/51708503971) tested `a9f1423ed24f4032abff6a10fffc6a283b42e1a0`: 25/25 negative fixtures rejected, no errors or warning markers. Four wording failures from the first run corrected without relaxing the validator. [WF01 receipt](WF01-RECEIPT.json) pins candidate Git blobs and individual dispositions. Draft contains 89 behavioral requirements, 14 unchanged SAF, 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 port records, 98 source package routes and ten correction groups. Seven WF-01 tasks remain partial/review-required; no checkbox/product task closure. Next WF-02 actual independent review and admission; product code and physical operation remain unauthorized. Historical research snapshots unchanged.


## WF-02 — Review preparation (2026-12-25)

[Review packet](spec/review/README.md), [manifest](spec/review/MANIFEST.json), [decision inventory](spec/review/DECISIONS.json), [preparation receipt](WF02-PREPARATION-RECEIPT.json). All six prior WF-01 pinned blobs checked; 249 decision rows cover the existing 89 requirements, 14 SAF, 18 features, 17 open decisions, 16 risks, 33 modules and 62 bindings. This is not a new task denominator. Role-gated reading order corrects earlier broad repository reading directions; an unexposed implementer must receive only separately approved exact neutral inputs and allowed public contracts, not this repo or reviewer material. Product-candidate profile is a design superset, not feature selection or physical permission. CR-04/CR-08 and WF-02 remain open, no actual independent reviewer or approved export. Existing WF-03 bounded receipts reusable, no duplicate compile or measured product claim. Run `node tools/check_review_preparation.cjs`; current manifest controls continuity.

### Verified WF-02 preparation receipt

[CI 51709273202](https://github.com/decopa-eng/THERMION/actions/runs/51709273202) tested `ec1ba5189b3ab82f26289bc6881e966337c5932f`: 18/18 negative scenarios rejected, 13 exact file SHA-256 records, six prior WF-01 blobs matched, all 249 decision rows pending; zero errors. Documentation, neutral specification and workflow regressions at the same commit passed. [Receipt](WF02-PREPARATION-RECEIPT.json). No independent review, admitted subset, physical authorization or product task closure. CR-04/CR-08 require actual independent review and admission; no self-approval. Next authorized action is independent reviewer disposition or concrete analyst correction; avoid further duplicate process work.

## WF-03 — SDK-only final-link feasibility

Prior R022/R026 only relocatable/component evidence. New [isolated SDK fixture](tools/wf03-sdk-link/README.md) and [receipt](WF03-LINK-RECEIPT.json): compare minimal final executable link of a generic libc-call probe under Picolibc and Newlib with pinned ESP-IDF 6.1.1 and effective GNU C++23. No product implementation, physical operation or claimed measured savings. CI pending. WF-02 remains open. Historical research snapshots untouched.

WF-03 [hosted SDK-only link run](https://github.com/decopa-eng/THERMION/actions/runs/51709716298) at 0d060068d70c19f92bbb6fdbca85f1c47b47bc68: observed HOSTED_LINK_IN_PROGRESS. Three regression runs at that commit passed. See exact receipt; no product task or optimization acceptance closure. If the run is unfinished, next authorized agent retrieves actual completed logs and records link results or a concrete failure, not a speculative pass.

## WF-03 verified SDK-only final link / WF-05 desk intake

[CI 51709716298](https://github.com/decopa-eng/THERMION/actions/runs/51709716298), tested commit 0d060068d70c19f92bbb6fdbca85f1c47b47bc68: both Picolibc and Newlib linked as ELF32 RISC-V EXEC, exact same probe hash, effective GNU C++23, no target execution. Picolibc vs Newlib TEXT 105788 / 122088 B; DATA 6184 / 6192 B; BSS 101732 / 103504 B. See [verified receipt](WF03-LINK-RECEIPT.json). Size categories are not product image size or runtime memory; no product optimization acceptance or exact provider attribution. Existing R022/R026 preserved. Bounded WF-03 link feasibility verified; WF-02 independent acceptance and WF-04 product scaffold admission remain open. [WF-05 desk intake](spec/review/WF05-EVIDENCE-INTAKE.md) maps all nine existing tasks to required actual-unit evidence; zero qualified observations obtained, no physical authority. No product tasks closed; no further duplicate desk experiments without a concrete gap.

WF-03 targeted evidence refinement: normalized effective config diff, ELF allocated sections and LOAD headers, exact named symbols and probe disassembly, focused map lines, archive path/hash candidates and Ninja command identities. Seven parser fixtures. Existing successful receipt remains valid; no runtime/physical or product claim. Markdown-only edits excluded from link CI; active prior run not cancelled. No independent admission. New details CI pending.

## WF-03 repeated link and focused evidence refinement

[Repeat run 51710248298](https://github.com/decopa-eng/THERMION/actions/runs/51710248298), tested 6a9326147a818642723e60397343a4bea4f303cd: successful; both profiles repeat identical source, sdkconfig and MAP SHA-256 and TEXT/DATA/BSS categories. Both ELF SHA-256 values differ. Bit-level reproducibility NOT verified. Pinned public SDK [esp_app_desc.c lines 53–58](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_app_format/esp_app_desc.c#L53-L58) conditionally embeds compile time/date, a possible cause only. No exact byte difference evidence yet. [Detail run 51710718531](https://github.com/decopa-eng/THERMION/actions/runs/51710718531), tested d5d4aa64e39320cf8636dd36a78ef2bbe23899a7: DETAIL_RUN_IN_PROGRESS; parser fixture step success. See [receipt](WF03-LINK-RECEIPT.json). The new audit captures generated configuration differences, linked artifact sections/symbols, and focused map context; no product approval or measured runtime saving. Existing WF-02/physical gates and 8/16 optimization evidence unchanged. Do not rerun the old link experiment again merely for confirmation. Next authorized action: inspect detail receipt and resolve any concrete errors or unclassified configuration differences; deterministic ELF work only if useful to admitted artifact provenance.

## WF-03 detailed evidence verified

[CI 51710718531](https://github.com/decopa-eng/THERMION/actions/runs/51710718531), tested d5d4aa64e39320cf8636dd36a78ef2bbe23899a7: both full ELF links and all 7 parser fixtures passed, no warning markers. Third comparison matches first source/config/MAP/size metrics. Five normalized config differences, all libc-named; no other differences detected by this parser. Final probe disassembly and map/ELF symbol records distinguish absolute strlen in both profiles, linked text strtoul for Picolibc and absolute strtoul for Newlib. This does not establish runtime speed. Actual .dram0.bss 4000 vs 3848 bytes, despite lower aggregate GNU size BSS; no physical RAM savings inferred. Full detail and section deltas in [receipt](WF03-LINK-RECEIPT.json). No product or physical gate closed. Remaining bounded gap: exact ELF reproducibility; investigate compile-time metadata with same-path clean builds under explicit timestamp policy, not repeated baseline runs.

WF-03 bounded reproducibility experiment: pinned public SDK APP_REPRODUCIBLE_BUILD removes compile timestamp/path policy and disables APP_COMPILE_TIME_DATE. Four fresh SDK-only links (two per libc, same path, fixed epoch) compare complete ELF, MAP, config and appdesc bytes plus section differences. [Receipt](WF03-REPRO-RECEIPT.json) pending. Original ELFs not retained; no proof of cause of earlier differences. No product admission or runtime claim. Stop repetitive desk linking after this concrete gap is assessed.

[Reproducibility run 51711319413](https://github.com/decopa-eng/THERMION/actions/runs/51711319413), tested 6560565417f5ed129e1b58d0bf04544dd37dc80d: observed HOSTED_REPRODUCIBILITY_IN_PROGRESS. SDK-only same-path scope; no cross-runner claim. Section extraction on copied ELF uses objcopy; raw pre-extraction hash not captured, so qualification must distinguish measured copied ELF from raw original linker bytes. Earlier ELF divergence cause remains unproven. Baseline workflow's broad path trigger also initiated run 51711319367; do not schedule further duplicate runs. See [receipt](WF03-REPRO-RECEIPT.json). Next: read completed result and decide whether a pre-extraction identity gap needs correction, otherwise stop bounded SDK research. WF-02 independent admission remains open.

## WF-03 raw ELF inspection correction

Fourth baseline run 51711319367 matched source/config/MAP/size in both profiles. No more baseline repeats. Previous reproducibility run 51711319413 observed COPIED_ELF_SAME_PATH_EQUAL. Preserve its original scope: copied ELF inspected with objcopy, no raw pre-inspection hash. Future fixture reads ELF directly and checks original linker hash before copy and after inspection; 12 synthetic host assertions, shell syntax check. Separate small host workflow; baseline link paths restricted to actual inputs and full reproducibility workflow now manual dispatch only. No new SDK link triggered merely by parser edits. No product reproducibility or independent acceptance.

## WF-03 bounded SDK research closeout

[Repro run 51711319413](https://github.com/decopa-eng/THERMION/actions/runs/51711319413) tested 6560565417f5ed129e1b58d0bf04544dd37dc80d. Both pairs of inspected ELF copies, MAP, sdkconfig and descriptor hashes match; zero differing byte positions or section records. TEXT 105694/121994 B, DATA 6184/6192 B, BSS 101732/103504 B (Picolibc/Newlib). `size.txt` file hashes differ due to path-dependent report text; numeric size rows identical. Raw pre-objcopy identity was not captured; prior cause of ELF divergence not proven. [Read-only parser run 51711841358](https://github.com/decopa-eng/THERMION/actions/runs/51711841358) tested `52718137ddcc6d8640e341a2fe6ed9e6fb6e7332`: shell syntax PASS, 12/12 synthetic checks PASS, zero warnings. Future inspections preserve and verify raw linker bytes; new full raw SDK pair not run. Baseline workflow narrowed, reproducibility explicit dispatch, parser-only CI verified. [Receipt](WF03-REPRO-RECEIPT.json). Bounded WF-03 desk work complete with explicit limits; no repeat builds without concrete need. WF-02 actual independent admission still absent, WF-05 qualified evidence 0/9, WF-23 conditional only. Product tasks remain unchecked; optimization evidence 8/16, all five physical gates open. No product or raw release reproducibility claim.

## WF-02 review packet Rev02 — SDK evidence refresh

Three regressions at input `7ece1b96e74ee45f76abb9aa484b7c7e8c0b787d` passed: documentation 51711967040, review preparation 51711967064, neutral specification 51711967118. The last unintended baseline run 51711841319 also passed; source/config/MAP/size match both original profiles, zero warnings. Manifest Rev02 pins the completed WF-03 receipts alongside earlier research, reviewer-only. Exact evidence-set and interpretation guards reject missing/replaced records or false raw/product acceptance. All 249 decision rows, neutral files, 342 tasks, 33 modules and 62 bindings unchanged. Historical WF-02 preparation receipt retained until refreshed verification. No independent reviewer or permitted handoff; WF-02 remains the critical path. No additional SDK build commissioned.

WF-02 Rev02 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51712327519): exact tested commit `746c734bca5404e16b78ac5a2b63760c56448ee9`; 22/22 rejected negative fixtures, 15 pinned file identities, 249 pending decisions, zero errors or warnings. Documentation and neutral specification regressions at same commit passed. Previous preparation receipt retained. Actual independent reviewer/implementer attestations and approved subset remain absent; CR-04/08 open. No additional planning or SDK repetition needed absent concrete new findings. Current next step: qualified independent reviewer disposition.

## WF-02 Rev03 safety trace refinement

Reviewed original 14 SAF against 89 behavioral requirements and existing task associations. Broad historical domain tags omit direct AC06 electrical-fault linkage for SAF-002/003, and broad task associations do not distinguish their exact oracles. [Safety trace](spec/review/SAFETY-TRACE.md) adds exact primary requirement and task routes, separate watchdog, channel-limit and open/short test objectives, and explicit required evidence tiers, without modifying historical WF-01 files or the 249-decision denominator. 31 draft scenario objectives, no execution, no physical authorization. Eight negative trace checks added; pending CI. Independent reviewer and approved export remain absent. No SDK experiment repeated.

WF-02 Rev03 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51713411965) at `dcc5edc130e73a56c86eaed28543df9773f57983`: 30/30 rejected negative fixtures, 17 file identities, 14 direct safety traces and 31 distinct unexecuted objectives, 249 pending decisions; zero errors/warnings. Neutral specification and documentation regressions passed on same commit. Historical candidate files and previous receipts preserved. No independent acceptance, physical evidence or product task closure; actual reviewer disposition remains required.

## WF-02 Rev04 — Scenario-specific evidence integrity

Rev03 regression CI 51713526186, 51713526269 and 51713526138 succeeded. Found concrete gaps: timing evidence absent from some temperature/fault/flash-pressure rows; a generic QUALIFIED_ prefix could replace a required tier; linked decision dependencies incomplete; and scenario-specific tiers absent. Safety trace Rev02 gives each of 31 existing objectives explicit evidence obligations (103 pairs, all NOT_COLLECTED), preserves all prior row tiers and adds missing timing/qualification where relevant, traces re-arm for open/short recovery and commit validity for contradiction, includes all primary requirement decisions, checks narrative parity. Seven new negative checks. No new task, decision, requirement, threshold, physical operation or acceptance. Review packet Rev04 pending CI; previous verified Rev03 receipt retained. No SDK rerun commissioned.

WF-02 Rev04 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51713920473) at `e7ae4ecb21bf63bc96a6f4b15d2ae17495d84cac`: 37/37 rejected negative fixtures, 17 file identities, 14 safety traces, 31 unexecuted scenario objectives and 103 uncollected scenario/evidence pairs. All 249 review decisions remain pending; zero errors/warnings. Neutral specification and documentation regressions passed on same commit. Prior candidate identities and receipts preserved. This completes the identified scenario-tier and dependency consistency gaps, not safety acceptance; no additional repeat checks absent new concrete findings. Actual independent review and physical qualification remain open.

## WF-02 Rev05 — Safety evidence workflow integration

Rev04 final record CI 51714064406/51714064451/51714064407 passed. Safety trace Rev03 connects all 103 existing scenario/evidence pairs to the pinned workflow graph Rev04, primary task owner WF-07, appropriate evidence-producing milestones, required follow-ups, WF-19 change impact and WF-21 final disposition. Evidence contract Rev03 and workflow navigation reconcile the same scope. Six negative route tests added; no new stage/edge/task, no firmware, actual evidence or physical permission. Independent review still absent. No repeat SDK work. Pending CI.

WF-02 Rev05 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51714416279) at `eee3c49e8a0ae22f5af2e6a40fc2412bea2d516b`: 43/43 rejected negative fixtures, 17 file identities, 14 SAF, 31 unexecuted objectives and 103 routed uncollected evidence obligations. Development workflow, documentation and neutral specification regressions passed on the same commit. Zero errors/warnings in review preparation. No changes to existing workflow graph or task ownership. Actual independent disposition of 249 decisions remains pending, no product or physical acceptance. Bounded routing review complete; no new process work absent concrete gaps.

## WF-02 Rev06 — Targeted research route review

Rev05 final record CI 51714522906/51714522925/51714522996 succeeded. Read eight previously uncertain source reports (snapshot aa8d55cb3445d5f042f51fdfcafd22d237ea325e) in full or relevant sections, with exact blob and line anchors: coherency, scheduler progress, integer range, rounding, mixed signedness, external field freshness, bounded control-flow and corrected delay evidence. [Analyst-only review](spec/review/TARGETED-SOURCE-REVIEW.md) adds direct candidate routes to existing neutral requirement/task IDs and explicit limits. No raw source transfer, new task, numerical policy, product evidence or independent approval. Historical 36/15 exception inventory unchanged; eight topics reviewed by analyst, remaining 28 topics and 15 weak artifact links conditional on relevance. Six negative checks; CI pending. No SDK repeat.

WF-02 Rev06 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51715070628) at `f0744aff55610393500797c1084227a6d2e5f829`: 49/49 rejected negative fixtures, 19 file identities and eight targeted source routes; 28 historical uncertain routes and 15 weak artifact links remain conditional on relevance. Documentation and neutral specification regressions passed on the same commit. Source-route review is analyst-only, not direct product evidence or independent disposition. Original exception inventory and prior receipts preserved. No product task closure, physical evidence or permission. Next action remains actual independent review, not repeated preparation absent concrete findings.

## WF-02 Rev07 — Persistence, transport and resource trace review

Rev06 final record CI 51715181313/51715181252/51715181248 passed. Twelve additional historical uncertain topic reports read at the pinned snapshot (selected relevant sections): persistence and notifications, local action ownership, OTA integrity/journal, transport acknowledgement, startup heap, task notifications, observation acceptance/order, envelope provenance, resource ledger. Targeted-source review Rev02 now contains 20/36 analyst-reviewed topic routes; 16 remaining and 15 weak supporting links conditional on relevance. Each conclusion and objective is checked against the reviewed candidate text as well as source identity, destinations and evidence class. Two new negative fixtures. No new tasks, direct product evidence, physical authorization or independent approval. Previous eight records, 103 safety pairs and historical source inventory unchanged. Pending CI.

WF-02 Rev07 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51715615421) at `4130b52172b52cf8dd59ca48439f0c8b03abf055`: 51/51 rejected negative fixtures, 19 file identities and 20 targeted source routes; 16 historical uncertain routes and 15 weak supporting links remain conditional on relevance. Documentation and neutral specification regressions passed on the same commit. Original source inventory, prior source routes, prior receipts and 103 safety evidence obligations preserved. Analyst-only trace is not product evidence or independent approval. No task closure, implementation admission or physical authority.

## WF-02 Rev08 — Bounded historical exception inventory disposition

Rev07 final record CI 51715724512/51715724476/51715724486 passed. Remaining 16 topic reports read in relevant sections at the pinned snapshot, with source identity and explicit limits; all 36 topic routes now have analyst dispositions. All 15 weak links classified: one navigation record (not evidence), four historical CI receipts (actual logs reread, exact checkout and PASS markers), six structured companions, four historical integrity batches. Stored batch records reconcile 31 rows/30 distinct batch blobs plus six prior images, 36 manifest images; 35 strict boundaries and one retained trailer exception. No digest recomputation or original test replay. Historical exceptions unchanged, independent reviewer still required; no product tasks, physical evidence or authority. Six new negative fixtures, CI pending. Stop repeating this bounded inventory; only material new evidence warrants further review.

WF-02 Rev08 [verified preparation](https://github.com/decopa-eng/THERMION/actions/runs/51716613360) at `362aa7280b58cb1884bf8b9095907c4da6266e94`: 57/57 rejected negative fixtures, 19 file identities, 36/36 historical uncertain topic routes and 15/15 weak supporting links classified. Documentation and neutral specification regressions passed on same commit. Historical exception inventory preserved. Four historical CI logs verified, no re-execution or binary hash recomputation. Ancillary manifest retains the strict-boundary exception. Classification scope complete, actual independent disposition remains pending. No product tasks, physical evidence or permission; do not repeat this bounded desk inventory without material new evidence.

## Rev08 final-record regression and navigation synchronization

At input `763bbde840e2873cc8dd8411c22e885871c2741d`, independent review preparation [51716739073](https://github.com/decopa-eng/THERMION/actions/runs/51716739073) and documentation consistency [51716739040](https://github.com/decopa-eng/THERMION/actions/runs/51716739040) verified actual checkout and passing logs (57/57 and 13/13 negative fixtures respectively; zero warning markers); neutral specification [51716739045](https://github.com/decopa-eng/THERMION/actions/runs/51716739045) completed successfully. Root entry points, content-index narrative and state now distinguish the historical exception inventory from completed analyst classification. Documentation checker cross-checks the live classification against manifest and trace. No modification to review candidate, historical exception inventory, source records, backlog or acceptance policy. No new SDK experiment. Next: actual independent WF-02 admission; no repeat preparation absent material evidence.

## Independent reviewer response submission

The Rev08 preparation checker intentionally rejects non-pending analyst decisions. No separate response template existed. [Separate response instructions](spec/review/REVIEW-RESPONSE.md) and [blank template](spec/review/REVIEW-RESPONSE-TEMPLATE.json) preserve the immutable 19-file verified candidate and all 249 decision identities; actual reviewer fills a separate copy and returns authenticated evidence through owner-controlled review. Seven negative blank-template checks added. No actual review, approval, implementation, physical operation or new task. Prior receipt unchanged. CI pending.

[Response template verification](https://github.com/decopa-eng/THERMION/actions/runs/51718134188) at `eefc75c62389af1002912de5e44d80431bb89e3f`: 64/64 rejected negative fixtures, 249 blank decisions, 19 exact candidate identities, zero errors/warnings. Documentation and neutral regressions passed. [Separate receipt](WF02-RESPONSE-TEMPLATE-RECEIPT.json) preserves the original pinned preparation receipt unchanged. Actual review and admission remain absent. No additional process work required without concrete new findings or actual reviewer response.

## Owner role-switching decision and WF-04 start

THM-POL-001 records the explicit owner directive. The active original software lane starts at WF-04 without separate staffing. Historical independent records remain unapproved. Initial host foundation implemented, CI pending; no product task marked closed, no full target link or operational authority. Scope: contracts, manual mock clock, bounded lifecycle runtime and composition root, with original host tests. Next: verify actual CI; extend the original mock foundation and target build only after applicable gates. Issue #1 was the historical staffing blocker, not an approval receipt.

Initial host foundation CI 51735058025: both normal and address/undefined sanitized profiles passed 22/22 assertions and 2/2 CTest cases. Documentation, workflow and neutral checks passed; review preparation failed only on legacy role-entry title. Restored the role-entry guard, added exact live policy verification and five negative checks; extended host coverage for rollback at start, early stop, invalid clock and instance isolation. New verification pending. Issue #1 closed as not_planned (superseded staffing requirement), not as independent acceptance.

## WF-04 host foundation verified

At exact tested commit `2d17c4d5ec55a9ec1ee2c6d52a36277b64f3e973`, [host CI](https://github.com/decopa-eng/THERMION/actions/runs/51735310437) passed 33/33 checks and 2/2 CTest cases in both normal and ASan/UBSan profiles. All five CI workflows succeeded; legacy role-entry regression corrected, review preparation passed 70 negative fixtures. [Receipt](WF04-HOST-FOUNDATION-RECEIPT.json). Same-agent technical review only. No product task closure or physical admission. Next: original mock contracts and target scaffold, verify effective ESP-IDF C++23 without execution on hardware.

## WF-04 foundation revision 2 and isolated target link

Input `70acc56bb2dc7a4215c8a5a37e4f4ec54af3c80e`: final record documentation, neutral and review preparation CI succeeded (51735419033, 51735418988, 51735418995). Same-agent technical review identified unsafe direct null clock callback invocation, provider copy/move ambiguity, and incomplete transition coverage. Original contract revision 2 uses checked optional clock observations, stable provider lifetime and monotonic observation at prepare/start/step; STOP remains clock-independent. Matrix covers 42 state/action combinations plus existing and new fault cases. Reuse exact four-module composition in host and isolated ESP32-C3 link-only fixture; official pinned SDK and Picolibc, actual C++23 translation-unit and ELF/map checks. No physical provider or operation, no product candidate acceptance or task closure. THM-POL-001 staged scope; initial host authorization and historical policy/receipts preserved. Host and target CI pending.

WF-04 Rev02 host verification: [run 51735898139](https://github.com/decopa-eng/THERMION/actions/runs/51735898139) on `87c0d4f2366e690222714e73c8cd9b20bed05c16`, both normal and ASan/UBSan GNU C++23 profiles 127/127 checks and 2/2 CTest cases, four exact first-party/test translation units per build, zero warning markers. All three applicable documentation/specification/review-preparation regressions succeeded. [Target link run 51735898110](https://github.com/decopa-eng/THERMION/actions/runs/51735898110): completed without verified link receipt; inspect failure. [Rev02 receipt](WF04-FOUNDATION-REV02-RECEIPT.json). Prior host receipt retained. No product closure or physical authorization.

Target link run 51735898110 actually reached `[521/521] Linking CXX executable thm_wf04_target.elf` with exact SDK commit, but the evidence parser rejected the SDK-generated `target/build/project_elf_src_esp32c3.c`. Failure retained in Rev02 receipt. Corrected parser admits only that exact generated path as a separate SDK C unit with compiler and digest evidence; every unexpected first-party/build-local source still rejected. Eight negative parser fixtures added; rerun the exact isolated link. No product or physical acceptance.

Second target link [51736431841](https://github.com/decopa-eng/THERMION/actions/runs/51736431841) completed linking but failed verification on SDK-generated x509_crt_bundle.S; all three documentation/specification regressions succeeded. [Failure receipt](WF04-TARGET-SECOND-LINK-FAILURE.json). Full generation log identifies two compiled generated sources, link stub and certificate bundle assembly; classify both explicitly, reject external sources outside the pinned SDK root and project, record SDK path inventory and tighten compiler basename checking. Twelve negative parser tests. No SDK configuration changes or new module scope.
