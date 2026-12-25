# Development workflow — review and correction ledger

Date 2026-12-25 | Baseline `7bf7ab47dc265b08c9f7c5f5f94788168ad26f56` | Internal analyst planning only; not independent approval.

| Pass | Review | Correction |
|---|---|---|
| 1 | Exact 342 backlog entries; 27 packages; 33 modules; architecture and research crosswalk | Primary stage assignment for each ID, no new denominator. |
| 2 | Cross-agent consolidated findings and DragonBreath/DragonCore Agent02 AC01–25 | Safety and STOP before policy integration, per-field validity, durable fault vs intent, image/boot/rollback and ownership semantics mapped to stages. |
| 3 | Critical-path and scope review | Split independent admission from public SDK feasibility; parallel mock development, physical preparation and optional features; milestone outputs distinct from product task completion; conditional archival lane nonblocking. |
| 4 | Resource/evidence and release ordering | Matched baseline before optimization; freeze package before acceptance; artifact changes invalidate affected evidence; no release on mock results. |
| 5 | Executable consistency check | 342/342 unique task IDs, 24 stages, 43 edges, acyclic; 26/26 negative cases rejected in review environment. Actual hosted CI pending. |

Reviewed consolidated source domains and prior architecture receipts, not every raw archival artifact. No additional upstream source code or vendor values needed for this process design. Remaining work is actual independent admission, implementation, measurements and qualified physical review. No product source, physical operation, optimization receipt or backlog item closed. No perfection claim.

## Second review — Rev 02

Pass 6: read committed plan; verify 342 unique task assignments against current backlog. Identified explicit gaps in full product link versus mock, early non-actuating optimization, P1/P2 disposition, task/receipt identity invalidation and gate/lane ownership. Refined WF-15/16/17/19/21 and created [evidence contract](WORKFLOW-EVIDENCE.md). All eleven open issues now mapped, including five non-P0/non-clean-room issues. Pass 7: added 15 new negative policy cases, all rejected in review environment. Combined 41 negative fixtures; hosted Rev02 CI pending. Same 24 stages, 43 edges, 342 tasks; no product evidence or physical work. These tests validate plan declarations only.

## Final readback and hosted verification

Run [51702894312](https://github.com/decopa-eng/THERMION/actions/runs/51702894312), job 159828302143, tested commit `e5db21afdf1b8609860cc29fc4d8804ea0d645e6`: SUCCESS. Actual checkout and log (32,799 characters) confirmed two passing suites, 41/41 rejected negative cases, zero warning markers. Both Markdown and JSON contain 342 unique original task IDs, 24 stages, 43 dependency edges, no missing or extra entries. Eleven open issues represented. Clarification: WF-21 records REL-14 explicitly pending authorized publication at WF-22; final review of all task IDs is not a requirement to publish before acceptance or claim release done. No product task closed, no independent review or physical operation. The bounded plan review is complete; new evidence or scope changes trigger targeted revision, not endless static repetition.


## 2026-12-25 — Research-aligned workflow Rev03 verified

[R027](research/agent02/dragon-structure-r027.md) and [research register](research/RESEARCH-TO-WORKFLOW.md) are the analyst reading points. The prior R004/R005 22 GPIO/15 pad evidence was already present; now reconciled against pinned upstream board declaration and documentation. 13 Breath + 14 Core component routes, 36 pinned anchors, 14 domain findings; 360/360 research Markdown input path/blob/size records match the pinned tree. 34 catalogue navigation, 294 title-based routes requiring actual source review, 27 Agent02 topic routes and 5 directly rechecked ambiguous topics; zero unrouted entries. Every referenced task owner stage is included and all 24 stages have research routing. No full content reread, physical confirmation, new scope or independent admission.

[CI 51704645804](https://github.com/decopa-eng/THERMION/actions/runs/51704645804), exact tested commit e22dba786750c8fb38a0925f3c6bc44f282ac4e4: 3/3 passing suites, 63/63 negative cases rejected, 0 warning markers. [Receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). 342 tasks, 24 stages, 43 dependencies and 33 logical modules preserved. No product task or acceptance gate closed. Next: WF-01 neutral requirements within permitted analyst lane, then actual independent WF-02 review/admission. Do not repeatedly reopen desk research without a concrete gap.
