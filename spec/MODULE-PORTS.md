# THERMION — Proposed runtime port and capability contract

Revision 02 | 2026-12-25 | Design only, pending independent review. [MODULE-PORTS.json](MODULE-PORTS.json) is the machine-readable proposed binding inventory. The compile graph is separate. Provider means the service or information owner, consumer means the caller or observer; this is not an execution order or a proof of real call paths.

## Binding matrix

| Port | Provider | Consumer(s) | Profiles | Kind |
|---|---|---|---|---|
| `clock` | `thm_platform` | `thm_sensor`, `thm_safety`, `thm_output_gate`, `thm_runtime`, `thm_modes`, `thm_diagnostics` | host_mock, target_mock, product_candidate | service |
| `raw_sample` | `fixture:host_input` | `thm_sensor` | host_mock | observation |
| `raw_sample` | `thm_hal` | `thm_sensor` | target_mock, product_candidate | observation |
| `raw_safety_snapshot` | `thm_sensor` | `thm_safety` | host_mock, target_mock, product_candidate | observation |
| `control_snapshot` | `thm_sensor` | `thm_regulation`, `thm_runtime` | host_mock, target_mock, product_candidate | observation |
| `regulation_request` | `thm_regulation` | `thm_runtime` | host_mock, target_mock, product_candidate | request |
| `heater_request` | `thm_heater` | `thm_runtime` | host_mock, target_mock, product_candidate | request |
| `fan_request` | `thm_fan` | `thm_runtime` | host_mock, target_mock, product_candidate | request |
| `command_intent` | `thm_modes` | `thm_local_ui` | host_mock, target_mock, product_candidate | authority |
| `local_stop` | `thm_modes` | `thm_local_ui` | host_mock, target_mock, product_candidate | authority |
| `authority_epoch` | `thm_modes` | `thm_safety`, `thm_output_gate`, `thm_runtime` | host_mock, target_mock, product_candidate | authority |
| `permit` | `thm_safety` | `thm_output_gate` | host_mock, target_mock, product_candidate | authority |
| `output_request` | `thm_output_gate` | `thm_runtime` | host_mock, target_mock, product_candidate | request |
| `raw_actuator` | `thm_actuator_hal` | `thm_output_gate` | product_candidate | private_capability |
| `output_status` | `thm_output_gate` | `thm_safety`, `thm_runtime`, `thm_diagnostics` | host_mock, target_mock, product_candidate | observation |
| `validated_config` | `thm_config` | `thm_sensor`, `thm_safety`, `thm_regulation`, `thm_heater`, `thm_fan`, `thm_modes`, `thm_runtime` | host_mock, target_mock, product_candidate | observation |
| `config_storage` | `fixture:host_storage` | `thm_config` | host_mock | service |
| `config_storage` | `thm_storage` | `thm_config` | target_mock, product_candidate | service |
| `health_snapshot` | `thm_diagnostics` | `thm_local_ui` | host_mock, target_mock, product_candidate | observation |
| `network_status` | `thm_wifi` | `thm_api`, `thm_provisioning`, `thm_diagnostics` | product_candidate | observation |
| `trust_policy` | `thm_tls` | `thm_http`, `thm_mqtt`, `thm_websocket` | product_candidate | service |
| `auth_decision` | `thm_auth` | `thm_api`, `thm_provisioning` | product_candidate | authority |
| `remote_intent` | `thm_modes` | `thm_api` | product_candidate | authority |
| `application_ingress` | `thm_api` | `thm_http`, `thm_mqtt`, `thm_websocket`, `thm_web_ui` | product_candidate | service |
| `api_status` | `thm_diagnostics` | `thm_api` | product_candidate | observation |
| `api_config` | `thm_config` | `thm_api`, `thm_provisioning` | product_candidate | service |
| `wifi_setup` | `thm_wifi` | `thm_provisioning` | product_candidate | service |
| `credential_store` | `thm_storage` | `thm_auth` | product_candidate | service |
| `printer_http` | `thm_http` | `thm_printer_bambu`, `thm_printer_klipper`, `thm_printer_snapmaker`, `thm_printer_prusa` | product_candidate | service |
| `printer_mqtt` | `thm_mqtt` | `thm_printer_bambu` | product_candidate | service |
| `printer_ws` | `thm_websocket` | `thm_printer_klipper`, `thm_printer_snapmaker` | product_candidate | service |
| `printer_observation_bambu` | `thm_printer_bambu` | `thm_modes` | product_candidate | observation |
| `printer_observation_klipper` | `thm_printer_klipper` | `thm_modes` | product_candidate | observation |
| `printer_observation_snapmaker` | `thm_printer_snapmaker` | `thm_modes` | product_candidate | observation |
| `printer_observation_prusa` | `thm_printer_prusa` | `thm_modes` | product_candidate | observation |
| `maintenance_admission` | `thm_safety` | `thm_update` | product_candidate | authority |
| `maintenance_intent` | `thm_modes` | `thm_update` | product_candidate | authority |
| `flash_operation_lease` | `thm_storage` | `thm_update` | product_candidate | service |
| `update_request` | `thm_update` | `thm_api` | product_candidate | service |
| `mode_context` | `thm_modes` | `thm_runtime`, `thm_regulation`, `thm_heater`, `thm_fan` | host_mock, target_mock, product_candidate | observation |
| `policy_sample` | `thm_sensor` | `thm_heater`, `thm_fan` | host_mock, target_mock, product_candidate | observation |
| `gate_config` | `thm_config` | `thm_output_gate` | host_mock, target_mock, product_candidate | observation |
| `qualified_feedback` | `fixture:host_input` | `thm_safety`, `thm_output_gate` | host_mock | observation |
| `qualified_feedback` | `thm_hal` | `thm_safety`, `thm_output_gate` | target_mock, product_candidate | observation |
| `local_input` | `fixture:host_input` | `thm_local_ui` | host_mock | observation |
| `local_input` | `thm_hal` | `thm_local_ui` | target_mock, product_candidate | observation |
| `local_indicator` | `fixture:host_input` | `thm_local_ui` | host_mock | service |
| `local_indicator` | `thm_hal` | `thm_local_ui` | target_mock, product_candidate | service |
| `fault_state` | `thm_safety` | `thm_config`, `thm_modes`, `thm_runtime`, `thm_diagnostics` | host_mock, target_mock, product_candidate | observation |
| `fault_restore` | `thm_config` | `thm_safety` | host_mock, target_mock, product_candidate | observation |
| `fault_reset_request` | `thm_safety` | `thm_modes` | host_mock, target_mock, product_candidate | request |
| `deadline_health` | `thm_platform` | `thm_safety` | host_mock, target_mock, product_candidate | observation |
| `runtime_health` | `thm_runtime` | `thm_diagnostics` | host_mock, target_mock, product_candidate | observation |
| `sensor_health` | `thm_sensor` | `thm_diagnostics` | host_mock, target_mock, product_candidate | observation |
| `mode_status` | `thm_modes` | `thm_diagnostics` | host_mock, target_mock, product_candidate | observation |
| `link_epoch` | `thm_wifi` | `thm_tls`, `thm_http`, `thm_mqtt`, `thm_websocket` | product_candidate | observation |
| `http_session` | `thm_http` | `thm_api`, `thm_printer_bambu`, `thm_printer_klipper`, `thm_printer_snapmaker`, `thm_printer_prusa` | product_candidate | observation |
| `mqtt_session` | `thm_mqtt` | `thm_api`, `thm_printer_bambu` | product_candidate | observation |
| `websocket_session` | `thm_websocket` | `thm_api`, `thm_printer_klipper`, `thm_printer_snapmaker` | product_candidate | observation |
| `boot_evidence` | `thm_platform` | `thm_update` | product_candidate | observation |
| `maintenance_config` | `thm_config` | `thm_update` | product_candidate | observation |
| `maintenance_status` | `thm_update` | `thm_diagnostics` | product_candidate | observation |

## Invariants

1. Only output gate holds the backend actuator capability; the capability is private to its backend boundary, not part of common headers. App constructs gate with opaque factory and cannot receive raw actuator handles. Host/target mock gate uses internal non-actuating provider; never select a physical provider at runtime.
2. Safety owns permission; modes owns intent epoch and explicit STOP/re-arm; auth owns identity/scope, not permission to heat. Runtime coordinates requests, not permission or independent emergency protection. Network and printer input remains advisory until independently admitted.
3. Local STOP enters the local modes boundary independently of transport and must reach qualified revocation/output inhibition without unbounded waiting. The authority path is a semantic contract, not a scheduling implementation or physical deadline proof. Test races between revocation and commit-to-output, stale generation and callback teardown. Independent physical protections remain required.
4. No public generic raw GPIO write port, shared mutable state pointer, global service locator, vendor-private schema or SDK handle exported. Distinguish public read-only status from authority-bearing interfaces. Config and storage own transactions, not direct actuator access. Update requires independent maintenance admission, stop/quiescence state and serialized flash operation ownership. Do not equate request acceptance with flash completion or safe restart.
5. Provider selection for each actual feature profile must be explicit and reviewed. A provider-neutral printer observation is not proof of specific HTTP/MQTT/WebSocket compatibility. Optional protocol and TLS dependencies may differ by admitted SDK implementation. Update both manifests and tests for material contract changes; no inferred product settings.
6. Runtime graphs may contain feedback loops; compile DAG does not prove absence of deadlock. Specify execution context, wait/lock order, callback lifetime, bounded queue/backpressure and failure paths. Prove control and protective response under flash/cache, network and diagnostics contention. No arbitrary numeric bounds or GPIO values admitted.
7. The architecture checks validate declarations only; actual include, call/capability ownership, generated CMake and symbol/link evidence, mocked integration, target timing and physical protection remain open.

Run `node tools/check_modular_ports.cjs` for declarative validation and negative cases. This is not independent review, target code validation or product acceptance.

## Research-derived additions (architecture Rev 02.3)

- **mode_context** (host_mock, target_mock, product_candidate): Versioned admitted mode, setpoint, intent generation and validity; no actuator permit; explicit STOP and unknown state.
- **policy_sample** (host_mock, target_mock, product_candidate): Coherent typed local measurements, source and age; requests cannot substitute for safety permission.
- **gate_config** (host_mock, target_mock, product_candidate): Immutable admitted config generation; gate rejects mismatched generation, unavailable or invalid configuration.
- **qualified_feedback** (host_mock): Synthetic feedback only; unknown, contradictory, unavailable and stale cases; no physical assertion.
- **qualified_feedback** (target_mock, product_candidate): Independently qualified observed feedback with provenance, per-channel age and capability; command mirror, PWM, RPM and airflow are distinct; never infer unsupported physical feedback.
- **local_input** (host_mock): Synthetic input events, sequence and loss for host tests.
- **local_input** (target_mock, product_candidate): Qualified input events, timestamp, sequence, overflow and revision; no network dependence.
- **local_indicator** (host_mock): Test-only indicator sink; never physical effect.
- **local_indicator** (target_mock, product_candidate): Narrow qualified non-actuating indicator service; no raw GPIO write interface or heater/fan capability.
- **fault_state** (host_mock, target_mock, product_candidate): Fault latch and reason generation, independent of logging and persistence success; no mutable fault handle.
- **fault_restore** (host_mock, target_mock, product_candidate): Validated durable fault record or explicit unavailable/corrupt status, never restored heat intent; safety decides latch.
- **fault_reset_request** (host_mock, target_mock, product_candidate): Narrow request to evaluate explicit authorized fault acknowledgement; no direct fault clear or re-arm, safety validates prerequisites.
- **deadline_health** (host_mock, target_mock, product_candidate): Timebase validity, observed deadline/watchdog evidence or unknown; missing/late/invalid events are distinct; runtime heartbeat is not permission or hardware safety proof.
- **runtime_health** (host_mock, target_mock, product_candidate): Bounded task/progress/loss snapshots; no blocking or safety authority.
- **sensor_health** (host_mock, target_mock, product_candidate): Per-channel raw/calibrated/filtered identity, age, quality and loss; no inferred physical measurement.
- **mode_status** (host_mock, target_mock, product_candidate): Requested/admitted mode, STOP/re-arm and generation; distinguish application intent from measured state.
- **link_epoch** (product_candidate): Link/IP generation changes retire sessions; association is not authenticated session, field freshness or authority.
- **http_session** (product_candidate): Session/request identity, completion and retirement; notification error cannot revive retired handle.
- **mqtt_session** (product_candidate): Session generation, complete validated payload, acknowledgement and retirement distinct; bounded partial ownership.
- **websocket_session** (product_candidate): Connection generation, complete frame/message, cancellation and retirement; no stale field refresh.
- **boot_evidence** (product_candidate): Actual running image/partition/security/boot identity, validation status and rollback eligibility; unavailable evidence blocks confirmation.
- **maintenance_config** (product_candidate): Versioned schema compatibility and durable migration state; candidate image must not strand previous valid configuration.
- **maintenance_status** (product_candidate): Authorized request, verified transfer, selected boot, running identity, confirmation, rollback and failure reported separately.

Keep original provider-neutral boundaries; no new tasks or allocations implied. Provider/consumer direction indicates access or observation, not execution order. See [research crosswalk](MODULAR-RESEARCH-CROSSWALK.md).

## Current document coordination (workflow Rev04)

Use [task application](RESEARCH-APPLICATION.md) for analyst/reviewer impact and evidence planning. Candidate module associations are not new ports, data-flow edges or granted authority. The 62 proposed binding records remain unchanged; verify actual contracts, ownership, profile exclusions and regressions after implementation. [Current project manifest](../CURRENT-PROJECT.json).
