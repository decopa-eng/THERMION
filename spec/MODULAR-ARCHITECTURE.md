# THERMION — Modular firmware architecture contract

Revision 01 | 2026-12-25 | Owner directive: fully modular firmware so a module can be changed without unnecessary changes to other modules.

Status: architecture direction mandatory; component names and interfaces below are proposed implementation-neutral design, pending independent review and admission. No production GPIO, thresholds, timing, resource numbers or implementation admitted. No product code or build claimed.

## 1. Isolation objective and limits

A module owns one bounded responsibility, its implementation, mutable state and resource budget. Replacing its private implementation while honoring the published semantic contract must not require edits to unrelated consumers. This is source/contract isolation, not independent binary hot-swap, MPU isolation, or a guarantee that latency, memory, power, RF or safety cannot change. ESP32-C3 shares CPU, interrupt, heap, radio, flash/cache and physical actuators. Every change still requires whole-image link and applicable integration, resource and safety regression evidence. Shared resource or contract changes must explicitly declare downstream impact.

## 2. Proposed ESP-IDF component layout

Use separate components, private source trees, minimal exported headers, explicit REQUIRES/PRIV_REQUIRES, no cyclic dependency and no cross-component private header includes. The composition root wires providers and owns start/stop ordering. Build host mocks without IDF hardware calls. Keep single-task execution where appropriate; modularity does not imply a task or heap allocation per component. Prefer bounded static storage, value types and compile-time composition when measurable; do not select ABI, virtual dispatch or allocation policy on assumptions.

| Component | Sole primary responsibility | Permitted dependency direction / boundary |
|---|---|---|
| thm_contracts | Typed units, IDs, status/result, immutable value snapshots, versioned port interfaces | Standard language only; no HAL, UI, networking or runtime ownership |
| thm_platform | Monotonic time, scheduling, synchronization, allocation and logging ports | contracts; ESP-IDF adapters private |
| thm_board | Board revision and exclusive physical pin/resource capabilities | contracts/platform; verified hardware descriptors only |
| thm_hal | Sensor and actuator hardware adapters, input/output ownership | contracts/platform/board; raw outputs private to authorized gate |
| thm_sensor | Acquisition, validity, calibration interface, age/epoch and coherent snapshot | contracts; injected sensor/time ports |
| thm_safety | Independent protective decision and fault state; fail-safe inhibit | contracts; sensor snapshots and qualified feedback, no PID/network/UI dependency |
| thm_output_gate | Sole authority to apply physical actuator commands after supervisor permission | contracts; injected HAL and safety ports; no transport access |
| thm_regulation | Independent control calculation and state | contracts; no direct HAL/actuator access |
| thm_heater | Heater request/state policy | contracts; no GPIO writes |
| thm_fan | Fan request and protective cooling policy | contracts; no GPIO writes |
| thm_modes | Mode transitions, STOP/re-arm, command authority arbitration | contracts; consumes validated observations and commands, never writes HAL |
| thm_runtime | Composition root and bounded scheduling/orchestration | explicitly wires approved providers; no business logic duplication |
| thm_config | Typed versioned configuration, validation and transactional lifecycle | contracts; injected storage port; no private NVS access by consumers |
| thm_storage | NVS/flash persistence adapter | contracts/platform; storage ownership separate from application schema |
| thm_wifi | Connection state, reconnection and RF resource lifecycle | contracts/platform; no actuator authority |
| thm_transport | Bounded HTTP/WebSocket/MQTT/TLS service adapters | contracts; injected network/auth ports; no actuator authority |
| thm_auth | Authentication, authorization and credential lifecycle | contracts; injected storage/crypto ports |
| thm_printer_common | Canonical provider-neutral observation contract | contracts; no provider private schemas exposed |
| thm_printer_bambu | Bambu adapter | printer_common/contracts; injected transport |
| thm_printer_klipper | Klipper/Moonraker adapter | printer_common/contracts; injected transport |
| thm_printer_snapmaker | Snapmaker adapter | printer_common/contracts; injected transport |
| thm_printer_prusa | Prusa adapter | printer_common/contracts; injected transport |
| thm_local_ui | Physical button/indicator presentation and intent | contracts; injected local I/O; no actuator authority |
| thm_web_ui | Browser assets and view model | contracts; validated API only; never privileged GPIO or persistence access |
| thm_update | Image admission, OTA lifecycle and rollback coordination | contracts; injected update/storage/safety-state ports |
| thm_diagnostics | Bounded read-only observability, health and performance reporting | contracts; cannot block safety or modify controller state |
| thm_app | Entry point, selected profile and module composition | runtime and selected providers only; no hidden application logic |

Provider dependencies flow toward contracts; implementations never depend on consumers. The above names are architectural proposals, not already existing files. Avoid duplicating contracts in provider-specific directories. Board, storage, network and update adapters may use SDK-private APIs only when reviewed and pinned.

## 3. Data and authority contracts

- Sensor snapshot: typed units, validity/quality, source identity, monotonic sample time, generation/epoch and explicit unknown state; reject stale/invalid data. Raw safety checks independent of smoothing.
- Command intent: origin/authorization, generation, expiry, validated action, result; transport completion is not authorization or physical effect. STOP and fault cannot be overridden by obsolete queued requests.
- Regulation/heater/fan output is a request, never permission to energize. Safety supervisor produces independent permit/inhibit; sole output gate owns hardware writes. Independent physical protection remains outside firmware and is not replaced by software. Protective cooling policy must be qualified, not guessed.
- Config and persistent faults use versioned typed records and atomic update/restore contracts; volatile intent is separate. No raw structs shared as persistent/wire format.
- Diagnostics and UI consume bounded immutable snapshots; no shared mutable references or blocking I/O on critical path.
- Explicit ownership, lifetime, cancellation, timeout and error semantics for every interface. No implicit global service locator or hidden cross-module side effect.

## 4. Contract versioning and change control

For each component, record public API version, semantic invariants, units, bounds, timing/resource budget, ownership, lifecycle, dependencies, failure behavior, owner-independent test suite and traceability to SAF/AC/backlog. Compatible private changes retain API and behavior; incompatible changes require version/migration plan, consumer impact analysis and explicit review. Preserve externally published wire, persistence and safety contracts unless an independently reviewed migration is admitted. No undocumented shared mutable global state; no private headers across boundaries. The dependency graph must be checked by CI, including SDK transitive dependencies and linked providers. No component is considered isolated merely because it has a directory.

## 5. Verification matrix

| Change class | Minimum evidence |
|---|---|
| Private compatible implementation | Module unit tests, port contract tests, dependency/ABI checks as applicable, whole-image compile/link and impacted integration tests |
| Public contract or schema | Contract version review, affected consumer tests, migration/backward-compatibility evidence, full link and regression |
| Safety, HAL, sensor, control or timing | Relevant SAF/AC tests, adverse-load/timing and qualified physical checks as required; no deployment until applicable gates close |
| Network/UI or printer provider | Parser/authorization/session/freshness tests, local-control isolation, memory/CPU/RF impact and regression |
| Build, libc, allocator, task or SDK settings | Matched ELF/MAP/BIN and resource measurements, dependency and provider attribution, deadline/functional regression |
| OTA/storage/boot | Interrupted operation, integrity, rollback/migration, safe-state and recovery evidence |

Host unit tests use fake ports and deterministic clocks. Contract tests exercise real and mock providers against identical observable rules. Integration tests exercise composed modules with non-actuating output profiles. Physical tests require qualified access, verified mappings and applicable safety approvals. Test failures remain visible; do not waive cross-module safety or resource regressions in the name of modularity.

## 6. Resource strategy

Track retained Flash/IRAM/DRAM by module and shared provider; allocate explicit RAM/stack/queue budgets, bounded communication, scheduling deadlines and worst-case concurrent load. Measure changes in final link and on authorized target; no blanket assumption that modularization reduces memory or CPU. Prefer no extra task, virtual dispatch, allocation, message copy or network dependency unless justified by actual service needs. Preserve the existing eight product optimization checkpoints. No changes to the fixed denominator.

## 7. Implementation admission and backlog integration

Map this contract to THM-WP-CR-02/03/04/06/07/08, SDK-05/11/12, HAL ownership, MOD authority, TST unit/host/CI/regression and all applicable SAF/AC gates. These are acceptance criteria within existing work, not additional counted tasks. Before implementation: reviewed neutral requirements, genuine independent lane, dependency graph, module contract templates and mock-only tests; then build minimal non-actuating composition, followed by independently admitted implementations. No generated GPIO mappings, gain values, vendor source or schemas. No single agent required; all changes and test receipts recorded under agent-neutral continuity.

## 8. Definition of modular acceptance

Replacing one provider or private module implementation requires no unrelated source edits when its documented contract is preserved; dependency graph remains acyclic; contract tests pass; no direct bypass of output authority; whole-image and applicable safety/resource regression receipts pass. If cross-module changes are needed, record the actual reason, dependency and contract version change. This acceptance is currently OPEN, not demonstrated.
