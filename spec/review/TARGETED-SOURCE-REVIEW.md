# Targeted research route review — analyst only

Revision 03 | All 36 historical uncertain topic routes and all 15 weak supporting links classified at pinned snapshot `aa8d55cb3445d5f042f51fdfcafd22d237ea325e`. Original exception inventory unchanged. Candidate routing and evidence classification only, not independent acceptance or direct product evidence. No source code, reference layout, numeric settings or implementation method forwarded. No new tasks or product tests. The actual reviewer must disposition applicable findings and limitations.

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

## research/agent01/README.md

Pinned source: [lines 3–12](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent01/README.md#L3-L12); blob `5a0d14e66ad0eebc9c1152a9fcdde510544b82fc`.

Original route: continuity. Candidate route: network, printer, resource, verification. Evidence class: BOUNDED_HOST_PROTOTYPE.

The limited projection experiment tests a subset of complete synthetic JSON inputs, not a general parser, protocol compatibility, MCU stack usage or heap-free behavior. The historical SDK fetch failure is not evidence of absent support.

Requirements: THM-NR-12-02, THM-NR-18-02, THM-NR-19-03, THM-NR-22-05. Tasks: THM-WP-INT-01, THM-WP-INT-02, THM-WP-NET-09, THM-WP-NET-16, THM-WP-RAM-15, THM-WP-CPU-09, THM-WP-TST-14.

Review objective: Review selected message semantics, malformed and incomplete inputs, actual allocation/stack and admitted dependency provenance; do not adopt prototype bounds.

## research/agent01/traceability-01.md

Pinned source: [lines 3–3](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent01/traceability-01.md#L3-L3), [lines 16–72](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent01/traceability-01.md#L16-L72); blob `961d444fd11ef09c36c08d3116b2c95d2374ba8f`.

Original route: build. Candidate route: printer, verification, continuity. Evidence class: HISTORICAL_RECEIPT_RECONCILIATION.

Existing recorded passing cases and ecosystem source observations are not distinct executed product tests. Model identity, field age, capability and actual local protection require independent evidence.

Requirements: THM-NR-12-01, THM-NR-12-02, THM-NR-12-03, THM-NR-23-03, THM-NR-24-02. Tasks: THM-WP-INT-01, THM-WP-INT-06, THM-WP-INT-09, THM-WP-INT-11, THM-WP-INT-12, THM-WP-CR-06, THM-WP-REL-02.

Review objective: Reuse the existing ecosystem records without double counting; review actual selected model/firmware and field semantics.

## research/agent98-c3-eco-rom-symbol-delta-07.md

Pinned source: [lines 102–121](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98-c3-eco-rom-symbol-delta-07.md#L102-L121), [lines 172–203](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98-c3-eco-rom-symbol-delta-07.md#L172-L203); blob `4174e3a6ccaad97805c6631e7e2872278dd69b86`.

Original route: hardware. Candidate route: hardware, build, resource. Evidence class: PUBLIC_SDK_SOURCE_CONTRACT.

ROM symbol tables and linker selection conditions do not prove identical mask ROM, actual retained code or numeric size savings. Changing the minimum silicon revision changes compatibility and may affect security and recovery.

Requirements: THM-NR-01-01, THM-NR-15-01, THM-NR-19-02, THM-NR-22-01, THM-NR-22-02, THM-NR-24-03. Tasks: THM-WP-HAL-01, THM-WP-HAL-14, THM-WP-SDK-06, THM-WP-SDK-09, THM-WP-SEC-10, THM-WP-FWO-02, THM-WP-FWO-12.

Review objective: Verify actual supported silicon and exact feature-equivalent link/security/recovery evidence before any revision policy change.

## research/agent98-esp32c3-soft-float-rom-proof-04.md

Pinned source: [lines 97–118](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98-esp32c3-soft-float-rom-proof-04.md#L97-L118), [lines 170–183](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98-esp32c3-soft-float-rom-proof-04.md#L170-L183); blob `5e076dbe0788fc954df7052cd48c40286f14db3b`.

Original route: hardware. Candidate route: build, control, resource. Evidence class: PUBLIC_SDK_AND_BOUNDED_STATIC_CORRELATION.

The selected C3 ROM helper mappings and unavailable RVfplib capability narrow candidate options, not actual CPU savings or numeric safety. Generic menu options are not target availability; dependency license and ABI must be independently admitted.

Requirements: THM-NR-09-01, THM-NR-09-02, THM-NR-19-04, THM-NR-22-02, THM-NR-22-05. Tasks: THM-WP-PID-03, THM-WP-PID-06, THM-WP-SDK-08, THM-WP-FWO-07, THM-WP-CPU-01, THM-WP-CPU-15, THM-WP-CR-05.

Review objective: Review actual emitted provider, mathematical oracle, exceptional values and matched target timing; no alternative arithmetic implementation chosen.

## research/agent98/R003-thermal-observability.md

Pinned source: [lines 35–37](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R003-thermal-observability.md#L35-L37), [lines 71–89](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R003-thermal-observability.md#L71-L89); blob `91b0a54ef9da1180ae1575658a2491e86e2ad9d2`.

Original route: build. Candidate route: sensor, control, verification. Evidence class: ABSTRACT_MODEL_ONLY.

Two measured temperatures and a heater request cannot generally identify hidden thermal states with unknown independent heat inputs. Point samples may miss events. The dimensionless model does not calibrate this product or demonstrate protection.

Requirements: THM-NR-04-02, THM-NR-05-02, THM-NR-07-04, THM-NR-10-01, THM-NR-10-02, THM-NR-20-02. Tasks: THM-WP-SNS-05, THM-WP-PID-10, THM-WP-PID-11, THM-WP-SAF-13, THM-WP-DIA-01, THM-WP-DIA-09, THM-WP-TST-20.

Review objective: Review actual spatial/installation applicability, independent measurements, secondary heat and diagnostic coverage; no operational threshold inferred.

## research/agent98/R062-final-receipt-verification.md

Pinned source: [lines 9–13](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R062-final-receipt-verification.md#L9-L13), [lines 17–23](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/R062-final-receipt-verification.md#L17-L23); blob `44199cf927ceda2b5d0f09fc12cbc433592d68d2`.

Original route: continuity. Candidate route: continuity, resource, verification. Evidence class: HISTORICAL_COMPILED_RECEIPT_RECONCILIATION.

The historical Stage 106 receipt resolves its bounded compiled-member question only. Retention, runtime allocation, cancellation and Stage 108 replay limits remain distinct. The fixed optimization denominator stays 8/16.

Requirements: THM-NR-18-01, THM-NR-18-03, THM-NR-18-04, THM-NR-19-03, THM-NR-19-04, THM-NR-23-03. Tasks: THM-WP-RAM-14, THM-WP-RAM-15, THM-WP-CPU-14, THM-WP-WFO-16, THM-WP-RES-03, THM-WP-RES-04, THM-WP-TST-20.

Review objective: Reuse exact historical receipts without recounting; require actual independent build/runtime when selected paths are reachable.

## research/agent98/RP04-authority-continuity.md

Pinned source: [lines 19–27](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/RP04-authority-continuity.md#L19-L27), [lines 31–39](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/RP04-authority-continuity.md#L31-L39); blob `a71c2bfcc00880ac803ab1ae35e761d377e4a3d8`.

Original route: ui. Candidate route: control, verification. Evidence class: ABSTRACT_MODEL_ONLY.

Current permission alone cannot establish that a delayed completion belongs to current authority. The finite ordering witness does not prove actual atomicity, cancellation latency or physical effect.

Requirements: THM-NR-08-02, THM-NR-08-04, THM-NR-11-03, THM-NR-18-04. Tasks: THM-WP-MOD-08, THM-WP-MOD-12, THM-WP-SAF-08, THM-WP-SAF-11, THM-WP-TST-12.

Review objective: Review revoke/recovery/new authorization/old completion as distinct outcomes; no implementation identity scheme selected.

## research/agent98/RP09-interoperability-boundary.md

Pinned source: [lines 5–14](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/RP09-interoperability-boundary.md#L5-L14); blob `b756c98b76adcb1502dc1cca89c682d550ae0e4a`.

Original route: build. Candidate route: printer, verification, conditional. Evidence class: HISTORICAL_CATALOGUE_RECONCILIATION.

The four ecosystems have bounded source coverage, not actual compatibility. Connectivity and global timestamps cannot establish local thermal authority. Missing historical Prusa evidence is not reconstructed.

Requirements: THM-NR-12-01, THM-NR-12-02, THM-NR-12-03, THM-NR-24-02. Tasks: THM-WP-INT-02, THM-WP-INT-03, THM-WP-INT-04, THM-WP-INT-05, THM-WP-INT-11, THM-WP-INT-12, THM-WP-RES-01, THM-WP-RES-02.

Review objective: Require actual selected provider provenance and independently observed capabilities; preserve optional scope and unresolved archive evidence.

## research/agent98/RP11-coupled-optimization.md

Pinned source: [lines 7–13](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/RP11-coupled-optimization.md#L7-L13), [lines 31–37](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98/RP11-coupled-optimization.md#L31-L37); blob `79964b57f40583cf6aa30e3c190df1f076cc055b`.

Original route: ui. Candidate route: resource, network, verification. Evidence class: ABSTRACT_MODEL_ONLY.

Retiring an old operation before replacement can trade peak residency against completion delay. The finite model excludes actual contention and cannot establish equivalent service or savings.

Requirements: THM-NR-17-03, THM-NR-18-01, THM-NR-19-03, THM-NR-19-04. Tasks: THM-WP-RAM-16, THM-WP-CPU-14, THM-WP-CPU-15, THM-WP-WFO-11, THM-WP-WFO-14, THM-WP-REL-04.

Review objective: Compare identical useful work, combined lifetimes, latency and qualified deadlines; no numeric optimization adopted.

## research/agent99/R015-closure-delta.md

Pinned source: [lines 7–17](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent99/R015-closure-delta.md#L7-L17), [lines 21–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent99/R015-closure-delta.md#L21-L21); blob `24004ccd753c5dc1e89caf822085fbf9634d83c6`.

Original route: continuity. Candidate route: build, resource, continuity. Evidence class: HISTORICAL_COMPONENT_RECEIPT_RECONCILIATION.

Three historical archive summaries and registry lock metadata support bounded compile feasibility, not actual linked providers, archive-byte integrity, product dependency admission or measured crypto costs.

Requirements: THM-NR-19-02, THM-NR-19-03, THM-NR-19-04, THM-NR-22-02, THM-NR-22-05. Tasks: THM-WP-SDK-01, THM-WP-SDK-07, THM-WP-FWO-03, THM-WP-RAM-11, THM-WP-CPU-11, THM-WP-REL-11.

Review objective: Reuse the archive evidence alongside newer SDK-only final-link results; verify selected exact providers, license, real allocation and measured performance at admitted stages.

## research/expansion-01.md

Pinned source: [lines 3–16](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/expansion-01.md#L3-L16), [lines 30–45](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/expansion-01.md#L30-L45); blob `8192cbfc172503e53c0378d7946dab7ea999068d`.

Original route: build. Candidate route: continuity, conditional, verification. Evidence class: BOUNDED_CATALOGUE_SCREEN.

Selected tree and ancillary image screening is not organization-wide file coverage or evidence of hardware equivalence. String, resource and firmware overlap observations do not prove behavior or safe controls.

Requirements: THM-NR-24-02, THM-NR-24-03, THM-NR-25-02, THM-NR-23-03. Tasks: THM-WP-CR-03, THM-WP-CR-05, THM-WP-INT-11, THM-WP-RES-05.

Review objective: Use only relevant authorized public contracts and independently reviewed applicability; do not broaden the research inventory without a concrete requirement.

## research/local-action-address-provenance.md

Pinned source: [lines 7–9](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/local-action-address-provenance.md#L7-L9), [lines 24–30](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/local-action-address-provenance.md#L24-L30); blob `5a294c29927b5c5d36d5cb44cb21da10730c1ac7`.

Original route: ui. Candidate route: control, resource, verification. Evidence class: BOUNDED_REFERENCE_STATIC_LIMIT_ONLY.

A bounded static walk can recover selected references missed by simpler scans, but no new consumer found does not establish its absence or event loss. Analysis counts are not executed instructions.

Requirements: THM-NR-18-01, THM-NR-18-04, THM-NR-20-01, THM-NR-23-03. Tasks: THM-WP-NET-10, THM-WP-RAM-12, THM-WP-TST-12, THM-WP-RES-05.

Review objective: Require actual independent ownership and completion tests for selected behavior; no inferred private queue layout or general negative reachability proof.

## research/observations.md

Pinned source: [lines 11–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/observations.md#L11-L21), [lines 35–47](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/observations.md#L35-L47); blob `be65ba6702834fd4ef322eea37f3f4ed334be3e5`.

Original route: ui. Candidate route: hardware, sensor, control, update. Evidence class: HISTORICAL_REFERENCE_SUMMARY_WITH_REFINEMENTS.

Historical reference observations are candidate evidence; later timing and architecture refinements limit the earlier inferences. UI bounds, static tables, messages and embedded library strings do not establish product limits, actual timing or features.

Requirements: THM-NR-01-01, THM-NR-04-01, THM-NR-05-01, THM-NR-07-01, THM-NR-10-03, THM-NR-15-02, THM-NR-24-01. Tasks: THM-WP-HAL-01, THM-WP-SNS-01, THM-WP-SNS-04, THM-WP-PID-02, THM-WP-OTA-07, THM-WP-REL-03.

Review objective: Use the later qualified evidence requirements and explicitly selected features; never turn reference constants or timing inferences into configuration.

## research/open-issues.md

Pinned source: [lines 3–19](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/open-issues.md#L3-L19); blob `930b8a34398fa278dad442b1351d976de7852d0a`.

Original route: continuity. Candidate route: continuity, verification, hardware. Evidence class: GOVERNANCE_AND_OPEN_ISSUE_REGISTER.

The register identifies unresolved hardware, provenance and independent acceptance obligations. It is a gate inventory, not a result or waiver. Current manifest and later receipts determine bounded desk progress.

Requirements: THM-NR-02-02, THM-NR-07-04, THM-NR-23-03, THM-NR-25-01, THM-NR-25-02, THM-NR-25-03. Tasks: THM-WP-CR-01, THM-WP-CR-04, THM-WP-CR-08, THM-WP-REL-06, THM-WP-REL-15.

Review objective: Disposition each applicable open issue with actual evidence; keep independent and physical acceptance separate from desk closure.

## research/primary-fingerprints.md

Pinned source: [lines 3–5](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-fingerprints.md#L3-L5), [lines 29–35](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-fingerprints.md#L29-L35); blob `deb6e117d1649b1fc2aa11b68bbc617e1e0b7a77`.

Original route: continuity. Candidate route: continuity, update, verification. Evidence class: HISTORICAL_BINARY_IDENTITY_AND_ARITHMETIC.

Selected exact image fingerprints identify research inputs, not publisher authentication, functional equivalence or safety. Cross-version byte overlap cannot quantify behavioral change.

Requirements: THM-NR-15-01, THM-NR-22-04, THM-NR-25-02, THM-NR-23-03. Tasks: THM-WP-CR-05, THM-WP-OTA-02, THM-WP-REL-03, THM-WP-REL-10.

Review objective: Verify independent artifact identities and exact applicable context; no reference executable transfer or product compatibility inferred.

## research/related-products.md

Pinned source: [lines 3–8](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-products.md#L3-L8), [lines 16–21](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-products.md#L16-L21); blob `8720f17b5bf827d35ef4523c8e6ecf0f9c1da010`.

Original route: conditional. Candidate route: conditional, resource, continuity. Evidence class: HISTORICAL_ANCILLARY_CATALOGUE_SUPERSEDED_COUNTS.

Auxiliary products are a separate research corpus. The later integrity manifest supersedes the original pending hash count; digest matches do not authenticate a publisher or establish hardware compatibility. Releases-only assets were not inspected.

Requirements: THM-NR-24-03, THM-NR-25-02, THM-NR-19-02, THM-NR-23-03. Tasks: THM-WP-CR-05, THM-WP-FWO-09, THM-WP-REL-10, THM-WP-RES-05.

Review objective: Keep conditional applicability, original assets and actual feature-equivalent measurements separate; retain the strict-boundary exception and license limitations.

## Weak supporting-link dispositions

One navigation record is not evidence; four historical CI logs were reread; six structured report companions and four integrity batches are bounded historical records. No tests rerun, no original binary digest recomputation, no physical or product claims.

### research/RESEARCH-TO-WORKFLOW.json

Classification: NAVIGATION_NOT_EVIDENCE; blob `92c8851da2b54cb0b8f82c8a797ab91615e65073`.

Report links: [research/RESEARCH-TO-WORKFLOW.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/RESEARCH-TO-WORKFLOW.md).

The JSON status, pinned input and 360-entry inventory agree with the narrative's analyst navigation purpose. Exclude from supporting test evidence.

### research/agent00-stage117-extension-ci-result.json

Classification: HISTORICAL_CI_LOG_CORRELATED; blob `0e3bf963727a71aaf775b17eee8f9a78c68cc8b2`.

Report links: [research/ota-nvs-blob-transaction.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-nvs-blob-transaction.md).

Later Stage 117 receipt, not the original 12/12 run or the pending earlier extension mentioned in the report. Exact later checkout and 13/13 source groups, 7/7 cut points observed in the actual log; no physical power-fail evidence.

[Historical CI run 51585030705](https://github.com/decopa-eng/THERMION/actions/runs/51585030705), job 159436211682, checkout `40a230d7d4c47369d869111a5b87f09928cc5a1a`, observed PASS markers: 13/13 pinned NVS source-contract groups; 7/7 bounded journal update cut-point classifications. Zero warning markers in retrieved log.

### research/agent00-stage95-ci-result.json

Classification: HISTORICAL_CI_LOG_CORRELATED; blob `3c4ba112f9c918ea3f4c08e2c5200ead0ea5fce3`.

Report links: [research/task-creation-rollback-ownership.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-creation-rollback-ownership.md), [research/task-initialization-admission.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-initialization-admission.md), [research/task-context-tls-boundary.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-context-tls-boundary.md).

Corrected Stage 94/95 run; prior failed checker preserved. Exact checkout and three reported groups observed; do not add cumulative counts.

[Historical CI run 51569198524](https://github.com/decopa-eng/THERMION/actions/runs/51569198524), job 159383415497, checkout `4cc8936156100f9af4cc9f28cbd711c75b37073f`, observed PASS markers: 9/9 creation rollback groups; 10/10 initialization admission groups; 16/16 abstract creation reclamation cases. Zero warning markers in retrieved log.

### research/agent00-stage96-ci-result.json

Classification: HISTORICAL_CI_LOG_CORRELATED; blob `2062b073d484949dfe46dfe44d5f3093dd958010`.

Report links: [research/task-context-tls-boundary.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-context-tls-boundary.md), [research/task-stack-target-contract.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-stack-target-contract.md).

Stage 96 exact checkout and five initial-context checks observed; not measured stack or runtime.

[Historical CI run 51569547153](https://github.com/decopa-eng/THERMION/actions/runs/51569547153), job 159384557467, checkout `96e8ad68703a6ecf7e784a078e8d007142cab66c`, observed PASS markers: 5/5 initial context groups. Zero warning markers in retrieved log.

### research/agent00-stage97-ci-result.json

Classification: HISTORICAL_CI_LOG_CORRELATED; blob `e215f49da95c38e1d3d62f899edd7e858973ed95`.

Report links: [research/task-stack-target-contract.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/task-stack-target-contract.md), [research/primary-resource-ledger.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/primary-resource-ledger.md).

Stage 97 exact checkout and SDK/abstract alignment and allowance groups observed; cumulative count is not new test evidence.

[Historical CI run 51570228640](https://github.com/decopa-eng/THERMION/actions/runs/51570228640), job 159386853538, checkout `685a36bd2b884b8eec98030127ec310c2b42cbbf`, observed PASS markers: 8/8 target SDK source contract groups; 512/512 abstract stack alignment cases; 16/16 abstract configuration allowance combinations. Zero warning markers in retrieved log.

### research/agent02/dragon-structure-r027.json

Classification: STRUCTURED_REPORT_COMPANION; blob `d0f6f68d0645b04b9a4305663b793ba46b4ab999`.

Report links: [research/agent02/dragon-structure-r027.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent02/dragon-structure-r027.md).

Fourteen DF identifiers, 36 anchors, 15 pin candidates and analyst-only physical=false boundary match the report scope. No actual board binding.

### research/agent98-tls-mqtt-ota-peak-memory-11.json

Classification: STRUCTURED_REPORT_COMPANION; blob `fc60b71eaad75bc8a69fcf3d8bcfb7f48866d9af`.

Report links: [research/agent98-tls-mqtt-ota-peak-memory-11.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/agent98-tls-mqtt-ota-peak-memory-11.md).

SDK-source and MQTT/OTA lifetime observations; exact selected product component/configuration and simultaneous peak remain unresolved. No measured savings.

### research/heap-api-cross-metric-evidence.json

Classification: STRUCTURED_REPORT_COMPANION; blob `56f38eec497671369984ad578a1021c22a634609`.

Report links: [research/heap-api-cross-metric.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/heap-api-cross-metric.md).

Stage 115 hypothetical four-region accounting, not actual heap API execution. Link by stage and scope; retain conditional metric distinction.

### research/ota-journal-order-evidence.json

Classification: STRUCTURED_REPORT_COMPANION; blob `54cc70ec755bfb5f10053ad8310f4b431e889baa`.

Report links: [research/ota-journal-write-order.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-journal-write-order.md).

Stage 116 selected local order and eight groups, not exact API identity or durable atomicity. Link by stage and scope.

### research/ota-mqtt-publish-evidence.json

Classification: STRUCTURED_REPORT_COMPANION; blob `ee07a0929c6758bb74d877ee64598d0cae3e240c`.

Report links: [research/ota-mqtt-publish.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-mqtt-publish.md).

Stage 132 bounded static publish correlation, not actual packet acceptance or backend processing. No protocol implementation imported.

### research/ota-nvs-page-manager-recovery-evidence.json

Classification: STRUCTURED_REPORT_COMPANION; blob `bfdaf09504917a553b585bc39065947c7240ceaf`.

Report links: [research/ota-nvs-page-manager-recovery.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/ota-nvs-page-manager-recovery.md).

Stage 120 pinned public older SDK source and abstract recovery cases, not actual target fault injection or vendor dirty-tree equivalence.

### research/related-integrity/batch-01.json

Classification: HISTORICAL_INTEGRITY_BATCH; blob `f91a4e2fbab3af49f67a49f73b65ab37beae35cc`.

Report links: [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-integrity/README.md).

Batch 01: 8 recorded rows; reconcile identity with final manifest, not a new digest computation. No publisher authentication or hardware acceptance.

### research/related-integrity/batch-02.json

Classification: HISTORICAL_INTEGRITY_BATCH; blob `11b77e611ce07d87a8189a8e03f3f13293cdfb00`.

Report links: [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-integrity/README.md).

Batch 02: 8 recorded rows; reconcile identity with final manifest, not a new digest computation. No publisher authentication or hardware acceptance.

### research/related-integrity/batch-03.json

Classification: HISTORICAL_INTEGRITY_BATCH; blob `d90faf564222edf20ab4398f9629fb5d28138bc9`.

Report links: [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-integrity/README.md).

Batch 03: 8 recorded rows; reconcile identity with final manifest, not a new digest computation. Preserve the repeated strict-boundary exception; prefix digest matches per final manifest. No publisher authentication or hardware acceptance.

### research/related-integrity/batch-04.json

Classification: HISTORICAL_INTEGRITY_BATCH; blob `b9e4972306348b3ef52e3c4a002e67a3729776fc`.

Report links: [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-integrity/README.md).

Batch 04: 7 recorded rows; reconcile identity with final manifest, not a new digest computation. Preserve the repeated strict-boundary exception; prefix digest matches per final manifest. No publisher authentication or hardware acceptance.

## Ancillary batch reconciliation

31 stored rows, 30 distinct batch blobs, six earlier records, 36 distinct manifest images. Final stored manifest: 36 prefix-digest matches, 35 strict boundaries, one retained 5,840-byte trailer exception. No duplicate counting or fresh hash computation. See pinned [manifest](https://github.com/decopa-eng/THERMION/blob/aa8d55cb3445d5f042f51fdfcafd22d237ea325e/research/related-integrity/manifest.json).
