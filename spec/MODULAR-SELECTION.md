# THERMION — Selective composition design contract

Revision 01 | 2026-12-25 | Design only. No approved firmware configuration, actual provider/dialect, target run or deployment.

The full 33-component product_candidate is a coverage fixture, not a mandatory feature set. This projection tool checks declared subsets without changing the approved compile graph or guessing SDK transitive retention. The local thermal/safety/output/board/config/storage/update/runtime/UI/diagnostics core remains present in every candidate projection. Optional radio, protocol, API, provisioning, browser and printer components are explicitly selected. Printer transports must be explicitly declared from candidate possibilities, not inferred from the printer model. Do not count a smaller graph as measured Flash/RAM/CPU savings.

Example input (design-only offline core, not a deployable profile):
```json
{"status":"DESIGN_ONLY","deployment_authorized":false,"features":[],"printer_transports":{}}
```

Use `node tools/check_modular_selection.cjs` to run positive and negative fixtures; pass a local JSON path to inspect a design projection. The tool refuses missing required dependencies, unreviewed features, invalid printer protocol selections, missing essential ports and raw-backend bypass in the selected graph. TLS/auth policy is conservative; any protocol/provider-specific alternative requires separately reviewed security and feature evidence. Projection rules do not select an actual SDK security configuration. Optional BLE and discovery remain conditional within provisioning; no new provider automatically admitted.

The projected graph is not an ESP-IDF build manifest. Actual implementation must generate and independently verify selected CMake roots, effective SDK dependency/include graph, final ELF/map, absent providers, contract tests, selected feature semantics and physical safety. No dynamic plugin framework, per-module task or default protocol selection. All original acceptance and clean-room gates preserved.

## Executed design fixtures

| Selection | Modules | Compile edges | Runtime ports |
|---|---:|---:|---:|
| offline core | 19 | 43 | 36 |
| radio diagnostics | 20 | 46 | 37 |
| web management | 25 | 58 | 47 |
| provisioning | 22 | 51 | 41 |
| Bambu MQTT candidate | 24 | 57 | 42 |
| Klipper HTTP candidate | 24 | 57 | 42 |
| combined providers | 33 | 81 | 57 |

7/7 valid declared projections accepted; 24/24 invalid selections/graph mutations rejected. These are original static design fixture results, not firmware tests or measurements.


## Current document coordination (workflow Rev04)

Use [task application](RESEARCH-APPLICATION.md) for analyst/reviewer scope and evidence review. Four printer adapters have explicit provider-specific pointers; these do not select a provider, protocol, BLE, HA or other optional feature. Record selected/omitted capabilities and review affected contracts and measured resources. [Current project manifest](../CURRENT-PROJECT.json).
