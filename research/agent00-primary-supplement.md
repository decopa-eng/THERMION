# Stage 107 — Primary research catalogue supplement and bounded desk-research handoff

Agent 00 / 2026-12-24. Pinned repository snapshot 24b6dbe07467fb4b2dd0bca6235158e87b4624eb. This supplements the [Stage 70 primary master catalogue](agent00-primary-catalogue.md) without changing its 68 historical reports or the cross-agent master. [Machine-readable supplement](agent00-primary-supplement-evidence.json). 36 additional stage reports, 71–106, indexed once by Git blob identity. Combined catalogue coverage: 104 distinct report files. Editorial inventory, not 104 independent discoveries or proof of exhaustive reverse engineering.

## Consolidated reading order

### Event and lifecycle (stages 71, 72)

Selected producer/bounded provenance confirmed; consumer and clear unresolved, no repeat negative scan.

- 71: [local-action-record-ownership](local-action-record-ownership.md)
- 72: [local-action-address-provenance](local-action-address-provenance.md)

### Drying and mode semantics (stages 73, 74, 75, 76, 77, 78, 79, 80, 81)

Six-image duration/restore and selected reporting paths; physical restart, durable outcome and safe authorization remain open.

- 73: [drying-session-lifetime](drying-session-lifetime.md)
- 74: [drying-cross-version](drying-cross-version.md)
- 75: [drying-material-cancellation](drying-material-cancellation.md)
- 76: [drying-legacy-profile](drying-legacy-profile.md)
- 77: [mode-change-recovery](mode-change-recovery.md)
- 78: [mode-restore-rearm](mode-restore-rearm.md)
- 79: [fault-work-gate-acceptance](fault-work-gate-acceptance.md)
- 80: [legacy-fault-report-durability](legacy-fault-report-durability.md)
- 81: [legacy-dirty-producers](legacy-dirty-producers.md)

### Transport and admission (stages 82, 83, 84, 85, 86, 89, 90)

Selected ownership, reconnect, parser and certificate construction; correlated acknowledgments, end-to-end auth, field expiry and actual cleanup remain open.

- 82: [legacy-websocket-lifetime](legacy-websocket-lifetime.md)
- 83: [legacy-websocket-shutdown](legacy-websocket-shutdown.md)
- 84: [cloud-mqtt-session-lifetime](cloud-mqtt-session-lifetime.md)
- 85: [mqtt-reconnect-lifetime](mqtt-reconnect-lifetime.md)
- 86: [source-field-freshness](source-field-freshness.md)
- 89: [mqtt-tls-verification](mqtt-tls-verification.md)
- 90: [ble-parser-admission](ble-parser-admission.md)

### Logical outputs and restart (stages 87, 88)

Logical mirrors and restart intents are not physical load feedback; no deployment authorization.

- 87: [gpio-request-mirror](gpio-request-mirror.md)
- 88: [restart-output-admission](restart-output-admission.md)

### Resource and scheduling (stages 91, 92, 93, 94, 95, 96, 97, 98)

Static image/heap/stack accounting and selected scheduler lifetimes; measured resource residency, timing and product build remain open.

- 91: [static-sram-budget-cross-version](static-sram-budget-cross-version.md)
- 92: [heap-telemetry-largest-fit](heap-telemetry-largest-fit.md)
- 93: [task-termination-reclaim](task-termination-reclaim.md)
- 94: [task-creation-rollback-ownership](task-creation-rollback-ownership.md)
- 95: [task-initialization-admission](task-initialization-admission.md)
- 96: [task-context-tls-boundary](task-context-tls-boundary.md)
- 97: [task-stack-target-contract](task-stack-target-contract.md)
- 98: [primary-resource-ledger](primary-resource-ledger.md)

### Target C++23 TLS and runtime ABI (stages 99, 100, 101, 102, 103, 104, 105, 106)

Five ET_REL profiles and one explicit partial link verified; final link and real concurrency/failure behavior open. Stage 106 CI last checked in progress.

- 99: [task-cpp23-tls-object-experiment](task-cpp23-tls-object-experiment.md)
- 100: [task-tls-cleanup-lifetime](task-tls-cleanup-lifetime.md)
- 101: [task-cpp23-destructor-provider](task-cpp23-destructor-provider.md)
- 102: [task-tls-archive-attribution](task-tls-archive-attribution.md)
- 103: [task-tls-placement-compatibility](task-tls-placement-compatibility.md)
- 104: [task-tls-residual-dependencies](task-tls-residual-dependencies.md)
- 105: [task-tls-first-use-publication](task-tls-first-use-publication.md)
- 106: [task-tls-return-flow](task-tls-return-flow.md)

## Evidence accounting and residual gates

Latest verified cumulative primary suite [51571791065](https://github.com/decopa-eng/THERMION/actions/runs/51571791065): 7,477 counted groups/cases (510 OEM static, 8 public SDK source, 6,953 synthetic/abstract, 6 arithmetic); five independently compiled ET_REL object profiles and one explicit one-member partial link tracked separately. Stage 105 abstract model executed connector-side, Stage 106 replay/return-register inspection [51574677122](https://github.com/decopa-eng/THERMION/actions/runs/51574677122) last observed in progress. Do not add historical counts or count pending tests as successful. No physical test performed.

| Outstanding discriminator | Why not closed |
|---|---|
| THM-OPEN-006 | Complete CFG, indirect-call reachability and measured timing not established. Avoid duplicate bounded negative scans. |
| THM-OPEN-008 | Selected network/parser contracts not end-to-end authorization or field freshness. |
| THM-OPEN-009 | Exact isolated C++23/Picolibc object feasibility established, not final product link or runtime resource baseline. |
| THM-OPEN-010 | Independent staffing, reviewed neutral handoff and admission still open. |
| THM-OPEN-001–005 | Physical revision, protection, calibrated sensing and installed boot/security evidence remain open. |

The Stage 104–105 first-use/ownership concerns are source/abstract evidence, not reproduced runtime faults. No independent implementation code, physical action, final product configuration, or measured savings. After the pending return-flow receipt, prioritize distinct acceptance evidence, not further equivalent TLS or raw-offset scans. The existing shared backlog remains authoritative; no gate closed by this editorial audit. Independent Clean-Room Firmware mandatory.

## Verified Stage 106 result

[Run 51574677122](https://github.com/decopa-eng/THERMION/actions/runs/51574677122), job 159401622076, exact head 24b6dbe07467fb4b2dd0bca6235158e87b4624eb: SUCCESS. Logs confirm 24/24 abstract ownership combinations and archive inspection PASS. Both archive members have identical SHA-256 ead442a5a43a83bcf26693d157ceb60cdbda509bd2d79fc372e1364d171421ad. [Actual receipt](agent00-stage106-ci-result.json).

| Selected call | Section-relative call offset | First fallthrough overwrite offset |
|---|---:|---:|
| pthread_key_create | 0x2a | 0x32 |
| pthread_once | 0x24 | 0x2c |
| pthread_setspecific | 0x5e | 0x66 |

The three recognized immediate overwrites of a0 without an observed intervening read corroborate the selected source-level status handling concerns. This is actual compiled member evidence, not a whole-function CFG, final application provider proof, or target reproduction of either failure. Primary cumulative suite remains 7,477; count this distinct replay (24 cases) and three archive observations separately. No runtime savings or physical P0 closure.

## Stage 115 catalogue update

Conditional heap free metric comparison and Stage114 deterministic CI replay correction: [Stage 115 report](heap-api-cross-metric.md). No actual runtime mismatch established.

**Stage 114 runner closure:** corrected run 51580943461 succeeded with 726/726 largest-free and 12/12 summed-metric combinations. See [receipt](agent00-stage114-ci-result.json). Stage 115 conditional API semantics is separately covered in [heap-api-cross-metric.md](heap-api-cross-metric.md).

## Stage 116 catalogue update

Selected OTA journal writer and sequence ordering evidence, with CI receipt: [Stage 116 report](ota-journal-write-order.md), [run result](agent00-stage116-ci-result.json). Durable commit and atomicity remain unresolved.
