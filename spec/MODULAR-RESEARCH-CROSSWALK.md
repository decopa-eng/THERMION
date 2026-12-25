# THERMION — Research-to-modular-architecture crosswalk

2026-12-25 | Rev 02.3 | Input `6e6b4b2268595cfd054571177d11150677734d53` | Internal analyst review, not independent admission.

Scope: all 25 consolidated acceptance domains, 10 shared printer principles and eight open optimization checkpoints, plus primary OEM, comparative and SDK residual findings at consolidated-domain level. The [unified research master](../research/CONSOLIDATED-RESEARCH.md) is the source index; this does not claim every raw file was reread. No copied implementation, new thresholds, GPIO assignments or feature admission.

## Acceptance crosswalk

| Domain | Modules | Independent design obligation | Outstanding evidence |
|---|---|---|---|
| AC01 — Board identity and typed pin ownership | board, hal, actuator_hal | Qualified board descriptor; silicon GPIO vs module pad namespaces; conflicts/actual polarity and reset not assumed | THM-OPEN-001/007 |
| AC02 — Reset and physical isolation | board, safety, output_gate, actuator_hal | Reset/ROM/brownout/partial power distinct; hardware cutoff and safe load state require external evidence | THM-OPEN-001/004 |
| AC03 — Event loss and independent deadlines | platform, runtime, safety, output_gate | deadline_health; actual event loss, cache-off closure, independent revoke timing; timer stop vs quiescence | THM-OPEN-002/006 |
| AC04 — Sensor identity and common-mode bias | board, hal, sensor, safety | raw_sample,raw_safety_snapshot,qualified_feedback; map/calibration epoch and swapped/stuck/reference tests | THM-OPEN-003 |
| AC05 — Calibration uncertainty | sensor, safety | raw_safety_snapshot; independently calibrated ranges/uncertainty, no inherited LUT or thresholds | THM-OPEN-003 |
| AC06 — Per-channel validity and age | sensor, safety, regulation | raw_safety_snapshot,control_snapshot; per-channel age/epoch and coherent snapshot, not heartbeat | THM-OPEN-003/006 |
| AC07 — Residual heat and physical protection | heater, fan, safety, output_gate | qualified_feedback,fault_state; actual airflow/residual energy/cutoff/stuck switch independent | THM-OPEN-002/004 |
| AC08 — Independent supervision | safety, regulation, output_gate | permit,output_request,authority_epoch,gate_config; independent permission at actual commit boundary | THM-OPEN-002/004 |
| AC09 — Numerics and state integrity | regulation, config | mode_context,validated_config,control_snapshot; finite/range/state/cadence/saturation tests | THM-OPEN-002/009 |
| AC10 — Matched plant response | regulation, heater, fan, sensor | policy_sample,mode_context; comparable plant/disturbance/workloads; no borrowed gains | THM-OPEN-002/003 |
| AC11 — Authority STOP and re-arm | modes, safety, output_gate | local_stop,authority_epoch,fault_reset_request; explicit new authorized decision; stale work cannot regain authority | THM-OPEN-002 |
| AC12 — Coherent source observations | printer_common, modes, http, mqtt, websocket | printer_observation_*,link_epoch,*_session; source/field freshness distinct from message completion | THM-OPEN-008 |
| AC13 — Fault durability vs runtime intent | safety, config, storage, modes | fault_state,fault_restore,config_storage; runtime heat intent never restored; failure explicit | THM-OPEN-005/008 |
| AC14 — Non-destructive configuration | config, storage | validated_config,gate_config,config_storage; validate whole change, preserve untouched fields, no automatic erase | THM-OPEN-005/008 |
| AC15 — Maintenance and boot evidence | update, storage, safety, modes, platform | maintenance_admission,flash_operation_lease,boot_evidence,maintenance_config; transfer != activation != confirmation | THM-OPEN-005 |
| AC16 — Transport trust and provisioning | tls, auth, api, provisioning | auth_decision,trust_policy,application_ingress; discovery not authentication; no reduced TLS trust | THM-OPEN-008 |
| AC17 — Reconnect and radio profile | wifi, http, mqtt, websocket | link_epoch,network_status,*_session; association/IP/session/readiness distinct; measured RF | WIFI-03/04 |
| AC18 — Resource lifetime and teardown | http, mqtt, websocket, tls, storage | *_session; consume-on-error distinct from retryable notification; partial cleanup and fault injection | RAM-04/WIFI-04 |
| AC19 — RAM/stack/queue budget | runtime, platform, diagnostics, wifi | Bounded resource ledger and actual concurrent peak; final linked providers and target measurements | FW-03/04; RAM-03/04; CPU-03/04 |
| AC20 — Passive diagnostics | diagnostics, runtime, sensor | runtime_health,sensor_health,fault_state; explicit loss/age, bounded no blocking safety | CPU-04/RAM-04 |
| AC21 — UI truth and cache | local_ui, web_ui, api, diagnostics | local_input,local_indicator,mode_status,maintenance_status; boot/schema mismatch, intent vs measured state | THM-OPEN-007/011 |
| AC22 — Build and artifact provenance | app, platform | Exact generated flags/SDK/libc/lock/ELF/map, component include/link checks | THM-OPEN-009 |
| AC23 — Test separation | app, output_gate, actuator_hal | Mock profiles exclude raw actuator provider; actual binary exclusion and board context still open | THM-OPEN-001/009 |
| AC24 — Feature scope | app, provisioning, printer_common | Optional providers/dialects need explicit selection and reviewed resource/security evidence; no scope expansion | THM-OPEN-008/010 |
| AC25 — Clean-room and provenance | contracts, app | Independent reviewed neutral handoff, role evidence, privacy and license, correction history | THM-OPEN-010 |

## Provider principles

| ID | Module(s) | Obligation |
|---|---|---|
| A01-ORTAK-01 | printer_common, printer_bambu, printer_klipper, printer_snapmaker, printer_prusa | Identity/version separate from discovery |
| A01-ORTAK-02 | printer_common, modes, api, web_ui | Unknown/null/invalid/zero/stale distinct |
| A01-ORTAK-03 | printer_common, modes | Per-field sample versus receipt time |
| A01-ORTAK-04 | wifi, http, mqtt, websocket, printer_common | Session/baseline/correlation/coherence |
| A01-ORTAK-05 | printer_common, sensor, safety, fan | Thermal source and fan request/RPM/airflow distinction |
| A01-ORTAK-06 | printer_common, modes, update | Job/machine/UI/maintenance namespaces |
| A01-ORTAK-07 | http, mqtt, websocket, runtime, diagnostics | Bounded parser and measured cost |
| A01-ORTAK-08 | auth, tls, api, provisioning | Authorization independent of checksum/reachability |
| A01-ORTAK-09 | modes, safety, output_gate | Advisory telemetry cannot authorize heat |
| A01-ORTAK-10 | app, printer_common | Catalog/release/installed/physical evidence tiers |

## Agent 00 / 98 / 99 integration and source boundaries

- Agent 00 primary catalogue domains A–L and subsequent OTA/MQTT/NVS research: typed hardware and boot identity, distinct thermal request/permission/feedback, lifecycle and deferred persistence, per-field source age, independent diagnostics and resource constraints. Map to AC01–23; no vendor implementation or raw metadata imported.
- Agent 98 RP01–12: ownership and lifecycle, GPIO startup, sensor uncertainty, authority continuity, blackout/backlog, local action/diagnostics, network ownership, persistence, interoperability, SDK integration and coupled optimization. Map to AC01–25. R062 and R056: eight linked/runtime receipts remain open; conditional VFS and TLS lifetime concerns only where actual provider/path selected. 
- Agent 99 R015: official managed components (cJSON, WebSocket, mDNS) archive compilation is not final retention. Optional discovery is a provisioning/network capability, not authentication; no new mDNS component or dependency is required unless admitted and measured. Crypto DMA/lock and heap lifetime require matched target evidence. No source copying or unmeasured savings.
- Agent 01: provider observations remain read-only context, not authorization; actual installed model/provider/dialect capability open. No mandatory protocol inferred from candidate graph.
- Agent 02: all AC remain open; model/host and isolated archive results inform neutral obligations, not physical or runtime proof.

## Eight open optimization receipts

| Checkpoint | Required evidence |
|---|---|
| FW-03 | Matched full image/ELF/map/partition, retained provider attribution |
| FW-04 | Repeatable feature-equivalent builds and semantic regression |
| RAM-03 | Capability heap/largest block/minimum and per-task stack |
| RAM-04 | Peak simultaneous residency, allocation failure cleanup, MQTT partial lifetime and conditional VFS/TLS paths |
| CPU-03 | Matched cycles/wall time, valid counters and instrumentation overhead |
| CPU-04 | Deadlines, jitter, adverse network/flash load, bounded parsing and independent safety |
| WIFI-03 | Controlled RF, useful throughput, loss/RTT, reconnect, cost |
| WIFI-04 | Adverse sessions, partial cleanup, source freshness, local control isolation |

## Resource and semantic closure rules

A shared resource ledger must identify owner, consumers, maximum concurrent occupancy (bytes/count), allocation and retirement, execution context, overflow/backpressure, timebase/deadline and measured receipt. Account separately for shared providers and avoid adding alternative archive objects or nonconcurrent peaks. No numerical budget adopted before actual matched measurements. Ensure producer progress, successful admission, consumption, completion, durable result, notification delivery and physical effect are separate observations. Test failure after ownership consumption, cancellation, late callbacks, generation wrap/boot identity, lost local input, corrupted configuration and flash/cache/network interference; do not derive physical safety from a mock or graph.

Machine-readable [crosswalk](MODULAR-RESEARCH-CROSSWALK.json) and `node tools/check_modular_research.cjs` validate reviewed endpoint topology and coverage identities. All 25 product domains, ten principles requiring product evidence and eight optimization receipts remain open.

## Current document coordination (workflow Rev04)

The Rev02.3 topology crosswalk remains the architecture-specific register; workflow Rev04 extends it through [task application](RESEARCH-APPLICATION.md) and [content index](RESEARCH-CONTENT-INDEX.md). The new 98 source-package pointers and 342 task routes are not new AC, port or dependency identities. Verify actual relevant sources and corrections before neutral review. [Current project manifest](../CURRENT-PROJECT.json).
