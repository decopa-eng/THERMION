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

## CI receipt and final design tightening

Pass 6: actual GitHub Actions run [51700700905](https://github.com/decopa-eng/THERMION/actions/runs/51700700905), job 159821143554, completed success. Normalized log length 38,390 characters, checkout `b3f9213fbf1fba05cab09032ff414acdefc93e23` verified, two passed=true and 57 rejected=true markers. The deprecated checkout v4 action produced a Node20 warning. Pass 7: lock exact reviewed first-party dependency/area/profile policy and 17 essential functional port definitions, test 20 negative mutations (20 rejected). This prevents structurally acyclic but unreviewed coupling and silent removal of functional bindings. Pin checkout to verified official v7.0.1 commit `3d3c42e5aac5ba805825da76410c181273ba90b1`, using Node24; credentials not persisted. Combined 77 distinct declared-architecture negative mutations, all rejected in review environment; combined latest CI pending at this point. No firmware execution or clean-room independent review. The design review is bounded; remaining uncertainty is actual implementation, provider selection, measured resource/timing and physical safety. Further static work needs concrete evidence, not repeated counts.

## Research-driven review (Rev 02.3)

Pass 8: compare consolidated research acceptance domains and primary/provider/SDK findings against actual runtime registry. Identified 23 omitted binding records (including distinct mock/target providers), kept 33 modules and original compile graph. Added full AC and shared principle crosswalk plus eight outstanding optimization receipts. 29/29 new topology/traceability mutations rejected in review environment; previous 77 cases preserved, combined CI pending. No claim of raw-corpus exhaustive reread, independent admission or product test.

Pass 9: review full-candidate versus selected feature profile inconsistency; add explicit conservative design-only subset projection and validation. 7 positive selections accepted, 24 negative fixtures rejected, including raw provider bypass and missing local STOP/selected printer port. No automatic product feature selection or measured savings. Combined design negatives 130; actual CI pending.
