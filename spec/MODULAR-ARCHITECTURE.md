# THERMION — Modular firmware architecture contract

Revision 02.4 | 2026-12-25 | Owner requires fully modular firmware; iterative architecture review. Supersedes Rev 01 component proposal. **DESIGN ONLY**: reviewed internally by an exposed analyst, not independent clean-room admission, physical acceptance or implementation. The 33 logical components are a proposed refinement; no requirement to create 33 tasks, heaps, binaries or runtime instances.

## 1. Architecture invariants and stop criteria

- Private, contract-compatible change requires no unrelated module source edits. Shared resource and timing impact must still be measured; ESP32-C3 is not a hardware isolation boundary. No hot-swapping independently flashed modules is implied.
- One responsibility, private state, explicit ownership/lifetime, bounded execution and dependency edges; no hidden global registry, mutable shared ownership, global constructor side effects, cyclic project dependencies or private-header access. Avoid generic event bus or universal service locator.
- No reference implementation, private protocol schema, calibration table or vendor assets admitted. Independent Clean-Room Firmware and all THM-SAF/OPEN gates remain controlling.
- Architecture review converges when the declared graphs, capability constraints, profile exclusions and negative tests pass, and all concrete design findings are resolved or recorded as implementation/physical evidence obligations. Never claim mathematical perfection or product correctness from a diagram.

## 2. Component catalog and explicit dependencies

[Machine-readable graph](MODULE-GRAPH.json) is authoritative for **proposed first-party compile dependencies** (consumer to provider), not for runtime wiring, SDK transitive graph, or actual CMake results. Table lists direct dependencies; runtime dependencies are expressed as narrow injected ports. Root app alone expands selected providers. Public dependencies only expose stable domain headers; private dependency implementation headers are not exported.

| Component | Responsibility | Direct first-party dependency |
|---|---|---|
| `thm_contracts` | Partitioned, lightweight domain port types; no concrete providers | None |
| `thm_platform` | Clock, scheduling, synchronization and bounded platform services | contracts |
| `thm_board` | Qualified board identity, pin/resource reservations | contracts, platform |
| `thm_hal` | Input/sensor acquisition and non-actuating indicator adapters | contracts, platform, board |
| `thm_actuator_hal` | Private physical output provider; exclusive gate access | contracts, platform, board |
| `thm_sensor` | Validated coherent samples and calibration abstraction | contracts |
| `thm_safety` | Independent protection decisions, fault latch and inhibit | contracts |
| `thm_output_gate` | Exclusive runtime actuator authority; binds private output provider | contracts; actuator_hal private in candidate |
| `thm_regulation` | Pure bounded regulation calculation and state | contracts |
| `thm_heater` | Heater request policy; never writes output | contracts |
| `thm_fan` | Fan request and qualified protective cooling policy | contracts |
| `thm_modes` | Intent arbitration, STOP and re-arm semantics | contracts |
| `thm_runtime` | Bounded execution orchestration; no concrete provider construction | contracts, platform |
| `thm_config` | Versioned typed configuration and domain validation | contracts |
| `thm_storage` | Persistence adapter and partition/handle lifetime | contracts, platform |
| `thm_wifi` | Radio lifecycle, connectivity and reconnect | contracts, platform |
| `thm_tls` | Trust policy and SDK TLS adapter; no custom crypto stack | contracts, platform |
| `thm_http` | HTTP client/server transport; no application command authority | contracts, platform |
| `thm_mqtt` | MQTT session, delivery and bounded queue adapter | contracts, platform |
| `thm_websocket` | WebSocket transport lifecycle and framing | contracts, platform |
| `thm_auth` | Identity, authorization and credential lifecycle | contracts |
| `thm_api` | Versioned application API, validation, command and read adapters | contracts |
| `thm_provisioning` | Optional authorized network setup lifecycle, BLE only if admitted | contracts, platform |
| `thm_printer_common` | Provider-neutral printer observation and capability contracts | contracts |
| `thm_printer_bambu` | bambu provider adapter | contracts, printer_common |
| `thm_printer_klipper` | klipper provider adapter | contracts, printer_common |
| `thm_printer_snapmaker` | snapmaker provider adapter | contracts, printer_common |
| `thm_printer_prusa` | prusa provider adapter | contracts, printer_common |
| `thm_local_ui` | Local intent and status presentation | contracts |
| `thm_web_ui` | Browser assets and presentation; validated API boundary | contracts |
| `thm_update` | Image admission, update lifecycle and rollback coordination | contracts, platform |
| `thm_diagnostics` | Bounded passive health, resource and fault observation | contracts |
| `thm_app` | Only composition root; constructs selected providers | contracts; selected profile providers private |

Changes from Rev 01: split raw output backend from input/indicator HAL; split transport into HTTP, MQTT, WebSocket and TLS; add application API and optional provisioning. 27 + 1 + 3 + 1 + 1 = 33. TLS is a trust/policy adapter over approved SDK providers, not a bespoke cryptographic implementation. HTTP/WebSocket upgrade and TLS ownership may require SDK-internal relationships; document actual dependencies and review deviations. Do not force unnecessary wrappers if a provider already implements the contract. Printer common owns provider-neutral types; contracts contains only shared core and ports, not duplicate provider schemas.

## 3. Dependency and build boundaries

Distinguish four graphs: first-party compile dependencies, actual generated SDK/link dependencies, runtime injected ports, and resource/authority coupling. Only the first is represented by the current JSON; validate all four when implementation exists. Acyclic project graph does not establish acyclic SDK internals, runtime calls or absence of deadlock. App is sole composition root; runtime only schedules already constructed providers. No other component includes app or runtime concrete state. Partition contracts headers by domain; avoid a global umbrella header causing broad rebuilds. Keep SDK types, FreeRTOS handles, sockets, JSON nodes and persistent implementation structs out of public core headers.

ESP-IDF integration: use explicit REQUIRES/PRIV_REQUIRES, minimal exported includes, and explicit selected component roots. The special main component can gain implicit dependencies; use an explicitly registered app component and prove actual generated graph rather than rely on directory layout. Verify MINIMAL_BUILD/COMPONENTS behavior at pinned SDK and avoid profile-dependent CONFIG macro evaluation during early dependency expansion. Choose profile composition at configure time with separately reviewed targets/roots, not only runtime flags. Capture compile_commands, CMake component dependency output, map/ELF symbol/provider retention; enforce project include and link boundaries even where SDK common includes are globally visible. A manifest alone cannot prevent raw SDK driver calls. Use [official ESP-IDF build-system guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/build-system.html) as public contract; exact pinned 6.1.1 implementation still needs actual build verification.

## 4. Physical capability and safety boundary

Input HAL does not export heater/fan writes or output capability. Actuator HAL is physically present only in candidate profile, has no public dependency/header export to arbitrary components, and its private factory/port is consumed only by output gate. App constructs the gate via a narrow factory; app never receives raw actuator capability. Gate is sole normal runtime owner of hardware writes. Startup/reset, independent cutout, emergency hardware inhibition and qualified protective cooling remain distinct safety obligations; no software exclusivity claim substitutes for these. A future implementation must verify raw SDK writes, linker symbols and pin ownership, including test/boot code. The logical graph cannot prove this.

Safety supervisor consumes qualified independent sensor/feedback inputs and monotonic validity, never PID/network/UI state as permission. Regulation, heater, fan and modes submit requests only. Gate applies validated request with current supervisor decision bound to the same authority generation, sensor epoch and valid configuration. On invalidation, STOP, stale permit, watchdog or fault, revoke permission and enforce qualified safe behavior; obsolete work cannot re-enable heating. Explicitly test interleavings and bounded revocation latency at actual commit-to-output boundary (not just check before queueing). The precise synchronization and physical thresholds remain unapproved; no task-priority, pin, duty or timing constant is invented. Fan/airflow and independent protection must be verified before heater-on tests. Independent hardware protection remains mandatory.

## 5. Runtime, state and ports

| Boundary | Required semantics |
|---|---|
| Sensor | Typed units, source identity, monotonic timestamp, epoch/generation, valid/unknown/invalid, uncertainty. Coherent snapshots; raw safety checks independent of filtering. |
| Command | Origin, authorized scope, epoch, expiry and bounded payload; transport acknowledgement is not execution. Duplicate/reordered/stale input cannot regain authority. STOP/re-arm explicit. |
| Output | Separate request, current permission, applied state and qualified feedback; no false claim of physical effect. Fault/STOP priority independent of network queues. |
| Config | Versioned immutable validated snapshots; validate before publication; failed transaction leaves last valid state or safe unavailable state. No direct NVS access by consumers. |
| Storage/update | Single ownership for storage handles and flash operations; explicit operation lifetime, cancellation, interruption and durable completion. Safety admission for maintenance. Rollback/migration are separate from boot confirmation and re-arm. |
| Network | Bounded buffers and session generations; complete validated message before publication; per-field freshness separate from transport readiness. Authenticated commands enter API/intent arbiter, never HAL. |
| Diagnostics/UI | Bounded snapshots and explicit loss counters; no blocking logging/serialization in safety path, no mutable controller pointers. Local STOP remains independent of transport. |

Runtime lifecycle: constructed → initialized → ready → running → quiescing → stopped or faulted. Lifecycle dependency ordering and partial-start failure rollback are explicit; no background constructor work. Define acquisition/release, cancellation and callback quiescence before destruction; no use-after-stop or cross-generation completion. Ownership transfers documented per interface; choose value, bounded borrow or single-owner handle. One execution context per mutable state unless explicit synchronization with bounded latency. No queue per module by default. Runtime scheduling and shared flash/cache/network contention require measured deadline evidence. For STOP/fault, avoid priority inversion and unbounded blocking behind diagnostics, storage or network; qualified response path and timing evidence remain required.

## 6. Build profiles and optional features

| Profile | Meaning | Physical outputs |
|---|---|---|
| host_mock | Deterministic host fixtures, fake time/storage/input/output ports; no target hardware providers | Excluded |
| target_mock | Non-actuating target build candidate; mock gate, input/board/storage adapters only when separately qualified | Physical actuator component excluded, not just disabled by configuration |
| product_candidate | Full proposed graph for coverage review; optional providers selected explicitly before actual product link | Only through admitted gate/backend; not deployment authorization |

The candidate graph includes all optional provider families to expose possible dependencies, not to require all features simultaneously. A real selected product profile must document enabled features, dependencies and omitted providers, and re-run graph checks; optional BLE, protocols and printers require scope and resource admission. No target run merely because a profile compiles; actual board reset/ROM pin effects must be qualified. No-actuator build cannot be asserted electrically safe solely by omission of a component.

## 7. Performance without unnecessary abstraction

Use static or bounded storage, small value types, private implementation, direct calls or compile-time composition where measured beneficial; avoid automatic vtables, heap ownership, copy-heavy event buses and extra FreeRTOS tasks. Narrow interfaces should preserve ABI/semantic stability where needed without imposing a dynamic plugin framework. Compare retained section/provider costs, peak concurrent heap and stack, timing tails, scheduling/interrupt and RF workload under matched features. Separate module-local from shared SDK costs; do not double count. Define resource/deadline budgets before product acceptance, not arbitrary numbers at design stage. Flash, RAM, CPU, Wi-Fi remain the four owner priorities and eight product receipts remain open.

## 8. Contract and acceptance template

Each module must record: responsibility, versioned public header family, semantic invariants and explicit unknown/error cases; public/private dependencies; port provider/consumer and lifetime; initialization/teardown; execution context and concurrency rules; bounded memory/work/time budgets; wire/persistent compatibility and migration; relevant SAF/AC/backlog IDs; unit/contract/integration tests and measured resource evidence. Private compatible change preserves documented semantics (including timing/resource bounds), not just signatures. Incompatible changes require reviewed migration and transitive consumer impact. Derive impacted tests from actual graph and runtime/authority/resource contracts; always full image link and applicable safety/resource regressions. A module directory or a passing unit test is not isolation evidence.

| Change | Required evidence |
|---|---|
| Private compatible | Unit + contract tests, no unrelated source edits, full link, impacted integration and measured resource checks |
| Public schema/contract | Version/migration review, all transitive consumers, compatibility tests, full link |
| HAL/control/safety/timing | Fault/invalidation and adverse-load tests, measured timing, qualified physical evidence before deployment |
| Network/UI/printer | Authorization/session/freshness, bounded memory, local isolation and regression |
| Build/SDK/libc | Exact configuration and dependency receipts, ELF/MAP/BIN, matched resources and functional regressions |
| Storage/update | Interruption, durability, rollback/migration, safe-state and recovery evidence |

## 9. Executable architecture review

Run `node tools/check_modular_architecture.cjs` from repository root. It checks the declared graph and rejects mutated manifests; CI may run it without target hardware or paid infrastructure. It does not inspect real compiled firmware, source calls, SDK symbols, runtime schedules or physical safety; those gates remain open. See [review and evidence](MODULAR-ARCHITECTURE-REVIEW.md) for the actual iterations and results. Map to existing CR-02/03/04/06/07/08, SDK-05/11/12, HAL, MOD, TST and SAF/AC. No new backlog denominator and no self-attested independent approval. When code exists, implement actual graph/include/symbol and contract checks against generated build artifacts, not just this proposal.

## 10. Runtime binding refinement (Rev 02.1)

[Runtime port contract](MODULE-PORTS.md) and [machine-readable binding registry](MODULE-PORTS.json) make runtime service and authority relationships explicit. Distinguish compile dependency from injected runtime service and physical capability. The exclusive raw output provider, supervisor permit, authority epoch, local STOP, remote API and maintenance/flash coordination now have named binding constraints. Actual runtime order, callback lifetimes, deadline and physical evidence remain implementation obligations. Run `node tools/check_modular_ports.cjs` as well as the graph checker. Candidate printer protocol bindings are proposals, not validated device capabilities.

## 11. Reviewed revision guard (Rev 02.2)

The architecture now has three complementary checks: structural compile graph, privileged runtime bindings, and reviewed revision policy. Run `node tools/check_modular_policy.cjs` in addition to the other two. The revision guard rejects unreviewed first-party edges, module role/profile changes and missing essential functional ports; it intentionally requires an explicit review when a legitimate architecture revision alters those boundaries. Do not edit the guard merely to silence a test. SDK transitive build graph and actual source/link enforcement still require real implementation. Profiles here are design fixtures, not the final selected product feature configuration. The fully populated product candidate is not a mandate to enable optional features. No numeric resource budgets, product GPIOs, timing or physical acceptance admitted.

## 12. Research-aligned functional closure (Rev 02.3)

[Research crosswalk](MODULAR-RESEARCH-CROSSWALK.md) maps all AC01–25, ten printer principles and eight open optimization receipts. 33 logical components remain unchanged; runtime binding records increase from 39 to 62. The previous architecture did not explicitly bind mode/setpoint context, heater/fan sample access, gate configuration generation, independent qualified feedback, local I/O, persistent fault reporting/restore, deadline observation, transport session invalidation or boot/migration evidence. These are now explicit ports. No raw GPIO, vendor constants or automatic fault reset are admitted. Separate physical feedback from command mirror, raw sensor quality from filtered value, durable fault from live intent, and link epoch from transport/field validity. Add resource/lifecycle obligations from the research without creating module-per-task or blanket optional dependencies. Four design checkers are required, including `node tools/check_modular_research.cjs`; actual generated graph, implementation and measured evidence remain open.

## 13. Selective composition (Rev 02.4)

[Selective composition contract](MODULAR-SELECTION.md) and `node tools/check_modular_selection.cjs` demonstrate that declared optional feature subsets can be projected without silently weakening the safety core, transport trust or explicit provider capability boundaries. The full 33-node candidate is not mandatory. No module count is a measured product footprint. Selective projections require independent review, actual generated SDK graph, link, capability and resource evidence before admission. Five complementary design checkers are now required.


## Current document coordination (workflow Rev04)

Workflow Rev04 provides [task application](RESEARCH-APPLICATION.md) and [content index](RESEARCH-CONTENT-INDEX.md) for analyst/reviewer traceability. Candidate module associations are impact-review pointers, not new compile edges or runtime bindings. The 33-module/62-record design remains Rev02.4; actual generated graph and resource/safety tests remain required. [Current project manifest](../CURRENT-PROJECT.json).
