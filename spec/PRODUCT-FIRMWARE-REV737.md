# THERMION — Rev737 / S18 PF-12 Four-lane acceptance and optimization evidence intake

**PENDING_EXACT_CI**. Input main `c34e7340d9e6ae2cb5ecbb24b99c3127a5bd72e1`; previous verified `736`. [Candidate](review/CANDIDATE-PRODUCT-OPTIMIZATION-INTAKE-REV737.json).

Prepare fail-closed exact-scope comparison and original-domain review routing without accepting any measured obligations or inventing limits.

[Rubric](ACCEPTANCE-INTAKE-REV737.json) covers 8/8 OPEN optimization checkpoints and 25/25 original AC domains, maps all 89 NR, 14 SAF and 342 original task route candidates without accepting them, pins original plan/profile/checker source inputs and preserves 8/16. The route reuses the existing optimization byte-envelope checker, documents the applicable static FW03/RAM03 / Wi-Fi event audit boundaries and requires independent review for all eight checkpoints. The original tooling remains unchanged. Synthetic tests: 8 positive routes, 114 refusals. No runtime execution or measurements.

Original product tasks 0/342; optimization 8/16. Actual qualified gates OPEN. No physical operation, device write, external provider, independent/product acceptance, USB Flasher or release.

## Use (offline, no measurement or operation requested)

- Check the rubric with `node tools/check_acceptance_intake.cjs`; execute `node tools/test_acceptance_intake.cjs` for synthetic negative cases.
- For a separately supplied, authorized local evidence package, use `node tools/check_acceptance_intake.cjs manifest.json artifact-directory context.json`. The existing manifest schema and byte roles remain defined in [OPTIMIZATION-INTAKE.md](../OPTIMIZATION-INTAKE.md). The context is a declaration, not proof of admission.
- Context fields: schema_version 1, scope UNREVIEWED_EXACT_SCOPE_DECLARATION_ONLY, checkpoint matching manifest, evidence_class copied from the corresponding rubric row, profile_class DECLARED_ACTUAL_PRODUCT_NOT_ADMITTED_BY_TOOL; baseline/candidate each declare source_commit, source_tree, run_id, job_id, feature_profile_sha256, toolchain_sha256. Runtime rows additionally declare workload_sha256, bench_sha256, instrumentation_sha256, board_id, scenario_ids. Source/profile/workload and execution fields are checked against the byte-verified envelope.
- A returned OPEN_REVIEW_REQUIRED is a routing decision only; the exact profile, source provenance, semantic evidence, actual workload equivalence, reviewed limits, gates and actual qualified/independent evidence still require separate review. Never infer physical operation from static link, host or SDK Linux fixtures. Original USB Flasher-related IDs are retained only as historical trace; no activity added.
