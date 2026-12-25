# Modular architecture — iterative review record

Date 2026-12-25; input `70e08c7680482dd46defd92b4992d80eae3a8ad5`; Ajan 00 exposed analyst, internal design review only. Owner asked repeated review/refinement until no concrete design-level issues remain. Three bounded passes, not an assertion of perfection.

| Finding | Rev 01 weakness | Rev 02 resolution | Actual implementation evidence |
|---|---|---|---|
| MA-01 | Common HAL could expose output access | Private actuator provider and sole gate consumer | Open source/link/pin enforcement |
| MA-02 | App and runtime both composition roots | App alone constructs; runtime schedules | Open lifecycle tests |
| MA-03 | One transport module couples protocols | HTTP/MQTT/WebSocket/TLS separate; SDK-native adapters | Open actual SDK graph and feature/resource fit |
| MA-04 | No explicit application trust boundary | API and optional provisioning components | Open auth/intent tests |
| MA-05 | Dependency rules prose only | Explicit project DAG and three profiles | Open actual CMake/include/link audit |
| MA-06 | Mock profile exclusion not structural | Physical backend absent in mock graph | Open actual ELF/map + qualified board |
| MA-07 | No explicit revoke/lifetime semantics | Generation-bound decision, cancellation, quiescence and fault priority | Open interleaving/timing/fault tests |
| MA-08 | Contract mega-header and abstraction overhead risk | Partition headers, bounded storage, measured composition | Open measured resources |
| MA-09 | SDK and runtime graph conflated | Distinct compile/SDK/runtime/resource graphs | Open actual build/measurement |
| MA-10 | Compatibility defined too narrowly | Semantic timing/resource and migration, full link/regression | Open actual substitution tests |

Executed in review environment using the same validator and mutation functions committed in `tools/check_modular_architecture.cjs`: base valid, 31/31 negative cases rejected. [Machine-readable results](MODULAR-ARCHITECTURE-RECEIPT.json). These tests validate the proposed graph, not code, CMake, SDK internals, real physical actuation, or product qualification. No new device operations. Do not claim independent review or close CR/P0/AC/optimization receipt. Further review should address actual new evidence, not repeat static mutations indefinitely.

## Recheck and refinement after commit

Pass 4: fetched the committed graph and performed a second topological elimination algorithm, independent of the original DFS implementation (not an independent reviewer). All three profiles acyclic with 14/17/33 nodes and 26/36/81 edges. Raw actuator consumer absent in both mocks, solely output gate in candidate; all dependency destinations enabled. Pass 5: found remaining ambiguity in runtime binding and authority ownership, added explicit registry and test suite. 26/26 negative port mutations rejected; all three baseline profiles passed. Combined declarative negative checks: 57/ 57. No product code, actual SDK graph, runtime interleaving or physical evidence. Remaining gaps need actual independent implementation, not another identical review. See [runtime bindings](MODULE-PORTS.md).
