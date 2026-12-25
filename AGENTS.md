# THERMION — Instructions for any incoming agent

Owner directive, 2026-12-25: the owner may use different agents and may transfer work without notice. No agent, chat, model or vendor is the permanent exclusive owner of development. Earlier assignment to Ajan 00 is a historical responsibility assignment, not an exclusivity rule. The repository is the durable source of project continuity. New agents do not require the prior conversation or permission from the previous agent to resume owner-authorized work.

## Start here (every session, including unexpected takeover)

1. Read the actual current main HEAD, working branch, local changes, open PRs and relevant recent commits; preserve other agents' work. Do not assume a recorded baseline is still HEAD.
2. Read [current project manifest](CURRENT-PROJECT.json), [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md), [README.md](README.md), [spec/requirements.md](spec/requirements.md), [research/open-issues.md](research/open-issues.md). Use relevant linked evidence, not all historical reports. Historical analyst records are not approved implementation inputs.
3. Identify your role and reference exposure, work package, prerequisites, ownership/conflicts and exact next action. Source-exposed agents cannot present themselves as unexposed independent implementers or independent reviewers of the same material. Do not read restricted analyst materials in the independent implementation lane; the reviewed neutral handoff must be provided separately. Strict Independent Clean-Room Firmware is mandatory until expressly changed by the owner. No copying/adaptation or self-attestation; keep provenance/licensing. Do not infer role separation from separate sessions or agent labels.
4. Work on highest-value unblocked tasks; do not redo completed work. Use free standard hosted runners only, no paid infrastructure; minimize owner interventions. Offline research/host tests are distinct from target build, target runtime, physical safety and release acceptance. P0 gates block deployment; preserve independent hardware protections and do not energize heater or flash hardware based on unverified evidence.
5. Before changing shared files, inspect current HEAD and coordinate non-overlapping work. Use scoped commits/branches and non-force updates; if HEAD changes, reconcile rather than overwrite. Do not erase or revert another agent's work. No secret, reference binary, private schema, decompiled code or vendor asset publication.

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

## Current execution workflow (Rev04; 2026-12-25)

Use [DEVELOPMENT-WORKFLOW.md](DEVELOPMENT-WORKFLOW.md) and [stage graph](DEVELOPMENT-WORKFLOW.json) as the execution sequence for the existing backlog. Run `node tools/check_development_workflow.cjs` on plan changes. Milestone output is distinct from product task receipt; never fabricate PASS or waive independent/physical gates. Follow the highest-value ready stage, record exact next action, preserve other agents' work and conditional scope. No exclusive agent.

Workflow Rev 02 additionally requires [evidence contract](WORKFLOW-EVIDENCE.md) and `node tools/check_workflow_evidence_policy.cjs`. Preserve identity and review receipt applicability; do not close gates through plan validation.

Workflow Rev03: see [research routes](research/RESEARCH-TO-WORKFLOW.md), R027 and verified receipt. Run all three workflow checkers; analyst source navigation is not implementation admission. Preserve independent review, actual evidence and physical gates.

Rev04: use [task application](spec/RESEARCH-APPLICATION.md), [verified content index](spec/RESEARCH-CONTENT-INDEX.md) and explicit exceptions; execute `node tools/audit_research_content.cjs` plus previous three workflow checks on material changes. Content matching is navigation only; independent approved neutral requirements and physical authorization remain mandatory.

Current checker inventory: five architecture checkers, four workflow checkers and `node tools/check_documentation_consistency.cjs`; see [current project manifest](CURRENT-PROJECT.json). Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Exceptions](spec/research-index/EXCEPTIONS.json) identify 36 uncertain topic routes and 15 weak artifact links; verify relevant ones, not global prerequisites. Independent implementers receive reviewed neutral obligations only.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.
