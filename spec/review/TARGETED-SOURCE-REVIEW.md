# Targeted research route review — analyst only

Revision 02 | Twenty of 36 previously uncertain topic routes read at pinned snapshot `aa8d55cb3445d5f042f51fdfcafd22d237ea325e`. Eight prior and twelve new records; original historical inventory unchanged. These are candidate route dispositions for an independent reviewer, not direct product evidence, new tasks or implementation instructions. No source code, reference layout, numeric settings or implementation method forwarded. 16 topic routes and 15 weak artifact links remain unreviewed by this supplement; verify when relevant. No independent review, product admission or physical permission.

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

## research/legacy-dirty-producers.md

Pinned source: [lines 26–30](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/legacy-dirty-producers.md#L26-L30); blob `bbfaa2e97f79ef1e70b5a535a24f821b6ae2d04a`.

Original route: ui. Candidate route: storage, control, verification. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

A change notification or persistence request does not establish a durable commit. Selected static producer paths do not prove successful flash writes or restart behavior.

Requirements: THM-NR-11-03, THM-NR-13-01, THM-NR-13-02, THM-NR-14-02. Tasks: THM-WP-MOD-12, THM-WP-NVS-05, THM-WP-NVS-08, THM-WP-NVS-12, THM-WP-SAF-09, THM-WP-TST-08.

Review objective: Review separate inhibition, durable outcome, interrupted persistence, retry and re-arm objectives without assuming that a report means a committed record.

## research/local-action-record-ownership.md

Pinned source: [lines 17–19](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/local-action-record-ownership.md#L17-L19); blob `3a7421e06d80807197527cc782bf9557beaa2e5c`.

Original route: ui. Candidate route: control, resource, ui. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Queued, consumed, acknowledged and durable local actions are different states. Selected record references are not a delivery, ownership or runtime proof.

Requirements: THM-NR-11-04, THM-NR-13-02, THM-NR-18-01, THM-NR-18-02, THM-NR-21-01. Tasks: THM-WP-MOD-09, THM-WP-MOD-10, THM-WP-NET-10, THM-WP-RAM-12, THM-WP-TST-12, THM-WP-UI-14.

Review objective: Review bounded delivery, overflow reporting, retirement and reset behavior; UI notification cannot own safety authority.

## research/notification-producer-inventory.md

Pinned source: [lines 23–31](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/notification-producer-inventory.md#L23-L31); blob `56f92d8e84af5e244aba9f162240c0bc4ec88a59`.

Original route: ui. Candidate route: resource, control, verification. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Repeated setting of an event bit need not retain multiplicity. Bounded negative address searches do not prove that a consumer or clearing path is absent.

Requirements: THM-NR-03-02, THM-NR-13-01, THM-NR-18-01, THM-NR-18-04, THM-NR-20-01. Tasks: THM-WP-SAF-08, THM-WP-SAF-11, THM-WP-NVS-12, THM-WP-NET-10, THM-WP-CPU-04, THM-WP-TST-12.

Review objective: Review event coalescence versus occurrence semantics, ownership, reset and independent inhibit; verify completion and loss without assuming event counts equal actions.

## research/ota-integrity-cross-version.md

Pinned source: [lines 6–11](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-integrity-cross-version.md#L6-L11), [lines 16–22](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-integrity-cross-version.md#L16-L22); blob `369c6007e22553c4e06aa0257b049dfddde33db0`.

Original route: continuity. Candidate route: update, storage, network. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

Digest equality is not authentication; standalone application data do not establish actual partition, bootloader or security state. Diagnostic strings cannot establish successful rollback or confirmation.

Requirements: THM-NR-15-01, THM-NR-15-02, THM-NR-15-03, THM-NR-15-04, THM-NR-16-01. Tasks: THM-WP-OTA-02, THM-WP-OTA-03, THM-WP-OTA-06, THM-WP-OTA-07, THM-WP-OTA-08, THM-WP-OTA-09, THM-WP-OTA-10, THM-WP-SEC-10, THM-WP-TST-09.

Review objective: Review independent image admission, authenticated metadata, recovery lifecycle and actual qualified partition identity; no reference layout or write authorization.

## research/ota-journal-schema-integrity.md

Pinned source: [lines 26–46](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-journal-schema-integrity.md#L26-L46), [lines 48–61](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-journal-schema-integrity.md#L48-L61); blob `53998a3b16a20e223ad13601dc04ecd73b068ffd`.

Original route: continuity. Candidate route: update, storage, verification. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Missing, malformed and unreadable durable records have different meanings; integrity validation and observed bounds do not establish atomic recovery or complete schema semantics.

Requirements: THM-NR-13-02, THM-NR-14-01, THM-NR-14-02, THM-NR-15-02, THM-NR-18-04. Tasks: THM-WP-NVS-02, THM-WP-NVS-04, THM-WP-NVS-05, THM-WP-NVS-08, THM-WP-OTA-08, THM-WP-OTA-11, THM-WP-OTA-12, THM-WP-TST-09.

Review objective: Review independent absent/corrupt/interrupted journal cases, version and lifecycle checks, representability and recovery outcome; no reference journal schema adopted.

## research/puback-guard-sequence-reservation-link.md

Pinned source: [lines 31–53](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/puback-guard-sequence-reservation-link.md#L31-L53); blob `30bcdfc783dd4bfa1d8bc5c309f1f2a0dee9bc4f`.

Original route: build. Candidate route: network, update, storage. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Transport message acknowledgement, local completion context and durable identity allocation are distinct. Static branches do not establish broker delivery or server application acknowledgement.

Requirements: THM-NR-13-02, THM-NR-14-02, THM-NR-15-02, THM-NR-18-04. Tasks: THM-WP-NET-04, THM-WP-NET-08, THM-WP-NET-12, THM-WP-NVS-05, THM-WP-OTA-11, THM-WP-OTA-12, THM-WP-TST-10.

Review objective: Review stale/duplicate completion, failed durable allocation and uncertain transport outcome; never advance a newer operation from an old acknowledgement.

## research/startup-heap-reclaim.md

Pinned source: [lines 11–11](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/startup-heap-reclaim.md#L11-L11), [lines 30–30](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/startup-heap-reclaim.md#L30-L30); blob `9ccc269d0e3b79669881a81e678af38d1c08588d`.

Original route: hardware. Candidate route: resource, build, verification. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

Static heap region and deferred registration arithmetic is not actual registered capacity, free heap or largest block. Runtime reservations and allocator costs require measurement.

Requirements: THM-NR-18-03, THM-NR-19-01, THM-NR-19-03. Tasks: THM-WP-RAM-01, THM-WP-RAM-02, THM-WP-RAM-03, THM-WP-RAM-04, THM-WP-RAM-05, THM-WP-RAM-07, THM-WP-RAM-16.

Review objective: Review actual capability-specific heap metrics, deferred registration and simultaneous residency for admitted configurations; no savings inferred from reference arithmetic.

## research/task-notification-resource.md

Pinned source: [lines 15–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-notification-resource.md#L15-L21); blob `7665c0f57ba0531c7b21a7f9337aec979d164675`.

Original route: ui. Candidate route: resource, control, verification. Evidence class: BOUNDED_REFERENCE_STATIC_ONLY.

Task notification count and delivered callbacks need not be equal. Static call inventories do not prove latency, stack sufficiency or interchangeable queue semantics.

Requirements: THM-NR-03-02, THM-NR-03-04, THM-NR-18-01, THM-NR-18-02, THM-NR-19-03, THM-NR-19-04. Tasks: THM-WP-RAM-06, THM-WP-RAM-07, THM-WP-RAM-12, THM-WP-CPU-04, THM-WP-CPU-06, THM-WP-CPU-08, THM-WP-CPU-15, THM-WP-TST-12.

Review objective: Review payload ownership, ordering, multiplicity, backpressure and measured notification-to-run latency and stack margins; no primitive substitution selected.

## research/auto-observation-acceptance.md

Pinned source: [lines 9–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/auto-observation-acceptance.md#L9-L21), [lines 23–23](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/auto-observation-acceptance.md#L23-L23); blob `314402f69c55bb6c6a9069cc09e91306bfdd6ae8`.

Original route: ui. Candidate route: printer, network, control. Evidence class: ABSTRACT_MODEL_AND_BOUNDED_STATIC_CONTEXT.

A complete transaction, individual field validity, clock certainty and local permission are different conditions. The bounded abstract oracle assumes a trusted epoch and unambiguous elapsed window; no actual firmware tests.

Requirements: THM-NR-03-01, THM-NR-11-01, THM-NR-12-01, THM-NR-12-02, THM-NR-12-03. Tasks: THM-WP-INT-06, THM-WP-INT-09, THM-WP-INT-10, THM-WP-MOD-04, THM-WP-SAF-11, THM-WP-TST-10.

Review objective: Review independently authored missing/invalid field, retired session, ambiguous clock and local inhibit cases without selecting a protocol field set or timeout.

## research/auto-observation-order.md

Pinned source: [lines 7–11](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/auto-observation-order.md#L7-L11), [lines 24–28](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/auto-observation-order.md#L24-L28); blob `d86dbba1246aadfb202665132a5c828516f403dc`.

Original route: ui. Candidate route: printer, network, control. Evidence class: ABSTRACT_MODEL_ONLY.

Last arrival can regress field state and a global watermark can discard useful partial observations. An abstract per-field ordering result does not establish coherence, freshness or trusted source identity.

Requirements: THM-NR-06-02, THM-NR-12-01, THM-NR-12-02, THM-NR-12-03, THM-NR-18-04. Tasks: THM-WP-INT-08, THM-WP-INT-09, THM-WP-INT-10, THM-WP-NET-12, THM-WP-SAF-11, THM-WP-TST-10.

Review objective: Review reorder, duplicate, session retirement and conflicting observations; keep coherent snapshot requirements separate from order. No sequence implementation selected.

## research/ota-envelope-builder.md

Pinned source: [lines 26–30](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-envelope-builder.md#L26-L30), [lines 42–44](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-envelope-builder.md#L42-L44); blob `803342ec58bb3677b5fc8079f464534ff9930357`.

Original route: ui. Candidate route: update, network, verification. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

Observed random-register use does not establish cryptographic entropy and a numeric timestamp transform does not establish time source or units. Topic context is not delivery or backend acceptance.

Requirements: THM-NR-03-01, THM-NR-15-02, THM-NR-16-01, THM-NR-18-04, THM-NR-20-02. Tasks: THM-WP-OTA-05, THM-WP-OTA-11, THM-WP-NET-04, THM-WP-NET-12, THM-WP-SEC-04, THM-WP-DIA-01, THM-WP-TST-10.

Review objective: Review explicit time provenance and identifier collision/retirement policy; require appropriate public SDK trust/entropy evidence where security depends on it. No private envelope or token format adopted.

## research/primary-resource-ledger.md

Pinned source: [lines 16–16](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-resource-ledger.md#L16-L16), [lines 31–42](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-resource-ledger.md#L31-L42), [lines 48–61](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-resource-ledger.md#L48-L61); blob `9d7febc22d90cb9f254d6589494dfe35b6880c91`.

Original route: ui. Candidate route: resource, build, verification. Evidence class: DERIVED_STATIC_LEDGER_ONLY.

Static reservations, component accounting limits and runtime allocations must not be double-counted or treated as measured residency. Prior image comparisons lack feature equivalence.

Requirements: THM-NR-17-03, THM-NR-19-01, THM-NR-19-02, THM-NR-19-03, THM-NR-19-04. Tasks: THM-WP-FWO-02, THM-WP-FWO-03, THM-WP-FWO-12, THM-WP-RAM-01, THM-WP-RAM-16, THM-WP-CPU-14, THM-WP-WFO-14, THM-WP-WFO-16, THM-WP-TST-20.

Review objective: Review matched feature/workload budgets for Flash, RAM, CPU and Wi-Fi with actual allocation lifetimes and independent timing/safety constraints; no product optimization closure.
