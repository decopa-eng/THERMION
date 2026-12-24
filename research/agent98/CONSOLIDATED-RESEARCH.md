# THERMION — Agent 98 consolidated research and final handoff (R061)

**Date:** 2026-12-24  
**Pinned input baseline:** 24b6dbe07467fb4b2dd0bca6235158e87b4624eb  
**Scope:** Agent 98 R001–R060 and consequential cross-agent evidence available at this baseline.  
**Status:** BOUNDED DESK RESEARCH CLOSED; PRODUCT LINK AND TARGET ACCEPTANCE OPEN

## 1. Executive decision boundary

The owner's four optimization priorities are firmware size, RAM, CPU and Wi-Fi. The research-only phase has been closed for handoff, not declared exhaustive or independently accepted as a product. The fixed [optimization evidence index](OPTIMIZATION-PROGRESS.md) remains **8/16 (50%) overall and 8/8 (100%) bounded desk/static checkpoints**. All eight remaining product link/runtime acceptance checkpoints remain open. The canonical tree has no independent product build tree at the pinned root. Do not change the denominator or convert source, host, abstract, isolated object or partial-link evidence into target savings. No production settings, deployment, safety waiver, OEM implementation transfer or device execution are authorized by this record.

This document consolidates the existing [R037 technical closeout](R037-closeout-optimization-priorities.md), [R056 optimization closeout](R056-optimization-closeout.md), R057–R060 admission updates and the new Stage 105 reconciliation below. The original records remain intact. It is a navigation and decision document, not a duplicate set of historical tests.

## 2. Foundational research R001–R037

| Stage group | Existing evidence scope | Remaining acceptance boundary |
|---|---|---|
| R001 | Virtual-target and clean-room admission feasibility | Actual emulator scope/execution and independent reviewer/implementer process |
| R002–R004 | Reproducibility, diagnostic lifetime, thermal observability, resource observations | Product build, physical sensors, timing, capture and workload measurements |
| R005–R006 | Image capacity, link reachability, archive/GC/LTO observations | Matched full product images and final maps |
| R007–R009, R011–R017 | Static instruction/relocation screening, actual SDK provider and partial-link costs | Complete final image dependency, placement and runtime closure |
| R010, R018–R019 | Persistence lifecycle, rollback compatibility, clocks and tick arithmetic | Actual partition, backend/clock behavior, effective target conversion and power-loss tests |
| R020–R023 | Numeric validity, compiler output, ABI/layout witnesses | Actual product contracts, final link and target execution; R022 reproduction renewed below |
| R024–R027 | Snapshot coherence, progress, notifications, epoch/retention models | Actual synchronization, scheduling, reset and product behavior |
| R028–R031 | Diagnostic re-entry, object lifetime, static startup and constructor extraction | Actual target runtime, failure paths and final startup dispatch; selected compile gaps closed below |
| R032–R036 | Range, rounding, specialization and signedness witnesses | Actual consuming domains, final target timing and product decisions; R032/R036 official compile gaps closed below |

R037's actual official SDK closeout, run [51538157953](https://github.com/decopa-eng/THERMION/actions/runs/51538157953), job 159280339100, includes 11 compile operations, two archives, eight relocatable links, nineteen header checks, and separately renewed R022 reproducibility evidence. Those historical observations resolve bounded source/compile questions; final linked placement, startup, actual task behavior, effective clock conversion and hardware qualification are not thereby accepted. The [R037 receipt](R037-closeout-evidence.json) remains authoritative for the precise scope and individual results. Earlier independent reproduction corrections (R002, R007, R009 and R022) must be preserved; never treat an older superseded provenance statement as a new successful test.

## 3. Optimization evidence R038–R055

| Stage | Research | Consolidated decision evidence |
|---|---|---|
| [R038](R038-wifi-resource-baseline.md) | Wi-Fi buffer/window and IRAM configuration | Five actual SDK configurations; bounded model static RX 10→6, dynamic RX/TX caps 32→12, TCP TX/RX 5760→2880 B. Capacity and throughput arithmetic only; no measured heap or RF gain. |
| [R039](R039-wifi-archive-placement.md) | Wi-Fi section placement | Two actual SDK archives; six selected executable section families total 39,958 input bytes. Placement and logging inputs are not retained image or RAM deltas. |
| [R040](R040-wifi-dependency-inventory.md) | Archive dependencies and extraction | Seven archives, 109 members, 14 candidate cross-archive edges; host ordering witness. Potential symbol graph is not a retained runtime call graph. |
| [R041](R041-bounded-payload-storage.md) | Bounded FIFO storage | Fixed versus equal-capacity arena versus reduced arena; 634 B isolated object reduction for reduced capacity accompanied by 245,744 more rejected pushes per host profile. Compare equal service, not reduced work. |
| [R042](R042-fifo-stack-codegen.md) | FIFO stack and code | Official Os/O2 code 964/1382 B and known nested local frames 64/32 B before external memcpy. No task stack or runtime bound. |
| [R043](R043-memcpy-provider.md) | Memory-copy provider | Actual source/ROM configuration selection evidence; optimized isolated memcpy object 212 executable B including anchor. No final provider resolution. |
| [R044](R044-memory-group-inventory.md) | Memory/string provider group | Seven isolated SDK objects, 1084 executable input B; assembly stack unknown, strncpy imports memset. No group-wide retained delta. |
| [R045](R045-pm-lock-residency.md) | CPU and Wi-Fi PM constraints | Ownership counter and interval-union witness; no measured clock residence or power. |
| [R046](R046-wifi-scan-ownership.md) | Wi-Fi scans and result ownership | Bounded scan-opportunity model and residual record accounting; explicit cleanup success and reconnect competition must be verified on target. |
| [R047](R047-runtime-measurement.md) | CPU runtime-stat validity | Wrap, deferred accounting and time-vs-cycle witnesses; do not interpret modeled counts as actual CPU utilization. |
| [R048](R048-runtime-stats-cost.md) | Runtime-stat instrumentation cost | Actual off/U32/U64 SDK inputs 11436/12804/12942 executable B; enabled status record 36/40 B. No measured instrumentation overhead. |
| [R049](R049-counter-formatting.md) | Full-width diagnostic formatting | Host capacity, truncation, conversion and nominal payload witness; no wire schema or target libc performance decision. |
| [R050](R050-tcp-backpressure.md) | TCP partial writes | 48 actual Linux loopback sessions, exact delivery; cursor progress and admission distinct from application acknowledgement. |
| [R051](R051-socket-readiness.md) | TCP readiness and completion | Actual Linux loopback readiness/timeouts, half-close and connect SO_ERROR witness; no target error semantics equivalence asserted. |
| [R052](R052-tcp-wait-cost.md) | TCP waiting CPU cost | Actual matched host receiver-thread time, select 96.91% lower than busy retry in the sampled host workload. Not a target savings estimate. |
| [R053](R053-descriptor-readiness-cost.md) | Descriptor readiness costs | 4.8 million actual host queries; descriptor count and extent matter. Host poll result does not transfer to IDF's poll-via-select. |
| [R054](R054-vfs-source-audit.md) | VFS ABI and allocation | Actual four configurations, 64 FD_SETSIZE and 8-byte fd_set unchanged; source-only conditional semaphore cleanup concern. |
| [R055](R055-vfs-dispatch-ownership.md) | VFS dispatch input inventory | Actual three-unit executable sums 8818/7370 B mixed/socket-only; other allocated 804/1164 B. Abstract ownership witness, no reproduced SDK leak. |

The nine successful SDK jobs were rechecked in R056; their status and the 22 evidence receipt readbacks remain separate from any actual new compile or replay. The results support candidate investigations, not production flag selection. Raw input bytes, retained image bytes, static reservations, heap, per-task stacks, CPU time, cycles and RF delivery are distinct measurement domains.

## 4. Final cross-agent and admission updates

| Stage | Decision evidence |
|---|---|
| [R056](R056-optimization-closeout.md) | Bounded desk closeout: 18 stages, 64 stage files, nine workflows; 22 JSON receipts parsed and 19 selected aggregate assertion groups reconciled. |
| [R057](R057-transition-recheck.md) | R054-FIND-001 persists as a conditional source concern in three inspected SDK revisions; no reproduced leak. |
| [R058](R058-cross-agent-admission.md) | Historical OEM resource ledger reconciled with independent product admission domains; no actual product budgets inferred. |
| [R059](R059-final-receipt-preflight.md) | Optional metadata preflight, 171 synthetic shape checks, zero admissions. Stage 99/100 successful existing job receipts reconciled. |
| [R060](R060-provider-reconciliation.md) | Stage 102 explicit TLS registration provider partial link reconciled: 496 executable B, 296 other allocated PROGBITS B, 17 NOBITS B; 17 residual names. Not final link or runtime RAM. |
| R061 (this document) | Full pinned stage manifest and prior reference identity reconciliation; new Agent 00 Stage 105 stored-data reconciliation, below. |

### Stage 105 and 106 — specific new receipt update

[Stage 105 report](../task-tls-first-use-publication.md), blob 5de61fa9b316669c66cb9ae7c3ee885944c457b6; exact Stage 105 [first-use receipt](../task-tls-first-use-evidence.json), blob 08a3ee7a31c2b592290ea99336b594c6f72afadf, is the source used here. Four executed aggregate assertion groups passed: distinct 24 case identities, exact recorded statistics, checked-model release accounting, and successful-publication status consistency. Recomputed counts: 24 Cartesian combinations, two successful publication combinations, ten allocated-node/nonpublication witnesses, ten success-without-publication witnesses, zero unowned nodes after the abstract checked-release policy. These are stored-model counts, including masked counterfactuals, not observed target paths or reproduced leaks. Agent 00 owns the original tests. No new SDK model execution, source transfer or product change occurred.

[Stage 106](../task-tls-return-flow.md), blob bbee09d1bf32a8a00e5ef7d5b0a03f6414a18d48, reports historical relocation reconciliation and a planned bounded return-register inspection. Its result is not present in the pinned tree. The attempted direct workflow-run listing endpoint was rejected by the connector; no current completion status or outcome is asserted. Agent 00 owns this investigation; do not duplicate it. The conditional findings THM-A00-FIND-104-01 and THM-A00-FIND-105-01 concern publication/cleanup ownership if the actual independent runtime uses the relevant provider, not proven target faults. Keep distinct from the conditional VFS finding R054-FIND-001.

## 5. Optimization decision order and remaining receipts

Establish matched complete product link provenance first; use a reviewed independent implementation with equivalent admitted features. Measure actual capability-specific RAM and stack use, CPU cycles and wall-time distributions and controlled RF/delivery together when feasible, so the same qualifying receipt can serve multiple relevant checkpoints without duplicating runs. Actual failure injection and deadline/regression acceptance follow under applicable authorization. Do not reduce queue or buffer capacity by sacrificing useful service, disable required diagnostic/peripheral functions, alter safety timing or security behavior, or use host timing as a device estimate. Candidate effects in the historical records must remain conditional until the corresponding receipt exists.

| Checkpoint | Status | Required next evidence |
|---|---|---|
| FW-03 | OPEN | Independent implementation and reviewed reproducible baseline; exact feature/flag manifests, linker map, ELF/BIN SHA256 and partition/boot context; change one dimension, attribute retained section and provider deltas. |
| FW-04 | OPEN | Repeat admitted builds; compare semantic/functional tests, image identity and signed/OTA fit as applicable; no regression or unexplained dependency/placement change. |
| RAM-03 | OPEN | Authorized instrumented target; capture capability-specific total/free/min/largest block and per-task stack bytes; synchronized workload/phase identity, instrumented/off comparison. |
| RAM-04 | OPEN | Startup, idle, traffic burst, reconnect, storage/update and faults; track simultaneous peak and exact failure/cleanup outcomes including R054-FIND-001 where reachable; preserve control deadlines. |
| CPU-03 | OPEN | Validated timebase/width, task identity, PM residency and measurement overhead; measured cycles and wall times, counts and distributions under paired equivalent workloads. |
| CPU-04 | OPEN | Approved control deadlines and independent safety requirements; stress and adverse load, report misses, tails and fault response; no unapproved threshold or clock changes. |
| WIFI-03 | OPEN | Authorized target and controlled AP/channel/RSSI, security and offered workload; payload/ack distinction, useful throughput, reconnect latency, delivery/loss, CPU/RAM cost. |
| WIFI-04 | OPEN | Loss, interruption, recovery, stale commands and pressure; generation/ownership correctness, bounded resources and independent local safety/control continuity. |

Within RAM-04, retain the VFS ownership and TLS first-use/publication concerns only when relevant to the independently admitted runtime. Verify actual resource acquisition, failure status, release, cleanup and continuity; a conditional concern or abstract witness is not a reproduced defect. Use the existing R059 intake aid only for structural screening, never automatic acceptance.

## 6. Provenance and complete stage register

The pinned tree is nontruncated. R001–R060 are contiguous: 62 Markdown reports (including R021/R023 companion reports), 69 JSON records and 84 other stage files, 215 files total. Eighteen Agent 98 workflows are separately indexed. Actual identity comparison: all 38 prior report references from R037 and all 64 stage-file references from the R056 manifest match this pinned tree, 102/102. These are Git tree/blob identity checks, not fresh content review or re-execution of all historical experiments. The 215 files are grouped below once each. Paths link to their immutable input baseline so subsequent updates cannot silently change the evidence used for this consolidation.

### R001

- [R001-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R001-evidence.json) — 51ddc3f545b067f8398fb19c85da04d4b4036430
- [R001-virtual-target-clean-room.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R001-virtual-target-clean-room.md) — c11b01920c5cfcebf24f51879b1f2c77dcc94586

### R002

- [R002-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R002-evidence.json) — 04937ce3a0310d0904217e182db64b7cbba5fd55
- [R002-host-repro-verification.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R002-host-repro-verification.json) — 7db6487421298e1d7f781603040bc2aa30a5b8d5
- [R002-host-repro.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R002-host-repro.py) — 9a7d1f41d5ed1c29c86c40f3d15bc3a9f12d78d3
- [R002-repro-crash-lifetime.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R002-repro-crash-lifetime.md) — f3d4ba60553406920da489379582f67fe19b9ecf

### R003

- [R003-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R003-evidence.json) — bd7f1c4c49e4137a3733e0a28babce8d6ff8fcff
- [R003-observation-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R003-observation-model.js) — 78227daad2db17a6001d44c1a05901df6a143730
- [R003-thermal-observability.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R003-thermal-observability.md) — 91b0a54ef9da1180ae1575658a2491e86e2ad9d2

### R004

- [R004-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R004-evidence.json) — 8f4ad18813510bf5b9e2b80f03a06b2c3f5c3103
- [R004-resource-measurement.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R004-resource-measurement.md) — c6a3155f9206b51f8ff6fdb4f8a18bfbb31383ad
- [R004-resource-observation.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R004-resource-observation.js) — 3f136b787fb8bacbf68318de850b0dc38f0cf100

### R005

- [R005-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R005-evidence.json) — 030665b2c6fc695a68da2aad578bee6706e78f0a
- [R005-host-footprint.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R005-host-footprint.py) — f21d9ad6bc54aa2e36f537bd47d0c50992bba7b5
- [R005-image-capacity.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R005-image-capacity.md) — 3b67adb08574be0eafd6e62e4aa5b88f51382b71

### R006

- [R006-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R006-evidence.json) — 4c0fc2b9b6f0463cb115bca127585f578081f8c5
- [R006-host-link-probe.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R006-host-link-probe.py) — 66e28798c03b7a894091c868d276a346bfce9813
- [R006-link-reachability.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R006-link-reachability.md) — f312c43407666aaebac5c86f0e01fc80d1c8e0ab

### R007

- [R007-cache-closure.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R007-cache-closure.md) — 2c3f59e337521b502c4705de9c1276f23d69f6a7
- [R007-clang-verification.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R007-clang-verification.json) — 9f1c4888e0186e9e27445cb81dfb029a79b52330
- [R007-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R007-evidence.json) — c31a3f057fcee3dac6b9b4d8a394bf04e0f9726e
- [R007-rv32-probe.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R007-rv32-probe.cpp) — c5ea74c8b259f88a8eae09f9754160d65048a76e

### R008

- [R008-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R008-evidence.json) — c9d84347e998de0f3624aece0e101d57dc657626
- [R008-providers.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R008-providers.cpp) — f242f4de04b0a5af89b9a9f39f8cdd0ebe0f4e8e
- [R008-relocation-graph.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R008-relocation-graph.md) — fad78bf7dfa71886b4f63b21326505952bce4d0a
- [R008-roots.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R008-roots.cpp) — 8f2d2e314fd8a0d5bc8e2faadc7469304aba8d60
- [R008-scan.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R008-scan.py) — 9813a962a31caab244b435d15b56feb93f7202dc

### R009

- [R009-branches.S](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R009-branches.S) — beeed3926f91ba99f43eaca99f982c861468d4d3
- [R009-clang-verification.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R009-clang-verification.json) — ddfd7eb619b4140316e5331a7ce82191aa2f8ec0
- [R009-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R009-evidence.json) — 2bb8731e9b8b3637711be3895341cea63b3cf268
- [R009-indirect-transfer.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R009-indirect-transfer.md) — e79897d8c502b3629489f0be3124b3253ccc0d17
- [R009-scan.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R009-scan.py) — 80d098797dbb59c9f5790ef7c6f4edad5e93b660

### R010

- [R010-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R010-evidence.json) — f8419bd0d80c0b14dc7599b3117c9307abf3e4a9
- [R010-storage-demand.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R010-storage-demand.js) — d9363683ec1b70126583dda957d9c1044812e5f5
- [R010-storage-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R010-storage-lifecycle.md) — cc26cb8ecfd6293bc900173544b3d06d3a6bb670

### R011

- [R011-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R011-evidence.json) — 9cd8f2c0de2502549ce937dd0c8c6868aecee248
- [R011-official-compiler.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R011-official-compiler.md) — 54dc1f85c7d41a153d56031d53d86a6645e2da10

### R012

- [R012-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R012-evidence.json) — b48e8ad68e52959e7eabcc00afb64117809497fe
- [R012-sdk-providers.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R012-sdk-providers.md) — 576adf707c6f356ce0f706daab066ea421471e4c

### R013

- [R013-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R013-evidence.json) — 51bb6358145e22cf33d5ba33b5c130f1dcfb3504
- [R013-provider-closure.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R013-provider-closure.md) — 96ef414833ea1f8f426fb2cb5bd2594d4997c2be

### R014

- [R014-attribution.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R014-attribution.py) — d22aaba32cdbf9c0dca4c85bc8c070fd75903860
- [R014-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R014-evidence.json) — 72bf955847867dbfd6f3e8169ad751b0206ea7b2
- [R014-helper-attribution.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R014-helper-attribution.md) — 6cafb08d3c66c4ea357c327ff8f3487e32a0b66b
- [R014-mask-probe.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R014-mask-probe.cpp) — 9de19c12d2aebe8f007db2109955e263e959bae4

### R015

- [R015-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R015-evidence.json) — 7c3f073df525b9dd8c48f18f8f56ebd668d8a308
- [R015-measured-helper-costs.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R015-measured-helper-costs.md) — c37d724482715970f97285174423207e9316af5c

### R016

- [R016-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-evidence.json) — 12ea45da40ec40be51e37446d5e054fd2bedcb62
- [R016-harness.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-harness.py) — 0de64059313e2b98d031392d2d337146e5963703
- [R016-provider.S](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-provider.S) — 8adf7192d20ff48d6dd33dc93481958c81b77047
- [R016-reloc.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-reloc.py) — f7f46762d46b3824c41fdd7e40d8424855dea6f7
- [R016-retained-relocations.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-retained-relocations.md) — 0760f1d2c75772cdf8d7c8e2c2c2fdb41ad8a98f
- [R016-root.S](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R016-root.S) — 64352c3d5839881c92822e4f47d8be4bc33b7f30

### R017

- [R017-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R017-evidence.json) — 06bd7b89675062256b30229f172865fa91145e8b
- [R017-measured-relocations.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R017-measured-relocations.md) — 30a5295ba7c4f8d17818612c5e823b9a75f3c6c8

### R018

- [R018-compatibility.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R018-compatibility.js) — d4a4f24213b3a9bf2e232b1876935d762a43ac86
- [R018-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R018-evidence.json) — 8344b3d4b8df463e25bbca16149ce63ed80efd16
- [R018-versioned-persistence.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R018-versioned-persistence.md) — 130c143f687ca6067007a12b978bdfaa40d54c77

### R019

- [R019-clock-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R019-clock-model.js) — 98507d19195b8e3fc072e91576e36ca451b531da
- [R019-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R019-evidence.json) — a10f31a3fef1e9c7fb2c6bf50d21490ccd55b848
- [R019-tick-probe.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R019-tick-probe.cpp) — 22c98528acac157bf2762b6e0d43cf40d73c6f10
- [R019-time-domain-boundaries.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R019-time-domain-boundaries.md) — b3d0e70c1955c170f167866ee166ff6302048a57

### R020

- [R020-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R020-evidence.json) — f344d0a7e40eda525588086c418131e54a375311
- [R020-numeric-probe.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R020-numeric-probe.cpp) — faddd94d31555eb0e0242bf33b5efa3cc381394e
- [R020-numeric-validity.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R020-numeric-validity.md) — a2d13002130a070b1292fd6f9d999d40b85566cd

### R021

- [R021-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-evidence.json) — 0cff9efed4f6bba65ce9d68be02161e9ca1219fe
- [R021-numeric-codegen.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-numeric-codegen.md) — 5faf1e9799fee7d3210c7e2d8854ad228d0d77a6
- [R021-sdk-numeric.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-sdk-numeric.py) — 0784bfd1b838b187ce2148b9f8dc4699db318ef8
- [R021-sdk-result.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-sdk-result.json) — 039acc77ac523a8c5ef561fac4c4b0acecccfa21
- [R021-sdk-result.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-sdk-result.md) — cc494d791f4e1d2d25caf5e08dd7b3a0eb18d29a
- [R021-target-numeric.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R021-target-numeric.cpp) — 0a3ae011121661eaa219aef2fe384036787229a6

### R022

- [R022-binary-layout.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R022-binary-layout.md) — 15af1c9ed9f84d3d5d5faf459901a39339ca654b
- [R022-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R022-evidence.json) — a94cab280b86f30e4c1190b37f92aacfd7ea9fae
- [R022-layout.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R022-layout.cpp) — 0b9cbd6d660d7d129507d764362e96e026981012
- [R022-rerun-verification.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R022-rerun-verification.json) — 7e32ea41a8edd1f668bdfd30dbeab30e14e8d164
- [R022-run.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R022-run.py) — 637ec4572b8519832a2b75d84a4ea178ea4be602

### R023

- [R023-caller.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-caller.cpp) — 9894f09e31394723bd27085cabd2fac821b07e95
- [R023-cross-language.h](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-cross-language.h) — 3066d9f9cb6c00453f1f8887b6079d1a4427fbb8
- [R023-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-evidence.json) — ae940d5bc1c955ff95752c9c39bd9954e2fdfd73
- [R023-mixed-language-abi.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-mixed-language-abi.md) — c97e567aae81f6ddc9851cc872284eb4d74a4703
- [R023-sdk-abi.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-sdk-abi.py) — 342a757dd317f1d3f4ce375492705a31d79f614b
- [R023-sdk-result.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-sdk-result.json) — caefaaaa9e2e35a70bd7b2f3bb05bb656fb4207a
- [R023-sdk-result.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R023-sdk-result.md) — af93bb45bd3d793c73b9267123b2a342dbdb52a1

### R024

- [R024-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R024-evidence.json) — a5ae9b8f2bdd7694b0626d841bb5c916c9d3a57f
- [R024-snapshot-coherency.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R024-snapshot-coherency.md) — f199906e5f6f582bb7331e50cd9f6e493780e3a0
- [R024-snapshot-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R024-snapshot-model.js) — d117c51aa02814b7c9eebae7e97c693798859c4e

### R025

- [R025-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R025-evidence.json) — 7f017b3d47db7a2621ec12f85aa333ecbbb6f379
- [R025-progress-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R025-progress-model.js) — 39aaf91741644a8685b463702dcc3a6cc53e661b
- [R025-progress-priority.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R025-progress-priority.md) — 1610df8a0b71f268233060ce3da295e2ba654eab

### R026

- [R026-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R026-evidence.json) — 499ce7ad30230885d47d3d6b32c64190e94fcfd4
- [R026-notification-loss.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R026-notification-loss.md) — f65093d7d5646998b756c20b1afea42b842c3c94
- [R026-notification-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R026-notification-model.js) — 652f375ec841ea0189e06152c7ddf48e60873459

### R027

- [R027-boot-identity-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R027-boot-identity-model.js) — cb35c55761907c7588c137d65608ec5168fe2a56
- [R027-boot-identity.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R027-boot-identity.md) — 7fc32b6a1da4fee16995980dbae876644585aa87
- [R027-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R027-evidence.json) — d2ff6f649c6f7a32a03e66fcda8c080d8b711fa2

### R028

- [R028-diagnostic-reentry.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R028-diagnostic-reentry.md) — 06c11b677ec0780f96728cccecf4dfe45ed2f655
- [R028-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R028-evidence.json) — 7e61047522d7b471f34668f937f0fc96fe00cab8
- [R028-hook-probe.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R028-hook-probe.cpp) — 0a15c7fc7903eb8710a85533b20686c8e9997e9d

### R029

- [R029-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R029-evidence.json) — 9ddd78f4b11367228101eee705642610dd2d46b4
- [R029-lifetime-termination.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R029-lifetime-termination.md) — 1d99d9238bd0fb413f6be3e0d767d190b6cc7447
- [R029-lifetime.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R029-lifetime.cpp) — 453b0a259ade4b09cbb2510d0302f70027c5fb71
- [R029-run.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R029-run.py) — 314fae925a279b5c61ce89173cf5188284e933d3

### R030

- [R030-consumer.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-consumer.cpp) — 304355a94a45d2396f43fb7ef499b2a8c69e3d7b
- [R030-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-evidence.json) — 1350f83cd49f079590175d46461d31d58d67afe2
- [R030-main.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-main.cpp) — 67d22eefeb79ee8fe00525bd15c51f4338634e77
- [R030-producer.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-producer.cpp) — 4328c47a06d6c5ec7a646ac07ba91353102097bf
- [R030-run.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-run.py) — 426503cacc01fd819a90a3b9003fdaaa71a2919d
- [R030-shared.hpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-shared.hpp) — c0e7275756ebdcbe8fc298ef73d5d704797f0b77
- [R030-startup-order.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R030-startup-order.md) — 16d9bdc6b3da9f447a7f931e50e2ec0dbdb7003e

### R031

- [R031-constructor-retention.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-constructor-retention.md) — b191e03008affd861924246baf2d7c7fce7fbdaf
- [R031-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-evidence.json) — ffe45f2d4f7ebf29d281d6ddf333dfa8114e1c97
- [R031-member.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-member.cpp) — fee8d0bad666507184984d1acffc91edaa4d31d7
- [R031-order.ld](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-order.ld) — 3b486de99860380daa3aa5fca3c4837472e4e4a3
- [R031-root.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-root.cpp) — f34a03b6185cc37576cd81829532c275cdff8f81
- [R031-run.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R031-run.py) — 4de4f38e60c36fab08a77cdeca0e627e95d5191c

### R032

- [R032-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R032-evidence.json) — 68e4ee1b45b00faedce12247676ad15c46ec7aa1
- [R032-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R032-host.cpp) — e7af200fcc6401c502fdaf453185b70c76ee3e04
- [R032-integer-range.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R032-integer-range.md) — 578361e1d894302452426609f21d923e31ff9829
- [R032-range.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R032-range.cpp) — 332501458b9c8d9d6de05678f716c51b2d563de5

### R033

- [R033-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R033-evidence.json) — 78503d03c8a576f92a3eed4c2ffbeb406cf33343
- [R033-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R033-host.cpp) — 1ee29a0f408a38be4e2d29f09021effa2723fb65
- [R033-quantization.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R033-quantization.js) — 288b34a152393d38d68499ee2f40ff0c6dc99b06
- [R033-rounding-quantization.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R033-rounding-quantization.md) — 8b2e95cb684338aa723b797cb638b81939898eea
- [R033-rounding.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R033-rounding.cpp) — a9e3d7710e4142e4f5123c69733d525cdb8e614f

### R034

- [R034-constant-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R034-constant-host.cpp) — 6dd63f3a4eb0f83fad035dcb8520db3ccfd8ad01
- [R034-constant.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R034-constant.cpp) — f6d19df0daf666a4a00e96846baaa469a7bd32b2
- [R034-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R034-evidence.json) — 487118d8393772405a0bae83f0955c086c9aecc5
- [R034-sdk-rounding.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R034-sdk-rounding.md) — a4bb511bf5096ee6afa51c826dccca5e951b50e3
- [R034-sdk-rounding.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R034-sdk-rounding.py) — abd066e086de56df2fa8170810a454d8ddc35f22

### R035

- [R035-boundary-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R035-boundary-evidence.json) — d8d6e61b5f1a9bfb5768b279ea18bf6d38e3d921
- [R035-boundary-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R035-boundary-host.cpp) — d6377340dc56ec2348115d6c24039b039936bd81
- [R035-constant-divisor-sdk.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R035-constant-divisor-sdk.md) — 2066651e9e5d7f198fe84e834df22b7fc7f9ab34
- [R035-sdk-constant.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R035-sdk-constant.py) — 49532d091b990a765470ad79f61b0bf6f0b8f6ba
- [R035-sdk-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R035-sdk-evidence.json) — 1213696bff6703d9fb75c988e85811e172dc4012

### R036

- [R036-compare.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R036-compare.cpp) — dc7c78a5aece0bf30f13d7584a1bf186c5deed1b
- [R036-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R036-evidence.json) — 9158c9d7aad37835ca296efec14248c677a6bb57
- [R036-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R036-host.cpp) — b463d94da6ecfe94501cf6a44e15805bf7ad435e
- [R036-mixed-signedness.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R036-mixed-signedness.md) — d3fad8b9ddfb03910a8aeb034e882a8b560b21a3
- [R036-run.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R036-run.py) — 120d00cb46b499157f054b1db29525a4d5084ce7

### R037

- [R037-closeout-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R037-closeout-evidence.json) — c64f8d8c7bb80f884e0aa174a4c81fdc682e81d4
- [R037-closeout-optimization-priorities.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R037-closeout-optimization-priorities.md) — 0c5b89800293c580533ab8cbadeeb37f7cb55a71
- [R037-sdk-closure.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R037-sdk-closure.py) — a977e648656eeb747b9609c88bbac69d32bf1570

### R038

- [R038-config.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R038-config.py) — 88c44eba2c8821e4c58c88ce50bfe2b7139635a0
- [R038-envelope-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R038-envelope-evidence.json) — 9ee57c22e389a019bb36b2eee32f8b65d31301e0
- [R038-resource-envelope.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R038-resource-envelope.js) — 1053cf62401683af9761672642bf6c37478c9304
- [R038-sdk-config-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R038-sdk-config-evidence.json) — 4264360d6a8a3b452a90ac3d270d306d71900273
- [R038-wifi-resource-baseline.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R038-wifi-resource-baseline.md) — 42b231726efd034e9053e02eb26c1a8b00c8195f

### R039

- [R039-archive.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R039-archive.py) — 3290d4cdc662f3ed0343f689fdbc94557cd23a83
- [R039-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R039-evidence.json) — 45bfce0ed95ad1ccf3abced13efade2c5ee70816
- [R039-wifi-archive-placement.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R039-wifi-archive-placement.md) — 24b04b4bd74d4b92db4357a1b0cab7f0ee2ff6b5

### R040

- [R040-dependencies.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R040-dependencies.py) — 1ffbe456233dac157f0a3e696e3a98bb0467c6c5
- [R040-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R040-evidence.json) — f34ee1f6324a1b9134e0138b01fcbaf277a2dec6
- [R040-host-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R040-host-evidence.json) — 04ba137984517c9a1f692c7e336f445f4d775653
- [R040-host-repro.sh](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R040-host-repro.sh) — 4475eddd3b38330bf14956b9fcb7ed61faa72744
- [R040-wifi-dependency-inventory.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R040-wifi-dependency-inventory.md) — d59412a721fca0f1cd6457610065e0fbc8e9db45

### R041

- [R041-bounded-payload-storage.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R041-bounded-payload-storage.md) — 1068a32d06cebd7ee73f6f357fc5220063230359
- [R041-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R041-evidence.json) — de32b273e525f55308b03dc32d891eea80a4815e
- [R041-fifo.hpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R041-fifo.hpp) — 0315c6f310a5ef1b32e8f76d95c24f4b3a5c325e
- [R041-host.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R041-host.cpp) — da2b99560bc54b13532495af4e93bcfafdf70642
- [R041-target.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R041-target.cpp) — c799bbf762d2d733d8175f5e8d91f9284d0b6ad9

### R042

- [R042-fifo-stack-codegen.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R042-fifo-stack-codegen.md) — 4b81a09f80605fe4ea29fe6b7d9870fd5fd4f966
- [R042-generic-stack-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R042-generic-stack-evidence.json) — 72c0e4e728de7591e299d6fac25920007c46731d
- [R042-sdk-stack-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R042-sdk-stack-evidence.json) — ce01af86ede7b4c9d61a3fc1ee9ad0c4ed74c23c
- [R042-sdk-stack.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R042-sdk-stack.py) — 9c414283fb11dc1fc3d4542523da2f76718dc0a5

### R043

- [R043-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R043-evidence.json) — e6b9cd7eb8f0a45bd194d4f4002ef033e0693b3d
- [R043-memcpy-provider.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R043-memcpy-provider.md) — 806f2d7cee886e3b33ad77bd83f2e451565f3973
- [R043-provider.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R043-provider.py) — 5b34bfec042ab92ea230bbbca8077a63294043ae

### R044

- [R044-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R044-evidence.json) — af260c9249d325519d3a8807de9f7a24224338eb
- [R044-group.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R044-group.py) — c64c720cda5f2f5932a9ad9b501cf3901b4a81f8
- [R044-memory-group-inventory.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R044-memory-group-inventory.md) — 2f83f70897d26f8d2f84145c70de618ef688aeb5

### R045

- [R045-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R045-evidence.json) — b1658a1f0a3b763ecbd1a37479ece73b25308ea3
- [R045-pm-lock-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R045-pm-lock-model.js) — 0f8c755a408c722ecb311790faef2d2dd9d14af4
- [R045-pm-lock-residency.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R045-pm-lock-residency.md) — c3735cd81fa734780a03efdc5967b0d9f7f19d42

### R046

- [R046-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R046-evidence.json) — 6284dfd0fd9faa29359541d8960591381dba6eb9
- [R046-scan-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R046-scan-model.js) — ac51b6de594bf704269f202f6ce8b7de0207e70c
- [R046-wifi-scan-ownership.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R046-wifi-scan-ownership.md) — 3825036f434b80a9a1a9e858a78bc197b7483fee

### R047

- [R047-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R047-evidence.json) — 9aede85368acf73659e565f9b539647104f2ba2b
- [R047-runtime-accounting.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R047-runtime-accounting.js) — 466a2f079b696c4e1f5f10449883fc96e5583282
- [R047-runtime-measurement.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R047-runtime-measurement.md) — 33cfadb0fa0ad3f2395f42dba5f289ba11b01823

### R048

- [R048-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R048-evidence.json) — 7cffad9e0a6786979f1a96b20049b9cc98ebbe23
- [R048-runtime-stats-cost.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R048-runtime-stats-cost.md) — 9da34f1f62160f1c5fdfe5dcecb5d98812fc3a3d
- [R048-runtime-stats.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R048-runtime-stats.py) — afb33ace6863e8e1e4ce97cdae0d871104f188e3

### R049

- [R049-counter-format.cpp](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R049-counter-format.cpp) — 10a02f2cc02d24d2862844eb91f6b55b59358a4a
- [R049-counter-formatting.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R049-counter-formatting.md) — f8966f1b1bbe24293596937c5ace5e374653e61f
- [R049-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R049-evidence.json) — b6c7ac323833639b0bd9b3ce89ab7adf360345e1

### R050

- [R050-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R050-evidence.json) — d54f1e0a2dd4c1f6bccc577ab7fc0b7dccca8f93
- [R050-loopback.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R050-loopback.py) — 0a88b0ef0b308a387ae5b839debdb53845b7892f
- [R050-tcp-backpressure.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R050-tcp-backpressure.md) — 06e07c24d0f958c53b5b645ab5f0069c606a1d29

### R051

- [R051-connect.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R051-connect.py) — c9842f61c72e806df919792e8ca8da460db3a487
- [R051-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R051-evidence.json) — 1d65a78399a42833657cb56773f980c6ccaca9a9
- [R051-readiness.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R051-readiness.py) — 84d28208924fdfce7c99b7b8ace6dc9bb1c53774
- [R051-socket-readiness.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R051-socket-readiness.md) — 4138e203e300a1f9b7db1f7838843c5e9405edba

### R052

- [R052-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R052-evidence.json) — 6eb1e595b04997769d7d92cbd4d6113a18a0765d
- [R052-tcp-wait-cost.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R052-tcp-wait-cost.md) — b5f9681d64c4adaa12d9cd2556e96426b5f956eb
- [R052-wait-cost.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R052-wait-cost.py) — e33208050c8372866276e304e3091ab1f3643bd6

### R053

- [R053-descriptor-cost.c](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R053-descriptor-cost.c) — 2a0d556b41c97aff95b7ece3d1390ad4a18506f6
- [R053-descriptor-readiness-cost.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R053-descriptor-readiness-cost.md) — 671729a42e634cb02229f3768fd4ab1184627033
- [R053-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R053-evidence.json) — dcffb9442c4bcbbd4d0317084395ade39ac1b259

### R054

- [R054-descriptor-abi.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R054-descriptor-abi.py) — 11988c103767a318d9c975d34fc048a8a67dec1f
- [R054-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R054-evidence.json) — 0eb0dca72f82abbcd4af09197601598df3bf7013
- [R054-vfs-source-audit.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R054-vfs-source-audit.md) — f6fc17fc1f415188e9b85dd1b99376d306d843fe

### R055

- [R055-ownership-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R055-ownership-evidence.json) — 8d959bba7b854fe72530293daaaf7175b776d1c4
- [R055-ownership-model.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R055-ownership-model.js) — 92d0fe5109237ce6dc950d6dce42195f0cf5b761
- [R055-sdk-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R055-sdk-evidence.json) — f029885a277cc935bef1d8d44240e5e9732eb26e
- [R055-vfs-dispatch-ownership.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R055-vfs-dispatch-ownership.md) — 97e9dad7da951c0fe232151ce259fecb964c4467
- [R055-vfs-dispatch.py](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R055-vfs-dispatch.py) — a8a25df1ac19fd26d4d17bb9966b01f636c6c501

### R056

- [R056-closeout-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R056-closeout-evidence.json) — cb8c127ba7a96918b85ca7c36dcd078a43050552
- [R056-optimization-closeout.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R056-optimization-closeout.md) — 276347824d2e662e2de2c11821a39115784c438a

### R057

- [R057-transition-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R057-transition-evidence.json) — 64cf67cf140990fb0a6e6f940e85bb124ceb2890
- [R057-transition-recheck.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R057-transition-recheck.md) — 51c85c97483c6e0cba1cc5be5fc4a68161acdd86

### R058

- [R058-cross-agent-admission.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R058-cross-agent-admission.md) — 28ccc4423e958a709ce3cf1e88d1b2c3de71170e

### R059

- [R059-evidence.json](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R059-evidence.json) — 2a56c5ed1eeff37bf273e3bc5f4ea780dd01faae
- [R059-final-receipt-preflight.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R059-final-receipt-preflight.md) — 7b589e230e6f19d3e192a2da9702db404fe04b37
- [R059-receipt-preflight.js](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R059-receipt-preflight.js) — 4b969a3a9f688e98adb8708b3c8f6aec41b0b6e3

### R060

- [R060-provider-reconciliation.md](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/research/agent98/R060-provider-reconciliation.md) — 24eafe7d95e4c7f20dc322cf87757be542c8105e

### Research workflows

- [agent98-r011-official-toolchain.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r011-official-toolchain.yml) — ef5b422d2347266604f949267452e7fbf0a1bf08
- [agent98-r012-sdk-providers.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r012-sdk-providers.yml) — 0aefdb929c1cec166b2d88401a432738d282e6bb
- [agent98-r014-helper-attribution.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r014-helper-attribution.yml) — 93226df83ec93904baaebf9ea8198668aed61bf1
- [agent98-r016-retained-relocations.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r016-retained-relocations.yml) — fcbdd3d1a5d559b7d71e598bbb0d80adfece1154
- [agent98-r021-numeric-codegen.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r021-numeric-codegen.yml) — 9f33e15510e74fc8b54656e8be2f474c11c658dc
- [agent98-r023-cross-language-abi.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r023-cross-language-abi.yml) — be1deceb6bc15228df7473e4c22c8e9db12bf10b
- [agent98-r034-rounding-codegen.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r034-rounding-codegen.yml) — 53c89c8598e87e9a5fdb4b365ebf38c7bde14d7e
- [agent98-r035-constant-codegen.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r035-constant-codegen.yml) — 27b5b30c75291708a9ea46e2ce843cae5e7aee99
- [agent98-r037-closure.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r037-closure.yml) — a47c3dba7e33db27f0e6f0d5d4a0e2fc5dc0eeae
- [agent98-r038-wifi-config.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r038-wifi-config.yml) — 7492ef11e8c6117004f8e778dc7e4dd1236a885a
- [agent98-r039-wifi-archive.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r039-wifi-archive.yml) — 8792485b3e115993e8dad594b69572932e7c2ccb
- [agent98-r040-wifi-dependencies.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r040-wifi-dependencies.yml) — e2fce6db2009e894720390e88c95883a295ddfef
- [agent98-r042-fifo-stack.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r042-fifo-stack.yml) — 8c319187ec6ad96f846cce22bac9baa480b9c272
- [agent98-r043-memcpy-provider.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r043-memcpy-provider.yml) — 2a5dbcf2f3c1113e4a1f8605956394746fb179d6
- [agent98-r044-memory-group.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r044-memory-group.yml) — 4ea82f92ed81c148080b32e54a186d2fb30772df
- [agent98-r048-runtime-stats.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r048-runtime-stats.yml) — 13e63220fbce4fd12a591a1156c53c91d273db85
- [agent98-r054-descriptor-abi.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r054-descriptor-abi.yml) — 193142b3237a9d1650cf97f2925c4c4af6c75f7e
- [agent98-r055-vfs-dispatch.yml](https://github.com/decopa-eng/THERMION/blob/24b6dbe07467fb4b2dd0bca6235158e87b4624eb/.github/workflows/agent98-r055-vfs-dispatch.yml) — a2d45f46a2a17300e12ae8b9add6105dbf319a03

## 7. Final blocker and governance

The [draft requirements](../../spec/requirements.md) and [open issues](../open-issues.md) remain controlling, with the same blob identities as R056. No admitted independent product tree, complete matched product link, authorized physical measurement or qualifying product acceptance receipt was found at the pinned baseline. No production optimization, measured improvement, safety/P0 closure, hardware operation, firmware release or certification is claimed. R061 is a consolidation and narrow evidence reconciliation; it does not establish new owner-approved requirements. No additional generic desktop research is needed unless a concrete new decision or qualifying receipt requires it. Independent Clean-Room Firmware mandatory.

## R062 — Final outstanding receipt verification (2026-12-24)

[English verification record](R062-final-receipt-verification.md), blob 44199cf927ceda2b5d0f09fc12cbc433592d68d2. Stage 106 run 51574677122/job 159401622076 verified success against actual normalized log (13,685 chars), exact checkout, 24/24 abstract replay, identical archive member hashes matching Stage 102 and three bounded return-register observations. Supersedes R061 pending status only; no runtime reproduction. Stage 108 six static groups screened; hosted replay unverified, no duplicated counts. RAM-04/WIFI-04/CPU-04 traceability clarified. No new qualifying product receipts; fixed 8/16 (50%), bounded desk 8/8 (100%). No production change, physical measurement or P0 closure. Independent Clean-Room Firmware mandatory.
