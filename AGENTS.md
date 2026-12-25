# THERMION — Instructions for any incoming agent

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. Current stage WF-04 starts with a host-only non-actuating foundation; no product or physical acceptance.

Owner directive, 2026-12-25: the owner may use different agents and may transfer work without notice. No agent, chat, model or vendor is the permanent exclusive owner of development. Earlier assignment to Ajan 00 is a historical responsibility assignment, not an exclusivity rule. The repository is the durable source of project continuity. New agents do not require the prior conversation or permission from the previous agent to resume owner-authorized work.

## Historical independent-lane entry — establish role before access (only if separately staffed)

For the active role-switching lane, follow THM-POL-001 and record actual source exposure. The original role-separated route below remains historical, not a prerequisite for active software development.

1. Determine your actual role and prior reference exposure **before reading repository content beyond this role-entry instruction**. If unexposed and intended to implement, do not browse or clone this research repository, its history, issues, source index or analyst handovers. Obtain a separate independently approved neutral package and explicitly allowed public contracts. If no package is approved, stop implementation and request the independent review decision. Opening a new chat or changing agent name does not establish independence.
2. Authorized analysts, governance agents and qualified reviewers in their permitted review scope inspect live HEAD, working changes, branches, PRs and relevant commits; preserve concurrent work. Read [CURRENT-PROJECT.json](CURRENT-PROJECT.json), [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md) and applicable requirements/evidence. Review access is not automatically implementation access; do not expose an unexposed implementer to analyst materials.
3. WF-02: use the [review packet](spec/review/README.md), exact candidate identity and decision inventory. Actual independent review and role/provenance attestation are mandatory, not an analyst self-approval. Record approved subset, scope and permitted dependency inputs. No agent exclusivity.
4. Continue highest-value unblocked work. Standard free hosted runners only, no paid infrastructure. Offline research/host tests, target build, runtime, physical and release evidence remain distinct. Preserve independent protections and P0 gates; no unverified flash or heating operation.
5. For authorized repository writes inspect current HEAD, coordinate non-overlapping work, use scoped commits and non-force updates. Preserve history. No secret, reference binary, private schema, decompiled code or vendor asset publication.

## Write durable state as work proceeds

After each material completed task, failed test, blocker, scope decision or interruption, update the relevant backlog entry and PROJECT-STATE.md in the same logical commit where feasible. Keep work resumable even if there is no planned handover. Record: date UTC, acting agent/role (not permanent ownership), input commit, branch/PR, exact task IDs, completed/partial/blocked status, changed files, tests/CI run and actual outcomes, artifact hashes/links, remaining dependencies, exact next executable action, safety/provenance implications. Do not mark DONE without relevant evidence. Distinguish observed from inferred and untested. No fabricated percent, external work or asynchronous claims. Keep current state compact, archive longer history in linked commits/reports. Record owner decisions with date, exact scope and whether they supersede earlier policy. If unexpected takeover, reconstruct state from git and receipts, not guesses; stale in-progress assignments may be reclaimed with a recorded reason after checking for conflicts. No prior-agent sign-off required to resume authorized work; independent reviews and safety approvals still required where applicable.

For new tasks, add stable identifiers without renumbering, record reason and update the denominator only explicitly. Progress metrics for product and optimization retain existing evidence denominators. Use English for canonical records, Turkish for owner communication if appropriate.

## Owner modularity directive (2026-12-25)

Read [AGENT-HANDOVER.md](AGENT-HANDOVER.md) for the portable takeover directive and [modular architecture contract](spec/MODULAR-ARCHITECTURE.md) before design changes. Maintain independently testable components, versioned contracts, private state and acyclic dependencies. No unrelated module source edits for compatible private changes; always full-link and run applicable integration, resource and safety regressions. The single research reading point is [Rev10](research/CONSOLIDATED-RESEARCH.md) for authorized analyst/reviewer roles only; independent implementers consume reviewed neutral handoffs. Preserve all existing restrictions.


Modular architecture Rev 02.4 is the current design proposal; Rev02 introduced the graph; see [graph](spec/MODULE-GRAPH.json) and run `node tools/check_modular_architecture.cjs` on graph changes. Declared graph validation is not actual code/SDK dependency enforcement, independent review or deployment approval. Preserve separate profile, capability and safety evidence.

For Rev 02.1 check both declared graph and [runtime ports](spec/MODULE-PORTS.md); execute both Node checkers. Do not infer actual safety/call ownership from declarations; require generated build and runtime evidence when implemented.

Rev 02.2: also run `node tools/check_modular_policy.cjs`. The revision guard rejects unreviewed dependency/profile/essential port changes; update only with explicit architecture review, not to suppress a failure. All three design checks are complementary, not a product proof.

Rev 02.3: read [research crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md) in authorized analyst/reviewer lane; run four design checkers including `node tools/check_modular_research.cjs`. Implementation lane consumes reviewed neutral contracts only. Preserve all research evidence, role and safety gates.

Rev 02.4: also run `node tools/check_modular_selection.cjs` for design-only feature subsets. No projected graph constitutes an admitted product configuration; actual selected provider, SDK and hardware evidence remain mandatory.

## Execution workflow (Rev04; active staffing overlay THM-POL-001)

Use [DEVELOPMENT-WORKFLOW.md](DEVELOPMENT-WORKFLOW.md) and [stage graph](DEVELOPMENT-WORKFLOW.json) as the execution sequence for the existing backlog. Run `node tools/check_development_workflow.cjs` on plan changes. Milestone output is distinct from product task receipt; never fabricate PASS or waive independent/physical gates. Follow the highest-value ready stage, record exact next action, preserve other agents' work and conditional scope. No exclusive agent.

Workflow Rev 02 additionally requires [evidence contract](WORKFLOW-EVIDENCE.md) and `node tools/check_workflow_evidence_policy.cjs`. Preserve identity and review receipt applicability; do not close gates through plan validation.

Workflow Rev03: see [research routes](research/RESEARCH-TO-WORKFLOW.md), R027 and verified receipt. Run all three workflow checkers; analyst source navigation is not implementation admission. Preserve independent review, actual evidence and physical gates.

Rev04: use [task application](spec/RESEARCH-APPLICATION.md), [verified content index](spec/RESEARCH-CONTENT-INDEX.md) and explicit exceptions; execute `node tools/audit_research_content.cjs` plus previous three workflow checks on material changes. Content matching is navigation only; independent approved neutral requirements and physical authorization remain mandatory.

Current checker inventory: five architecture checkers, four workflow checkers and `node tools/check_documentation_consistency.cjs`; see [current project manifest](CURRENT-PROJECT.json). Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Historical exceptions](spec/research-index/EXCEPTIONS.json) preserve the original 36 uncertain topic routes and 15 weak artifact links. Current analyst classification: 36/36 historical topic routes and 15/15 historical supporting links; independent disposition pending. See [classified source review](spec/review/TARGETED-SOURCE-REVIEW.md) (analyst/reviewer only) and [review packet](spec/review/README.md). Historical exception inventory remains immutable; no global reread, automatic acceptance, or implementer export. WF-03 bounded SDK feasibility is complete; do not repeat it without a concrete new requirement. Historical critical path: WF-02 independent review and permitted handoff; superseded for active development by THM-POL-001. Current next stage: WF-04 host foundation. Independent implementers receive reviewed neutral obligations only.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.


## WF-02 — Review preparation (2026-12-25)

[Review packet](spec/review/README.md), [manifest](spec/review/MANIFEST.json), [decision inventory](spec/review/DECISIONS.json), [preparation receipt](WF02-PREPARATION-RECEIPT.json). All six prior WF-01 pinned blobs checked; 249 decision rows cover the existing 89 requirements, 14 SAF, 18 features, 17 open decisions, 16 risks, 33 modules and 62 bindings. This is not a new task denominator. Role-gated reading order corrects earlier broad repository reading directions; an unexposed implementer must receive only separately approved exact neutral inputs and allowed public contracts, not this repo or reviewer material. Product-candidate profile is a design superset, not feature selection or physical permission. CR-04/CR-08 and WF-02 remain open, no actual independent reviewer or approved export. Existing WF-03 bounded receipts reusable, no duplicate compile or measured product claim. Run `node tools/check_review_preparation.cjs`; current manifest controls continuity.
