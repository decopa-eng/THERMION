# THERMION — Agent 00 primary research catalogue

**Document:** THM-AG00-PRIMARY-MASTER · **Revision:** 01 · **Stage:** 70 · **Date:** 2026-12-24  
**Archive snapshot:** [3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be](https://github.com/decopa-eng/THERMION/tree/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be)  
**Status:** BOUNDED PRIMARY DESK RESEARCH / PHYSICAL AND IMPLEMENTATION ACCEPTANCE OPEN

This is the consolidated analyst reading point for 68 root-level primary research reports from stages 01–69. It indexes 276 canonical editorial identifiers, not 276 independent discoveries or requirements. Repeated evidence is described once by domain, source IDs retained, original report history preserved. Auxiliary work and other agents are not reclassified; see the existing [cross-agent master](CONSOLIDATED-RESEARCH.md). [Machine-readable archive and correction ledger](agent00-primary-catalogue-evidence.json). The primary corpus is the six pinned official Panda Breath application files only; upstream SDK is used as a public contract comparison. No EmberCore/EmberBase reuse or consultation in this Agent 00 pass. Analyst archive is not an approved implementation handoff; separate reviewed neutral requirements and independent staffing attestation are still mandatory.

## 1. Current domain conclusions

| Domain | Current evidence, not product acceptance | Existing gates |
|---|---|---|
| A. Primary image and provenance | Six official applications, 7,321,200 bytes; all six file/internal digests and XOR checked; 36 segment fingerprints and 30 directed exact-block comparisons. Header size is a declaration, not installed Flash; no secure-boot authenticity. Keep 04.x a separate analysis family. No source or binary reuse. | THM-OPEN-005,006,010 |
| B. Thermal request, fault and safety control | Two-stage policy/request/IRQ handoff; selected sensor-status and elapsed supervision paths clear requests. Conditional mode-disable setter, notification word, update busy word, operation count and physical feedback are distinct. No universal fault latch, physical off or shutdown-time proof. Vendor comparison constants are observations, never approved limits. | THM-OPEN-001,002,003,004,006 |
| C. Sensor acquisition, calibration and freshness | Two selected ADC channels, separate calibration gates and five-sample averaging; table invariants corroborated for six images without reproducing tables. Raw classification, calibrated value, loop timestamp, validity and coherent publication are not interchangeable. Physical roles, calibrated accuracy and sample age remain unverified. | THM-OPEN-003,002,006 |
| D. Startup, interrupts, reset and independent physical protection | All six selected BSS clear ranges contain prior logical requests; five legacy local control entries register IRQ before output configuration; selected 04.x reverses that order and checks errors. GPIO latch, output enable, pad/load state and sensor-ready state are distinct. Watchdog/brownout paths are static; independent cutoff and actual revision remain unproven. | THM-OPEN-001,002,003,004,006 |
| E. Operating modes, local inputs and indicators | Mode selection and enable fields are separate. Selected 04.x input timer/list, 10-ms nominal observation window, pending vs published events and update-generation suppression are evidenced. Deferred defaults/restart linkage and indicator mapping are not complete factory-reset semantics or physical LED behavior. | THM-OPEN-001,002,007,008 |
| F. Printer telemetry, AUTO freshness and public protocol boundaries | Bambu and Moonraker field projection, session state and selected AUTO consumer traced; both selected threshold operands use target temperature. Klipper-associated alternate record is not proof of a live connection. Retry/discovery/connection timers are not per-field expiry. Network authentication, complete producer coverage and stale behavior open. | THM-OPEN-002,006,008 |
| G. BLE provisioning and radio lifecycle | Selected GATT bounds, callback staging, host/controller lifecycle and cleanup evidence. Normal shutdown, complete authenticated lifecycle and actual resource reclaim remain open. No private credential extraction or cloud impersonation. | THM-OPEN-006,008,010 |
| H. OTA integrity, journal and recovery | Application digest, journal CRC/bounds, selected mark-valid and rollback invocation are distinct from actual security policy and physical isolation. Stage 64 full-file screen found three raw magic hits, zero plausible standard records. No installed partition/eFuse/bootloader evidence; no deployment. | THM-OPEN-001,002,004,005,008 |
| I. Persistent schema, deferred writes and migration | Selected legacy payload sums 429/429/565/711/719 B and 04.x 1021 B; six distinct expected markers. 255 direction/key cases, 285 abstract interruption prefixes and 570 abstract publication cases demonstrate model boundaries only. Per-key commit is not a multi-key transaction; actual migration and durable intent remain open. | THM-OPEN-002,005,008 |
| J. Network and crypto resource lifecycle | Selected task stacks and MQTT buffers, Wi-Fi requests, pbuf/TCP and TLS allocation paths; all six selected TLS record requests total 21,146 B per setup path, not measured peak. Revised mailbox requests 220/116 B include queue control. Crypto lock/DMA lifetime and actual simultaneous contexts open. | THM-OPEN-006,008,009 |
| K. Heap, SRAM and power budget | Selected capability routing, TLSF/coalescing/realloc, SRAM alias and startup reclaim contracts; no free-heap/fragmentation benchmark. Nominal clock-query and Wi-Fi power-save paths do not prove runtime frequency, current consumption or safe power-state choice. | THM-OPEN-001,006,009 |
| L. Scheduler, timers and synchronization | Selected ready-list, ISR context, tick replay, timer backlog, notifications, queue/mutex and Event Group paths. Nominal tick 1 kHz; actual control period, starvation, latency, cache-disabled closure and full CFG not measured. Timeout bitmap review concern is not a reproduced fault. | THM-OPEN-002,006,009 |

## 2. Supersession and reconciliation ledger

Retain original Git history. Use the current attribution instead of superseded historical wording. Cross-reference both records where a later pass refines rather than contradicts.

| Ref | Historical record | Current authority | Reconciliation |
|---|---|---|---|
| C01 | observations.md / THM-RE-001 | primary-fingerprints.md / THM-BIN-001; hardware-protection-partition-boundary.md / THM-OTA-012 | Header speed nibble F means divider one; replace early 80 MHz wording. Actual clock unmeasured. |
| C02 | observations.md / THM-RE-012 | stage-07-thermal-timing.md; stage-08-architecture.md; stage-09-delay-refinement.md | 500 is a tick argument; nominal tick established later; no measured period. |
| C03 | ble-app-auto-cross-version.md / THM-NET-006 | mqtt-event-projection.md / THM-NET-013 | Both selected threshold operands are target, not actual. |
| C04 | netconn-pbuf-resource.md / THM-RES-020 | tcp-pbuf-allocation.md / THM-RES-021–022 | Earlier literal screen missed C.LUI; selected 04.x initial 5760 B established, not legacy runtime windows. |
| C05 | lwip-mailbox-resource.md / THM-RES-014 | queue-mutex-resource.md / THM-RES-078 | Earlier 136 B was an incomplete subtotal; 220 B core and 116 B receive mailbox are calculated requests including queue control. |
| C06 | sensor-publication-coherency.md (historical IDs 005–008) | thermal-fault-routing.md registry correction; current SENS-009–012 | Stage 24 retains SENS-005–008; stage 57 uses SENS-009–012. |
| C07 | button-mode-cross-version.md / THM-UI-004 | button-event-lifetime.md / THM-UI-008 | Suppression tracks update busy generation, not demonstrated mode change. |
| C08 | button-event-lifetime.md initial CI failure | 1dca2fe691f0766b57087f1c3add0a2bb6581f06 | Compressed-LUI decoder fixed; final successful run preserved. |
| C09 | hardware-protection-partition-boundary.md historical THM-OTA-011 | current THM-OTA-013 | Stage 27 THM-OTA-011 retains distinct boot-comparison identity. Stage 64 partition screen renumbered only; CI and evidence unchanged. |
| C10 | task-resource-inventory.md | primary-fingerprints.md; manifest.json | Per-image overhead, not constant. 1.0.4 plaintext 212139 B versus 1.0.5 uncompressed 212141 B are different version measurements; compression correlation is not attribution. |
| C11 | mode-ota-cross-version.md / THM-OTA-001 | update-admission-lifetime.md; thermal-fault-routing.md | Software guard acknowledgment is not proof of physical off or permission to re-arm. Mode ordinal zero is not independently verified physical off. |
| C12 | ota-integrity-cross-version.md unresolved mark-valid/rollback | ota-recovery-validation.md; reset-recovery.md | Selected invocation resolved; actual bootloader/eFuse/rollback configuration remains unknown. |

## 3. Verification accounting (last observed completed run)

[Run 51513093976](https://github.com/decopa-eng/THERMION/actions/runs/51513093976), job 159198949337, exact verified commit c8bf6e2c5d20ec7fcece859605508521106a4fec; prior result [Stage 69](agent00-stage69-ci-result.json). Count the latest cumulative suite once, not the sum of historical runs.

| Evidence class | Count | Meaning |
|---|---:|---|
| Static anchor/image groups | 174 | Selected metadata/operand/control-transfer checks, not exhaustive CFG |
| Synthetic/abstract cases | 5222 | Independent arithmetic and requirements models, not vendor execution |
| Nominal entry arithmetic groups | 6 | Storage accounting model, not measured Flash |
| Total counted checks/cases/groups | 5402 | All passed in the cited prior run |
| Physical tests in that suite | 0 | No deployment or physical acceptance |

This Stage 70 pass audits the existing results and source registry. It does not claim a new primary CI run or new firmware tests.

## 4. Residual evidence and stop criteria

The [shared backlog](open-issues.md) is authoritative; all five P0, five P1 and one P2 items remain open. Prioritize new evidence over repeated negative scans.

| Gate | Current missing evidence | Recommended next discriminator (not authorization) |
|---|---|---|
| 001 | Actual PCB revision, physical output/polarity and reset/partial-power state | Manufacturer schematic or qualified isolated inspection and documented electrical measurement |
| 002 | Complete request ownership, persistent fault/re-arm and actual shutdown latency | Independent requirements review and non-energized simulated fault/ownership tests; physical acceptance separately |
| 003 | Actual NTC topology, independent calibration and per-channel coherent validity | Independently characterized safe sensor fixtures; no copied table |
| 004 | Independent thermal cutoff, stuck-switch and protective isolation | Qualified inspection of actual protective parts and circuit independence |
| 005 | Installed partition/bootloader/eFuse and recovery evidence | Authorized read-only metadata acquisition when separately approved; no flash or reset operation in this stage |
| 006 | Indirect CFG, callback consumers and measured timing | Targeted unresolved application-specific traces; stop repeating already exhausted direct-address scans |
| 007 | Actual button/indicator mapping by revision | Manufacturer mapping or safe isolated verification |
| 008 | Authentication, protocol freshness, full event consumption and durable migration | Authorized local protocol fixtures, exact schema/semantic validation, independent fault models |
| 009 | Exact C++23 toolchain/build compatibility and measured RAM/Flash/CPU | Separate independently authored SDK build baseline when implementation gates permit |
| 010 | Independent staffing, reviewed neutral handoff and provenance/licensing | Explicit independent review and attestation before implementation transfer |
| 011 | Logo import and small-size variant | Approved asset retrieval and review |

No percentage of firmware completeness inferred from these counts. No production thresholds, GPIO mapping, reference code, calibration table, private schema or vendor assets approved. No target execution, hardware access, deployment or physical gate closure.

## 5. Pinned archive registry

Each source links to the exact pre-audit snapshot and retains its finding identities. Stage 64 partition-screen canonical ID is THM-OTA-013 (historical 011). Documents without numbered findings retain contextual/methodological evidence; they are not assigned invented identifiers.

### A. Primary image and provenance

| Archived report | Canonical finding identifiers |
|---|---|
| [observations.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/observations.md) | THM-RE-001, THM-RE-002, THM-RE-003, THM-RE-004, THM-RE-005, THM-RE-006, THM-RE-007, THM-RE-008, THM-RE-009, THM-RE-010, THM-RE-011, THM-RE-012, THM-RE-013, THM-RE-014, THM-RE-015 |
| [primary-fingerprints.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/primary-fingerprints.md) | THM-BIN-001, THM-BIN-002, THM-BIN-003 |
| [stage-08-architecture.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/stage-08-architecture.md) | THM-RE-020, THM-RE-021, THM-RE-022, THM-RE-023, THM-RE-024 |
| [stage-11-resolved-cfg.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/stage-11-resolved-cfg.md) | THM-RE-CFG-011, THM-RE-CFG-012, THM-RE-CFG-013, THM-RE-CFG-014, THM-RE-RES-011 |

### B. Thermal request, fault and safety control

| Archived report | Canonical finding identifiers |
|---|---|
| [stage-07-thermal-timing.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/stage-07-thermal-timing.md) | THM-RE-016, THM-RE-017, THM-RE-018, THM-RE-019 |
| [stage-09-control-flow.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/stage-09-control-flow.md) | THM-RE-025, THM-RE-026, THM-RE-027 |
| [stage-09-delay-refinement.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/stage-09-delay-refinement.md) | Context / refinement |
| [thermal-control-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/thermal-control-cross-version.md) | THM-CTL-001, THM-CTL-002, THM-CTL-003, THM-CTL-004 |
| [thermal-fault-routing.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/thermal-fault-routing.md) | THM-FAULT-001, THM-FAULT-002, THM-FAULT-003, THM-FAULT-004 |
| [update-admission-lifetime.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/update-admission-lifetime.md) | THM-FAULT-005, THM-FAULT-006, THM-FAULT-007, THM-FAULT-008 |
| [notification-producer-inventory.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/notification-producer-inventory.md) | THM-FAULT-009, THM-FAULT-010, THM-FAULT-011, THM-FAULT-012 |

### C. Sensor acquisition, calibration and freshness

| Archived report | Canonical finding identifiers |
|---|---|
| [sensor-status-freshness.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/sensor-status-freshness.md) | THM-SENS-001, THM-SENS-002, THM-SENS-003, THM-SENS-004 |
| [thermal-state-persistence.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/thermal-state-persistence.md) | THM-SENS-005, THM-SENS-006, THM-SENS-007, THM-SENS-008 |
| [adc-filter-workload.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/adc-filter-workload.md) | THM-RES-089, THM-RES-090, THM-RES-091, THM-RES-092 |
| [adc-calibration-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/adc-calibration-cross-version.md) | THM-RES-093, THM-RES-094, THM-RES-095, THM-RES-096 |
| [adc-calibration-arithmetic.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/adc-calibration-arithmetic.md) | THM-RES-097, THM-RES-098, THM-RES-099, THM-RES-100 |
| [sensor-publication-coherency.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/sensor-publication-coherency.md) | THM-SENS-009, THM-SENS-010, THM-SENS-011, THM-SENS-012 |

### D. Startup, interrupts, reset and independent physical protection

| Archived report | Canonical finding identifiers |
|---|---|
| [irq-timing-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/irq-timing-cross-version.md) | THM-IRQ-004, THM-IRQ-005, THM-IRQ-006 |
| [irq-persistence-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/irq-persistence-cross-version.md) | THM-IRQ-001, THM-IRQ-002, THM-IRQ-003, THM-NVS-001, THM-NVS-002, THM-NVS-003 |
| [startup-watchdog.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/startup-watchdog.md) | THM-BOOT-001, THM-BOOT-002, THM-BOOT-003, THM-BOOT-004 |
| [reset-recovery.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/reset-recovery.md) | THM-BOOT-005, THM-BOOT-006, THM-OTA-010, THM-OTA-011 |
| [interrupt-watchdog-event.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/interrupt-watchdog-event.md) | THM-BOOT-007, THM-BOOT-008, THM-IRQ-007, THM-IRQ-008 |
| [rtc-watchdog-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/rtc-watchdog-lifecycle.md) | THM-BOOT-009, THM-BOOT-010, THM-BOOT-011, THM-BOOT-012 |
| [brownout-shutdown.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/brownout-shutdown.md) | THM-BOOT-013, THM-BOOT-014, THM-BOOT-015, THM-BOOT-016 |
| [startup-request-initialization.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/startup-request-initialization.md) | THM-BOOT-017, THM-BOOT-018, THM-BOOT-019, THM-BOOT-020 |
| [control-startup-order.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/control-startup-order.md) | THM-BOOT-021, THM-BOOT-022, THM-BOOT-023, THM-BOOT-024 |
| [gpio-driver-service.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/gpio-driver-service.md) | THM-BOOT-025, THM-BOOT-026, THM-BOOT-027, THM-BOOT-028 |
| [hardware-protection-partition-boundary.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/hardware-protection-partition-boundary.md) | THM-HW-001, THM-HW-002, THM-OTA-012, THM-OTA-013 |

### E. Operating modes, local inputs and indicators

| Archived report | Canonical finding identifiers |
|---|---|
| [mode-ota-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/mode-ota-cross-version.md) | THM-MODE-001, THM-MODE-002, THM-MODE-003, THM-OTA-001, THM-OTA-002 |
| [button-mode-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/button-mode-cross-version.md) | THM-UI-001, THM-UI-002, THM-UI-003, THM-UI-004 |
| [button-event-lifetime.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/button-event-lifetime.md) | THM-UI-005, THM-UI-006, THM-UI-007, THM-UI-008 |
| [local-action-indicator.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/local-action-indicator.md) | THM-UI-009, THM-UI-010, THM-UI-011, THM-UI-012 |

### F. Printer telemetry, AUTO freshness and public protocol boundaries

| Archived report | Canonical finding identifiers |
|---|---|
| [printer-telemetry-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/printer-telemetry-cross-version.md) | THM-NET-001, THM-NET-002, THM-NET-003, THM-NET-004 |
| [protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/protocol-observations.md) | Context / refinement |
| [ble-app-auto-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ble-app-auto-cross-version.md) | THM-BLE-005, THM-BLE-006, THM-BLE-007, THM-NET-005, THM-NET-006 |
| [auto-source-freshness.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/auto-source-freshness.md) | THM-NET-007, THM-NET-008, THM-NET-009 |
| [mqtt-event-projection.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/mqtt-event-projection.md) | THM-NET-010, THM-NET-011, THM-NET-012, THM-NET-013 |

### G. BLE provisioning and radio lifecycle

| Archived report | Canonical finding identifiers |
|---|---|
| [ble-provisioning-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ble-provisioning-cross-version.md) | THM-BLE-001, THM-BLE-002, THM-BLE-003, THM-BLE-004 |
| [ble-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ble-lifecycle.md) | THM-BLE-008, THM-BLE-009, THM-BLE-010, THM-BLE-011 |

### H. OTA integrity, journal and recovery

| Archived report | Canonical finding identifiers |
|---|---|
| [ota-integrity-cross-version.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ota-integrity-cross-version.md) | THM-OTA-003, THM-OTA-004, THM-OTA-005, THM-OTA-006 |
| [ota-recovery-validation.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ota-recovery-validation.md) | THM-OTA-007, THM-OTA-008, THM-OTA-009 |

### I. Persistent schema, deferred writes and migration

| Archived report | Canonical finding identifiers |
|---|---|
| [nvs-restore-error.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/nvs-restore-error.md) | THM-NVS-004, THM-NVS-005, THM-NVS-006, THM-NVS-007 |
| [nvs-schema-deferred-write.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/nvs-schema-deferred-write.md) | THM-NVS-008, THM-NVS-009, THM-NVS-010, THM-NVS-011 |
| [nvs-cross-version-migration.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/nvs-cross-version-migration.md) | THM-NVS-012, THM-NVS-013, THM-NVS-014, THM-NVS-015 |
| [nvs-migration-fault-model.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/nvs-migration-fault-model.md) | THM-NVS-016, THM-NVS-017, THM-NVS-018, THM-NVS-019 |

### J. Network and crypto resource lifecycle

| Archived report | Canonical finding identifiers |
|---|---|
| [task-resource-inventory.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/task-resource-inventory.md) | THM-RES-001, THM-RES-002, THM-RES-003, THM-RES-004 |
| [mqtt-memory-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/mqtt-memory-lifecycle.md) | THM-RES-005, THM-RES-006, THM-RES-007, THM-RES-008 |
| [wifi-outbox-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/wifi-outbox-resource.md) | THM-RES-009, THM-RES-010, THM-RES-011, THM-RES-012 |
| [lwip-mailbox-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/lwip-mailbox-resource.md) | THM-RES-013, THM-RES-014, THM-RES-015, THM-RES-016 |
| [netconn-pbuf-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/netconn-pbuf-resource.md) | THM-RES-017, THM-RES-018, THM-RES-019, THM-RES-020 |
| [tcp-pbuf-allocation.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/tcp-pbuf-allocation.md) | THM-RES-021, THM-RES-022, THM-RES-023, THM-RES-024 |
| [tls-record-allocation.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/tls-record-allocation.md) | THM-RES-025, THM-RES-026, THM-RES-027, THM-RES-028 |
| [crypto-allocator-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/crypto-allocator-resource.md) | THM-RES-029, THM-RES-030, THM-RES-031, THM-RES-032 |
| [crypto-gdma-lock.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/crypto-gdma-lock.md) | THM-RES-033, THM-RES-034, THM-RES-035, THM-RES-036 |
| [ecc-curve-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/ecc-curve-resource.md) | THM-RES-037, THM-RES-038, THM-RES-039, THM-RES-040 |

### K. Heap, SRAM and power budget

| Archived report | Canonical finding identifiers |
|---|---|
| [clock-power-saving.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/clock-power-saving.md) | THM-PWR-001, THM-PWR-002, THM-PWR-003, THM-PWR-004 |
| [heap-tlsf-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/heap-tlsf-resource.md) | THM-RES-041, THM-RES-042, THM-RES-043, THM-RES-044 |
| [heap-realloc-coalescing.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/heap-realloc-coalescing.md) | THM-RES-045, THM-RES-046, THM-RES-047, THM-RES-048 |
| [sram-cache-boundary.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/sram-cache-boundary.md) | THM-RES-049, THM-RES-050, THM-RES-051, THM-RES-052 |
| [startup-heap-reclaim.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/startup-heap-reclaim.md) | THM-RES-053, THM-RES-054, THM-RES-055, THM-RES-056 |

### L. Scheduler, timers and synchronization

| Archived report | Canonical finding identifiers |
|---|---|
| [scheduler-selection.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/scheduler-selection.md) | THM-RES-057, THM-RES-058, THM-RES-059, THM-RES-060 |
| [interrupt-context-resume.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/interrupt-context-resume.md) | THM-RES-061, THM-RES-062, THM-RES-063, THM-RES-064 |
| [systimer-tick.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/systimer-tick.md) | THM-RES-065, THM-RES-066, THM-RES-067, THM-RES-068 |
| [esp-timer-dispatch.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/esp-timer-dispatch.md) | THM-RES-069, THM-RES-070, THM-RES-071, THM-RES-072 |
| [task-notification-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/task-notification-resource.md) | THM-RES-073, THM-RES-074, THM-RES-075, THM-RES-076 |
| [queue-mutex-resource.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/queue-mutex-resource.md) | THM-RES-077, THM-RES-078, THM-RES-079, THM-RES-080 |
| [mutex-timeout-event-group.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/mutex-timeout-event-group.md) | THM-RES-081, THM-RES-082, THM-RES-083, THM-RES-084 |
| [task-delay-timeout.md](https://github.com/decopa-eng/THERMION/blob/3ab3212e1cec9145e3a1a4c45d4ad2d4cefc78be/research/task-delay-timeout.md) | THM-RES-085, THM-RES-086, THM-RES-087, THM-RES-088 |

GNU C++23 · ESP-IDF 6.1.1 · Independent Clean-Room Firmware. Research evidence only.

**Post-snapshot extension (Stage 71):** [THM-UI-013–015 / THM-FAULT-013](local-action-record-ownership.md). The original 68-report/276-ID pinned catalogue counts remain unchanged; this additional research is not counted in that archived snapshot. Consumer and physical P0 gates remain open.

**Post-snapshot extension (Stage 72):** [THM-UI-016–017 / THM-FAULT-014](local-action-address-provenance.md). Method validation, not additional consumer behavior. Original archived counts unchanged.

**Post-snapshot extension (Stage 73):** [THM-MODE-004–007](drying-session-lifetime.md). Selected drying timebase and terminal request/report boundary; original archive counts unchanged.

**Post-snapshot extension (Stage 74):** [THM-MODE-008–011](drying-cross-version.md). Legacy countdown comparison and selected preset evidence; original archive counts unchanged.

**Post-snapshot extension (Stage 75):** [THM-MODE-012–015](drying-material-cancellation.md). Selected material attribution and cancellation/reset evidence; pinned archive counts unchanged.

**Post-snapshot extension (Stage 76):** [THM-MODE-016–018](drying-legacy-profile.md). Numeric profile mapping across five legacy images, selected duration ownership and synthetic arithmetic; pinned archive counts unchanged.

**Post-snapshot extension (Stage 77):** [THM-FAULT-015–017 / THM-MODE-019](mode-change-recovery.md). Selected change flag consumers and guarded return contract; original archive counts unchanged.

**Post-snapshot extension (Stage 78):** [THM-BOOT-029 / THM-NVS-020–022](mode-restore-rearm.md). Selected restore and work-gate evidence; original archive counts unchanged.

**Post-snapshot extension (Stage 79):** [THM-FAULT-018–019 / THM-ACCEPT-001](fault-work-gate-acceptance.md). Five legacy live work-gate clears and proposed model; archived counts unchanged.

**Post-snapshot extension (Stage 80):** [THM-FAULT-020–021 / THM-NVS-023](legacy-fault-report-durability.md). Legacy reporting consumers and durability boundary; archived counts unchanged.

**Post-snapshot extension (Stage 81):** [THM-NVS-024–025 / THM-FAULT-022](legacy-dirty-producers.md). Original archive counts unchanged.

**Post-snapshot extension (Stage 82):** [THM-NET-014A–016A](legacy-websocket-lifetime.md). Selected legacy transport lifetime; original archive counts unchanged.

**Post-snapshot extension (Stage 83):** [THM-RES-025A–026A / THM-NET-017A](legacy-websocket-shutdown.md). Selected allocation failure and stop contracts; original archive counts unchanged.

**Post-snapshot extension (Stage 84):** [THM-NET-018A–020A](cloud-mqtt-session-lifetime.md). Selected cloud lifecycle; original archive counts unchanged.

**Post-snapshot extension (Stage 85):** [THM-NET-021A–023A](mqtt-reconnect-lifetime.md). Selected reconnect configuration and task exit; original archive counts unchanged.

**Post-snapshot extension (Stage 86):** [THM-NET-024A–026A](source-field-freshness.md). Selected projection and local AUTO admission; original archive counts unchanged.

**Post-snapshot extension (Stage 87):** [THM-CTL-005–007](gpio-request-mirror.md). Selected callback mirror provenance; original archive counts unchanged.

**Post-snapshot extension (Stage 88):** [THM-CTL-008 / THM-FAULT-023–024](restart-output-admission.md). Selected restart and output admission; original archive counts unchanged.

**Post-snapshot extension (Stage 89):** [THM-NET-027A–029A](mqtt-tls-verification.md). Selected TLS verification configuration; original archive counts unchanged.

**Post-snapshot extension (Stage 90):** [THM-BLE-012–014](ble-parser-admission.md). Selected application parser and rejection boundary; original archive counts unchanged.

**Post-snapshot extension (Stage 91):** [THM-RES-057A–059A](static-sram-budget-cross-version.md). Six-image static SRAM budget; original archive counts unchanged.

**Post-snapshot extension (Stage 92):** [THM-RES-060A–062A](heap-telemetry-largest-fit.md). Resolves selected largest-fit helper; original archive counts unchanged.

**Post-snapshot extension (Stage 93):** [THM-RES-063A–065A](task-termination-reclaim.md). Selected task reclamation; original archive counts unchanged.

## Stage 107 catalogue update

For the 36 additional distinct stage reports (71–106), current evidence accounting and residual gaps, see the [primary supplement](agent00-primary-supplement.md). Historical Stage 70 scope and counts above are preserved. The two catalogues jointly index 104 report files, not independent findings.

**Post-snapshot extension (Stage 122):** [OTA NVS API ABI binding](ota-nvs-api-abi-binding.md). Resolves NVS BLOB API flow, exact OTA payload sizes, legacy-key erase-before-v2-read semantics, and distinct lock layers; the original catalogue snapshot counts remain unchanged.

**Post-snapshot extension (Stage 123):** [OTA journal schema and CRC integrity](ota-journal-schema-integrity.md). Establishes ESP32-C3 ROM fingerprint, fixed 4-slot schema, magic/version/CRC32-LE checks, and distinct missing-key versus corruption recovery paths; original catalogue counts remain unchanged.

**Post-snapshot extension (Stage 124):** [OTA sequence high-water reservation](ota-sequence-reservation.md). Resolves 64-ID persistent high-water reservation, RAM-only allocation, reboot gaps and 3 OTA coordinator call sites; original catalogue counts remain unchanged.

**Post-snapshot extension (Stage 125):** [OTA sequence to JSON status event](ota-sequence-event-trace.md). Resolves the OTA sequence ID as a JSON numeric `sequence` property inside the `ota_device_status` event; the allocator's <2^53 boundary makes the uint64-to-double conversion exact. Original catalogue snapshot counts remain unchanged.

**Post-snapshot extension (Stage 126):** [OTA event JSON field contracts](ota-event-schema-validation.md). Distinguishes ota_upgrade and ota_device_status payload validation, exact JSON node types, and nested components.hw0003 string lookup; original catalogue counts remain unchanged.

**Post-snapshot extension (Stage 127):** [OTA protocol generation delta](ota-generation-delta.md). Compares all archived 1.x binaries with 04.00.00.02, distinguishes legacy pushall sequence_id from the new journal-backed OTA status sequence, and establishes that ota_journal is not present in the archived 1.x snapshots.

**Post-snapshot extension (Stage 128):** [OTA task-result fallback schema](ota-task-result-schema.md). Recovers the third validator branch, conditional FAILED error allow-list (22 entries), optional message/component_code, component_sn rejection and CONFIRMED metadata-tail reuse; original catalogue counts remain unchanged.

**Post-snapshot extension (Stage 130):** [MQTT topic namespace and ESP-MQTT provenance](mqtt-topic-namespace.md). Establishes seven direction/channel topic templates, separates legacy report/request literals, pins the ESP-MQTT submodule revision and checks upstream task/event/publish/enqueue/outbox contracts. OTA envelope-to-client/publish/QoS mapping remains unresolved; original catalogue counts remain unchanged.

**Post-snapshot extension (Stage 131):** [OTA payload to outbound up/ack staging queue](ota-ack-queue-trace.md). Direct OTA caller passes topic slot base+1453 and serialized payload to the shared queue function; Stage 130 topic ordering maps that seventh slot to up/ack. Verifies four-record queue, 6144-byte aggregate and 2048-byte per-payload bounds. Downstream MQTT publication and PUBACK remain open; original catalogue counts unchanged.
