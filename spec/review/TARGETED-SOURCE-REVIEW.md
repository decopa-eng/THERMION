# Targeted research route review — analyst only

Revision 01 | Eight of 36 previously uncertain topic routes read at pinned snapshot `aa8d55cb3445d5f042f51fdfcafd22d237ea325e`. Historical inventory remains unchanged. These are candidate route dispositions for an independent reviewer, not direct product evidence, new tasks or implementation instructions. No source code, reference layout, numeric settings or implementation method forwarded. 28 topic routes and 15 weak artifact links remain unreviewed by this supplement; verify when relevant. No independent review, product admission or physical permission.

## research/agent98/R024-snapshot-coherency.md

Pinned source: [lines 11–25](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R024-snapshot-coherency.md#L11-L25), [lines 50–77](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R024-snapshot-coherency.md#L50-L77); blob `f199906e5f6f582bb7331e50cd9f6e493780e3a0`.

Original route: sensor. Candidate route: sensor, control, resource. Evidence class: ABSTRACT_MODEL_AND_PUBLIC_CONTRACT.

Equal tokens or indices do not establish coherent, race-free, current observations when publication can wrap, overlap or reuse storage. The model is sequential and abstract; no real memory-model or timing proof.

Requirements: THM-NR-03-03, THM-NR-06-01, THM-NR-06-02, THM-NR-18-01. Tasks: THM-WP-SNS-08, THM-WP-SNS-09, THM-WP-SNS-12, THM-WP-SAF-07, THM-WP-TST-12.

Review objective: Review independently authored tests for delayed readers, repeated generation identity, concurrent producers and retirement. Check actual language/SDK synchronization and bounded completion separately; no implementation selected.

## research/agent98/R025-progress-priority.md

Pinned source: [lines 11–20](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R025-progress-priority.md#L11-L20), [lines 24–36](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R025-progress-priority.md#L24-L36), [lines 50–63](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R025-progress-priority.md#L50-L63); blob `1610df8a0b71f268233060ce3da295e2ba654eab`.

Original route: continuity. Candidate route: control, resource, verification. Evidence class: ABSTRACT_MODEL_AND_PUBLIC_CONTRACT.

Coherent data can still arrive too late. Strict-priority synthetic schedules show that retry/yield need not establish producer progress; retained inheritance can alter latency. No actual scheduler or target deadline was measured.

Requirements: THM-NR-03-01, THM-NR-03-02, THM-NR-03-04, THM-NR-10-03, THM-NR-19-04. Tasks: THM-WP-PID-02, THM-WP-SAF-08, THM-WP-SAF-11, THM-WP-CPU-02, THM-WP-CPU-06, THM-WP-CPU-14, THM-WP-TST-12.

Review objective: Review producer/consumer completion, retry exhaustion and priority/ownership interactions; verify actual timing and independent inhibit on qualified target. No priority, mutex or deadline selected.

## research/agent98/R032-integer-range.md

Pinned source: [lines 9–32](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R032-integer-range.md#L9-L32), [lines 66–73](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R032-integer-range.md#L66-L73); blob `578361e1d894302452426609f21d923e31ff9829`.

Original route: control. Candidate route: control, resource, verification. Evidence class: HOST_AND_GENERIC_OBJECT.

Defined narrowing or unsigned wrap can violate a mathematical range/capacity predicate without a sanitizer diagnostic. Host grid and selected full-width boundaries do not prove application-wide validity; generic relocatable object costs are not final linked costs.

Requirements: THM-NR-09-01, THM-NR-09-02, THM-NR-18-02, THM-NR-19-02. Tasks: THM-WP-PID-03, THM-WP-PID-06, THM-WP-NET-10, THM-WP-TST-05, THM-WP-TST-14.

Review objective: Review actual intermediate ranges, representability and boundary oracles for numeric and capacity decisions; compare feature-equivalent official target results. No arithmetic formulation selected.

## research/agent98/R033-rounding-quantization.md

Pinned source: [lines 9–24](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R033-rounding-quantization.md#L9-L24), [lines 39–52](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R033-rounding-quantization.md#L39-L52), [lines 73–74](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R033-rounding-quantization.md#L73-L74); blob `8b2e95cb684338aa723b797cb638b81939898eea`.

Original route: control. Candidate route: sensor, control, verification. Evidence class: HOST_GENERIC_OBJECT_AND_ABSTRACT_MODEL.

Rounding policy and accumulation order change individual outcomes; zero aggregate signed error does not establish individual validity. Generic scalar and abstract sequence results are not a thermal control model or product error budget.

Requirements: THM-NR-05-01, THM-NR-05-02, THM-NR-09-01, THM-NR-09-02, THM-NR-10-02. Tasks: THM-WP-SNS-03, THM-WP-SNS-05, THM-WP-SNS-06, THM-WP-PID-03, THM-WP-PID-04, THM-WP-TST-05.

Review objective: Review explicit units, signed rounding, accumulation range, saturation and bounded error against independent mathematical and metrology oracles. No production rounding mode or coefficient selected.

## research/agent98/R036-mixed-signedness.md

Pinned source: [lines 9–27](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R036-mixed-signedness.md#L9-L27), [lines 44–48](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R036-mixed-signedness.md#L44-L48); blob `d3fad8b9ddfb03910a8aeb034e882a8b560b21a3`.

Original route: control. Candidate route: control, verification. Evidence class: HOST_AND_GENERIC_OBJECT.

Mathematical ordering and membership of a valid application domain are different predicates. Mixed signedness conversions can yield unintended results even when behavior is defined. No exhaustive full-width or official SDK/product proof.

Requirements: THM-NR-05-02, THM-NR-06-04, THM-NR-09-01, THM-NR-18-02. Tasks: THM-WP-SNS-08, THM-WP-SNS-10, THM-WP-SNS-11, THM-WP-PID-03, THM-WP-TST-05, THM-WP-TST-06.

Review objective: Review negative, invalid and upper-bound inputs separately from the intended mathematical ordering; preserve an explicit validity state. No threshold or implementation selected.

## research/source-field-freshness.md

Pinned source: [lines 5–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/source-field-freshness.md#L5-L21), [lines 23–25](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/source-field-freshness.md#L23-L25); blob `7e2bfaf13936e8c4c6d42ec15c2d4ff16ad2dca6`.

Original route: control. Candidate route: network, printer, control. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Selected static reference observations distinguish report acceptance from individual field publication and session readiness. No full dominance, actual stale acceptance, authentication or physical effect established.

Requirements: THM-NR-11-01, THM-NR-11-03, THM-NR-12-01, THM-NR-12-02, THM-NR-12-03. Tasks: THM-WP-INT-06, THM-WP-INT-08, THM-WP-INT-09, THM-WP-INT-10, THM-WP-SAF-11, THM-WP-TST-10.

Review objective: Review original partial, missing, duplicate, stale and reconnected-session field cases; transport/session readiness cannot renew old observations or confer heater permission. No private layout or protocol implementation transferred.

## research/stage-09-control-flow.md

Pinned source: [lines 5–20](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/stage-09-control-flow.md#L5-L20), [lines 34–35](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/stage-09-control-flow.md#L34-L35); blob `6e1f768d4a82d76037cd5420f4be0e9a16d637e2`.

Original route: control. Candidate route: sensor, control, verification. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

Bounded control-flow counts are not runtime counts or safety measures. Candidate lookup monotonicity is not physical calibration. The delay addendum refines incomplete direct-call coverage.

Requirements: THM-NR-03-01, THM-NR-05-01, THM-NR-05-02, THM-NR-10-03. Tasks: THM-WP-SNS-03, THM-WP-SNS-04, THM-WP-SNS-05, THM-WP-PID-02, THM-WP-SAF-07.

Review objective: Require independent sensor metrology and measured actual timing; do not adopt reference table, call count or implied period. Read paired delay addendum before using timing context.

## research/stage-09-delay-refinement.md

Pinned source: [lines 3–5](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/stage-09-delay-refinement.md#L3-L5), [lines 16–16](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/stage-09-delay-refinement.md#L16-L16); blob `e585794e42fced1c11eac499d7f7c18670079674`.

Original route: control. Candidate route: control, verification. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

Earlier direct-call walker could miss PC-relative call forms; zero reported matches was not evidence of absent delay. Revalidated nominal anchors still do not prove runtime reachability, cadence or time units.

Requirements: THM-NR-03-01, THM-NR-03-02, THM-NR-10-03. Tasks: THM-WP-HAL-12, THM-WP-PID-02, THM-WP-SAF-08, THM-WP-CPU-06.

Review objective: Use explicit timebase and measured deadline/cadence evidence for independently designed control; no reference delay argument, tick rate or timing imported.
