# Ajan 99 — R008: evidence admission and resource-comparison protocol

Date: 2026-12-24. Independent Clean-Room Firmware research. Exposed comparative analyst; this is a quarantined review record, not an implementation specification, production acceptance or independent staffing attestation. Previous [R007](R007-consolidation-diagnostics.md).

## 1. Scope and current project state

Pinned public THERMION main [dea81ef1b91d2964ca075d6ee712db35125f1c54](https://github.com/decopa-eng/THERMION/tree/dea81ef1b91d2964ca075d6ee712db35125f1c54). Complete recursive tree: 282 entries. Twelve selected public THERMION files read. No additional private source consultation in this pass: use prior quarantined question packet index only. No source imports, primary BIN decoding, product code, target build, hardware or network-device operations.

The current [README](../../README.md) and [draft requirements](../../spec/requirements.md) still prohibit EmberCore/EmberBase inputs, while the owner assigned Ajan 99 comparative research. This is an unresolved written-policy discrepancy, not a blanket exception to the clean-room restriction. No comparative lead is admitted to an implementer or a normative specification on the basis of the assignment alone. Ajan 99 is an exposed analyst and cannot attest to independent implementer status. An independent reviewer must establish admissible evidence, licensing and disposition. Do not amend shared project policy or assert compliance here. Prior 121 leads remain quarantined and OPEN.

### Public evidence ledger at pinned revision

| File | Blob | Evidence boundary |
|---|---|---|
| README.md | 73251014bceb11e49a15d003777fee3332f0705e | Project baseline; written exclusion remains |
| spec/requirements.md | 5b2758cc14ea46dc53a17786cd7efc7211c6a7cd | 14 draft safety requirements |
| research/open-issues.md | b324533af59b0c7db7d16caf66e61aad3b907ae9 | Five P0 gates open |
| research/agent99/R007-consolidation-diagnostics.md | 1b5cd902200db5862d36aa234d289167fe410b9b | 121 leads in 12 review packets |
| research/agent02/acceptance-matrix-01.md | 3684083f1c89a7d4f0542427e015e1a4f745b5b9 | 25 independent acceptance domains, all open |
| research/agent02/resource-r015.md | 658ad87a183ce98cdb619f82f3aec82f2d9348da | Prior static arithmetic cross-audit; not live RAM |
| research/agent02/resource-r015-evidence.json | 8512569b4d3792010c5b60c2c65d5aeb24aa0f5e | Existing arithmetic evidence; not re-executed |
| research/task-resource-inventory.md | aeb0b6c106675f2bbe6cb0fd060676ab06d9ed44 | Primary bounded task sites and image categories |
| research/wifi-outbox-resource.md | be4bdcf5d33e2c8e58291205cd6572304e7975b5 | Primary static Wi-Fi/outbox evidence; no heap measurement |
| research/agent02/sdk-r012-evidence.json | 65fb00650769e82bab508c88995d5247613b8749 | Actual isolated component compile, no app link/runtime |
| research/agent02/observation-r016.md | b3cd0c64cec01c2c59023d4f492c7d7d30d1a312 | Independent abstract observation fixture |
| research/agent02/fragment-r017.md | b3d4b7e21bf0698dd4185889ab92f3aca214a6de | Managed MQTT research and separate synthetic fixture |

R017's [workflow run 51483108018](https://github.com/decopa-eng/THERMION/actions/runs/51483108018) was queried through the GitHub API in this turn: completed/success; head 40391a52dcd8def9c7e889297ae599694d7c7c22. Metadata-only independent check; actual job logs, component/archive contents and lock details not inspected by Ajan 99. Leave detailed disposition to Ajan 02. Do not count its result as an Ajan 99 test or product build.

## 2. Crosswalk: avoid a parallel specification

W01–W12 are quarantined comparative topic packets, AC01–AC25 are the existing independent editorial domains in [Ajan 02 R014](../agent02/acceptance-matrix-01.md). Proposed cross-links only, not a claim that private-derived material is required, equivalent or admitted. Each AC remains open. Actual connector JS counted 42 links and all 25 AC numbers present, no missing domain. No new finding ID or gate created.

| W packet | Existing AC links | Purpose of cross-link |
|---|---|---|
| W01 | 01,02,03,07,08 | Board and independent physical protection |
| W02 | 04,05,06,07 | Sensor identity, validity and metrology |
| W03 | 03,08,09,10,11 | Independent supervision, numerical behavior and authority |
| W04 | 13,14,15 | Persistent configuration and recovery |
| W05 | 02,15 | Boot/recovery and physical safety |
| W06 | 06,12,17,21 | Freshness, connectivity and truthful status |
| W07 | 11,15,16,25 | Authority, trust, privacy and provenance |
| W08 | 03,17,18,19 | Asynchronous lifetime and resources |
| W09 | 20,21 | Passive diagnostics and UI evidence |
| W10 | 10,19,20 | Matched performance and observer overhead |
| W11 | 22,23 | Exact build and isolated test tier |
| W12 | 22,23,24,25 | Independent acceptance, authority and provenance |

Mapping choices are editorial and not independent semantic verification. Reviewer should use the existing independent AC domains and trace to primary/OEM or public SDK evidence directly, rather than treating these W packets as a development input. No duplicated Ajan 01 printer research or Ajan 02 SDK experiment required.

## 3. Fresh public SDK documentation review

Three exact v6.1.1 ESP32-C3 pages actually opened on 2026-12-24:

- [IDF Size](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tools/idf-size.html), lines 9–13, 36–57: map-based static memory categories, image padding and reserved regions differ; some regions share physical memory; uninitialized static data costs RAM without stored initialization bytes. Do not add overlapping categories or treat remaining static region space as actual free heap.
- [Heap Memory Debugging](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/heap_debug.html), lines 19–40, 58–62: total free memory, largest contiguous allocation and startup-registered-region low-watermark have different scopes; dynamically added regions are excluded from the latter metric. Allocation hooks may execute in interrupt context; observation instrumentation must not introduce blocking or allocation work there. A failed-allocation hook is an independent observation channel.
- [IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/freertos_idf.html), lines 74–97, 107–109: static and dynamic task storage differ; stack depth uses bytes in IDF; task deletion and memory reclamation can be separate events. Actual task lifecycle/peak allocation must be measured.

These are public contracts, not measurements. Prior documents' source retrieval claims have not been retroactively independently verified by this pass.

## 4. Performance baseline plan — no arbitrary percentage target

Ajan 00 and Ajan 02 already established static image and literal task-site accounting. Do not re-count their arithmetic. Example from those public records: 1.0.4 to 04.x image becomes smaller while file-backed internal RAM increases; this is not a workload-equivalent benchmark. BSS, driver allocations, allocator metadata, stack lifetimes, reserved regions and runtime peaks are not resolved by image length. The public primary Wi-Fi/outbox record adds static buffer and per-item overhead evidence, not measured concurrent heap consumption.

Proposed measurement receipt (all actual candidate values NOT_MEASURED unless explicitly stated otherwise):

| Metric | Baseline and candidate witness | Comparison constraint |
|---|---|---|
| Application / bootloader Flash | Final binary sizes, actual partition capacities, ELF/map and section reports | Same features, target, build configuration; actual partition layout separately verified |
| Static RAM | Map categories and section ownership, including BSS and reserved/overlapping regions | No double-counting; no image-size proxy |
| Runtime RAM | Capability-specific free/minimum/largest block, failures, allocation lifetimes | Same capability and sampling scope; account for newly registered regions |
| Task stacks | Per-task creation/lifetime and minimum remaining stack in bytes | Same workload, boot segment, task identity; not configured size alone |
| CPU and control latency | Actual time-distribution data, missed deadlines, workload and observation overhead | Same clock/profile/conditions; no host-to-target extrapolation |
| Network/transient resources | Item counts, bytes, allocation failures, reconnect and retirement evidence | Same protocol features, workload and fault schedule |
| Storage workload | Logical writes, actual flash operation and erase observations where authorized | No logical-request-to-erase equivalence |
| Safety and correctness | Existing independent requirements and test evidence, negative outcomes, actual physical gates | No optimization accepted by resource savings alone |

Baseline for meaningful THERMION optimization is the first independently admitted, reproducibly built candidate with equivalent features, not an unverified cross-product comparison. Build-only and runtime metric tiers must be labeled accurately. Set numerical acceptance targets only after baseline, uncertainty, required functions and safety margins are established; no invented percentage reductions. Do not delay safety-critical work to reduce resource use. No scope/authority change, device activity or hardware energization.

## 5. Executed independent comparison-evidence fixture

Actual connector JavaScript execution. This is a generic **test-only evidence classifier**, not firmware, a production gate, safety proof or a benchmark. Synthetic numbers and labels are arbitrary. For one selected metric, assume an already defined reference context A/W/flash/B/target. Baseline row: matching profile A, workload W, metric flash, unit B, tier target, complete=true, safety="unchanged" (synthetic label only), before=100, after=90. Each test changes only the listed value(s). The safety label is not independently authenticated by the model. Real evidence needs distinct validated receipts; static build metrics may be compared under a properly defined build-only tier, which is not covered by this particular fixture.

Classification pseudocode (exact evaluated conditions):
- Require profile A, workload W, metric flash and unit B, tier target, complete true, safety label unchanged, finite before/after, before > 0 and after >= 0. Otherwise incomparable.
- If comparable, classify numeric direction: after < before = decrease; after > before = increase; otherwise equal.
- This labels only that metric, never total product improvement.

| Fixture | Override | Expected and actual |
|---|---|---|
| decrease | none | decrease |
| equal | after=100 | equal |
| increase | after=101 | increase |
| profile mismatch | profile=B | incomparable |
| workload mismatch | workload=X | incomparable |
| metric mismatch | metric=heap | incomparable |
| unit mismatch | unit=KiB | incomparable |
| host only | tier=host | incomparable |
| incomplete | complete=false | incomparable |
| safety unknown | safety=unknown | incomparable |
| safety regression | safety=regressed | incomparable |
| missing before | before=null | incomparable |
| nonfinite after | after=Infinity | incomparable |
| negative | after=-1 | incomparable |
| zero baseline | before=0 | incomparable |
| zero candidate | after=0 | decrease |

16/16 explicit baseline fixture oracles matched. Seven selected mutations (omit exactly one predicate group) rerun against all 16 expected outcomes; all seven detected:

| Omitted group | Counterexample fixtures |
|---|---|
| profile | profile mismatch |
| workload | workload mismatch |
| metric/unit | metric mismatch; unit mismatch |
| tier | host only |
| completeness | incomplete |
| safety | safety unknown; safety regression |
| numeric | missing before; nonfinite after; negative; zero baseline |

128 fixture executions = 16 baseline + 7 x 16 mutated executions. These are 16 distinct synthetic inputs and seven selected weakened rules, not 128 unique tests, not exhaustive validation, and not actual RAM/Flash/CPU measurements. Zero candidate is accepted only as a numerical case; actual availability/completeness must be established separately. No private reference code, schema, fixture or threshold used.

## 6. Disposition and next work

- 121 historical leads unchanged; 12 packets mapped to 25 independent domains; 42 cross-links. No normative admission or safety closure.
- Independent reviewer/staffing and written baseline reconciliation remain OPEN-010. Until that is resolved, do not send comparative designs to implementers or expose further private details.
- OPEN-009 remains partial build feasibility: Ajan 02's isolated actual component compile is real partial evidence; full application link, linked libc, exact dependency graph and runtime remain distinct.
- OPEN-001–005 remain physical/deployment P0. No target, flash, OTA, power, hardware or runtime operation authorized by this record.
- Next useful Ajan 99 work: independent public-evidence gap review of measurement receipts and narrowly scoped provenance checks without further private source exposure; do not multiply speculative findings. Coordinate with Ajan 00/01/02; no duplicate CI or independent upstream search for already answered questions.

R008 accounting: 12 public repository files, three exact-version public SDK documents, one workflow metadata result; 16/16 abstract fixture checks, seven of seven chosen mutants detected, 128 total executions. No new private source reads, no actual performance measurements, no imported code or new accepted requirements. No strict clean-room attestation.
