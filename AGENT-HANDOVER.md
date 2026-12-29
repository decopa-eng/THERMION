## Current complete agent transfer — 2026-12-29 (Rev588)

**Owner's sole-agent authority update:** Successor has full project-operating responsibility and completes ordinary work without another agent or previous-agent approval. Physical operation, flashing, product acceptance, release and independent certification are not self-authorized. THERMION USB Flasher is outside scope. See [authority directive](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.md).


The authoritative current takeover guide is [AGENT-TRANSFER-REV588.md](AGENT-TRANSFER-REV588.md), with its machine-readable snapshot [AGENT-TRANSFER-REV588.json](AGENT-TRANSFER-REV588.json). It is a full-repository, agent-neutral handoff; prior Ajan 00 and historical research notes remain preserved historical records. Start from the live main HEAD, then read the transfer, [AGENTS.md](AGENTS.md), [CURRENT-PROJECT.json](CURRENT-PROJECT.json), [PROJECT-STATE.md](PROJECT-STATE.md) and [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md). The live execution pointer is `active_software_first.current_execution`; snapshot last verified firmware is Rev588, source commit `0acb3a999b883420c7e1e6c6c7c3be9ca5bf9368`. Incoming full-repository developer role is owner-authorized original development with source exposure under THM-POL-001, not independent clean-room implementation or independent review. No physical operation, flash, external producer admission, product acceptance or release is authorized. See the transfer package for exact CI/job/artifact identities, open tasks, limitations and first executable task.

---

# THERMION — Agent handover and execution directive

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. WF-04 was the historical starting stage. THM-POL-002 governs active software-first execution; use [the live execution index](CURRENT-PROJECT.json) (`active_software_first.current_execution`) and `next` for current readiness. No product or physical acceptance.

Repository: https://github.com/decopa-eng/THERMION

Take over THERMION from the actual current GitHub state. The owner may replace agents or transfer the project without notice. No agent, conversation, model or platform has exclusive ownership.

## Current entry point

Current baseline: research master Rev10, architecture Rev02.4, workflow Rev04. 342 original tasks, 33 logical modules, 62 runtime binding records, 24 stages and 43 dependency edges. See [current project manifest](CURRENT-PROJECT.json) and [latest workflow receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). Independent development admission and all five P0 gates remain open.

Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Historical exceptions](spec/research-index/EXCEPTIONS.json) preserve the original 36 uncertain topic routes and 15 weak artifact links. Current analyst classification: 36/36 historical topic routes and 15/15 historical supporting links; independent disposition pending. See [classified source review](spec/review/TARGETED-SOURCE-REVIEW.md) (analyst/reviewer only) and [review packet](spec/review/README.md). Historical exception inventory remains immutable; no global reread, automatic acceptance, or implementer export. WF-03 bounded SDK feasibility is complete; do not repeat it without a concrete new requirement. Historical critical path: WF-02 independent review and permitted handoff; superseded for active development by THM-POL-001. Historical starting stage: WF-04 host foundation. Current execution is indexed in [CURRENT-PROJECT.json](CURRENT-PROJECT.json), not this historical snapshot. Independent implementers receive reviewed neutral obligations only.

## 1. Role-gated entry (supersedes earlier general reading lists)

First establish role, prior reference exposure and permitted inputs. An unexposed implementation agent must **not** browse or clone this research repository or follow its analyst links; request the exact independently approved neutral package and allowed public contracts. This handover is for authorized analysts/governance/reviewers, not that implementation package.

Authorized analysts and qualified reviewers: read [AGENTS.md](AGENTS.md), [current manifest](CURRENT-PROJECT.json), [state](PROJECT-STATE.md), relevant [backlog](DEVELOPMENT-BACKLOG.md), and [WF-02 review packet](spec/review/README.md). Check live HEAD and concurrent work. Access only material permitted for the actual role. No self-attestation or inferred separation.

## 2. Engineering requirements

- Independent Clean-Room Firmware is mandatory unless explicitly superseded by the owner. Preserve analyst/implementer/reviewer separation, provenance, licensing and confidentiality; no copied or adapted reference firmware implementation. A new session alone does not prove independence.
- Target ESP32-C3, ESP-IDF 6.1.1 and GNU C++23. Validate effective toolchain, libc, dependencies and complete product link. Use standard free GitHub-hosted runners only where appropriate.
- Fully modular firmware: explicit versioned component contracts, private implementation details, acyclic dependencies, dependency injection or compile-time composition, isolated tests and evidence-based impact analysis. Do not introduce shared mutable globals or direct cross-module private access. Changing an implementation must not require unrelated module source changes when contracts are preserved. Re-link the full image and run applicable regression and resource checks; shared MCU resources and safety behavior cannot be assumed unaffected.
- Prioritize firmware size, RAM, CPU and Wi-Fi; use matched workloads and measured results, not theoretical savings. Keep local safety independent from network/UI and regulation. Do not invent GPIO polarity, thermal thresholds, gains or hardware capabilities.
- Physical safety gates, safe update/rollback and independent hardware protection remain mandatory. No unverified firmware flashing, actuator operation, eFuse writes or heater-on tests. The earlier separate bootloader recovery incident was owner-reported resolved, not evidence of THERMION product acceptance.

## 3. Continuous handover and execution

Work autonomously within approved scope, with maximum practical effectiveness and minimal owner involvement. Use scoped commits, check HEAD before writes, avoid force pushes and preserve other agents' work. Do not make unsupported claims about tests, physical access or completion.

For each material checkpoint, update PROJECT-STATE.md and the corresponding backlog entries in the same logical commit where feasible. Record date, agent/role, input HEAD, branch/PR, task IDs, changes, test outcomes and links, artifact hashes, blockers, policy/safety implications and the exact next action. Keep the active state concise and historical evidence linked. Record owner decisions and scope changes. Do not mark an item complete without appropriate evidence. Distinguish desk research, host tests, full target builds, runtime tests and physical acceptance.

If interrupted, leave a reproducible next step. A replacement agent may resume owner-authorized work without approval from the previous agent, but applicable independent review and safety gates still apply. Keep the repository as the permanent source of truth. Canonical engineering records are in English; communicate with the owner in Turkish when appropriate.

**Begin now from the actual repository state and deliver the highest-value remaining authorized work.**


Architecture Rev 02: inspect the declared graph, review receipt and proposed 33-component structure before design changes. Run the design validator; actual build/link and safety evidence remain mandatory. Do not confuse design-only profiles with authorization to execute hardware.


## Historical modular architecture checkpoint (Rev 02.2)

- [Architecture](spec/MODULAR-ARCHITECTURE.md), [compile graph](spec/MODULE-GRAPH.json), [runtime port contract](spec/MODULE-PORTS.md), [binding registry](spec/MODULE-PORTS.json), [review record](spec/MODULAR-ARCHITECTURE-REVIEW.md), [verified receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json).
- Run all three design checkers: `node tools/check_modular_architecture.cjs`, `node tools/check_modular_ports.cjs`, `node tools/check_modular_policy.cjs`. Historical verified [CI](https://github.com/decopa-eng/THERMION/actions/runs/51700953136): 77/77 negative scenarios rejected, 3/3 suites passed, no warning markers. Do not treat these design checks as actual firmware or hardware evidence. 33 logical components are proposed, not implemented. Independent admission and actual generated graph, runtime and physical checks remain open.

Rev 02.3 supersedes the earlier design review: [research crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md), updated [runtime ports](spec/MODULE-PORTS.md), fourth checker `node tools/check_modular_research.cjs`. Review only in appropriate role. Check latest receipt/CI before claiming completion.

Rev 02.4: use the [selective composition design contract](spec/MODULAR-SELECTION.md) and fifth design checker `node tools/check_modular_selection.cjs`; all actual product gates remain open.


## Current research-aligned architecture (Rev 02.4)

Latest [architecture](spec/MODULAR-ARCHITECTURE.md), [research crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md), [selective composition](spec/MODULAR-SELECTION.md), [verified receipt](spec/MODULAR-ARCHITECTURE-RECEIPT.json). Run all five design checkers, including research and selection checks. [CI 51701800722](https://github.com/decopa-eng/THERMION/actions/runs/51701800722): five passing suites, 130 rejected negative fixtures, seven accepted design projections, zero warning markers. Actual implementation, role admission, target evidence and physical gates remain open. No product configuration selected; 33 components is the full logical catalogue, not a mandatory link set.


## Historical master execution workflow checkpoint (Rev 01)

Read [DEVELOPMENT-WORKFLOW.md](DEVELOPMENT-WORKFLOW.md), [DEVELOPMENT-WORKFLOW.json](DEVELOPMENT-WORKFLOW.json) and [workflow receipt](DEVELOPMENT-WORKFLOW-RECEIPT.json). Use the 24-stage sequence, select highest-value ready task within role and scope, update state and exact next action; do not confuse bounded milestone with all task receipts. Run the plan consistency checker when changing workflow. Independent admission and physical gates remain mandatory.

Workflow Rev 02: use [evidence contract](WORKFLOW-EVIDENCE.md) and both workflow checkers; full product link is separate from mock, early non-actuating optimization permitted, all eleven issue IDs and task dispositions required at final review. No workflow status implies operation authorization.


Workflow Rev 02 verified: [CI 51702894312](https://github.com/decopa-eng/THERMION/actions/runs/51702894312), 2/2 suites passed, 41 negative cases rejected, no warning markers. 24 stages / 342 original tasks / 43 edges; [receipt](DEVELOPMENT-WORKFLOW-RECEIPT.json). Next: select ready WF-01/03/05 desk/23 conditional tasks after checking live HEAD; actual independent WF-02 admission before product code. No checklist or gate completion inferred. WF-21 disposition of REL-14 is pending WF-22 publication, not publication before acceptance.


## 2026-12-25 — Research-aligned workflow Rev03 verified

[R027](research/agent02/dragon-structure-r027.md) and [research register](research/RESEARCH-TO-WORKFLOW.md) are the analyst reading points. The prior R004/R005 22 GPIO/15 pad evidence was already present; now reconciled against pinned upstream board declaration and documentation. 13 Breath + 14 Core component routes, 36 pinned anchors, 14 domain findings; 360/360 research Markdown input path/blob/size records match the pinned tree. 34 catalogue navigation, 294 title-based routes requiring actual source review, 27 Agent02 topic routes and 5 directly rechecked ambiguous topics; zero unrouted entries. Every referenced task owner stage is included and all 24 stages have research routing. No full content reread, physical confirmation, new scope or independent admission.

[CI 51704645804](https://github.com/decopa-eng/THERMION/actions/runs/51704645804), exact tested commit e22dba786750c8fb38a0925f3c6bc44f282ac4e4: 3/3 passing suites, 63/63 negative cases rejected, 0 warning markers. [Receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). 342 tasks, 24 stages, 43 dependencies and 33 logical modules preserved. No product task or acceptance gate closed. Next: WF-01 neutral requirements within permitted analyst lane, then actual independent WF-02 review/admission. Do not repeatedly reopen desk research without a concrete gap.


## 2026-12-25 — Rev04 research application and content audit verified

[Task matrix](spec/RESEARCH-APPLICATION.md), [content index](spec/RESEARCH-CONTENT-INDEX.md), [receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json), [CI run 51705847176](https://github.com/decopa-eng/THERMION/actions/runs/51705847176), exact tested commit `aa8d55cb3445d5f042f51fdfcafd22d237ea325e`. Master Rev10 / workflow Rev04. 342/342 tasks, 98/98 source-package line anchors, all 25 AC and 33 modules, 24 stages and 43 dependencies unchanged. All 360 report texts scanned (29,423 lines; 3,841,595 bytes); 552 supporting-file hashes; 913 tracked research files including one navigation document. 2,984 content anchors, 1,361 per-report finding ID occurrences, 576 corroborated topic routes, 36 explicitly unconfirmed topic routes, 2,408 incidental context signals separated. 537 exact report links, 15 weaker supporting-file candidates retained for review. 4/4 passing suites, 77/77 negative cases rejected, 4/4 route fixture assertions true, zero warning markers. Verified data shards pinned to actual checked commit; do not conflate automated content navigation with full human semantic review. Independent neutral handoff and product/physical gates remain open; no task closure, new product scope, code or physical tests. Next: WF-01 review applicable actual findings/corrections and produce neutral obligations; WF-02 independent admission before implementation. Revisit only concrete relevant gaps.

For the current checker inventory and receipts use [CURRENT-PROJECT.json](CURRENT-PROJECT.json). Historical counts are dated; run the documentation checker on relevant changes.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.


## WF-02 — Review preparation (2026-12-25)

[Review packet](spec/review/README.md), [manifest](spec/review/MANIFEST.json), [decision inventory](spec/review/DECISIONS.json), [preparation receipt](WF02-PREPARATION-RECEIPT.json). All six prior WF-01 pinned blobs checked; 249 decision rows cover the existing 89 requirements, 14 SAF, 18 features, 17 open decisions, 16 risks, 33 modules and 62 bindings. This is not a new task denominator. Role-gated reading order corrects earlier broad repository reading directions; an unexposed implementer must receive only separately approved exact neutral inputs and allowed public contracts, not this repo or reviewer material. Product-candidate profile is a design superset, not feature selection or physical permission. CR-04/CR-08 and WF-02 remain open, no actual independent reviewer or approved export. Existing WF-03 bounded receipts reusable, no duplicate compile or measured product claim. Run `node tools/check_review_preparation.cjs`; current manifest controls continuity.

### Actual independent reviewer response

Use [separate response instructions](spec/review/REVIEW-RESPONSE.md) and [blank response template](spec/review/REVIEW-RESPONSE-TEMPLATE.json). The pending analyst matrix and the pinned Rev08 packet remain immutable. Actual reviewer decisions and authenticated attestations are returned separately; no self-approval or automatic admission. Do not expose the unexposed implementer to this repository or reviewer material.
