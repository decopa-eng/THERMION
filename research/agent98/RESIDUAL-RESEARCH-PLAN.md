# THERMION — Agent 98 ordered residual research plan (RP01–RP12)

**Date:** 2026-12-24
**Pinned planning baseline:** d292d8d2a0973e0ba2377cbd6f59954a8a7f1a08
**Status:** BOUNDED DESK PLAN CLOSED; EXTERNAL AND INDEPENDENT ACCEPTANCE OPEN

## 1. Mandate and boundaries

The owner requires research completion before independent firmware development. Agent 98 will investigate specifically unanswered cross-subsystem questions, complementing Agent 00 primary binary analysis, Agent 01 printer interoperability, Agent 02 Dragon-family/public SDK evidence, and Agent 99 comparative research. Do not repeat equivalent scans, host microbenchmarks, models, or receipt reconciliation. Existing completed scoped research is not reopened indiscriminately.

Existing [Agent 98 consolidated research](CONSOLIDATED-RESEARCH.md) and [R062](R062-final-receipt-verification.md) remain valid within their bounded scope. The old optimization evidence index remains 8/16 (50%); its desk/static subset was 8/8. It is a separate product-evidence measure, not the completion percentage of this new residual research plan. No new product implementation, deployment, device actuation, copied reference implementation, private schema or calibration data transfer. International thermal/electrical standards and certification surveys remain outside this agent's assigned scope. Applicable safety gates and clean-room independence remain unchanged. Authorized free standard public GitHub runners may be used for justified research only.

## 2. Ordered packages and concrete exit criteria

Execute RP01 through RP12 in sequence. Each row identifies a question to investigate, not an assertion that no previous agent has addressed it. At the start of each package, check the cited existing records and the latest relevant agent delta. Close an already answered question with its specific receipt instead of reproducing the work. Investigate only demonstrable missing parts.

| ID | Research package | Specific residual question | Required desk deliverable |
|---|---|---|---|
| RP01 | Architecture and control-flow coverage | Are remaining unresolved indirect transitions, cross-module ownership and version differences explicitly bounded, especially where they affect authority or resource lifetime? | Version/transition coverage matrix with source anchors, unresolved edges, confidence and owner; no claim of exhaustive CFG coverage. |
| RP02 | Board variants, GPIO and startup ownership | Are silicon, module, PCB revision, pad/strap, shared peripheral and pre-application states distinguished across reset, partial power and update? | Cross-lifecycle ownership and conflict matrix; separate public contracts from physical unknowns; precise future evidence needs. |
| RP03 | NTC, ADC and thermal observability | Are calibration uncertainty, sensor identity/common-mode errors, sample validity, filtering delay and hidden thermal states considered together? | Dimensionless sensitivity/observability study only for gaps not already answered; source/assumption ledger; no copied LUT or adopted calibration/threshold. |
| RP04 | Thermal control, modes and fault arbitration | Can contradictory observations, cancellation, power restoration, competing modes and late events create ambiguous authority or recovery? | Implementation-neutral transition/invariant matrix and new discriminating abstract cases where necessary; no controller implementation, gains or physical safety assertion. |
| RP05 | Scheduling, interrupts and shared resources | Are cross-context progress and failure boundaries covered when flash, network, diagnostics and resource contention coincide? | Public SDK contract matrix and conditional end-to-end timing/ownership reasoning; no invented real deadlines or measured target latency. |
| RP06 | Local controls and diagnostics | Do local inputs, indication, reset and diagnostic status remain distinguishable from output actuation, fault latching and authorization? | Input/indication/lifecycle evidence matrix with ambiguous behaviors and bounded review-only cases; no vendor UI asset transfer. |
| RP07 | Network authority and protocol composition | Are concurrent HTTP/WebSocket/MQTT/BLE observations, identities, sessions, cancellation, replay and local override coherently separated? | Cross-transport authority/ownership/freshness threat-and-failure matrix; abstract tests for distinct unaddressed interactions; no credentials, private schema, bypass or live-device test. |
| RP08 | NVS, Flash, bootloader and OTA recovery | Are configuration compatibility, interrupted writes, image eligibility, rollback, reset and state rearm treated as separate dependent decisions? | Cross-version recovery and transaction evidence matrix; gaps in boot/partition/security state explicitly classified; no flash, eFuse or device action. |
| RP09 | Printer interoperability residuals | Do public Bambu, Klipper/Moonraker, Snapmaker and Prusa contracts leave materially different state/identity/availability semantics that affect the local supervisor? | Targeted cross-provider comparison of unresolved semantics only; preserve Agent 01's historical archive gap and actual-device compatibility as separate items. |
| RP10 | ESP-IDF 6.1.1 / GNU C++23 / Picolibc integration feasibility | Are there specific remaining SDK/API/ABI/configuration interactions whose desk/isolated evidence can change a later design decision? | Pinned dependency and interaction disposition ledger, original nondeployable compile/ET_REL probes only where justified; no full application build or runtime admission. |
| RP11 | Coupled firmware-size, RAM, CPU and Wi-Fi trade-offs | Do combined subsystem resource lifetimes and equivalent-service constraints expose a new feasible desk-level decision beyond R038–R056? | Cross-resource budget model with separate reservations, observed inputs and conditional peaks; sensitivity/constraint analysis only for new gaps; no numerical product saving claim. |
| RP12 | Final clean-room research acceptance and handoff | Is each distinct research question answered, explicitly ruled out by evidence, or demonstrably dependent on unavailable inputs/physical/product evidence? | One deduplicated English research closure record with neutral behavior requirements, provenance, evidence class, unresolved dependencies, owner/reviewer boundaries, and no unsupported claims; independent staffing/review remains an external requirement. |

## 3. Starting evidence and workstream separation

- Agent 00 [handover](../../AGENT-00-HANDOVER.md), blob cb5a664a8add0b42345e20728530096448c8363c; primary OEM function and selected flow analysis. Agent 98 does not repeat primary disassembly without an explicitly distinct agreed gap.
- Agent 01 [consolidation](../agent01/CONSOLIDATED-RESEARCH.md), blob 1b8a72fea3a12e5f84c1b5754f20873147c664c8; bounded four-ecosystem source scope closed, actual interoperability and archive gap distinguished.
- Agent 02 [consolidation](../agent02/CONSOLIDATED-RESEARCH.md), blob 8dcadac2a434e9a3cd51cb2cf7a98ed651a14807; bounded 25-domain research, product validation open.
- Agent 99 [master](../agent99/RESEARCH-MASTER.md), blob b7c405bf083014cc8ce53f8543e101db5baa3b32; [closure delta](../agent99/R015-closure-delta.md), blob 24004ccd753c5dc1e89caf822085fbf9634d83c6; bounded comparative work closed, independent admission remains open.
- Agent 98 [consolidation](CONSOLIDATED-RESEARCH.md), blob 2a3d06165d6cdd6f9d12b42f5732ef51e68a82e4; completed source/static and bounded optimization evidence.
- [Requirements](../../spec/requirements.md), blob d61d4888be0675be96f0f6cd45b8d0635c8597b9; [open issues](../open-issues.md), blob 930b8a34398fa278dad442b1351d976de7852d0a. All existing physical P0 and draft safety conditions preserved.

## 4. Completion discipline

For each package, first record the concrete unanswered question and why existing evidence is insufficient; then use the smallest discriminating source comparison or experiment. Record exact inputs, source revisions, actual execution results, limits, and implementation-neutral conclusion in English in the canonical repository. Do not count an experiment design, scheduled runner or repeated receipt as a new result. If no distinct gap remains after targeted review, record the existing answer and close the package without invented extra work.

Allowed terminal package dispositions:
- CLOSED-EVIDENCED: bounded research question answered by a qualifying desk receipt.
- CLOSED-DUPLICATE: demonstrably answered in a previous record, with precise reference.
- DESK-CLOSED-EXTERNAL: desk possibilities exhausted; exact unresolved question and necessary physical, implementation, unavailable source, or independent-review evidence recorded. This does not close that external obligation or represent a positive finding.

An actual unresolved desk question remains OPEN. Do not close it merely because a turn ends. RP12 cannot close until all earlier packages have a substantiated terminal desk disposition. If genuinely new material changes the scope, record it separately rather than silently changing the denominator. Report the number of closed packages out of 12, with external blockers explicitly distinguished. Do not confuse this with the old 8/16 optimization acceptance index or whole-project completion. No percentage is a safety acceptance claim.

## 5. Initial progress

| Package | State |
|---|---|
| RP01 | CLOSED-EVIDENCED — [coverage matrix](RP01-flow-coverage.md); underlying primary unknowns preserved |
| RP02 | DESK-CLOSED-EXTERNAL — [GPIO lifecycle](RP02-gpio-lifecycle.md); actual board evidence open |
| RP03 | CLOSED-EVIDENCED — [correlated uncertainty](RP03-sensor-uncertainty.md); physical calibration open |
| RP04 | CLOSED-EVIDENCED — [authority continuity](RP04-authority-continuity.md); runtime and physical supervision open |
| RP05 | CLOSED-EVIDENCED — [blackout/backlog](RP05-blackout-backlog.md); measured timing open |
| RP06 | CLOSED-EVIDENCED — [local action and diagnostics](RP06-local-action-diagnostics.md); delivery/physical evidence open |
| RP07 | CLOSED-EVIDENCED — [network ownership](RP07-network-ownership.md); runtime acceptance open |
| RP08 | CLOSED-EVIDENCED — [persistence and recovery](RP08-persistence-recovery.md); actual boot and recovery open |
| RP09 | CLOSED-DUPLICATE — [provider boundary](RP09-interoperability-boundary.md); actual compatibility and provenance gaps open |
| RP10 | CLOSED-EVIDENCED — [SDK integration](RP10-sdk-integration.md); final build/runtime open |
| RP11 | CLOSED-EVIDENCED — [coupled optimization](RP11-coupled-optimization.md); measured product optimization open |
| RP12 | CLOSED-EVIDENCED — [final closure](RP12-final-research-closure.md); independent acceptance open |

**Residual research plan:** 12/12 (100%) desk dispositions. RP01–RP12 complete within stated desk scope. Physical, primary-analysis, product and independent acceptance dependencies remain open. See RP12 for the verified handoff. Previous completed evidence remains valid. Firmware development remains deferred by owner instruction until the research phase is reviewed and completed. Independent Clean-Room Firmware mandatory.
