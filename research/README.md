# Research index (2026-12-24)

**[Agent 00 — Primary research catalogue](agent00-primary-catalogue.md)**: 68 primary reports organized into 12 domains, canonical identifier registry, supersession ledger and residual gates; [structured archive](agent00-primary-catalogue-evidence.json). Distinct from the cross-agent master below.

**[Unified research and evidence catalogue — Agents 01, 02 and 99](CONSOLIDATED-RESEARCH.md)**: canonical English cross-agent reading point with 25 acceptance domains, 31 provider-specific records, 58 Agent 99 comparative finding groups and 196 pinned archive entries. The latest owner decision (2026-12-24) makes Independent Clean-Room Firmware mandatory; no reference firmware copying or direct adaptation. Agent 99 remains an analyst research lane; independently reviewed implementation-neutral handoff only. Original reports and Agent 00 research preserved. No safety gate closure or independently staffed clean-room attestation.

Immutable upstream snapshot: [2b9596864c24d57048f6ae2f8554dceb617c3241](https://github.com/bigtreetech/Panda_Breath/tree/2b9596864c24d57048f6ae2f8554dceb617c3241).
Six application images, 7,321,200 bytes. The six complete byte streams were fetched via the GitHub connector and their SHA-256 and internal image checksum/digest independently recomputed in this session (SHA-256 implementation checked against the abc known-answer test). Internal image digest is not an authenticity signature.

- [Manifest](manifest.json): paths, hashes, segment sizes, dates, address anchors and observed resource sizes.
- [Observations](observations.md): evidence consolidated from research stages 1–6.
- [Open issues](open-issues.md): unresolved hardware, software and verification boundaries.
- [Independent requirements](../spec/requirements.md): proposed non-vendor design requirements.
- [Verifier](../tools/verify_images.py): offline reproducible image/inventory verification (not full disassembly).

Evidence levels: **STATIC** = observed bytes or decoded instructions, **INFERENCE** = interpretation needing corroboration, **OPEN** = unproven. No physical measurements or target execution. Historical repository completeness and release history were not independently rechecked in this session.

- [Stage 07: thermal arithmetic and task timing](stage-07-thermal-timing.md): ROM symbol validation, vTaskDelay identification across all six images, task registration and GPIO19 reference-selection evidence.
- [Stage 08: scheduling, resource allocation and SDK pinning](stage-08-architecture.md) and [structured evidence](stage-08-evidence.json): 36 segments, 18 task calls, nominal tick period corroborated in six images, and official SDK tag resolution.
- [Stage 09: bounded control-flow and NTC invariants](stage-09-control-flow.md), [structured evidence](stage-09-control-flow.json), [offline analysis tool](../tools/analyze_control_flow.cjs).

- [Stage 09 delay-call reconciliation](stage-09-delay-refinement.md): revalidated six 500-tick anchors, clarified direct-only CFG metric.
- [Auxiliary product research](related-products.md), [36-image manifest and comparison evidence](related-products.json), [BIGTREETECH repository catalog](bigtreetech-catalog.json).
- [Protocol observations and independent test inventory](protocol-observations.md).

- [Auxiliary integrity audit](related-integrity/README.md), [final 36-image SHA-256 manifest](related-integrity/manifest.json), [offline verifier](../tools/verify_related_images.py): all digests match; one unexplained trailer, no authenticity assertion.
- [GPIO7 timing and initialization](irq-timing-cross-version.md), [structured evidence](irq-timing-evidence.json): six rising-edge setups, timer and 18.18 ms split, ISR allocation and initialization differences.

- [Expansion 01 — additional official repository research](expansion-01.md), [38-tree screening/source evidence](expansion-01-screening.json), [15 new verified applications](expansion-01-images.json), [C3 comparison](expansion-01-c3-comparison.json). Organization research remains open; selected corpus 57 images.

- [Expansion 02 — recovery, executable overlap and field reports](expansion-02.md), [recovery evidence](expansion-02-recovery.json), [multi-reference code overlap](expansion-02-code-overlap.json), [issue evidence](expansion-02-issues.json), [synthetic protocol fixtures](fixtures/moonraker-response-lengths.json). No new unique applications; 57 remain verified.
- [Thermal control and timing](thermal-control-cross-version.md), [structured evidence](thermal-control-evidence.json): request handoff, six 104/11999 comparison anchors, five 59999 anchors, and 04.x event-driven policy bridge.
- [Stage 11 — resolved PC-relative calls, task decomposition and ROM cross-check](stage-11-resolved-cfg.md), [CFG](stage-11-resolved-cfg.json), [button callee evidence](stage-11-button-callees.json), [ROM and resources](stage-11-rom-resources.json). Bounded static observations; no P0 closure.
- [Operating modes and OTA control coordination](mode-ota-cross-version.md), [structured evidence](mode-ota-evidence.json): mode identity and enable fields, 04.x command validation, GPIO21 decision paths and software update guard handshake.
- [Printer telemetry normalization](printer-telemetry-cross-version.md), [structured evidence](printer-telemetry-evidence.json): six Bambu tables, two state mappings, Moonraker request and detailed response normalization.

- [Final targeted auxiliary source review](auxiliary-final.md), [pinned source evidence](auxiliary-final-evidence.json), [synthetic tests](auxiliary-final-tests.json), [offline model test](../tools/test_auxiliary_message_model.cjs). Recommend closure of broad auxiliary discovery; primary firmware and physical gates unchanged.
- [Primary image and OTA integrity](ota-integrity-cross-version.md), [structured evidence](ota-integrity-evidence.json): six image boundaries, digest comparison, four-iteration journal CRC and recovery-path limits.

- [Bambu Lab stage 01](bambulab-01.md), [public-source evidence](bambulab-01-evidence.json), [synthetic telemetry tests](bambulab-01-tests.json), [offline test model](../tools/test_bambulab_telemetry_model.cjs). Independent authorized read-only integration research; no primary firmware reanalysis.

- [Bambu Lab stage 02 — capability matrix and telemetry schemas](bambulab-02.md), [source evidence](bambulab-02-evidence.json), [synthetic tests](bambulab-02-tests.json), [offline model](../tools/test_bambulab_schema_model.cjs).
- [OTA read validation and first-boot confirmation](ota-recovery-validation.md), [structured evidence](ota-recovery-validation-evidence.json): read CRC, record bounds and history consistency, state query and mark-valid wrapper.

- [Bambu Lab stage 03 — readiness, version flags and diagnostics](bambulab-03.md), [evidence](bambulab-03-evidence.json), [tests](bambulab-03-tests.json). Static error candidate, independent synthetic regression checks; no physical verification.
- [Primary segment fingerprints and IROM overlap](primary-fingerprints.md), [evidence](primary-fingerprints-evidence.json), [offline verifier](../tools/verify_primary_fingerprints.py): 36 segment digests, 15 pairwise comparisons, four directed independent repeats.

- [Ajan 01 handoff](agent01/HANDOFF.md), [Bambu Lab stage 04 — bounded projection host experiment](agent01/README.md). Research only; CI results separate.
- [Stage 17 — button events and mode outputs](button-mode-cross-version.md), [structured evidence](button-mode-evidence.json), [Ajan 00 continuity](../AGENT-00-HANDOVER.md).
- [AJAN 01 — Klipper3D upstream stage 01](agent01/klipper-01.md), [evidence](agent01/klipper-01-evidence.json), [tests](agent01/klipper-01-tests.json).
- [04.x BLE provisioning transport](ble-provisioning-cross-version.md), [structured evidence](ble-provisioning-evidence.json): direct GATT table, bounds, MTU-aware pending path and seven GAP events.
- [AJAN 01 — Klipper stage 02](agent01/klipper-02.md), [evidence](agent01/klipper-02-evidence.json), [tests](agent01/klipper-02-tests.json).
- [AJAN 01 — Klipper stage 03 targeted closure](agent01/klipper-03.md), [evidence](agent01/klipper-03-evidence.json), [tests](agent01/klipper-03-tests.json).
- [AJAN 01 — Klipper final evidence audit](agent01/klipper-04.md), [evidence](agent01/klipper-04-evidence.json), [tests](agent01/klipper-04-tests.json).
- [Stage 19 — BLE application handoff and AUTO telemetry bridge](ble-app-auto-cross-version.md), [structured evidence](ble-app-auto-evidence.json): callback registration, two TX staging regions, selected cleanup paths, masked field transfer and AUTO consumer.
- [AJAN 01 — Snapmaker stage 01](agent01/snapmaker-01.md), [evidence](agent01/snapmaker-01-evidence.json), [tests](agent01/snapmaker-01-tests.json). Prusa research deferred by owner.
- [AJAN 01 — Snapmaker stage 02](agent01/snapmaker-02.md), [evidence](agent01/snapmaker-02-evidence.json), [tests](agent01/snapmaker-02-tests.json).
- [Stage 20 — AUTO alternate source and network timer separation](auto-source-freshness.md), [structured evidence](auto-source-freshness-evidence.json): Klipper-associated record and retained Moonraker configuration, three distinct timing comparisons, teardown path and unresolved freshness.
- [Stage 21 — MQTT events, projection lifecycle and AUTO correction](mqtt-event-projection.md), [evidence](mqtt-event-projection-evidence.json): pinned SDK event ABI, fragment checks, reset range, ten numeric mask transfers and corrected threshold operands.
- [AJAN 01 — Snapmaker U1 stage 03](agent01/snapmaker-03.md), [evidence](agent01/snapmaker-03-evidence.json), [tests](agent01/snapmaker-03-tests.json).
- [Stage 22 — BLE host/controller lifecycle](ble-lifecycle.md), [evidence](ble-lifecycle-evidence.json): SDK wrapper matching, controller state transitions, host exit and bounded cleanup-reference search.
- [AJAN 01 — Snapmaker stage 04](agent01/snapmaker-04.md), [evidence](agent01/snapmaker-04-evidence.json), [tests](agent01/snapmaker-04-tests.json).
- [AJAN 01 — Snapmaker stage 05](agent01/snapmaker-05.md), [evidence](agent01/snapmaker-05-evidence.json), [tests](agent01/snapmaker-05-tests.json).
- [Stage 23 — Sensor status and sample-age readiness](sensor-status-freshness.md), [evidence](sensor-status-freshness-evidence.json): direct status dataflow in two families, state-dependent publication, local timestamp consumer and idle readiness boundary.
- [AJAN 01 — Snapmaker stage 06](agent01/snapmaker-06.md), [evidence](agent01/snapmaker-06-evidence.json), [tests](agent01/snapmaker-06-tests.json).
- [Stage 24 — Thermal state persistence and dual-loop readiness](thermal-state-persistence.md), [evidence](thermal-state-persistence-evidence.json): routing-associated state dirty mask/NVS paths in both families, legacy read-back, second timestamp writer and readiness failure label.
- [Stage 25 — NVS restore and restart boundary](nvs-restore-error.md), [evidence](nvs-restore-error-evidence.json): 04.x ntc_bit restore, cross-family error cleanup, deferred-write result and strict OTA read distinction, selected mode normalization.
- [AJAN 01 — Snapmaker stage 07](agent01/snapmaker-07.md), [evidence](agent01/snapmaker-07-evidence.json), [tests](agent01/snapmaker-07-tests.json).
- [AJAN 01 — Snapmaker stage 08](agent01/snapmaker-08.md), [evidence](agent01/snapmaker-08-evidence.json), [tests](agent01/snapmaker-08-tests.json).
- [Stage 26 — Startup watchdog and output initialization](startup-watchdog.md), [evidence](startup-watchdog-evidence.json): six-image initial TWDT configuration, reference scope, startup calls and checked GPIO init ordering.
- [AJAN 01 — Snapmaker stage 09](agent01/snapmaker-09.md), [evidence](agent01/snapmaker-09-evidence.json), [tests](agent01/snapmaker-09-tests.json).
- [Stage 27 — Reset reason and OTA rollback invocation](reset-recovery.md), [evidence](reset-recovery-evidence.json): normalized reset classifier, recovery diagnostic dataflow, selected rollback call and distinct boot timer comparisons.
- [AJAN 01 — Prusa stage 01](agent01/prusa-01.md), [evidence](agent01/prusa-01-evidence.json), [tests](agent01/prusa-01-tests.json).
- [Stage 28 — Interrupt watchdog and external event observation](interrupt-watchdog-event.md), [evidence](interrupt-watchdog-event-evidence.json): IWDT startup/tick-hook stages, bounded timestamp reference screen, request/cache/mirror distinction.
- [Stage 29 — RTC watchdog lifecycle and restart/panic boundary](rtc-watchdog-lifecycle.md), [evidence](rtc-watchdog-lifecycle-evidence.json): restart and panic RTC paths, registered startup release initializer, watchdog domains and physical limits.
- [AJAN 01 — Prusa stage 03 model vocabulary](agent01/prusa-03.md), [evidence](agent01/prusa-03-evidence.json), [tests](agent01/prusa-03-tests.json).
- [AJAN 01 — Prusa stage 04 historical status](agent01/prusa-04.md), [evidence](agent01/prusa-04-evidence.json), [tests](agent01/prusa-04-tests.json).
- [Stage 30 — Brownout and shutdown callback lifecycle](brownout-shutdown.md), [evidence](brownout-shutdown-evidence.json): five-field initial BOD configuration, interrupt and reset path, five-slot shutdown registry and bounded caller screen.
- [AJAN 01 — Prusa stage 05](agent01/prusa-05.md), [evidence](agent01/prusa-05-evidence.json), [tests](agent01/prusa-05-tests.json).
- [Stage 31 — CPU clock and Wi-Fi power saving](clock-power-saving.md), [evidence](clock-power-saving-evidence.json): six-image ROM clock query, APB distinction, two-family update references and five legacy power-save diagnostic references.
- [AJAN 01 — Prusa stage 06](agent01/prusa-06.md), [evidence](agent01/prusa-06-evidence.json), [tests](agent01/prusa-06-tests.json).
- [AJAN 01 — Prusa stage 07](agent01/prusa-07.md), [evidence](agent01/prusa-07-evidence.json).
- [Stage 32 — Task creation and resource inventory](task-resource-inventory.md), [evidence](task-resource-inventory-evidence.json): 44 direct task-create sites, selected stack requests and six-image flash/RAM category deltas.
- [AJAN 01 — Prusa stage 08](agent01/prusa-08.md), [evidence](agent01/prusa-08-evidence.json).
- [AJAN 01 — Prusa stage 09](agent01/prusa-09.md), [evidence](agent01/prusa-09-evidence.json).
- [Stage 33 — MQTT memory and lifecycle](mqtt-memory-lifecycle.md), [evidence](mqtt-memory-lifecycle-evidence.json): selected two client buffer/stack/outbox configurations, dynamic task arguments, allocation and teardown paths.
- [AJAN 01 — Prusa stage 10 and cross-ecosystem evidence index](agent01/prusa-10.md), [evidence](agent01/prusa-10-evidence.json).
- [Stage 34 — Wi-Fi and MQTT outbox resources](wifi-outbox-resource.md), [evidence](wifi-outbox-resource-evidence.json): six-image initial Wi-Fi buffer configuration, illustrative resource estimate, per-item outbox allocation and expiry.
- [AJAN 01 — cross-ecosystem traceability 01](agent01/traceability-01.md), [evidence ledger](agent01/traceability-01-evidence.json).
- [Stage 35 — lwIP core thread and mailbox resources](lwip-mailbox-resource.md), [evidence](lwip-mailbox-resource-evidence.json): six-image TCPIP parameters, 04.x queue allocation/error cleanup, thread wrapper linkage and TLS evidence limits.
- [AJAN 01 — Moonraker contract cross-check](agent01/moonraker-contract-01.md), [evidence](agent01/moonraker-contract-01-evidence.json).
- [Stage 36 — netconn and pbuf ownership](netconn-pbuf-resource.md), [evidence](netconn-pbuf-resource-evidence.json): six-slot receive queue attribution, reference-counted free/ref pairing and bounded TCP literal screen.
- [AJAN 01 — provider metadata contracts 01](agent01/provider-metadata-01.md), [evidence](agent01/provider-metadata-01-evidence.json).
- [AJAN 01 — outstanding verification triage](agent01/blocker-triage-01.md), [evidence](agent01/blocker-triage-01-evidence.json).
- [Stage 37 — TCP PCB and pbuf allocation](tcp-pbuf-allocation.md), [evidence](tcp-pbuf-allocation-evidence.json): corrected mixed-width screen, selected 04.x initial TCP fields, 18 descriptor sizes and pbuf allocation cleanup.
- [Stage 38 — TLS record and handshake allocation](tls-record-allocation.md), [evidence](tls-record-allocation-evidence.json): six-image record allocation sizes and cleanup, 04.x handshake requests and allocator dispatch.

- **[AGENT 01 — Canonical consolidated research (English)](agent01/CONSOLIDATED-RESEARCH.md)**: deduplicated BIGTREETECH, Bambu Lab, Klipper, Snapmaker and Prusa findings; stable record identifiers, pinned evidence and open verification gates. Original reports remain in the archive.
- [Stage 39 — Crypto hardware and initial allocator binding](crypto-allocator-resource.md), [evidence](crypto-allocator-resource-evidence.json): six-image register-base screen, selected AES/SHA hardware paths, legacy RSA register evidence and TLS initial capability binding.
- [Stage 40 — Shared crypto locks and GDMA allocation](crypto-gdma-lock.md), [evidence](crypto-gdma-lock-evidence.json): shared AES/SHA lock, nested candidate, lazy channel pair, retry and selected cleanup.
- [Stage 41 — ECP curve metadata and GDMA release boundary](ecc-curve-resource.md), [evidence](ecc-curve-resource-evidence.json): six-image 12-entry curve tables, 04.x lookup paths, C3 capability distinction and bounded release screening.
- [Stage 42 — Capability-aware heap and TLSF](heap-tlsf-resource.md), [evidence](heap-tlsf-resource-evidence.json): checked calloc, priority-based heap selection, selected free/minimum accounting and TLSF linkage.
- [Stage 43 — TLSF coalescing and realloc](heap-realloc-coalescing.md), [evidence](heap-realloc-coalescing-evidence.json): selected two-sided merge, free-list/bitmap updates, realloc ownership and accounting.
- [Stage 44 — SRAM aliases and cache boundary](sram-cache-boundary.md), [evidence](sram-cache-boundary-evidence.json): six-image region tables and physical intervals, 04.x reservations and selected cache/IRQ closure concern.
- [Stage 45 — Startup heap registration and reclaim](startup-heap-reclaim.md), [evidence](startup-heap-reclaim-evidence.json): runtime ROM reservation, selected region subtraction/merging, heap descriptors and deferred registration.
- [Stage 46 — Scheduler selection and stack sentinel](scheduler-selection.md), [evidence](scheduler-selection-evidence.json): selected tick deferral, bitmap priority selection, equal-priority time slicing and stack checks.
- [Stage 47 — Interrupt context and scheduler resume](interrupt-context-resume.md), [evidence](interrupt-context-resume-evidence.json): selected ISR stack transition, hardware stack monitoring, pending-ready migration and deferred tick replay.
- [Stage 48 — SYSTIMER and hardware tick catch-up](systimer-tick.md), [evidence](systimer-tick-evidence.json): six-image literal inventory, selected 04.x snapshot/conversion, one-shot/periodic separation and hardware tick replay.
- [Stage 49 — ESP Timer dispatch and backlog](esp-timer-dispatch.md), [evidence](esp-timer-dispatch-evidence.json): selected object sizing, named creation sites, task dispatch, ordered deadlines, periodic policy and deferred deletion.
- [Stage 50 — Direct notifications and stack watermark](task-notification-resource.md), [evidence](task-notification-resource-evidence.json): selected TCB notification fields, ISR wakeup and pending-ready routing, bounded callers and stack fill scan.
- [Stage 51 — Queue and mutex resource paths](queue-mutex-resource.md), [evidence](queue-mutex-resource-evidence.json): selected 84-byte queue structure, mailbox request arithmetic, semaphore/mutex ownership and priority inheritance.
- [Stage 52 — Mutex timeout and Event Group](mutex-timeout-event-group.md), [evidence](mutex-timeout-event-group-evidence.json): selected timeout adjustment, bitmap review concern, 36-byte group allocation, 24 application bits and event lifecycle.
- [Stage 53 — Task delay and timeout accounting](task-delay-timeout.md), [evidence](task-delay-timeout-evidence.json): selected relative delay, delayed-list wrap, remaining-wait accounting and application-loop timing boundary.
- [Stage 54 — ADC filter and workload](adc-filter-workload.md), [evidence](adc-filter-workload-evidence.json): selected driver lock path, rolling mean, bounded lookup, sample validity boundary and static floating-helper workload.
- [Stage 55 — ADC calibration and cross-version filter](adc-calibration-cross-version.md), [evidence](adc-calibration-cross-version-evidence.json): six-image table checks, legacy filter layout, selected ADC configuration and repeatable host verification.
- [Stage 56 — ADC calibration arithmetic](adc-calibration-arithmetic.md), [evidence](adc-calibration-arithmetic-evidence.json): selected constructor/callback, allocations, term workload and independent raw-count envelope.
- [Stage 57 — Sensor publication coherency](sensor-publication-coherency.md), [evidence](sensor-publication-coherency-evidence.json): selected error/abort contract, gated publication and independent coherency model.
- [Stage 58 — Thermal fault routing](thermal-fault-routing.md), [evidence](thermal-fault-routing-evidence.json): selected conditional mode-disable, notification and request-clear paths; Stage 57 ID collision corrected.
- [Stage 59 — Update admission lifetime](update-admission-lifetime.md), [evidence](update-admission-lifetime-evidence.json): selected operation counter, busy generation, guard acknowledgement and unresolved notification consumer.
- [Stage 60 — Notification producer inventory](notification-producer-inventory.md), [evidence](notification-producer-inventory-evidence.json): fixed-mask wrappers, selected fetch-OR-like contract, bounded address search and explicit negative-evidence limits.
- [Stage 61 — Startup request initialization](startup-request-initialization.md), [evidence](startup-request-initialization-evidence.json): six-image BSS range operands, prior request containment, selected RTC zero-span and physical reset boundary.
- [Stage 62 — Control startup order](control-startup-order.md), [evidence](control-startup-order-evidence.json): five legacy entry sequences, six common output configuration records and selected 04.x readiness boundary.
- [Stage 63 — GPIO driver and interrupt service](gpio-driver-service.md), [evidence](gpio-driver-service-evidence.json): selected register contract, 176 B table request, registration/rollback and pending status dispatch.
- [Stage 64 — Hardware protection and partition boundary](hardware-protection-partition-boundary.md), [evidence](hardware-protection-partition-boundary-evidence.json): manufacturer claims classified, independent physical cutoff unproven, full-file partition signature screen and header limits.
- [Stage 65 — Button event lifetime](button-event-lifetime.md), [evidence](button-event-lifetime-evidence.json): selected periodic timer/list, millisecond sampling window, pending/publication and corrected busy-generation suppression.
- [Stage 66 — Local action and indicator](local-action-indicator.md), [evidence](local-action-indicator-evidence.json): selected reset-to-defaults request chain, bounded record producer and logical indicator transitions.
- [Stage 67 — NVS schema and deferred write](nvs-schema-deferred-write.md), [evidence](nvs-schema-deferred-write-evidence.json): selected key/length inventory, worker mask order, producer boundary and synchronous configuration path.
- [Stage 68 — NVS cross-version migration boundary](nvs-cross-version-migration.md), [evidence](nvs-cross-version-migration-evidence.json): selected legacy record inventory, length changes and startup marker comparison.
- [Stage 69 — NVS migration fault model](nvs-migration-fault-model.md), [evidence](nvs-migration-fault-model-evidence.json): pinned upstream contract, directional metadata comparison, abstract fault boundaries and entry estimates.
- [Stage 71 — Local action record ownership](local-action-record-ownership.md), [evidence](local-action-record-ownership-evidence.json): bounded producer, static ring span, adjacent word distinction and negative-evidence limits.
- [Stage 72 — Bounded address provenance](local-action-address-provenance.md), [evidence](local-action-address-provenance-evidence.json): branch-following and call-preserved register screen, explicit negative-evidence limits.
- [Stage 73 — Drying session lifetime](drying-session-lifetime.md), [evidence](drying-session-lifetime-evidence.json): selected timebase, duration units, fractional elapsed boundary and completion reporting.
- [Stage 74 — Cross-version drying](drying-cross-version.md), [evidence](drying-cross-version-evidence.json): five legacy countdowns, terminal/disabled behavior and selected presets.
- [Stage 75 — Drying material and cancellation](drying-material-cancellation.md), [evidence](drying-material-cancellation-evidence.json): canonical profile mapping, explicit start parameter ownership and stop/reset boundaries.
- [Stage 76 — Legacy profile attribution](drying-legacy-profile.md), [evidence](drying-legacy-profile-evidence.json): legacy numeric branch mapping and independent time-accounting examples.
- [Stage 77 — Mode change and recovery](mode-change-recovery.md), [evidence](mode-change-recovery-evidence.json): selected admission return contract, change flag consumption and fault recovery boundary.
- [Stage 78 — Mode restore and re-arm boundary](mode-restore-rearm.md), [evidence](mode-restore-rearm-evidence.json): six-image record containment, five legacy work gates and 04.x selected normalization.
- [Stage 79 — Fault work gate and proposed re-arm acceptance](fault-work-gate-acceptance.md), [evidence](fault-work-gate-acceptance-evidence.json): five legacy fault-to-record links and finite independent acceptance model.
- [Stage 80 — Legacy fault report and durability](legacy-fault-report-durability.md), [evidence](legacy-fault-report-durability-evidence.json): selected flag consumers, reporting priority and separate dirty-word persistence.
- [Stage 81 — Legacy dirty producers](legacy-dirty-producers.md), [evidence](legacy-dirty-producer-evidence.json): 158 direct sites, 65 mode-bit sites and corrected expiry attribution.
- [Stage 82 — Legacy WebSocket ownership](legacy-websocket-lifetime.md), [evidence](legacy-websocket-lifetime-evidence.json): selected report serialization, per-client asynchronous copies and release boundaries.
- [Stage 83 — Legacy WebSocket allocation and shutdown](legacy-websocket-shutdown.md), [evidence](legacy-websocket-shutdown-evidence.json): selected internal byte-capability allocation, conditional failure hook and stop wait.
- [Stage 84 — Cloud MQTT session lifetime](cloud-mqtt-session-lifetime.md), [evidence](cloud-mqtt-session-lifetime-evidence.json): selected admission, subscription counter and teardown ownership.
- [Stage 85 — MQTT reconnect and task exit](mqtt-reconnect-lifetime.md), [evidence](mqtt-reconnect-lifetime-evidence.json): selected configuration, manual/automatic wait and outbox cleanup order.
- [Stage 86 — Source field freshness](source-field-freshness.md), [evidence](source-field-freshness-evidence.json): selected report marker, publication markers and AUTO admission boundary.
- [Stage 87 — GPIO request mirror provenance](gpio-request-mirror.md), [evidence](gpio-request-mirror-evidence.json): six-image post-call reload and 04.x logical idle mirror origins.
- [Stage 88 — Restart and output admission](restart-output-admission.md), [evidence](restart-output-admission-evidence.json): restart coordination getter, selected status outcomes and additional GPIO intent.
- [Stage 89 — MQTT TLS verification](mqtt-tls-verification.md), [evidence](mqtt-tls-verification-evidence.json): selected verification fields, public SDK callback contract and independent acceptance boundary.
- [Stage 90 — BLE parser admission](ble-parser-admission.md), [evidence](ble-parser-admission-evidence.json): selected repeated operation-state checks, typed lookup and rejection ownership.
- [Stage 91 — Six-image static SRAM budget](static-sram-budget-cross-version.md), [evidence](static-sram-budget-cross-version-evidence.json): selected legacy reservation tables, BSS and comparable static baseline.
- [Stage 92 — Heap telemetry and largest fit](heap-telemetry-largest-fit.md), [evidence](heap-telemetry-largest-fit-evidence.json): selected capability aggregation, per-region block walk and fit provenance.
- [Stage 93 — Task termination and reclamation](task-termination-reclaim.md), [evidence](task-termination-reclaim-evidence.json): selected task disposal, ownership and watermark callers.
- [Stage 94 — Dynamic task creation and rollback](task-creation-rollback-ownership.md): selected stack/TCB allocations, second-failure release, ready admission and conditional site arithmetic; connector verification, CI pending.
- [Stage 95 — Task initialization and admission](task-initialization-admission.md): stack fill/alignment, name and priority bounds, handle publication and ready-list admission; Stage 94/95 replay registered, CI pending.
- [Stage 96 — RISC-V context and TLS boundary](task-context-tls-boundary.md): selected alignment, TLS extent candidates, frame reservation, Stage 95 CI correction and new replay.
- [Stage 97 — Target stack and TLS contract](task-stack-target-contract.md): pinned public SDK source checks, frame and configuration arithmetic; runner pending.
- [Stage 98 — Integrated primary resource ledger](primary-resource-ledger.md): six-image baseline, conditional task/MQTT/TLS, Wi-Fi/outbox and CPU accounting; no runtime measurement.
- [Agent 98 — TLS, MQTT outbox and HTTPS OTA peak-memory interference 11](agent98-tls-mqtt-ota-peak-memory-11.md): joins TLS record buffers, partial-range OTA (documented ~12 KB RX opportunity), OTA staging allocation and QoS 1/2 outbox lifetime/cap semantics; MQTT source pinned separately to upstream commit and awaiting THERMION component revision reconciliation.
- [Agent 98 — ESP32-C3 LwIP TCP buffer and memory deep dive 10](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md), [structured evidence](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.json): v6.1.1 per-socket windows/mailboxes, OOSEQ zero-is-unbounded trap, TCP oversize candidates, custom-pbuf ownership and DMA-capability allocator split; runtime traces pending.
- [Agent 98 — C3 flash cache critical window and write chunking 09](agent98-c3-flash-cache-critical-window-09.md), [structured evidence](agent98-c3-flash-cache-critical-window-09.json): v6.1.1 256–8192 B write-chunk trade, 32 B staged-buffer path, cache-disabled IRAM/DRAM closure and C3 auto-suspend gates; no target timing or config change.
- [Agent 98 — C3 ROM services, CRC and crypto boundary audit 08](agent98-c3-rom-services-crypto-crc-audit-08.md), [structured evidence](agent98-c3-rom-services-crypto-crc-audit-08.json): exact C3 CRC/MD5 ROM aliases, capability-guarded fallback exclusion, NVS/wear-levelling consumers and C3 mbedTLS-ROM unavailability; no THERMION ELF or byte-savings claim.
- [Agent 98 — C3 ECO ROM symbol delta 07](agent98-c3-eco-rom-symbol-delta-07.md), [structured evidence](agent98-c3-eco-rom-symbol-delta-07.json): exact ESP-IDF v6.1.1 base/ECO3/ECO7 ROM linker inventory and revision/Bluetooth gates; symbol counts are not byte savings; silicon and final-map A/B remain open.
- [Agent 98 — ESP32-C3 revision and release build profile 06](agent98-esp32c3-revision-and-release-build-profile-06.md), [structured evidence](agent98-esp32c3-revision-and-release-build-profile-06.json): ECO3 ROM-linker/secure-boot boundary, development reflash-padding trap, LTO archive/exclusion mechanics and explicit GNU C++23 assertion requirements; no target build or revision change.
- [Agent 98 — ESP32-C3 64-bit division cost 05](agent98-esp32c3-64bit-division-cost-05.md), [structured evidence](agent98-esp32c3-64bit-division-cost-05.json): Stage 56's 50 selected per-batch 64-bit division calls mapped to ROM __udivdi3; fixed-point/narrowing caveats and operand-proof/benchmark plan; no timing measurement.
- [Agent 98 — ESP32-C3 software-float ROM attribution 04](agent98-esp32c3-soft-float-rom-proof-04.md), [structured evidence](agent98-esp32c3-soft-float-rom-proof-04.json): exact Stage 54 ROM symbol resolution, C3 RV32IMC/F=0/D=0 and v6.1.1 capability proof that RVfplib is unavailable; microbenchmark/fixed-point gates remain open.
- [Agent 98 — CPU, flash and measurement-instrumentation deep dive 03](agent98-cpu-flash-profiling-deep-dive-03.md): reconciles Stage 54 floating-helper workload with ESP32-C3 software-FP contract; defines cycle/time/task/SystemView measurement separation, linker-map/LTO/IRAM/flash experiments and strict numerical/fault acceptance; desk research only.\n- [Agent 98 — Wi-Fi memory and power-management contract deep dive 02](agent98-wifi-memory-power-contracts-02.md): ESP-IDF v6.1.1 Kconfig ranges/defaults, PSRAM-dependent TX selection, DMA/capability heap constraints, DTIM/DFS latency contract and corrected RX/TX experiment boundaries; target measurements remain open.
- [Agent 98 — Independent optimization research 01](agent98-optimization-research-01.md): ESP-IDF 6.1.1 cross-check, 6,400-byte static-RX experiment, ~25,600-byte static-TX capacity comparison, flash/RAM/CPU/Wi-Fi experiment ranking and matched-profile acceptance contract; desk research only.
- [Stage 99 — C++23 target TLS object experiment](task-cpp23-tls-object-experiment.md): independent five-profile compiler witness, CI pending.
- [Stage 100 — Task TLS cleanup lifetime](task-tls-cleanup-lifetime.md): selected pre-delete hook, target lifecycle boundaries and Stage 99 strict compiler correction.
- [Stage 101 — C++ TLS destructor provider](task-cpp23-destructor-provider.md): exact compiler source, conditional ownership, official SDK test intent and Stage 100 verified CI receipt.
- [Stage 102 — TLS archive attribution](task-tls-archive-attribution.md): exact target provider candidate and one-member ET_REL experiment, runner pending.
- [Stage 103 — TLS placement and compatibility](task-tls-placement-compatibility.md): Stage 102 actual provider closure and pinned linker contracts.
- [Stage 104 — TLS residual dependency ledger](task-tls-residual-dependencies.md): 17-symbol source attribution and bounded initialization ordering witness.
- [Stage 105 — TLS first-use publication](task-tls-first-use-publication.md): CAS scope, returning allocation failures and abstract ownership model.
- [Stage 106 — TLS return-flow evidence](task-tls-return-flow.md): verified historical relocation chain and new focused archive inspection/model replay pending.
- [Stage 107 — Primary catalogue supplement](agent00-primary-supplement.md): stages 71–106 grouped, 36 additional reports pinned, outstanding gates preserved.
- [Stage 108 — MQTT fragment lifecycle](mqtt-fragment-lifecycle.md): selected result/reset/ownership boundaries, replay pending.
- [Stage 109 — MQTT finalization lifecycle](mqtt-finalization-lifecycle.md): selected reject result, clearing and publication boundary; Stage 108 CI receipt.
- [Stage 110 — Observation publication acceptance](auto-observation-acceptance.md): independent abstract test oracle and Stage109 CI receipt.
- [Stage 111 — Observation ordering](auto-observation-order.md): partial-field supersession and epoch retirement oracle; Stage 110 CI closure.
- [Stage 112 — Heap diagnostic accounting](heap-diagnostic-accounting.md): target source contracts and abstract aggregation review; Stage111 CI closure.
- [Stage 113 — Heap monitor lifetime](heap-monitor-lifetime.md): observer cost, region identity and Stage112 CI closure.
- [Stage 114 — Heap aggregate accounting](heap-aggregate-accounting.md): multi-region largest-fit and summed free/minimum metrics; Stage113 CI closure.
- [Stage 115 — Heap API cross-metric semantics](heap-api-cross-metric.md): conditional get_free_size vs info total_free accounting and Stage114 checker correction.
- [Stage 114 CI result](agent00-stage114-ci-result.json): two checker-only failures and corrected 726+12 successful replay receipt.
- [Stage 116 — OTA journal write order](ota-journal-write-order.md): separate sequence update and journal-writer ordering; replay pending.
- [Stage 116 — OTA journal write order](ota-journal-write-order.md): eight primary instruction groups and recorded CI correction/receipt.
- [Stage 117 — OTA NVS blob transaction](ota-nvs-blob-transaction.md): pinned SDK write-through, versioned BLOB ordering and startup repair; firmware helper mapping remains conditional.
- Stage 117 geometry refinement: pinned NVS page is 4096 B, 32 B entries, 126 entries; 2288-B blob requires 74 entries at one chunk, plus one metadata entry per additional chunk. See ota-nvs-blob-transaction.md.
- [Stage 118 — OTA journal helper xrefs](ota-journal-helper-xrefs.md): 25 helper callsites and exact journal/status key arguments; backend identity unresolved.
- Stage 118 read-path observation was corrected in Stage 122: legacy `ota_journal` is erased, not read; commit only on successful erase; then `ota_journal_v2` is read. See `ota-nvs-api-abi-binding.md`.
- [Stage 119 — Target-version NVS contract](ota-nvs-533-target-contract.md): ESP-IDF 5.3.3 signed release baseline for firmware reporting 5.3.3-dirty; API address mapping remains unresolved.
- [Stage 120 — v5.3.3 NVS PageManager recovery](ota-nvs-page-manager-recovery.md): sequence-ordered duplicate resolution, legacy blob fallback and interrupted page compaction recovery; source-only, CI pending.
- [Stage 120 CI receipt](agent00-stage120-ci-result.json): 24/24 pinned v5.3.3 NVS source-contract and recovery groups; no physical power-cut execution.
- [Stage 121 — Conditional OTA NVS entry budget](ota-nvs-2288-entry-budget.md): conditional 2,288-byte BLOB entry geometry, partition API write shape and fragmentation arithmetic; actual backend/length binding unresolved.
- [Stage 121 CI receipt](agent00-stage121-ci-result.json): 29/29 source/recovery, 53/53 one-chunk placement and 8/8 fragmentation checks; conditional payload/API assumptions remain.

- [Stage 122 — OTA NVS API ABI binding](ota-nvs-api-abi-binding.md): strong binary/source correlation for NVS open/set_blob/get_blob/erase_key/commit/close, exact 2,288-byte and 8-byte BLOB lengths, separate application and NVS internal lock scopes.
- [Stage 122 CI receipt](agent00-stage122-ci-result.json): 12/12 call/mode/helper, 5/5 address, 8/8 ABI, 25/25 helper xrefs; static-only.
- [Stage 123 — OTA journal schema and CRC integrity](ota-journal-schema-integrity.md): ESP32-C3 ROM fingerprint, 4×568-byte journal slots, magic/version/CRC32-LE validation, missing-key vs corruption handling, status/progress admission.
- [Stage 123 CI receipt](agent00-stage123-ci-result.json): 3/3 ROM, 5/5 cut-points, 6/6 layout/integrity, 3/3 structure, 8/8 slot rules; static-only.
- [Stage 124 — OTA sequence high-water reservation](ota-sequence-reservation.md): 64-ID persistent block reservation, volatile +1 cursor, 64-bit carry/ceiling, reboot gap/no-reuse behavior, and 3 high-level caller sites.
- [Stage 124 CI receipt](agent00-stage124-ci-result.json): 4/4 mirrors, 3/3 compare/fallback, 5/5 reserve/carry/ceiling, 7/7 persistence/cursor, 3/3 OTA coordinator callers; static-only.
- [Stage 125 — OTA sequence to JSON status event](ota-sequence-event-trace.md): traces the 64-bit persisted ID through `__floatundidf`, JSON number property `sequence`, and `ota_device_status` event builder. The <2^53 ceiling preserves exact integer values through double serialization.
- [Stage 125 CI receipt](agent00-stage125-ci-result.json): 3/3 allocator output slots, 2/2 string bindings, 1/1 ROM conversion, 7/7 JSON numeric ABI, 5/5 event-builder flow; static-only.
- [Stage 126 — OTA event JSON field contracts](ota-event-schema-validation.md): strcmp-selected ota_upgrade and ota_device_status schemas, JSON node type tags, and nested components.hw0003 validation.
- [Stage 126 CI receipt](agent00-stage126-ci-result.json): 8/8 strings, 2/2 event discriminators, 6/6 field lookups, 3/3 type helpers, 4/4 ota_upgrade fields, 2/2 ota_device_status fields, 4/4 nested component checks.
- [Stage 127 — OTA protocol generation delta](ota-generation-delta.md): compares 1.0.1–1.0.5 with 04.00.00.02; separates generic pushall sequence_id from the new ota_status_seq/ota_device_status mechanism and corrects legacy ota_journal provenance.
- [Stage 127 CI receipt](agent00-stage127-ci-result.json): 5/5 old marker presence, 5/5 generic pushall, 5/5 old absence of 04.x markers, and new-image positive/negative controls; image SHA-256 inventory included.
- [Stage 128 — OTA task-result fallback schema](ota-task-result-schema.md): unnamed third validator branch, required field types, FAILED 22-code allow-list, conditional message/component_code rules, component_sn rejection guard, and CONFIRMED reuse of device-status metadata checks.
- [Agent 98 — ESP32-C3 Wi-Fi power-save and RX buffer budget 12](agent98-c3-wifi-power-rx-buffer-budget-12.md), [structured evidence](agent98-c3-wifi-power-rx-buffer-budget-12.json): modem-sleep/DTIM/listen-interval contract, persistent static RX ~16 KB baseline, AMPDU BA coupling, finite dynamic RX/OOSEQ admission, TX burst buffers and sleep-beacon IRAM/power trade; hardware measurements remain open.
- [Agent 98 — ESP32-C3 Wi-Fi task-stack and security-feature budget 13](agent98-c3-wifi-task-stack-security-feature-budget-13.md), [structured evidence](agent98-c3-wifi-task-stack-security-feature-budget-13.json): traces WPA3-SAE/OWE-STA defaults to the 6,144 B Wi-Fi task stack branch (+512 B without Newlib nano), proves the 3,072 B alternative requires disabling both security features, and defines init-call/high-water verification; no security or stack change made.
- [Agent 98 — C3 Wi-Fi feature-pruning and security/size matrix 14](agent98-c3-wifi-feature-pruning-security-size-matrix-14.md), [structured evidence](agent98-c3-wifi-feature-pruning-security-size-matrix-14.json): resolves default SoftAP/Enterprise/WPA3/OWE/H2E feature graph, mbedTLS Kconfig dependencies, official size-guide candidates and the distinction between flash pruning and the WPA3/OWE task-stack OR condition; no feature removal or byte saving claimed.
- [Agent 98 — ESP32-C3 effective Wi-Fi capability mask 15](agent98-c3-wifi-feature-capability-mask-15.md), [structured evidence](agent98-c3-wifi-feature-capability-mask-15.json): resolves C3 hardware-supported FTM/GCMP versus disabled defaults, parent-gated FTM, BSS Max Idle and 802.11k/v dependencies, and derives pristine v6.1.1 default feature mask 0x0CA1; not asserted as THERMION runtime mask.
- [Agent 98 — C3 Wi-Fi scan lifetime and reconnect budget 16](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md), [structured evidence](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.json): bounded AP-result retention, one-time driver-result release, single-record retrieval, unsupported concurrent scans, connection-priority scan starvation and conditional roaming source groups; no THERMION heap/size delta claimed.
- [Stage 128 CI receipt](agent00-stage128-ci-result.json): 13/13 strings, 3/3 strcmp, 4/4 core types, 6/6 FAILED flow, 22/22 allow-list, 4/4 optional component guards, 2/2 CONFIRMED reuse; static-only.
