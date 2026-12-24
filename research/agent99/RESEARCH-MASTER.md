# THERMION — Agent 99 | Consolidated Research Master Record

**Precision Thermal Intelligence · Independent Clean-Room Firmware**  
**Date:** 2026-12-24  
**Status:** TARGETED_RESEARCH_COMPLETE / IMPLEMENTATION_ADMISSION_OPEN  
**Source baseline:** [dd491d87842664669df505ace09aa6522bf5255f](https://github.com/decopa-eng/THERMION/tree/dd491d87842664669df505ace09aa6522bf5255f)  
**Scope:** Agent 99, R001–R015. English canonical editorial consolidation; historical reports remain immutable audit records.

> **Current mandatory policy:** Owner decision (2026-12-24, latest and controlling): Independent Clean-Room Firmware is mandatory for THERMION. The prior permission for verbatim copying, direct reuse or adaptation of EmberCore/EmberBase implementation is revoked; a hybrid implementation is not authorized. Authorized analysts may examine Panda Breath, EmberCore, EmberBase and other permitted references, but only independently verified implementation-neutral behavioral specifications, public hardware/protocol/SDK contracts and original test evidence may pass to independent implementers. No reference firmware source, decompiled code, derived implementation, private schemas, vendor UI/assets, calibration tables or binary components may be incorporated into THERMION application code. Official SDK and independently reviewed, licensed general-purpose dependencies are a separate category; no reference-project implementation may be relabeled as a dependency. Preserve provenance, licensing, confidentiality, independent review and all safety gates. The mandatory clean-room process is not yet attested as independently staffed or fully demonstrated. Historical research remains intact. Agent 99 remains authorized as an analyst; no automatic implementation admission or deployment.

## 1. Executive disposition and how to use this record

The 15 original research rounds have been consolidated into 12 work packages and 58 non-redundant editorial finding clusters. All 121 historical A99 identifiers retain a single primary assignment; 63 separate rows have been absorbed into related clusters, not deleted as evidence or declared invalid. The 42 links to 25 existing independent acceptance domains are retained. Related topics can cross-reference one another without being counted as additional findings. Each cluster records the original identifiers and original draft relationships or priority labels. These are **OPEN research distinctions and proposed validation questions**, not 58 accepted requirements, 121 confirmed defects, or an exhaustive audit of two private repositories. No independently accepted requirement, full firmware qualification, physical safety closure, or private implementation transfer is claimed.

The bounded desk-research scope is complete (12/12 packages reviewed). Further work must address a specific new evidence gap, independently authored and validated implementation following a reviewed neutral handoff, actual measured target behavior, or separately qualified physical validation. No numerical RAM/Flash/CPU improvement for THERMION has been established. Actual isolated ESP32-C3 compile and explicit archive-relocation evidence exists; full application link, final SDK/ROM providers, runtime and device acceptance remain open.

### Navigation

- [Scope, confidentiality and provenance](#2-scope-confidentiality-and-provenance)
- [Consolidated finding register](#3-consolidated-finding-register)
- [Independent evidence and public contracts](#4-independent-evidence-and-public-contracts)
- [Actual CI and corrected findings](#5-actual-ci-and-corrected-findings)
- [Independent experiment evidence](#6-independent-experiment-evidence)
- [Measurement and acceptance handoff](#7-measurement-and-acceptance-handoff)
- [Source register and integrity checks](#8-source-register-and-integrity-checks)

## 2. Scope, confidentiality and provenance

Agent 99 was assigned targeted comparative research of EmberCore and EmberBase. Historical policy changes on 2026-12-24 are superseded by the latest mandatory Independent Clean-Room Firmware decision. Agent 99 has reviewed private materials and remains an authorized analyst, not an unexposed implementer for those materials. Comparative findings are research inputs only; an independent reviewer must establish transferable behavior from admissible public contracts, authorized OEM observations or original independent tests. Do not transfer reference source code, derived implementation, private schemas, algorithms as code, confidential artifacts or unverified physical settings. The public historical record deliberately does not contain a reproducible private-source receipt. Original reports and 58 research clusters remain unchanged.

The two private reference trees had 478 and 1713 entries (including directories, untruncated); these are inventory sizes, not examined-file counts. Exact original snapshot identifiers are retained in [R001](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R001-intake.md) and fixed-revision review in [R002](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R002-pinned-evidence.md). Initial reads in R001 were not all pinned; subsequent selected reads were at fixed revisions. Coverage is bounded, not exhaustive.

| Round | Research intake and evidence scope |
|---|---|
| R001 | Documentation, intended behavior, build/qualification, resource/recovery and tree inventory; 28 original questions; no source bodies reviewed that round. |
| R002 | 8 private documents/evidence records (3 EmberCore, 5 EmberBase), 7 public project files; 13 questions; bounded excerpts. |
| R003 | 5 EmberCore source/test files, 9 focused ranges, 4 EmberBase records, 4 primary THERMION records; 20 questions. |
| R004 | 6 EmberCore source/config/tool files, 4 EmberBase records, 4 THERMION records and 3 SDK guides; 20 questions; ideal-divider analysis. |
| R005 | 4 EmberCore source files, 6 focused ranges, 4 historical EmberBase records, 5 THERMION records and 3 SDK guides; 20 questions; abstract retirement and numerical recheck. |
| R006 | 5 EmberCore source/header files (2 full reads, 3 focused ranges), 4 EmberBase records, 4 THERMION records and public storage/update guidance; 20 questions; analytical persistence/workload checks. |
| R007 | 121-row consolidation; 5 private diagnostic/build files screened; no new EmberBase reading; diagnostic trace. |
| R008–R009 | No new private-source exposure; independent public evidence crosswalk, provenance checks and measurement methods. |
| R010–R014 | No new private-source exposure; public workflow/receipt review, independently authored local link fixtures and scoped closure. |
| R015 | Independent review of newly completed official-component CI and static crypto/allocation evidence; closure delta. |

Counts across rounds describe activities, not unique private files. Historical host/mock results of the private projects remain reference-scope only: status-only commits, immediate-write mock backends, excluded configurations/cases and isolated linkage are not independently reproduced product proof.

## 3. Consolidated finding register

Every row is OPEN / RESEARCH AUTHORIZED; independent validation is required before product acceptance. The M identifiers are editorial cluster labels, not new A99 findings or approved requirements. Original source references in the last two columns are retained so each individual nuance can be traced to its initial round. SAF and OPEN abbreviate the existing THM-SAF and THM-OPEN draft identifiers; original P0/P1 labels are analyst priorities, not newly imposed project gates.

| Packet | Subject | Historical IDs | Consolidated clusters | Existing AC cross-links |
|---|---|---:|---:|---|
| W01 | Physical identity, isolation and actuator feedback | 6 | 4 | AC01, AC02, AC03, AC07, AC08 |
| W02 | Sensor metrology, validity and coherent observations | 11 | 6 | AC04, AC05, AC06, AC07 |
| W03 | Control authority, regulation and fault response | 14 | 6 | AC03, AC08, AC09, AC10, AC11 |
| W04 | Persistence, configuration and interrupted recovery | 18 | 8 | AC13, AC14, AC15 |
| W05 | Image, boot-chain and update evidence | 5 | 2 | AC02, AC15 |
| W06 | Network observations, readiness and semantic validity | 14 | 6 | AC06, AC12, AC17, AC21 |
| W07 | Trust, authority and privacy | 9 | 4 | AC11, AC15, AC16, AC25 |
| W08 | Asynchronous resource ownership and retirement | 17 | 6 | AC03, AC17, AC18, AC19 |
| W09 | Diagnostic capture and evidence identity | 5 | 4 | AC20, AC21 |
| W10 | Matched resource and performance evidence | 7 | 4 | AC10, AC19, AC20 |
| W11 | Configured build, dependency and ABI provenance | 6 | 4 | AC22, AC23 |
| W12 | Evidence admission, independence and acceptance | 9 | 4 | AC22, AC23, AC24, AC25 |
| Total | | 121 | 58 | 42 links / 25 domains |

### W01 — Physical identity, isolation and actuator feedback

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M001 | Logical state is not physical load state | Distinguish demand, attempted transition, command acknowledgement, failed/incomplete effect and independent current/rotation/airflow evidence. Challenge contradictory feedback and a logically successful command with no actual effect; physical isolation and independent protection remain separate. | A99-001 (R001), A99-042 (R003), A99-043 (R003) | original P0; SAF-001/014; SAF-006/013/014 |
| M002 | Cooling request is not airflow proof | Distinguish cooling demand, output acknowledgement and physical airflow, including unknown and contradictory feedback. Do not infer switching scheme or sensor hardware. | A99-052 (R003) | SAF-006/010/014 |
| M003 | Maintenance requires independently qualified safety evidence | Treat a maintenance/reset request with missing physical-off evidence as unverified, even when software readiness reports success. | A99-056 (R003) | SAF-001/012/013 |
| M004 | Board identity is not inferred from a single ambiguous observation | Compare independently established hardware identity across boots and revisions; retain unknown or contradictory states rather than assign physical mapping. | A99-067 (R004) | OPEN-001/003 |

### W02 — Sensor metrology, validity and coherent observations

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M005 | Smoothing must not hide raw invalidity | Exercise valid, faulted and recovered samples, including faults between valid readings. Preserve raw validity, timestamp and smoothing provenance; a retained displayed value is not new protection evidence. | A99-002 (R001), A99-069 (R004) | original P0; SAF-007 |
| M006 | Sensor role and local protection are independent of regulation | Equal cold values cannot identify wiring; remote/process temperature cannot replace verified local protection. Challenge swapped, absent, implausible and contradictory data with independent role mapping. | A99-003 (R001), A99-049 (R003) | original P0; SAF-004/005/007/011 |
| M007 | Acquisition progress is not a valid sample | Count attempts, successes, timeouts, invalid arguments, calibration errors, missing values and transport failures separately; never replace absence or failed conversion with zero. | A99-029 (R002), A99-063 (R004) | SAF-007, OPEN-003; SAF-002/003/007 |
| M008 | ADC calibration is not full-circuit metrology | Separate voltage and reference-temperature calibration, residuals, component tolerances, gradients and uncertainty. Analyze ideal-divider conditioning independently without adopting reference curves, thresholds or circuit topology. | A99-065 (R004), A99-066 (R004) | OPEN-003; SAF-007, OPEN-003 |
| M009 | Range saturation is not valid endpoint evidence | Test outside the independently validated conversion domain; distinguish saturated/out-of-range readings from valid endpoints. | A99-068 (R004) | SAF-002/003/007 |
| M010 | Calibration and multi-channel time coherence | Associate each raw/derived sample with calibration version and acquisition time; test concurrent calibration changes and individually valid but skewed reads before cross-channel inference. | A99-070 (R004), A99-071 (R004) | SAF-007, OPEN-003; SAF-006/007 |

### W03 — Control authority, regulation and fault response

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M011 | Regulation, authorization and independent protection | Separate numeric control output, local protective veto and hardware protection. Invalid/nonfinite output cannot establish safe demand; isolated PID target linkage is not numerical, plant, fault or physical qualification. | A99-004 (R001), A99-051 (R003), A99-060 (R003) | original P0; SAF-007/011; SAF-011, OPEN-002/009 |
| M012 | Retained intent, fault acknowledgement and restart authorization | Distinguish hazard resolution, acknowledgement, fresh user intent, explicit stop, natural completion and interruption across modes. Restored preferences or valid configuration do not themselves permit resume; derive policy independently. | A99-035 (R002), A99-046 (R003), A99-055 (R003), A99-110 (R006) | SAF-009; SAF-009/011 |
| M013 | Acknowledgement must not erase a newer hazard | Enumerate orderings of acknowledgement request, new hazard and completion; preserve unresolved newer events. | A99-044 (R003) | SAF-008/011 |
| M014 | Stop, task progress and real deadlines | Separate ingress, decision, command, effect, watchdog feed and valid measurements. Model delayed storage/network work, missing completion and independently justified deadline; measure actual physical response later. | A99-047 (R003), A99-048 (R003), A99-073 (R004) | SAF-001/008; SAF-008/011, OPEN-006 |
| M015 | Superseded, expired and newly authorized demand | Change source, mode, session and command identity independently; distinguish previous controller state, absent observation, current/expired/superseded intent and competing local/remote events. No inherited precedence or lease rule. | A99-050 (R003), A99-054 (R003) | SAF-007/011; SAF-009/011, OPEN-008 |
| M016 | Missing, duplicate and delayed events | Challenge timing and event loss, distinguish freshness, logical output and actual cooling; no inherited event-filter timing. | A99-053 (R003) | SAF-007/010 |

### W04 — Persistence, configuration and interrupted recovery

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M017 | Live state, durable state and safety permission | Challenge failed fault/calibration/config writes, mixed old/new reads and restart. Distinguish live connectivity, current inhibition, source/validity and durable values from authorization; retry alone cannot prove durability. | A99-007 (R001), A99-045 (R003), A99-057 (R003), A99-072 (R004) | original P0; SAF-008/009/012; SAF-009/012; SAF-007/012 |
| M018 | Non-destructive, repeatable recovery | Exercise missing, corrupt, truncated, unsupported and I/O-failed metadata, ownership and validity checks, repeated interruption and re-entry. Do not mutate uncertain records or assume destructive recovery is safe. | A99-008 (R001), A99-105 (R006), A99-108 (R006) | original P0; SAF-012; SAF-009/012 |
| M019 | Operation status is not persistence | Separate write return, commit, close and reboot read-back; an error can leave old/new/unknown contents. Generic NVS semantics do not establish atomic multi-key behavior. | A99-102 (R006), A99-103 (R006), A99-107 (R006) | SAF-012, OPEN-005/008; OPEN-008/009; SAF-012 |
| M020 | Version coherence of related fields | Classify coherent old, coherent new, mixed and unknown pairs; no assumption of reachability or transaction implementation. | A99-104 (R006) | SAF-009/012 |
| M021 | Factory/reset intent and retained protection | Distinguish authorized default reset, ordinary recovery, immutable factory identity and retention of safety evidence; do not restore intentionally removed data or erase necessary protection records. | A99-109 (R006), A99-115 (R006) | SAF-008/012; OPEN-001/005 |
| M022 | Stale persistence and unsafe no-change optimization | Test delayed write outcomes after successive edits and equal logical values with unknown durability; bind durable evidence to exact value/version. | A99-111 (R006), A99-112 (R006) | SAF-012, OPEN-008; OPEN-005/009 |
| M023 | Storage capacity and populated-history initialization | Compare fragmented capacity, actual requested write result and empty/populated storage initialization latency; no free-entry proxy or assumed watchdog timing. | A99-113 (R006), A99-114 (R006) | OPEN-005/009; SAF-008/012 |
| M024 | Host NVS tests are not power-loss qualification | Separate backend mocks, configured target, real flash interruption and product recovery; preserve omitted, failed and nonrepresentative cases. | A99-120 (R006) | OPEN-005/009 |

### W05 — Image, boot-chain and update evidence

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M025 | Build, transfer, installation and rollback are different milestones | Require distinct artifact identity, transfer completeness, image verification, boot selection, eligible previous image, first boot and reviewed confirmation. A second slot, build or reboot does not prove actual recovery, security state or safe output. | A99-005 (R001), A99-034 (R002), A99-117 (R006), A99-118 (R006) | original P0; SAF-012, OPEN-005; OPEN-005 |
| M026 | First-boot readiness must be time-coherent | Challenge readiness assembled from incompatible moments; independently establish temporal coherence and physical safety evidence. | A99-119 (R006) | SAF-001/008/012 |

### W06 — Network observations, readiness and semantic validity

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M027 | Connectivity is not fresh valid observation or authority | Model delayed, partial, invalid and absent observations, clock discontinuity, new generation and a live connection without useful status; check age and field validity at use time separately from authority. | A99-006 (R001), A99-094 (R005) | original P0; SAF-007/011 |
| M028 | Field-specific age and observation identity | Distinguish periodic status from slow optional/job metadata; test omissions, previous job/configuration, ambiguous identities and delayed auxiliary responses. No inherited common expiry. | A99-010 (R001), A99-097 (R005), A99-098 (R005) | original P1; SAF-007, OPEN-008 |
| M029 | Layered readiness and recovery lifecycle | Distinguish configured state, radio association, usable IP and service readiness, initial failure and loss of established service; test delayed address, cancellation, bounded reconnect and user recovery. | A99-011 (R001), A99-082 (R005), A99-083 (R005) | original P1; OPEN-008 |
| M030 | Delayed result attribution | Reconfiguration, replacement or cancellation can invalidate old responses; challenge old/new success and failure orderings independently. | A99-015 (R001), A99-086 (R005) | original P1; SAF-007, OPEN-008 |
| M031 | Absent, empty, invalid and semantically valid input | Separate empty result/message, absent, unavailable, incomplete, malformed and valid data. Check syntax versus field types/ranges, fractions, nonfinite representations and application semantics; no copied parser/schema. | A99-058 (R003), A99-087 (R005), A99-092 (R005) | SAF-007, OPEN-008; OPEN-008 |
| M032 | Send/queue success is not consumption | Separate admission, queuing, transmission, transport acknowledgement and consumer application observation; report unavailable evidence. | A99-099 (R005) | OPEN-008 |

### W07 — Trust, authority and privacy

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M033 | Least authority for monitoring and setup | Separate observer, provisioning/recovery and controller scope; multiple observers do not imply multiple controllers. Exercise malformed mock responses and unauthorized operations without live actuation. | A99-009 (R001), A99-017 (R001), A99-033 (R002) | original P1; SAF-011, OPEN-008 |
| M034 | Integrity, encryption and authenticated identity | Distinguish checksum/corruption detection, encrypted transport, peer authenticity and authority. Parsed wireless observations or legacy compatibility are not security proof; independently examine trust/time/replay requirements. | A99-012 (R001), A99-027 (R001), A99-106 (R006) | original P1; OPEN-005/008 |
| M035 | Retained status is not replayable command authority | Distinguish retained observations from stale/replayed command intent; use public protocol contracts and abstract replay scenarios, no private representation. | A99-016 (R001) | original P1 |
| M036 | Bounded discovery and data retention | Assess discovery/diagnostic resource cost, intent, privacy and no automatic trust. Logical erase is not physical confidentiality; review retention/backups without handling actual private data. | A99-026 (R001), A99-116 (R006) | original P1; OPEN-008 |

### W08 — Asynchronous resource ownership and retirement

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M037 | Fragmentation, bounds and borrowed lifetime | Distinguish complete application messages, partial/non-NUL/oversize input and interrupted delivery. A copied envelope does not preserve pointee lifetime; independently establish ownership and buffer bounds. | A99-013 (R001), A99-036 (R002), A99-093 (R005) | original P1; OPEN-008/009 |
| M038 | Retirement requires more than a status or timeout | Callback return, empty queue, released lock, revoked delivery, impending exit and caller timeout do not prove all admitted work, workers and resources retired. Verify terminal witness, outstanding work and actual cleanup contract. | A99-014 (R001), A99-038 (R002), A99-085 (R005), A99-090 (R005), A99-096 (R005) | original P1; OPEN-008/009 |
| M039 | Admission and terminal event disposition | Successful API/scan admission is not delivery or completed result. Test multiple outstanding operations, allocation refusal, cancellation, pending work and event-specific terminal outcomes. | A99-037 (R002), A99-084 (R005) | OPEN-008/009 |
| M040 | Partial startup and failed cleanup | Inject failure at allocation/configuration boundaries; distinguish synchronous pre-return notification and deferred notification, owner validity, original startup error, cleanup result and repeat initialization. | A99-062 (R004), A99-088 (R005), A99-089 (R005) | SAF-007/008, OPEN-009; OPEN-008/009; OPEN-009 |
| M041 | Configured execution context and destruction constraints | Check actual selected driver options, task/ISR/cache-disabled contexts, callback restrictions and blocking/ownership boundaries; no assumed private ISR or teardown strategy. | A99-064 (R004), A99-091 (R005) | SAF-008, OPEN-006/009; OPEN-008/009 |
| M042 | Reconnect ownership and retained resources | Distinguish provider reconnect, owner replacement and disabled state; account for memory, work, cancellation and retirement after repeated failures. Static/mock evidence is not proof of a real leak. | A99-095 (R005), A99-100 (R005) | OPEN-008/009; OPEN-009 |

### W09 — Diagnostic capture and evidence identity

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M043 | Bounded, passive diagnostics and loss accounting | Distinguish overwritten, missing, unavailable and lost records; exercise bounded overflow/allocation failure and avoid blocking safety-critical work. | A99-018 (R001) | original P1 |
| M044 | Boot identity and time discontinuity | Do not aggregate across resets without identity; exercise rollover, time reversal, missing boot and duplicate observations; separate demand from physical energy. | A99-019 (R001), A99-030 (R002) | original P1; OPEN-001/006 |
| M045 | Running identity and displayed identity | Verify firmware, UI/API and running-image identities independently; handle mismatches and absent fields. | A99-024 (R001) | original P1 |
| M046 | Observation overhead and deadline evidence | Compare instrumented and uninstrumented profiles, capture overhead and gaps separately from actual deadline misses. | A99-076 (R004) | OPEN-006/009 |

### W10 — Matched resource and performance evidence

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M047 | Feature-equivalent resource comparison under adverse workload | Match configuration, build, workload, boot identity and measurement tier; include concurrent communication and safety activity. Compare distributions and worst observed gaps without sacrificing safety or inventing improvement targets. | A99-023 (R001), A99-040 (R002), A99-081 (R004) | original P1; OPEN-006/009; SAF-008/011, OPEN-006/009 |
| M048 | Static sections, heap and stacks are distinct | Measure capability-specific total/minimum/largest free heap, allocation outcomes and actual per-task free stack in startup/reconnect/error/combined workloads, not only configured sizes. | A99-074 (R004), A99-075 (R004) | OPEN-009; OPEN-006/009 |
| M049 | Output size is not peak serialization allocation | Measure bounded output, peak allocation and error cleanup independently; a post-serialization length check is not an allocation bound. | A99-077 (R004) | OPEN-008/009 |
| M050 | Logical requests are not physical erase counts | Measure actual bytes, erase/GC distribution, wear amplification and part endurance before predicting lifetime; no checkpoint interval or safety delay adopted. | A99-121 (R006) | OPEN-005/009 |

### W11 — Configured build, dependency and ABI provenance

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M051 | Declarations, resolved graph and linked provider | Pin SDK/compiler, manifest, lock, effective flags, graph, actual link/map, archive/member identity and SBOM. Generated libc config or default lookup does not prove final linked provider. | A99-021 (R001), A99-078 (R004), A99-079 (R004) | original P1; OPEN-009 |
| M052 | C ABI under actual configured C++23 | Verify public headers, C/C++ linkage and configured target symbols/layout; host assumptions do not qualify target ABI. | A99-039 (R002) | OPEN-009 |
| M053 | Text inventory is not configured reachability | Distinguish text matches, direct and indirect edges, actual link graph and runtime execution; no removal decision from a negative bounded search. | A99-061 (R003) | OPEN-006/009 |
| M054 | Historical tests do not qualify a new dependency | Require exact current package, configured graph and matched execution scope; host mocks do not prove selected target behavior. | A99-101 (R005) | OPEN-009/010 |

### W12 — Evidence admission, independence and acceptance

| Cluster | Consolidated finding | Independent verification objective | Historical identifiers | Original relationship labels |
|---|---|---|---|---|
| M055 | Complete artifact set is not independent execution proof | Check hashes, provenance, content completeness and actual execution witness. Interrupt publication before/after completion; reject partial, mismatched or self-consistent but unverified captures. | A99-020 (R001), A99-031 (R002), A99-080 (R004) | original P1; OPEN-009, evidence quality; OPEN-009/010 |
| M056 | Test-tier and outcome accounting | Separate host, sanitizer, target compile/link, runtime and physical stages; planned, executed, PASS, FAIL, BLOCKED, NOT_RUN, SKIPPED and UNKNOWN. Roadmaps and historic approval are not results; preserve failures and missing prerequisites. | A99-022 (R001), A99-028 (R001), A99-032 (R002), A99-041 (R002) | original P1; OPEN-009; OPEN-010, all gates |
| M057 | Independent research admission is not deployment acceptance | Require independently sourced traceability, authorized reviewer and scope; keep physical gates and implementation exclusion intact. | A99-025 (R001) | original P1 |
| M058 | Numeric equality is not representation equivalence | Independently distinguish value equivalence, exact serialized representation and field domain semantics; no inherited oracle or corpus. | A99-059 (R003) | OPEN-008/009 |

Cross-package relationships: W01/W02/W03/W05 govern separate physical, sensor, control and recovery evidence; W04 persistence must not establish W03 authority; W06 observations do not confer W07 authority; W08 lifetime affects W09/W10 observation cost; W11 and W12 determine whether any evidence is comparable or independently admissible. The original R007 packet assignments and R008 42-link crosswalk are preserved. The 25 AC domains belong to [Agent 02 R014](../agent02/acceptance-matrix-01.md), not a parallel Agent 99 specification.

## 4. Independent evidence and public contracts

These are references already reviewed in the historical rounds, not a new upstream fetch on consolidation. Public primary observations are attributed to their originating agent, not counted as Agent 99 reverse-engineering executions.

### 4.1 Thermal, metrology, boot and storage

- [Thermal control across versions](../thermal-control-cross-version.md), [thermal state persistence](../thermal-state-persistence.md), [startup watchdog](../startup-watchdog.md), [brownout shutdown](../brownout-shutdown.md): selected request flow, readiness timebases, initialization and reset/shutdown behavior are static evidence only; no physical load mapping, all-path dominance, measured latency or independent cutoff proof.
- [Sensor status/freshness](../sensor-status-freshness.md) THM-SENS-001–004 and [stage 07 thermal timing](../stage-07-thermal-timing.md): selected logical routing, loop progress and generic divider arithmetic do not prove successful fresh per-channel samples, actual sensor roles or component values.
- [Reset/recovery](../reset-recovery.md), [NVS restore/error](../nvs-restore-error.md), [OTA integrity](../ota-integrity-cross-version.md), [OTA recovery validation](../ota-recovery-validation.md): static reset classification, metadata checks and rollback invocation do not prove durability, boot-chain eligibility, trust, actual recovery or physical safety.
- Public ESP-IDF 6.1.1 ESP32-C3 [ADC oneshot](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_oneshot.html) and [ADC calibration](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_calibration.html): allocation/configuration can fail, timeout invalidates result, context restrictions apply, shared ADC hardware and chip reference variation do not establish application coherence or full-system calibration.
- Public [NVS](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/storage/nvs_flash.html) and [OTA](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/ota.html) contracts: commit/close distinction; earlier internal writes possible; available entries not particular allocation guarantee; unstable-power/initialization concerns; boot selection, confirmation, anti-rollback and previous-image eligibility separate. [Filesystem considerations](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/file-system-considerations.html) was a search excerpt, not part-specific endurance evidence. No partition, eFuse, safety threshold or checkpoint period selected.

### 4.2 Network, ownership and diagnostic scope

- [AUTO source freshness](../auto-source-freshness.md) and [MQTT event projection](../mqtt-event-projection.md): session/subscription/assembly and field-specific age are distinct. No physical shutdown or provider interoperability proof.
- [Klipper stage 04](../agent01/klipper-04.md), [Prusa stage 08](../agent01/prusa-08.md), [Agent 01 blocker triage](../agent01/blocker-triage-01.md): upstream and release evidence does not certify installed-device behavior. Prusa stage 02 remains absent after blocked write; do not reconstruct blocked material or bypass controls.
- [Wi-Fi 6.1.1 API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/network/esp_wifi.html): scan-result ownership and cleanup separate from notification. [ESP-MQTT guide](https://docs.espressif.com/projects/esp-mqtt/en/latest/esp32/) and [WebSocket guide](https://docs.espressif.com/projects/esp-protocols/esp_websocket_client/docs/latest/index.html) were current-reference docs, not exact pinned versions in R005. Fragment metadata, queue admission, terminal notifications, destruction/context constraints and actual completion differ. See Agent 02 R017/R018 for exact MQTT 1.2.0 research, not a product dependency decision.
- [Wi-Fi/outbox](../wifi-outbox-resource.md), [MQTT memory lifecycle](../mqtt-memory-lifecycle.md), [lwIP mailbox](../lwip-mailbox-resource.md), [netconn/pbuf](../netconn-pbuf-resource.md), [TCP/pbuf allocation](../tcp-pbuf-allocation.md): historical resource arguments and static lifetime evidence are not live allocations. Stage 36 corrected the earlier six-slot mailbox attribution to per-connection receive mailbox, not listening accept queue or global mailbox. Stage 37 resolved selected 04.x initial TCP fields, not negotiated runtime capacity or all legacy versions. Reference decrement need not reclaim a chain; counted nodes are not bytes. Negative bounded scans are not absence proof. Selected historical values are not target defaults.
- [TLS record allocation](../tls-record-allocation.md) stage 38: six selected input/output allocation pairs each 16717 + 4429 = 21146 B; 6/6 independent arithmetic reconciliations. Selected 04.x handshake objects 220 + 152 + 592 = 964 B; five-request sum 22110 B; example overhead 333 B. These are static selected requests, not guaranteed concurrency or total TLS heap; certificates, crypto, transport and allocator overhead omitted. Normal zeroize/free evidence does not prove every error path clears everything.
- [Crypto allocator](../crypto-allocator-resource.md) stage 39 and [Agent 02 R025](../agent02/crypto-r025.md): initial file-backed allocator binding and memory capability narrow earlier gap; actual runtime dispatch/rebinding, allocation success, negotiated cipher, DMA contention, timing and utilization remain unknown. Literal address construction counts are not operation counts. Preserve peer authentication, cryptographic security and thermal timing.

### 4.3 Build, resource and measurement contracts

- [RAM usage](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/ram-usage.html), [IDF size](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/tools/idf-size.html): static map categories, overlapping regions, reserved/padded memory and uninitialized data are distinct. Do not interpret static sums as live heap or final image bytes.
- [Heap debugging](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/heap_debug.html): capability scope, largest free block, minimum free memory and region registration differ. Trace overflow is incomplete evidence; concurrent dumps may duplicate; allocations retained within a window do not establish permanent leaks. Hooks may run in interrupt context.
- [FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/freertos_idf.html): task creation/storage, stack byte units, deletion and reclamation, status-array capacity, runtime counters and formatted diagnostics require exact context. Zero records with insufficient capacity is not zero tasks. Idle time is only a conditional slack surrogate; verify actual configured clock and units.
- [Speed optimization](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/performance/speed.html) and [ESP Timer](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/esp_timer.html) reviewed as stable-series excerpts: timer overhead/cache effects and delayed task-dispatched callbacks matter; resolution is not a deadline guarantee.
- [GNU ld options](https://sourceware.org/binutils/docs-2.44/ld/Options.html), [GCC developer options](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Developer-Options.html), [GCC specs](https://gcc.gnu.org/onlinedocs/gccint/Spec-Files.html), [GCC link options](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html): archive extraction, named lookup, driver-expanded library selection, partial link, placement and section GC are distinct. Earlier excerpts support the experiments, not a target qualification.
- [Task resource inventory](../task-resource-inventory.md) and [Agent 02 R015](../agent02/resource-r015.md): 1.0.4 to 04.x mapped flash decreased while file-backed internal RAM increased, and known-site stack sum increased; no equivalent workload, dynamic allocation or live resource conclusion. Do not sum wrapper sites twice or count all requests as concurrent allocations.

## 5. Actual CI and corrected findings

The table records existing CI, not CI launched by this consolidation. Target experiments below are attributed to Agent 02; selected logs/receipts were independently checked by Agent 99 in R008–R015. Negative results are retained rather than erased by later success.

| Evidence | Observed outcome | Qualification boundary |
|---|---|---|
| [SDK component run 51478734960](https://github.com/decopa-eng/THERMION/actions/runs/51478734960) | SUCCESS, R012 isolated component compile | No application link/runtime. |
| [MQTT run 51483108018](https://github.com/decopa-eng/THERMION/actions/runs/51483108018) | SUCCESS, MQTT 1.2.0; 1011 build actions; selected archive TEXT 19516 B, probe TEXT 6 B | R018 receipt reviewed by Agent 99; msg/outbox/transitive archives excluded, no actual product link. |
| [Libc run 51485127033](https://github.com/decopa-eng/THERMION/actions/runs/51485127033), job 159106974466 | FAIL; 626-line log. Both labelled profiles used same default libc.a, same hash, partial TEXT 813 B; both functions defined, __getreent unresolved. | Method failure, not Picolibc incompatibility. Final distinct-hash guard correctly failed. |
| [Libc run 51485615813](https://github.com/decopa-eng/THERMION/actions/runs/51485615813), job 159108603277 | FAIL; 364-line log. GCC driver applied default picolibc.ld; backward location counter at line 292. | Picolibc probe compiled; partial link failed, Newlib phase not reached. |
| [Libc run 51486524137](https://github.com/decopa-eng/THERMION/actions/runs/51486524137), job 159111622250 | SUCCESS; 703-line log. Explicit distinct multilib archive extraction via raw ld -r. | Real ET_REL RISC-V, no entry/program headers, no final SDK provider selection or runtime. |
| [Official components run 51488389919](https://github.com/decopa-eng/THERMION/actions/runs/51488389919), job 159117785055 | SUCCESS; 1445-line log, terminal R024_COMPONENT_ONLY_PASS, 1022 build actions. | cJSON/WebSocket/mDNS isolated archive compile, not product admission/full link. |

### 5.1 Corrected libc comparison

The initial two failures have different causes. The first used literal -print-file-name=libc.a and bypassed specs-selected search by explicitly invoking raw ld with the same archive. The second used the GCC driver and triggered default executable-script injection. The successful third method explicitly resolved distinct multilib archives, avoiding the executable placement script. It does not establish final SDK default provider resolution. The initial failure is not evidence of an SDK defect.

| Result | Picolibc | Newlib |
|---|---|---|
| SHA256 reported by CI | 586c29ebc3968fabe65aec8253db372b016edf3bf79986e8a87ceed61633d07c | 233ba870ed9e95f1f665541be24e4492ace40d41c0f263eaf91adb996d574442 |
| Path suffix | picolibc/riscv32-esp-elf/lib/rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a | riscv32-esp-elf/lib/rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a |
| Archive members | strlen.c.o; libc_tinystdio_strtoul.c.o; libc_errno_errno.c.o | libc_a-strtoul.o; libc_a-ctype_.o; libc_a-strlen.o |
| Probe TEXT/DATA/BSS (B) | 100/0/0 | 100/0/0 |
| Partial TEXT/DATA/BSS (B) | 378/0/4 | 813/0/0 |
| Partial category sum (B) | 382 | 813 |
| Definitions | strlen, strtoul | strlen, strtoul |
| Remaining undefined listing | none printed | __getreent |

TEXT difference -435 B (53.505535% relative to Newlib), BSS +4 B, category sum -431 B (53.013530%). This is a two-function partial-object experiment, not actual flash, memory residency or CPU savings. Different errno/reentrancy dependencies prevent treating it as a fully closed functional comparison. Archive hashes were observed in logs, not independently recomputed from archive bytes. See [Agent 02 R022](../agent02/libc-r022.md) and [R011](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R011-libc-provider-evidence.md), [R012](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R012-linker-script-isolation.md), [R013](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R013-riscv-symbol-evidence.md). Owner-selected Picolibc remains unchanged.

Verification correction: a regex accepting either of two definitions is not proof both exist. Check each required symbol, type/binding appropriate to its documented contract, actual archive/member provider, unresolved dependencies, ELF machine/type and stage-specific map. Legitimate weak or platform overrides require explicit review. Do not relax distinct-provider guards or infer complete application linkage from ET_REL.

### 5.2 Official managed components

SDK 6.1.1 pin 051e4c4eb20346e043cdd47bc388fde75ff8af63; effective C++23 probe and generated Picolibc config observed. The JSON/MQTT move to managed components and package lock/source/provider distinction are documented in [Agent 02 R023](../agent02/dependencies-r023.md). Candidate necessity, licensing, independent acceptance, complete final link and actual resource use remain open.

| Candidate | Resolved version | Objects printed | TEXT B | DATA B | BSS B | Registry lock hash (observed metadata) |
|---|---|---:|---:|---:|---:|---|
| cJSON | 1.7.19~2 | 2 | 14171 | 12 | 23 | e788323270d90738662d66fffa910bfe1fba019bba087f01557e70c40485b469 |
| ESP WebSocket Client | 1.9.0 | 1 | 12472 | 0 | 0 | 5a1afd42ebf82269a50245fcc163c69e1b71b3c9d920836d8ddcc47cbadac398 |
| mDNS | 1.16.0 | 14 | 88869 | 48 | 4150 | b45092fd24df8389889e42e2c23aa9490bd4edf763cf912f3db8a4047733da4d |

R015 parsed 17 object rows; 3/3 sums and 3 reported registry hashes matched [R026 receipt](../agent02/components-r026-evidence.json). Registry metadata is not independent archive-byte hash verification. Declaration probe TEXT 6 B, ELF32 ET_REL RISC-V, no runtime calls. Archive object categories are not final inclusion, avoidable cost or all-transitive cost. Do not assume selected versions are latest or admitted.

## 6. Independent experiment evidence

These are the original historical Agent 99 receipts consolidated by experiment, not rerun in this editorial pass. Original fixture inputs are synthetic, not private or production parameters. Keep coverage units separate; do not add build actions, truth-table cases, fixture assertions, source checks or other agents' tests into a fictitious firmware-test total.

### 6.1 Ideal divider sensitivity — R004/R005

The ideal-divider model assumes lower resistance R and upper reference R0, normalized voltage x between zero and one. R/R0 = x/(1-x); derivative of ln(R/R0) = 1/[x(1-x)]. Central difference h=0.000001 and relative tolerance 0.0000001, at x=0.10,0.25,0.50,0.75,0.90,0.99. R004 reported Python 6/6 but its execution receipt was missing; R005 independently rechecked all six in connector JavaScript, 6/6 with maximum relative difference 3.3287e-9. This supersedes any assumption of independently verified Python execution; it is not actual sensor calibration.

### 6.2 Abstract asynchronous retirement — R005

This is a finite logic sanity check of a deliberately conservative research-evidence classification, NOT a network client, teardown algorithm, real concurrency simulation or independently admitted production policy. No SDK or private test executed.

Enumerated Cartesian product of:
- new work admission open/closed (2)
- terminal witness confirmed/failed/unknown (3)
- owned resource count 0/1/2 (3)
- outstanding work count 0/1/2 (3)

Research verdict complete iff all four independent evidence predicates are true: admission closed, terminal witness confirmed, owned count zero, outstanding count zero. Cross-check conjunction versus number of satisfied predicates equals four. Actual connector JavaScript execution: 54 combinations; 1 complete; 53 incomplete; 0 mismatches; 17 combinations have confirmed terminal witness but are still incomplete. The comparison validates only the truth table for the stated abstract rule; it is not evidence that the rule is sufficient for a real system. Counts and categorical labels are test-only and not private provider representations. Reproduce with four nested loops over the listed finite sets.

### 6.3 Persistence coherence and logical write workload — R006

Actual connector JavaScript execution, 2026-12-24. No private code, SDK or actual flash operated.

### A. Two related observations

Enumerated two abstract read-back fields A/B, each old/new/unknown (3 x 3 = 9 combinations). Classification: old/old = coherent-old; new/new = coherent-new; old/new and new/old = mixed; any unknown = unknown. Observed counts: 1 coherent-old, 1 coherent-new, 2 mixed, 5 unknown. All nine combinations accounted for; 4 aggregate assertions passed (total, coherent, mixed, unknown counts). This is classification only: no probabilities, no claim that every combination is reachable on NVS, no actual recovery procedure or storage implementation tested.

### B. Write workload sensitivity

Independent illustrative assumption: exactly one logical checkpoint request at each fixed interval, continuously for a 365-day year. No batching, changed-value suppression, failure, retry, wear amplification or concurrent traffic included. Computed day/year counts in JavaScript; the four annual counts verified against interval x count = 365 x 86400 seconds (one aggregate assertion).

| Illustrative interval (seconds) | Logical requests/day | Logical requests/365 days | Relative to hourly |
|---:|---:|---:|---:|
| 10 | 8640 | 3153600 | 360x |
| 60 | 1440 | 525600 | 60x |
| 300 | 288 | 105120 | 12x |
| 3600 | 24 | 8760 | 1x |

No checkpoint period proposed. These are logical requests, not physical sector erases or endurance estimates. Safety-critical state cannot be delayed solely to optimize wear. For actual lifetime evidence require exact flash part/revision and rated endurance under relevant conditions, partition occupancy, physical erase distribution, write amplification, update workload, power-failure behavior and retention margin. No measured Flash lifetime claimed.

### 6.4 Diagnostic trace — R007

Actual connector JavaScript execution. Arbitrary abstract observation values, not temperatures or private protocol data. Input in arrival order (boot, relative time, observation):

| Row | Boot | Time | Value/status |
|---:|---|---:|---|
| 1 | A | 1 | 12 |
| 2 | A | 2 | 15 |
| 3 | A | 3 | read error |
| 4 | A | 4 | absent |
| 5 | B | 1 | 4 |
| 6 | B | 2 | 6 |
| 7 | B | 1 | 99 |
| 8 | unknown | 8 | 50 |

For this illustrative evidence policy, classify read error, missing boot, absent value, or regression relative to last accepted time in that boot separately; otherwise update count and maximum for that boot. This is a simple test-only aggregation rule, not a production logger, a complete timing policy or a replay/security mechanism.

Result: 4 accepted observations, 1 read error, 1 absent, 1 time regression, 1 unknown boot. Boot A count 2 and maximum 15; B count 2 and maximum 6. Ten assertions executed and passed: all input rows accounted for, five outcome counts, two maxima and two segment counts. No real log, device, network, credential or firmware exercised. W09 scenario only; no requirement admission or timing certification.

### 6.5 Comparison evidence classifier — R008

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

### 6.6 Host archive extraction and section GC — R010

Ajan 99 executed a new, independent, benign three-translation-unit fixture in local Linux x86_64; GCC Debian 14.2.0-19 / GNU ld 2.44. It is not an ESP32 or libc comparison, not C++23 qualification, and not a deployable product. Purpose: demonstrate how archive extraction, partial linking and final section GC differ. No private source or test case used.

Exact original fixture and shell commands, reproducible in a fresh local directory (requires cc, ar, ld, size, readelf and nm):

```sh
set -eu
d=$(mktemp -d)
cd "$d"
cat > main.c <<'EOF'
extern int chosen(int);
int main(void) { return chosen(3) != 7; }
EOF
cat > pair.c <<'EOF'
int chosen(int x) { return x + 4; }
static volatile unsigned char reserve[4096];
int unused_peer(void) { return reserve[0]; }
EOF
cat > separate.c <<'EOF'
int unselected(void) { return 17; }
EOF
cc -Os -ffunction-sections -fdata-sections -c main.c pair.c separate.c
ar rcs libexample.a pair.o separate.o
ld -r -Map=partial.map -o partial.o main.o libexample.a
cc -Wl,-Map=full.map -o full main.o libexample.a
cc -Wl,--gc-sections,-Map=gc.map -o gc main.o libexample.a
cc -Wl,--gc-sections,-Map=from_partial.map -o from_partial partial.o
size pair.o separate.o partial.o full gc from_partial
for f in partial.o full gc from_partial; do
  readelf -h "$f" | grep 'Type:'
  nm "$f" | grep -E ' (chosen|unused_peer|unselected|reserve)$' || true
done
for f in full gc from_partial; do
  ./"$f"
  echo "$f exit=0"
done
```

Actual size output (GNU size default categories, bytes):

| Artifact | TEXT | DATA | BSS | Sum |
|---|---:|---:|---:|---:|
| pair.o | 76 | 0 | 4096 | 4172 |
| separate.o | 54 | 0 | 0 | 54 |
| partial.o | 146 | 0 | 4096 | 4242 |
| full | 1297 | 528 | 4128 | 5953 |
| gc | 1257 | 520 | 8 | 1785 |
| from_partial | 1257 | 520 | 8 | 1785 |

Actual ELF/symbol observations:

| Artifact | ELF type | chosen | unused_peer | reserve | unselected |
|---|---|---|---|---|---|
| partial.o | REL | present | present | present | absent |
| full | DYN (host PIE) | present | present | present | absent |
| gc | DYN (host PIE) | present | absent | absent | absent |
| from_partial | DYN (host PIE) | present | absent | absent | absent |

All four link commands succeeded. All three benign host executables returned exit 0. No execution of the ET_REL artifact. No assertion of equivalent full executable bytes, only matching selected size categories and symbol observations for the two GC links.

The separately archived unselected function was not extracted. The unreferenced peer function and its 4096-byte synthetic static reservation remained in the selected object at partial link and ordinary final link. Explicit final section GC removed both. On this host fixture ordinary vs GC final size categories changed by TEXT -40 B, DATA -8 B, BSS -4120 B; the BSS difference includes alignment/other section effects and is not exactly the 4096-byte reservation. This is an intentionally constructed demonstration, not a general library savings estimate, actual allocated physical RAM or timing result. The 4096 value is arbitrary test-only data, not a product memory budget.

### 6.7 Host driver-spec provider distinction — R011

Public GCC documentation search excerpts checked 2026-12-24: [GCC 15.2 Developer Options](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Developer-Options.html) distinguishes a named-file lookup from actual linking; [GCC spec files](https://gcc.gnu.org/onlinedocs/gccint/Spec-Files.html) describes the library command-line spec. A lookup for a particular literal name is not a trace of every library actually selected by an expanded driver link. Raw ld with an explicitly chosen archive also does not expand the compiler driver's library spec. Exact ESP-IDF spec contents and actual alternate archive name/path were NOT established by this experiment. Do not guess them.

Actual original Linux x86_64 host fixture executed here: GCC Debian 14.2.0-19, GNU ld 2.44. No private code. Two benign synthetic archives contain distinct implementations returning 11 and 22. Two custom GCC specs select different synthetic libraries while lookup of the same literal libc.a name remains equal. This is a narrow demonstration of the measurement error, not an emulation of the actual Espressif spec or proof that the target correction works.

Reproduction in a fresh directory:

```sh
set -eu
D=$(mktemp -d)
cd "$D"
cat > main.c <<'EOF'
extern int provider(void);
int main(void) { return provider(); }
EOF
printf 'int provider(void) { return 11; }\n' > a.c
printf 'int provider(void) { return 22; }\n' > b.c
cc -c main.c a.c b.c
ar rcs libchoice_a.a a.o
ar rcs libchoice_b.a b.o
printf '*lib:\n-lchoice_a -lc\n' > a.specs
printf '*lib:\n-lchoice_b -lc\n' > b.specs
for p in a b; do
  cc -specs="$p.specs" -L. -print-file-name=libc.a
  cc -specs="$p.specs" -L. main.o -Wl,-Map="$p.map" -o "$p.exe"
  grep -E '^\./libchoice_[ab]\.a\(' "$p.map" | head -1
  rc=0; ./"$p.exe" || rc=$?
  printf 'exit=%s\n' "$rc"
  test "$rc" = "$(if [ "$p" = a ]; then echo 11; else echo 22; fi)"
done
sha256sum libchoice_a.a libchoice_b.a
```

Actual result:

| Profile | Named libc lookup | Actual map member | Observed exit | Expected |
|---|---|---|---:|---:|
| a | same host libc.a | libchoice_a.a(a.o) | 11 | 11 |
| b | same host libc.a | libchoice_b.a(b.o) | 22 | 22 |

Two actual host links succeeded and both explicit expected-exit assertions passed (the nonzero exit values are intentional fixture values, not failed links). Both named lookups returned /usr/lib/gcc/x86_64-linux-gnu/14/../../../x86_64-linux-gnu/libc.a. Observed archive SHA256 a=2cb68b9cb479e7a7b73f65546d8bf11f7fd31749bfe5bd392faef04b672a308e and b=ef2cba4bacb80b49dd5a5a91e0764c81de785a0978b73861c4b28ce60144be42. These are local fixture identities only; not universal reproducibility guarantees.

### 6.8 Host injected-script failure and isolation — R012

Local x86_64 Linux, GCC Debian 14.2.0-19 / GNU ld 2.44. Original synthetic C fixture; no private source, SDK code, target binary, hardware or real libc implementation involved. Two distinct toy libraries with the same basename, selected via separate spec search paths. An intentionally contradictory default script provides a controlled failure. A separate explicit research script provides a neutral relocatable link for this fixture only.

Initial fixture attempt placed backwards location-counter assignments outside an output section; the first link unexpectedly returned zero and the assertion stopped the run. This negative result is retained; it did not reproduce the desired failure. The corrected fixture puts both assignments inside the same output section. Exact commands of successful reproduction:

```sh
set -eu
D=$(mktemp -d)
cd "$D"
printf 'extern int marker(void); int probe(void){return marker();}\n' > probe.c
printf 'int marker(void){return 17;}\n' > a.c
printf 'int marker(void){return 29;}\n' > b.c
mkdir a b
cc -ffunction-sections -fdata-sections -c probe.c a.c b.c
ar rcs a/libchoice.a a.o
ar rcs b/libchoice.a b.o
printf 'SECTIONS { .text : { *(.text*) . = 0x100; . = 0x80; } }\n' > bad.ld
printf '*link:\n-L%s/a %%{!T:-T%s/bad.ld}\n' "$D" "$D" > a.specs
printf '*link:\n-L%s/b %%{!T:-T%s/bad.ld}\n' "$D" "$D" > b.specs
printf 'SECTIONS { .text : { *(.text*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }\n' > rel.ld
for p in a b; do
  cc -specs="$p.specs" -### -r -nostdlib probe.o -lchoice -o "$p.bad.o" 2>&1 | grep collect2
  rc=0
  cc -specs="$p.specs" -r -nostdlib probe.o -lchoice -o "$p.bad.o" > "$p.err" 2>&1 || rc=$?
  echo "default_rc=$rc"
  cat "$p.err"
  test "$rc" -ne 0
  cc -specs="$p.specs" -T rel.ld -r -nostdlib probe.o -lchoice -Wl,-Map,"$p.map" -o "$p.rel.o"
  readelf -h "$p.rel.o" | grep 'Type:'
  grep -F "libchoice.a(" "$p.map" | head -1
  nm "$p.rel.o" | grep ' T marker$'
  test -z "$(nm -u "$p.rel.o")"
done
sha256sum a/libchoice.a b/libchoice.a
```

| Profile | Default injected script | Explicit fixture script | Map provider | Undefined symbols |
|---|---|---|---|---|
| a | exit 1, backward location counter 0x100 -> 0x80 | success, ET_REL | a/libchoice.a(a.o) | none |
| b | exit 1, backward location counter 0x100 -> 0x80 | success, ET_REL | b/libchoice.a(b.o) | none |

Both corrected fixture default-link negative cases and both explicit-script positive cases behaved as expected; 4/4 expected outcomes. Both selected archive hashes differ: a 9a57c389444c831abddb67ca7f7e1de8a6b818b6ebb5b057258a313e999bf0c8; b 847b434ef9c547d4832692300bce12184d443ea6f5780f9c39e94ebea3c01b7f. Both outputs define marker. No executable or runtime test performed. These are local archive identities, not universally reproducible binary hashes.

Public references checked via search excerpts 2026-12-24: [GCC link options](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html), [GNU ld options](https://sourceware.org/binutils/docs/ld/Options.html). These explain explicit script selection and library search; the actual fixture above is the evidence for the observed spec interaction.

### 6.9 RISC-V symbol-oracle sensitivity — R013

Executed in local x86_64 Linux with Clang 17.0.0, LLVM lld and llvm-ar, GNU readelf/size (GNU Binutils 2.44). This is a fresh independent freestanding RISC-V fixture, not the Espressif compiler, IDF, actual libc, product code or a runtime test. Four C translation units with arbitrary arithmetic, compiled to RV32IMC/ILP32, followed by four actual ld.lld -r links. All outputs inspected using readelf and map text; no target execution, no entry point, no physical interaction.

Motivation: R010 identified that an alternation grep in the Ajan 02 workflow accepts either of two symbols. R022's actual log contains both, so the real successful experiment is not invalidated by this review. Test the weakness independently instead of merely assuming it.

Exact fixture and commands (fresh directory):

```sh
set -eu
D=$(mktemp -d); cd "$D"
cat > probe.c <<'EOF'
extern int sample_a(int), sample_b(int);
int probe(int n) { return sample_a(n) + sample_b(n); }
EOF
printf 'int sample_a(int n) { return n+1; }\n' > a.c
printf 'int sample_b(int n) { return n+2; }\n' > b.c
printf '__attribute__((weak)) int sample_b(int n) { return n+3; }\n' > weak.c
for f in probe a b weak; do
  clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -ffreestanding -Os -ffunction-sections -c "$f.c" -o "$f.o"
done
llvm-ar rcs libcomplete.a a.o b.o
llvm-ar rcs libmissing.a a.o
llvm-ar rcs libweak.a a.o weak.o
llvm-ar rcs libother.a b.o
for p in complete missing weak split; do
  if [ "$p" = split ]; then set -- libmissing.a libother.a; else set -- "lib$p.a"; fi
  ld.lld -r -Map="$p.map" -o "$p.rel.o" probe.o "$@"
  readelf -h "$p.rel.o" | grep -E 'Class:|Type:|Machine:|Flags:'
  readelf -Ws "$p.rel.o" | grep -E ' sample_[ab]$'
  grep -E 'lib.*\.a\(' "$p.map" | head -12
  size "$p.rel.o"
done
python - <<'PY'
import re, subprocess, pathlib
expected={'complete':True,'missing':False,'weak':False,'split':False}
for p,want in expected.items():
    sym=subprocess.check_output(['readelf','-Ws',p+'.rel.o'],text=True)
    rows={r.split()[-1]:r.split() for r in sym.splitlines() if r.endswith((' sample_a',' sample_b'))}
    naive=any(r[4] in ('GLOBAL','WEAK') and r[6]!='UND' for r in rows.values())
    both=all(n in rows and rows[n][4]=='GLOBAL' and rows[n][6]!='UND' for n in ('sample_a','sample_b'))
    m=pathlib.Path(p+'.map').read_text()
    libs=set(re.findall(r'(lib\w+\.a)\(',m))
    strict=both and libs=={'lib'+p+'.a'}
    print(p,'naive=',naive,'both_global=',both,'providers=',sorted(libs),'strict=',strict,'expected=',want)
    assert strict==want
PY
```

Actual result (all four outputs ELF32 REL RISC-V, RVC soft-float):

| Profile | sample_a | sample_b | Map archive(s) | TEXT/DATA/BSS (B) | Loose any-defined check | Fixture strict oracle |
|---|---|---|---|---|---|---|
| complete | GLOBAL defined | GLOBAL defined | libcomplete.a | 50/0/0 | true | true |
| missing | GLOBAL defined | UND | libmissing.a | 46/0/0 | true | false |
| weak | GLOBAL defined | WEAK defined | libweak.a | 50/0/0 | true | false |
| split | GLOBAL defined | GLOBAL defined | libmissing.a; libother.a | 50/0/0 | true | false |

4/4 C compilations succeeded; 4/4 relocatable links succeeded, including intentionally incomplete output. 4/4 explicit fixture assertions passed. Loose predicate accepted all four, including three deliberately inadmissible fixtures under this particular test oracle. This is not a universal requirement that weak symbols or multi-archive linkage are invalid: both are legitimate with an explicitly reviewed provider contract. The oracle assumes two strong functions in one expected synthetic archive solely for this experiment. The simple map parser is not a production parser and is tested only against these four controlled outputs. No SDK C++23, libc behavior, execution or memory benchmark claimed.

### 6.10 RISC-V dependency closure and staged provenance — R014

Executed locally on x86_64 Linux with Clang 17.0.0, LLD 17.0.0, llvm-ar and GNU readelf/size. Freestanding RV32IMC ILP32 synthetic C, no Espressif SDK or real libc, no product code, no target executable or execution. Four translation units and four actual ET_REL links. This tests the distinction between a named symbol, its actual provider, transitive unresolved dependencies and staged provenance. No private source or fixture used.

Exact commands (reproduce in fresh directory):

```sh
set -eu
D=$(mktemp -d); cd "$D"
printf 'extern int sample(int); int probe(int x){return sample(x);}\n' > probe.c
printf '__attribute__((weak)) int sample(int x){return x+1;}\n' > fallback.c
printf 'extern int dependency(int); int sample(int x){return dependency(x)+2;}\n' > provider.c
printf 'int dependency(int x){return x*3;}\n' > dependency.c
for f in probe fallback provider dependency; do
  clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -ffreestanding -Os -ffunction-sections -c "$f.c" -o "$f.o"
done
llvm-ar rcs libprovider.a provider.o
llvm-ar rcs libdependency.a dependency.o
ld.lld -r -Map=fallback.map -o fallback.rel.o probe.o fallback.o libprovider.a libdependency.a
ld.lld -r -Map=partial.map -o partial.rel.o probe.o libprovider.a
ld.lld -r -Map=closed.map -o closed.rel.o partial.rel.o libdependency.a
ld.lld -r -Map=forced.map -o forced.rel.o probe.o fallback.o --whole-archive libprovider.a --no-whole-archive libdependency.a
for p in fallback partial closed forced; do
  readelf -h "$p.rel.o" | grep -E 'Class:|Type:|Machine:|Entry point address|Number of program headers'
  readelf -Ws "$p.rel.o" | grep -E ' (sample|dependency)$'
  grep -E 'lib(provider|dependency)\.a\(' "$p.map" | head -12 || :
  size "$p.rel.o"
done
python - <<'PY'
import subprocess,pathlib
expected={'fallback':('WEAK',None,False,False),'partial':('GLOBAL','UND',True,False),'closed':('GLOBAL','defined',False,True),'forced':('GLOBAL','defined',True,True)}
for p,e in expected.items():
 s=subprocess.check_output(['readelf','-Ws',p+'.rel.o'],text=True)
 rows={r.split()[-1]:r.split() for r in s.splitlines() if r.endswith((' sample',' dependency'))}
 m=pathlib.Path(p+'.map').read_text()
 a=(rows['sample'][4],None if 'dependency' not in rows else ('UND' if rows['dependency'][6]=='UND' else 'defined'),'libprovider.a(' in m,'libdependency.a(' in m)
 print(p,a,'PASS' if a==e else 'FAIL')
 assert a==e
PY
```

| Profile | sample binding | dependency | provider archive in current map | dependency archive in current map | TEXT B | Oracle |
|---|---|---|---|---|---:|---|
| fallback | WEAK | absent | no | no | 12 | PASS |
| partial | GLOBAL | UND | yes | no | 28 | PASS |
| closed | GLOBAL | defined | no (prior stage) | yes | 36 | PASS |
| forced | GLOBAL | defined | yes | yes | 40 | PASS |

Actual: four compiles and four links successful, 4/4 explicit tuple assertions passed. All four ELF32 REL RISC-V, entry 0, program headers 0; DATA/BSS 0 in these tiny examples. No actual function execution. Weak definition in the direct object prevented normal archive extraction in the fallback case. A strong definition alone did not imply dependency closure. The second-stage map does not re-list the earlier archive, despite its code being present via the partial input. Preserve maps and identities from every stage; the final map alone may not reconstruct provenance. Whole-archive forced extraction in this fixture and produced a larger TEXT category, not an optimization recommendation. Weak providers and staged links can be legitimate with an explicit contract. No ROM, SDK final-placement, runtime or actual memory measurement inferred.

## 7. Measurement and acceptance handoff

Use the first independently admitted, feature-equivalent reproducible candidate as baseline. No arbitrary percentage target. Build-only and runtime metrics are different tiers. Record unknown or not measured explicitly. Do not reduce protection, authentication, timing margin or error handling to optimize size.

| Evidence class | Required witness and matched conditions | Current disposition |
|---|---|---|
| Build identity / Flash | Exact source, compiler, configured flags and packages, actual ELF/map, final binary, partition capacity, ROM providers, GC/LTO, stage maps | Partial isolated compile and explicit ET_REL only; full link open |
| Static RAM | Map section ownership, BSS, overlapping/reserved regions | No complete product map |
| Runtime RAM / fragmentation | Capability-specific free/minimum/largest block, allocation request/result, region scope, peak and lifetime | NOT_MEASURED |
| Task stacks | Task identity, boot segment, creation/lifetime and free-stack units, normal and adverse workloads | NOT_MEASURED |
| CPU / deadline response | Counter clock/unit/width/overflow, boot/task identity, start/end and elapsed interval, scheduler configuration, missing/new/deleted tasks; scheduled/actual start/completion, sample/use time, misses | NOT_MEASURED |
| Diagnostics / heap trace | Trace mode, capacity/count, overflow, concurrent-dump state, alloc/free/fail and lifecycle endpoint; paired observation overhead | NOT_MEASURED |
| Networking / TLS | Equivalent protocol/security features, handshake versus steady state, concurrent contexts, queue/pbuf lifetime, reconnect/failure workload and actual allocator | Static and component-compile evidence only |
| Storage | Logical write workload, actual erase/GC and endurance evidence where independently authorized | NOT_MEASURED |
| Correctness / safety | Independent requirements, negative evidence, physical verification | OPEN; no safety waiver |

### Existing gates and next responsible evidence

- THM-OPEN-001–005 remain P0: board/GPIO/reset/brownout, heater/fan control and latency, sensor topology/calibration, independent cutoff and physical isolation, flash/boot/OTA recovery. No deployment or energization authorization.
- THM-OPEN-006/007/008 remain open: actual timing/control-flow, button/LED identity, storage/network behavior and authentication. Printer interoperability remains unverified. The button/LED and logo issues remain in their existing lanes rather than being invented Agent 99 packages.
- THM-OPEN-009: official SDK, C++23/Picolibc isolated evidence established; exact product link/runtime and measured resources remain unverified.
- THM-OPEN-010: Independent Clean-Room Firmware is mandatory. Independent role separation, reviewed behavioral handoff, original implementation provenance, licensing, confidentiality and independent validation remain open. This master is not implementation or product acceptance.
- THM-OPEN-011 remains the existing visual-asset issue. Refer to [official backlog](../open-issues.md) and [draft requirements](../../spec/requirements.md); all 14 SAF requirements remain draft.

Existing agents retain ownership of primary firmware research (Agent 00), printer ecosystems (Agent 01) and independent SDK/Dragon-family study (Agent 02). No concurrent work overwritten. Further authorized comparative research should address a specific new evidence gap; avoid duplicate CI. Follow the mandatory clean-room analyst/implementer, licensing, provenance, independent-validation and confidentiality boundaries. Preserve all original evidence, including failed and blocked attempts.

## 8. Source register and integrity checks

All 15 source files were fetched at the same immutable baseline; returned blob IDs matched the recursive tree. The editorial cluster assignments were checked against all 121 source rows and the original 12 packet memberships; no missing, unknown or multiply assigned IDs. Exactly 58 clusters, 42 cross-links and 25 existing AC domains. This is a structural integrity and editorial deduplication check, not semantic certification of every proposition. R009 separately verified 13/13 Agent 02 source identities and 151/151 indexed ID/priority line references, 151 assignments in 25 groups, all 14 draft SAF and 10 technical gate references, plus 12/12 R008 source-identity entries. Those historical records are not added to Agent 99's 121 leads.

| Round | Immutable source | Blob |
|---|---|---|
| R001 | [R001](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R001-intake.md) — Ajan 99 — R001: isolated comparative research intake | fd8f5a5096e8e9e3a14f4e7524798b90f1e86f79 |
| R002 | [R002](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R002-pinned-evidence.md) — Ajan 99 — R002: pinned evidence review and independent validation matrix | fcdf71f217e0d71ffbd15f65727f933b78e8f8f7 |
| R003 | [R003](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R003-thermal-authority.md) — Ajan 99 — R003: thermal safety, authority and fault-recovery comparative review | 5c771aaf10c270280d6e4ea814ec886226623e7a |
| R004 | [R004](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R004-measurement-resources.md) — Ajan 99 — R004: measurement-chain integrity and resource evidence | d475a645ba9fc9b833c00fd43b2c8c06e79b70b7 |
| R005 | [R005](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R005-network-lifetime.md) — Ajan 99 — R005: network lifetime, observation ownership and resource accounting | aa0f0190c3309b96ee3da7d10cef85f69f1033e2 |
| R006 | [R006](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R006-persistence-ota.md) — Ajan 99 — R006: persistent state, interrupted updates and flash workload | 630235a089aa4e217c0d80f36ec1c20c1dda5ad2 |
| R007 | [R007](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R007-consolidation-diagnostics.md) — Ajan 99 — R007: comparative research consolidation and diagnostic evidence | 1b5cd902200db5862d36aa234d289167fe410b9b |
| R008 | [R008](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R008-admission-performance.md) — Ajan 99 — R008: evidence admission and resource-comparison protocol | 9352bd208a4ffaa4933ff9226af8c31ef53fe6bd |
| R009 | [R009](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R009-provenance-measurement.md) — Ajan 99 — R009: source-identity audit and measurement completeness | 983c6dae7c32543398fbb22fa6ccaada43564539 |
| R010 | [R010](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R010-link-evidence.md) — Ajan 99 — R010: archive selection, partial linking and final resource evidence | 01d91b7f4d007ca1d39b8c701714d3a9e1020a8e |
| R011 | [R011](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R011-libc-provider-evidence.md) — Ajan 99 — R011: failed libc comparison, provider identity and driver-spec experiment | 3aa9c464b893e4202fcaf742c0f3c6dfbf49a0db |
| R012 | [R012](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R012-linker-script-isolation.md) — Ajan 99 — R012: GCC specs-injected linker script and provider isolation | 14586592d2193f0b2d80abb094ef441234e06de7 |
| R013 | [R013](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R013-riscv-symbol-evidence.md) — Ajan 99 — R013: distinct libc archive closure and RISC-V symbol evidence | b3c92cb536809256d80ad84e22d1e8cb2cb26b98 |
| R014 | [R014](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R014-research-closure.md) — Ajan 99 — R014: scoped research closure, dependency evidence and handoff | 8ff588b9b5730bebd93b9d4e10afbf76f29a6033 |
| R015 | [R015](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R015-closure-delta.md) — Ajan 99 — R015: closure delta — official components and crypto evidence | 24004ccd753c5dc1e89caf822085fbf9634d83c6 |

**Final scope:** 100% of bounded comparative desk-research packages reviewed; 0 newly admitted requirements, 0 product validation or physical gate closures. All 121 historical questions retain OPEN status, not solved defects. The original reports are preserved for detailed source lineage and reproduction. This consolidated master supersedes their repeated editorial summaries, not the original receipts.
