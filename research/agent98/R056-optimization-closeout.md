# THERMION — Agent 98 R056 | Optimization research closeout and acceptance handoff

**Date:** 2026-12-24  
**Pinned baseline:** 943003a4247fcebed7c4761e05b0902af04fb661  
**Status:** BOUNDED DESK RESEARCH CLOSED / PRODUCT LINK AND TARGET ACCEPTANCE OPEN

## 1. Scope and decision

The owner requested completion in one turn. This record closes the defined desk/static optimization workstream instead of indefinitely extending microbenchmarks that cannot qualify the remaining product checkpoints. It is an analyst-defined scheduling boundary, not proof of exhaustive external research, product readiness, measured savings or independently staffed clean-room acceptance. Earlier research remains indexed by R037 and HANDOFF. The four mandatory optimization lanes are firmware size, RAM, CPU and Wi-Fi. The fixed denominator from R046 is unchanged: **8/16 (50%) overall evidence coverage; 8/8 bounded desk/static checkpoints evidenced.** All eight product-link/runtime/acceptance checkpoints are open. No product settings selected.

## 2. Evidence audit performed in this round

[Structured closeout evidence](R056-closeout-evidence.json), blob cb8c127ba7a96918b85ca7c36dcd078a43050552. The pinned repository tree is not truncated. R038–R055 contain 18 stage reports, 22 JSON evidence receipts and 24 reproducer/source files (64 files), plus nine research workflows. The manifest records each path, blob and size. All 22 JSON receipts parsed in this turn; 19 selected aggregate assertion groups in nine stored receipts rechecked successfully. Nine historical SDK jobs were queried anew and all remain completed/success. The job response omitted head SHA; exact heads are retained from the prior receipts. Current workflow/harness blob identities match those receipts. This is metadata/readback and selected aggregate reconciliation, not a replay of the historical host tests, an independent full content audit or new SDK compilation. An initial oversized read batch hit the tool-call limit and was recovered by smaller batches; no outstanding retrieval blocker remains for those receipts.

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

## 3. Rechecked official SDK job receipts

| Stage | Run | Job | Current result |
|---|---:|---:|---|
| R038 | [51539539757](https://github.com/decopa-eng/THERMION/actions/runs/51539539757) | 159284850983 | success |
| R039 | [51543359912](https://github.com/decopa-eng/THERMION/actions/runs/51543359912) | 159297424548 | success |
| R040 | [51544855701](https://github.com/decopa-eng/THERMION/actions/runs/51544855701) | 159302370972 | success |
| R042 | [51547023734](https://github.com/decopa-eng/THERMION/actions/runs/51547023734) | 159309578496 | success |
| R043 | [51551667030](https://github.com/decopa-eng/THERMION/actions/runs/51551667030) | 159324974912 | success |
| R044 | [51552840722](https://github.com/decopa-eng/THERMION/actions/runs/51552840722) | 159328829998 | success |
| R048 | [51556572805](https://github.com/decopa-eng/THERMION/actions/runs/51556572805) | 159341134609 | success |
| R054 | [51565463207](https://github.com/decopa-eng/THERMION/actions/runs/51565463207) | 159370867638 | success |
| R055 | [51568548710](https://github.com/decopa-eng/THERMION/actions/runs/51568548710) | 159381242453 | success |

These are existing successful configuration/compile/inventory jobs, not nine new builds or product tests. Do not aggregate heterogeneous model executions, source counts, input bytes, host timing or successful job counts into an optimization percentage. Retain the individual evidence domains and limitations.

## 4. Optimization decisions and sequencing

- **Firmware:** establish a matched independent product build and retained provider/section attribution before any change. Screen Wi-Fi placement, logging, VFS select dispatch, memory providers and compiler settings separately. Input size is not final image size. No unsupported feature removal.
- **RAM:** prioritize measured simultaneous residency, capability-specific largest free block, task stack high water and allocation recovery. A smaller queue or buffer is not equivalent service if it increases rejected work. Verify scan/result ownership and connection lifetime.
- **CPU:** compare identical useful work and deadline coverage with validated clock/counter width, instrumentation overhead, actual cycles and elapsed time. Host busy-wait evidence motivates a target comparison, not a mandated wait policy. Preserve independent safety work.
- **Wi-Fi:** baseline actual RF and workload first, then compare buffer limits, scan/reconnect admission, transport service, power-save and IRAM settings individually. Preserve authentication/security, delivery semantics, local control and fault observability. Do not trade thermal deadlines for throughput.

The candidate priority is measurement-driven, not a list of approved product flags. No unmeasured savings claim. Where settings alter feature support, such as mixed peripheral/socket select, validate actual requirements before an equivalent-feature comparison. Do not count nominal loss of service as a gain.

## 5. Remaining qualifying receipts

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

R054-FIND-001 remains a source-level conditional concern corroborated by an original abstract ownership model. Actual controlled allocator-failure injection and descriptor/semaphore ownership verification remain open if the admitted product uses that path. No SDK patch, reproduced leak or proof of target reachability. Preserve this specific follow-up within RAM-04, not as a reason to endlessly extend the desk phase.

## 6. Blockers and admission boundary

At the pinned baseline the canonical README describes research only; no independent product build tree at root, matched complete linked product images, admitted runtime profile or physical measurement receipts were established. The [requirements](../../spec/requirements.md) and [open issues](../open-issues.md) remain controlling: all fourteen SAF requirements draft; THM-OPEN-001–005 P0 open; THM-OPEN-009/010 product-level open. No firmware production setting or device operation authorized by this closure. The remaining evidence depends on an independently admitted implementation, applicable reviews and authorized target/bench access. Do not manufacture a completion percentage by changing the denominator. The [fixed progress index](OPTIMIZATION-PROGRESS.md) remains 8/16.

The bounded desktop optimization phase is closed for handoff. Reopen a specific investigation only when a concrete product decision or qualifying receipt requires it. All raw reports, reproductions and limitations remain intact. Independent Clean-Room Firmware mandatory.
