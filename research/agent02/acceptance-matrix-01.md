# THM-A02-R014 — Deduplicated acceptance-domain index and power-management evidence
24/12/2026 | Ajan 02 | Research-only editorial index; not an approved product specification.

## Scope and identity
Starting main 226d284222a5b71800867d2cb45541e3537bdb51, complete tree bf3d96b02dbc610188f3a82e96b143e9051bf515. Agent 00 stage 31, Agent 01 Prusa stage 06 and Agent 02 R013 handoffs reviewed. All thirteen prior Ajan 02 report files were reread at this commit. The [machine-readable index](acceptance-index-01.json) at commit fe1fc3883244506992497c7cbed6abce7a8b0b23 pins each report blob, exact finding ID, priority and line number. This is an editorial consolidation of evidence, not another count of findings. No new upstream replacement source or implementation reviewed or imported; no new direct OEM BIN decoding, no target build or physical test.

## Coverage audit
- 151 extracted unique finding IDs, exactly 151 primary assignments in 25 domains; no missing, unknown or multiply assigned IDs.
- Original recorded priorities: 92 P0-labelled and 59 P1-labelled **records**, not 92 unique hazards or unresolved incidents. A repeated observation or corrected historical report is retained for auditability, not counted as a new defect.
- Cross-links cover all fourteen existing draft THM-SAF requirements in [spec/requirements.md](../../spec/requirements.md), blob 5b2758cc14ea46dc53a17786cd7efc7211c6a7cd, and all ten technical THM-OPEN gates in [research/open-issues.md](../open-issues.md), excluding the P2 logo task THM-OPEN-011. Coverage means traceability, not satisfaction.
- Primary assignment is deliberately single for indexing; secondary relationships remain valid. Example DB03-08 belongs to claim correction AC25 but also relates to OTA AC15; SDK13-06 belongs to resource lifetime AC18 and also OTA AC15. Groupings are analyst decisions subject to review, not proof that all records in a domain have identical meaning. No original source file modified or deleted.
- R013 corrections retained: Core #6 closed invalid; Breath #106 reportedly resolved by another browser. These cannot be counted as confirmed firmware bugs. Existing numerical counts remain historical records. No new finding ID added in this pass.

## 25 acceptance domains
Evidence label describes selected existing evidence, not an accepted implementation. All domain-level acceptance remains OPEN. AC22/23 have partial compile-only evidence, not a passed product profile. Proposed verification directions do not authorize physical operation or any safety setting.

| Domain | Records | Existing evidence (partial) | Required next evidence |
|---|---:|---|---|
| AC01 — Physical board identity, pad/strap and pin ownership | 13 | Physical / static | Typed pad vs GPIO, board revision and peripheral conflict fixtures; qualified isolated net and startup ownership evidence. |
| AC02 — Reset, partial power and physical isolation | 4 | Physical | Cold/warm reset, partial power, brownout and independent isolation evidence; no software off-state surrogate. |
| AC03 — External event loss, interrupt and deadline independence | 6 | Static / physical | Missing/extra/late event and scheduling failure cases; independent safe shutdown path and measured response under flash/network load. |
| AC04 — Sensor identity and common-mode bias | 5 | Static / physical | Swapped/equal/stuck channels, reference ambiguity; independently establish channel identity and common-mode error. |
| AC05 — Calibration and independent protection uncertainty | 4 | Physical / numerical | Calibrated reference sweep, conversion uncertainty and physical protection evidence; no copied curves. |
| AC06 — Per-channel sample validity, age and epoch | 4 | Abstract model | Per-channel status, acquisition and mapping epoch, time wrap and clock uncertainty; real acquisition and deadline evidence required. |
| AC07 — Residual heat, outliers and physical protection | 9 | Abstract model / physical | Raw vs displayed observations, sensor ambiguity and residual thermal behavior; physical independent protection and airflow evidence. |
| AC08 — Independent supervision and regulation boundary | 4 | Static / abstract model | Demand versus authority, fault precedence and external observation isolation; verify actual independent supervisor and physical isolation. |
| AC09 — Regulation numerics and state integrity | 6 | Upstream / numerical | Finite/nonfinite, state commit on failure, changing bounds and variable cadence; original implementation regression not yet available. |
| AC10 — Matched plant response and comparative performance | 8 | Numerical / upstream | Matched plant, disturbances, measurement setup and metrics; no winner until controlled comparison. |
| AC11 — Exclusive authority, handoff, stop and re-arm | 7 | Abstract model / upstream | Competing owners, stale session, stop/re-arm identity and fault transitions; independently test actual implementation. |
| AC12 — Coherent source observations, unknown/explicit off | 5 | Abstract model / upstream | Missing/incomplete/explicit-off and old/new observations; actual source integration evidence owned by Agent 01. |
| AC13 — Fault persistence versus runtime intent | 4 | Abstract model / primary static | Failed commit, old/mixed generation, readback and reset; real persistence interruption evidence and safe physical startup. |
| AC14 — Non-destructive configuration lifecycle | 3 | SDK contract / upstream | Missing/short/corrupt/versioned data and pre-start editing; non-destructive recovery evidence. |
| AC15 — Authenticated maintenance and image/boot evidence | 6 | SDK contract / primary static | Transfer, validation, authentication, boot selection, running identity and confirmation; actual fallback eligibility and recovery evidence. |
| AC16 — Transport trust, advisory plane and provisioning | 5 | Upstream / static | Authorization across surfaces, recovery privilege, advisory observations; independent endpoint and transport trust verification. |
| AC17 — Reconnect readiness and measured radio profile | 6 | Upstream / primary static | Link/service/freshness distinction, repeated loss and bounded resources; measured radio/clock/latency envelope. |
| AC18 — Network resource lifetime and teardown | 8 | SDK static / abstract model | Partial allocations, lifetime retirement vs notification and stale callbacks; actual SDK concurrency and teardown regression. |
| AC19 — RAM/stack/queue budgets and workload measurement | 8 | Abstract model / upstream | Matched build and workload, capability-specific heap, contiguous block, stack and CPU timing; actual product measurements. |
| AC20 — Bounded passive diagnostics and data loss | 6 | Upstream / abstract model | Coherent bounded capture, explicit loss and read-only operation; measure probe overhead and concurrency. |
| AC21 — UI truthfulness, capability and cache | 6 | Upstream / abstract model | Unknown product and measured/command distinctions; stable intent, cache and boot identity; actual independent UI regression. |
| AC22 — Exact build, dependency and artifact provenance | 12 | Real component compile PASS (partial) | Exact SDK/toolchain/image and per-component flag verification; full product link, libc evidence and reproducible artifact provenance open. |
| AC23 — Test separation and no-actuator research profiles | 3 | Real component compile PASS (partial) | Keep no-actuator experiment separate; independently verify eventual profile exclusions and actual test tiers. |
| AC24 — Scope discipline and unverified feature requests | 3 | Reported / scope review | Unverified fan or post-print features remain excluded pending owner approval and physical capability evidence. |
| AC25 — Independent provenance, privacy and claim correction | 6 | Verified metadata / editorial | Corrected incidents, licensing and independent analyst/implementer review; keep raw third-party implementation and identifiers out of product inputs. |

## Evidence tier rules
Primary official BIN static observations, official SDK static contracts, upstream-reported hardware observations, verified upstream CI, original abstract/host checks, original cross/component compile, independent real runtime and qualified physical evidence are different categories. No tier automatically replaces another. In particular, R006 cross object and R012 actual component archive are reproducible compiler feasibility evidence only; no full app link/Picolibc linkage, deployed RAM/CPU or physical safety established. The current draft requirements' introductory SDK status predates R006/R012; record this discrepancy without overwriting Agent 00/owner-controlled spec. All P0 gates remain open.

## New targeted SDK corroboration — power management
Agent 00 [stage 31](../clock-power-saving.md), blob dd0442e54e0f0cbc2e5f438c59a097a1bf90c164, establishes clock query/conversion and selected APB cap and Wi-Fi power-save argument evidence, not measured operating frequencies or active radio policy. R007/R011 earlier DragonCore board-specific radio tuning and regression reports do not establish a universal profile.

Retrieved exact ESP-IDF 6.1.1 public headers at commit 051e4c4eb20346e043cdd47bc388fde75ff8af63:
- [esp_pm.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_pm/include/esp_pm.h), blob 8ba33b16da70bbe7a6b8bc9856c7f19c541b5cb9, lines 47–70,113,138,162. CPU-frequency, APB-frequency and light-sleep constraints are distinct. PM configuration can be unsupported if not enabled. Lock creation can fail; acquire/release on same handle are not thread-safe relative to other lock operations. These API contracts do not imply configured PM, held locks or actual power/timing behavior.
- [esp_wifi.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi.h), blob d37c9da0e6e1c111f3b564fb677e27defbeea7a7, lines 727/738. Public set/get declarations and documented minimum-modem default; default is not evidence of actual OEM or THERMION mode. No target setter/getter called.
- Refines AC03/AC17/AC19: keep PM configuration/lock state, actual clock and sleep residency, radio power mode, network readiness, task and sample timing distinct. Measure the same workloads and hardware before selecting an optimization. No frequency, radio setting or energy-saving percentage proposed. No physical P0 closure. This corroboration is an addendum to existing domains, not an extra counted finding.

## Independent follow-up sequence (proposed)
1. Review traceability and scope with project owner; use the index to avoid re-reading already covered upstream reports.
2. Prioritize unresolved physical identity, protection and event/thermal independence (AC01–08) as evidence gates; offline research can continue without energizing hardware.
3. Independently specify host acceptance for ownership, configuration, resource life and observability (AC09–21); actual implementation and regression evidence not yet created by this indexing task.
4. Preserve exact SDK component evidence and independently review final build/link/resource budget (AC22–23) within authorized boundaries.
5. Keep AC24–25 provenance, scope and incident corrections visible in every handoff. Do not claim all technical research complete, physical qualification, production acceptance or independent-team clean-room attestation.

## Closure
13 files/151 IDs/25 domains reconciled; 14/14 draft requirement IDs and 10/10 technical gate IDs linked. Mechanical coverage checks PASS; semantic mapping is an editorial proposal. No new model or hosted runner necessary. All existing primary evidence and historical uncertainty preserved. No external implementation/dependency transfer or product code change. Agent 00/01 scope unchanged.
