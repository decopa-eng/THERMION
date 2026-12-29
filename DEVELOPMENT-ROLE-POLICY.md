# THM-POL-001 — Owner-authorized original development with role switching

Owner decision, 25 December 2026: “bak tüm işi sen yapacaksın gerektiğinde o role bürün” (the assistant performs all work and assumes the necessary functional role). This is interpreted as removing the requirement for separately staffed agents before software development, not as a declaration of actual independence. The project is now original firmware development with explicit source exposure, not independently staffed clean-room development. No reference implementation copying, adaptation, derived code, private schemas, calibration, binary assets or vendor UI; preserve provenance and licenses.

## Active development lane

WF-02 staffing is no longer a blocker to the owner-authorized original development lane. Start WF-04 with the non-actuating host foundation (contracts, platform, runtime, composition root). Expand only through applicable staged engineering evidence; no product candidate admission or physical permission follows from this decision. Existing WF-01/02 draft, 249 pending independent decisions, blank reviewer response, all receipts, historical requirements and graph stay intact. THM-NR-25-01 and WF-02 staffing text are historical requirements superseded for this lane only. Independent acceptance, if claimed, still requires genuinely independent evidence. Do not mark CR-04 complete as independent review, nor close any task without actual evidence.

## Retained boundaries

All five physical P0 gates, 14 SAF, 25 AC, 103 safety evidence obligations, actual board/protection, thermal qualification, exact release identity and measured optimization requirements remain. No fabricated evidence, unsafe configurations, device flash, physical actuator operation or heater test. Original code must be independently checked against public contracts and neutral objectives through tests; label the technical review as same-agent. No exclusive ownership; owner can transfer work. Use only standard free public-repository GitHub runners. This policy is the live authority overlay on the historical workflow graph Rev04; graph task ownership/edges and prior receipts remain unchanged. See [current project](CURRENT-PROJECT.json) and [machine-readable policy](DEVELOPMENT-ROLE-POLICY.json).

## WF-04 staged scope refinement

Following the verified four-module host foundation, the same four original modules may be cross-compiled and linked in an isolated non-actuating ESP32-C3 fixture only. No new hardware capability, GPIO binding, physical execution, product admission or reference implementation input. This is an engineering-stage refinement under the owner-authorized development lane, not a change to the initial scope record or an independent acceptance. See [target link fixture](firmware/target/README.md).

## WF-06 staged host sensor slice

After verified WF-04 foundation host and isolated target link evidence, add thm_sensor as an isolated non-actuating synthetic host library/test only, per [scope](firmware/SENSOR-MOCK-SCOPE.md). Historical initial four-module scope record stays intact. Remaining WF-04 task evidence is open; WF-06 mock work does not authorize physical binding, full product or other modules. No independent review claim.

## WF-07 staged inhibit-only observer

Following verified synthetic sensor Rev03, add an isolated thm_safety host library and tests with raw revalidation, fault latch and STOP-gated acknowledgement. [Scope](firmware/SAFETY-MOCK-SCOPE.md). No permit minting, output backend or physical operation; initial policy scope record remains historical, no independent acceptance. All SAF/P0 and actual qualification remain open.

## WF-07 staged output boundary witness

After verified safety Rev02, add an isolated host-only thm_output_gate denial witness. Read current synthetic context, verify identity/time/STOP/fault/replay; no positive permit or backend, no physical operation. [Scope](firmware/GATE-MOCK-SCOPE.md). All physical and product gates remain open.

## WF-07 staged serialized chain witness

Compose only the verified host mock modules through a test-only root. Permit no physical backend or operational command, no full target/product acceptance; [scope](firmware/CHAIN-MOCK-SCOPE.md). Gate observation and conservative unknown-interval retirement are bounded engineering refinements under THM-POL-001.

## WF-08 staged local intent witness

Following verified WF-07 chain Rev02, extend serialized host fault evidence and add isolated thm_modes local intent witness only. [Scope](firmware/MODES-MOCK-SCOPE.md). No physical mode, permit, backend or product admission; all physical gates remain open.

## WF-08 staged numeric witness

Extend mode-chain terminal/local-provider evidence and add isolated original thm_regulation dimensionless host arithmetic witness, [scope](firmware/REGULATION-MOCK-SCOPE.md). No physical algorithm selection, output binding or product permission.

## WF-08 staged thermal intent diagnostics

Add isolated original thm_heater and thm_fan host witnesses with independent protective assessment, no physical output or product state machine; [scope](firmware/THERMAL-INTENT-MOCK-SCOPE.md). All physical and product gates remain open.

## WF-09 staged host preference witness

Begin isolated original thm_config with test-only transaction port after verified WF-04 foundation. thm_actuator_hal remains physical-only, excluded from host and target mock; no physical implementation or target storage authority. [Scope](firmware/CONFIG-MOCK-SCOPE.md). No task closure or independent acceptance.

## WF-09 staged fault restore witness

Separate original append-only synthetic fault record and restore-aware safety observer. [Scope](firmware/FAULT-JOURNAL-MOCK-SCOPE.md). No real storage, durable clear, product acceptance or physical operation.

## WF-13 staged diagnostic witness

Original bounded typed host diagnostic observer only; [scope](firmware/DIAGNOSTICS-MOCK-SCOPE.md). No control authority, target telemetry or physical operation; all product gates remain open.

## WF-08 staged local UI witness

Original contracts-only host local intent and passive diagnostic projection, separate STOP port. [Scope](firmware/LOCAL-UI-MOCK-SCOPE.md). No physical UI binding, independent acceptance or product task closure.

## WF-04 target mock unavailable-provider link

Original non-actuating target mock composition and three explicit unavailable providers under staged development. No physical pin assignment, SDK peripheral driver calls, actual storage or flash/run authority. [Scope](firmware/target_mock/README.md).


## Owner directive — sole-agent project authority (2026-12-29)

The incoming successor is the single accountable end-to-end THERMION agent with autonomous authority over all ordinary in-scope project work. No second agent, previous-agent sign-off or repeated routine owner confirmation is required. See [OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.md](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.md) and [machine-readable record](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.json). This does not authorize physical operation, flashing, product acceptance or release, and does not permit self-assertion of independent certification. THERMION USB Flasher is excluded.
