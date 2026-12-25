# WF-01 — Internal iterative review

Input baseline: 1a340eae. Analyst author; no independent reviewer. Draft scope only.

| Pass | Review and correction |
|---|---|
| 1 | Read workflow, 25-domain synthesis, SAF and task/source application; drafted 81 behavioral obligations, open decisions and feature dispositions. |
| 2 | Compared domain conclusions, corrected electrical fault, independent limit, derivative, timed session, mode, asynchronous completion, dependency and post-print scope gaps; 89 requirements. |
| 3 | Built 342-task and 89-requirement test objectives, 33 module and 62 port records; 98 source routes and 16-risk threat model. |
| 4 | Separated analyst/reviewer tasks from potential implementation handoff; ten correction groups, 36 uncertain topics and 15 weak artifact links excluded as direct evidence pending relevant review. |
| 5 | Added machine-checkable consistency/negative fixtures; independent review still required. |

No full raw-corpus semantic reread, no actual independent staffing or license admission, no implementation/test receipts, and no physical authorization. All seven WF-01 primary tasks remain PARTIAL/REVIEW_REQUIRED; the submitted draft milestone is distinct from product task completion. WF-02 reviewer must decide actual admission; no self-attestation.

Pass 6: first hosted neutral check [51708392567](https://github.com/decopa-eng/THERMION/actions/runs/51708392567) failed four normative wording checks (NR-11-01, NR-19-03, NR-19-04, NR-22-05). Corrected the actual SHALL statements in JSON and Markdown without relaxing the checker; rerun required. Workflow regression 51708392374 succeeded. Earlier failure retained.

## WF-01 verified draft submission

[CI run 51708503971](https://github.com/decopa-eng/THERMION/actions/runs/51708503971) tested `a9f1423ed24f4032abff6a10fffc6a283b42e1a0`: 25/25 negative fixtures rejected, no errors or warning markers. Four wording failures from the first run corrected without relaxing the validator. [WF01 receipt](WF01-RECEIPT.json) pins candidate Git blobs and individual dispositions. Draft contains 89 behavioral requirements, 14 unchanged SAF, 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 port records, 98 source package routes and ten correction groups. Seven WF-01 tasks remain partial/review-required; no checkbox/product task closure. Next WF-02 actual independent review and admission; product code and physical operation remain unauthorized. Historical research snapshots unchanged.
