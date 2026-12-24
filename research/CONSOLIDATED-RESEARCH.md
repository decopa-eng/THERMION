# THERMION — Unified Research and Evidence Catalogue

**Document:** THM-RESEARCH-MASTER · **Revision:** 07 · **Date:** 2026-12-24  
**Scope:** Agents 00, 01, 02, 98 and 99 · **Language:** Technical English  
**Pinned source snapshot:** [`d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc`](https://github.com/decopa-eng/THERMION/tree/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc)  
**Status:** TARGETED_DESK_RESEARCH_COMPLETE / INDEPENDENT_CLEAN_ROOM_MANDATORY / IMPLEMENTATION_AND_ACCEPTANCE_OPEN

> Research catalogue, not an approved firmware specification. Owner decision (2026-12-24, latest and controlling): Independent Clean-Room Firmware is mandatory for THERMION. The prior permission for verbatim copying, direct reuse or adaptation of EmberCore/EmberBase implementation is revoked; a hybrid implementation is not authorized. Authorized analysts may examine Panda Breath, EmberCore, EmberBase and other permitted references, but only independently verified implementation-neutral behavioral specifications, public hardware/protocol/SDK contracts and original test evidence may pass to independent implementers. No reference firmware source, decompiled code, derived implementation, private schemas, vendor UI/assets, calibration tables or binary components may be incorporated into THERMION application code. Official SDK and independently reviewed, licensed general-purpose dependencies are a separate category; no reference-project implementation may be relabeled as a dependency. Preserve provenance, licensing, confidentiality, independent review and all safety gates. The mandatory clean-room process is not yet attested as independently staffed or fully demonstrated. Agent 99 remains an authorized analyst; comparative records are not approved implementation inputs. Agent 00 primary OEM research remains separately owned.

## A. Scope, authoritative sources and consolidation rules

| Agent | Canonical source at the pinned snapshot | Source blob | Coverage and evidence boundary |
|---|---|---|---|
| 00 | [Agent 00 primary research catalogue](agent00-primary-catalogue.md) | `8862802a07540c663a5d20fc7abe680b913f794d` | Primary Panda Breath reverse-engineering lane; post-catalogue OTA/MQTT/NVS evidence through Stages 134–143 are synthesized in section I; detailed reports and CI receipts remain linked |
| 01 | [Consolidated Research, Rev 04](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md) | `1b8a72fea3a12e5f84c1b5754f20873147c664c8` | 31 technical record groups, 10 common principles, six open items, 120 archival references; auxiliary products and four printer ecosystems |
| 02 | [Consolidated Research, R001–R026](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md) | `8dcadac2a434e9a3cd51cb2cf7a98ed651a14807` | 25 acceptance domains, 151 historical records, 61 archived artifacts; independent desk research and partial SDK experiments |
| 99 | [Research Master, R001–R015 — historical snapshot](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md) | `fc429c29d2a052449d54cd63c2b1944ace2c9dcc` | 12 work packages, 58 editorial clusters, 121 historical identifiers; research authorized, product acceptance OPEN |
| 98 | [Agent 98 Unified Research Findings](AGENT98-CONSOLIDATED-RESEARCH.md) | `5095161139e45d58aca4e2410621774665b5dda6` | 51 indexed ESP32-C3 / ESP-IDF v6.1.1 research stages across toolchain/ROM, Wi-Fi/TCP/IP/TLS, runtime/peripherals, flash/NVS/security/OTA; source-contract research only, product measurements OPEN |

**Navigation:** [B. Shared findings](#shared-findings) · [C. Printer and auxiliary evidence](#provider-evidence) · [D. Quantitative evidence and tests](#quantitative-evidence) · [E. Open gates and corrections](#open-gates) · [F. Agent 99 comparative findings](#agent99-comparative-findings) · [G. Agent 98 ESP32-C3 / ESP-IDF research](#agent98-research) · [H. Unified archive](#unified-archive) · [I. Agent 00 OTA/MQTT/NVS reverse engineering](#agent00-ota-mqtt-nvs) · [J. Editorial integrity](#editorial-integrity).

### Evidence and deduplication policy

- Preserve stable identifiers and original reports. Use the existing AC01–AC25 acceptance-domain structure as the primary subject taxonomy; do not invent additional product requirements. Agent 01 provider-specific observations retain their original A01 identifiers and are cross-indexed to relevant AC domains. Editorial associations are not proof of requirement satisfaction.
- Record common conclusions once by acceptance domain. Keep provider-specific schema differences and independent experiment receipts separate. Historical Agent 02 individual source observations remain available through their exact linked IDs; the current conclusions are reproduced below. Agent 99 comparative findings and independent validation objectives are integrated in section F, with package-to-domain links and per-domain cross-references in section B. Shared conclusions are not counted twice. The source files preserve all original wording and qualifications. Repeated status boilerplate and cross-agent recitations of the same CI runs are not counted as new findings or tests.
- Treat source, metadata, field reports, candidate defects, original synthetic models, host builds, cross objects, component archives, ET_REL, full link, runtime and qualified physical tests as different evidence levels. No aggregate number of unique defects, unique tests, requirements, or resource savings is inferred from heterogeneous records.
- Existing [project README](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/README.md), [draft requirements](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/spec/requirements.md) and [open-issues ledger](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/open-issues.md) govern admission and deployment. The latest owner decision supersedes the previous source-reuse permission and mandates Independent Clean-Room Firmware; see the current [project policy](../README.md) and [draft requirements](../spec/requirements.md). Historical pinned sources retain the policy in force at their respective snapshots. No safety gate is waived. Source-reported public metadata is carried forward without asserting that external sources were re-fetched in this consolidation.

<a id="shared-findings"></a>

## B. Shared findings and acceptance domains

The Agent 02 canonical conclusions below form the domain-level synthesis, augmented with editorial cross-indexes to complementary Agent 01 observations and Agent 99 comparative research packages. Independent validation is still required; section F contains the comparative findings once. These are research conclusions and validation questions, not admitted requirements. All 25 acceptance domains remain OPEN. The 151 historical source links remain assigned to their original primary domains.

### B.1 Common-principle crosswalk

| Existing Agent 01 principle | Related acceptance domains (editorial, not new requirements) |
|---|---|
| [A01-ORTAK-01](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC01, AC12, AC21, AC22, AC25 |
| [A01-ORTAK-02](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC04, AC06, AC12, AC21 |
| [A01-ORTAK-03](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC03, AC06, AC17 |
| [A01-ORTAK-04](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC12, AC17, AC18 |
| [A01-ORTAK-05](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC04, AC05, AC07, AC12 |
| [A01-ORTAK-06](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC11, AC12, AC13, AC21 |
| [A01-ORTAK-07](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC18, AC19, AC20, AC22 |
| [A01-ORTAK-08](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC15, AC16, AC25 |
| [A01-ORTAK-09](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC02, AC07, AC08, AC11, AC23 |
| [A01-ORTAK-10](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md#a01-section-2) | AC22, AC23, AC25 |

### B.2 Domain register

<a id="ac01"></a>

### AC01 — Physical board identity, pad/strap and pin ownership

**Current conclusion.** Maintain distinct silicon GPIO and module-pad namespaces. Resolve board revision, actual nets, peripheral conflicts and electrical polarity independently before adopting a pin assignment. The candidate ESP32-C3-MINI-1 mapping is public module evidence, not proof of the installed module. Six-image static edge/call evidence supports GPIO3/18 load candidates, GPIO7 event input, GPIO0/1 ADC channels, inputs 2/8/9/10, outputs 4/5/6/21 and GPIO19 reference-selection candidate. The physical roles and routing remain conditional. GPIO11 unresolved; GPIO12–17 reserved in the silicon inventory. USB18/19, JTAG4–7, UART20/21 and strap2/8/9 conflict checks remain mandatory. The module exposes 15 GPIOs among 53 pads (22 ground, 14 NC, one power, one enable); GPIO-to-pad pairs: 0:12, 1:13, 2:5, 3:6, 4:18, 5:19, 6:20, 7:21, 8:22, 9:23, 10:16, 18:26, 19:27, 20:30, 21:31. None of these pairs share the same numeric identifier. No definitive production pin map or electrical schematic established.

**Traceability:** THM-SAF-001; THM-OPEN-001, THM-OPEN-007. **Acceptance:** OPEN. **Next evidence:** Typed pad vs GPIO, board revision and peripheral conflict fixtures; qualified isolated net and startup ownership evidence.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W01 (Physical identity, isolation and actuator feedback). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (13):** [DB01-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L12) · [PIN-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L57) · [PIN-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L58) · [PIN-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L64) · [PIN-10 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L65) · [PIN-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L66) · [PIN-12 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L67) · [PAD-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L43) · [PAD-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L44) · [PAD-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L45) · [PAD-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L46) · [PAD-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L47) · [SDK-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L24). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L19).

<a id="ac02"></a>

### AC02 — Reset, partial power and physical isolation

**Current conclusion.** Reset, ROM, brownout, partial power and software restart are distinct. The GPIO18 typical startup pulse is a pre-application concern, not a guaranteed maximum duration or evidence of switch conduction. Straps: GPIO9 high selects SPI boot, GPIO9 low with GPIO8 high supports joint download; GPIO2 recommended high, not the mode selector. Unknown combinations, eFuse state, external pulls and sampling time matter. Firmware cannot demonstrate physical isolation from its output mirror. Preserve independent hardware protection and qualify actual electrical state with an appropriate isolated setup. No physical gate passed.

**Traceability:** THM-SAF-001, THM-SAF-008, THM-SAF-009, THM-SAF-013, THM-SAF-014; THM-OPEN-001, THM-OPEN-004. **Acceptance:** OPEN. **Next evidence:** Cold/warm reset, partial power, brownout and independent isolation evidence; no software off-state surrogate.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W01 (Physical identity, isolation and actuator feedback) · W05 (Image, boot-chain and update evidence). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (4):** [PIN-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L56) · [PIN-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L59) · [PAD-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L48) · [SDK13-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L32). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L39).

<a id="ac03"></a>

### AC03 — External event loss, interrupt and deadline independence

**Current conclusion.** Event source, edge polarity, pulse cadence, missed events, ISR cache accessibility, scheduler latency and independent safe response are separate. GPIO7 rising-edge candidate is not proof of a zero-cross source or full-cycle timing. IRAM safety requires code and data across the call chain; ordinary ADC reads have context constraints. R015: timer stop disarms future events but does not necessarily end an executing callback; blocking-stop result and context matter. GPTimer enable/disable and start/stop are distinct. xTaskDelayUntil expresses scheduled wake, not actual acquisition or completion. Use independent time/epoch evidence and measured workload timing before accepting any deadlines. R014 PM locks distinguish CPU/APB/no-light-sleep constraints; lock creation and concurrent use have limitations.

**Traceability:** THM-SAF-001, THM-SAF-008, THM-SAF-010, THM-SAF-011; THM-OPEN-001, THM-OPEN-002, THM-OPEN-006. **Acceptance:** OPEN. **Next evidence:** Missing/extra/late event and scheduling failure cases; independent safe shutdown path and measured response under flash/network load.

**Agent 01 corroborating or complementary records:** [A01-KLP-04](#a01-klp-04)

**Agent 99 comparative research:** W01 (Physical identity, isolation and actuator feedback) · W03 (Control authority, regulation and fault response) · W08 (Asynchronous resource ownership and retirement). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [PIN-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L60) · [PIN-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L61) · [PAD-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L52) · [DF03-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L33) · [DF04-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L42) · [SDK12-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L40). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L50).

<a id="ac04"></a>

### AC04 — Sensor identity and common-mode bias

**Current conclusion.** Channel identity cannot be inferred solely from matching temperatures. Upstream warm reboot bias and reported sensor-swap cases make common-mode error and board-routing uncertainty distinct verification targets. Public ADC1 channel mapping is not physical sensor assignment. Preserve raw channel identity, calibration state, reset/remap epoch and known-reference verification; no copied resistor table or conversion curve.

**Traceability:** THM-SAF-002, THM-SAF-003, THM-SAF-007; THM-OPEN-001, THM-OPEN-003. **Acceptance:** OPEN. **Next evidence:** Swapped/equal/stuck channels, reference ambiguity; independently establish channel identity and common-mode error.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W02 (Sensor metrology, validity and coherent observations). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (5):** [DB01-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L15) · [DB02-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L33) · [DB03-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L12) · [PIN-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L62) · [PIN-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md#L63). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L63).

<a id="ac05"></a>

### AC05 — Calibration and independent protection uncertainty

**Current conclusion.** Independent calibration requires traceable resistance and temperature evidence across the relevant range, both channels and error conditions, including endpoints and protection uncertainty. ADC calibration is not thermistor conversion. Reported two-degree shift and equal readings do not establish absolute accuracy or protector rating. No upstream calibration constant, trip limit, or physical protection assumption admitted.

**Traceability:** THM-SAF-004, THM-SAF-005, THM-SAF-007; THM-OPEN-003. **Acceptance:** OPEN. **Next evidence:** Calibrated reference sweep, conversion uncertainty and physical protection evidence; no copied curves.

**Agent 01 corroborating or complementary records:** [A01-KLP-01](#a01-klp-01)

**Agent 99 comparative research:** W02 (Sensor metrology, validity and coherent observations). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (4):** [DB01-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L13) · [DB01-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L14) · [DB02-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L29) · [PAD-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L50). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L75).

<a id="ac06"></a>

### AC06 — Per-channel sample validity, age and epoch

**Current conclusion.** Per-channel successful acquisition, sample time, calibration validity, age, sequence, mapping epoch and pair coherence must not be replaced by a heartbeat. SDK ADC timeout makes a reading invalid. R016 original observation fixtures passed 23/23; seven chosen weakened variants detected, 184 executions. R017 fragment completeness is not semantic validity or freshness. These are synthetic oracles, not actual acquisition timing, concurrent atomicity or production limits.

**Traceability:** THM-SAF-002, THM-SAF-003, THM-SAF-007; THM-OPEN-003, THM-OPEN-006. **Acceptance:** OPEN. **Next evidence:** Per-channel status, acquisition and mapping epoch, time wrap and clock uncertainty; real acquisition and deadline evidence required.

**Agent 01 corroborating or complementary records:** [A01-BBL-02](#a01-bbl-02), [A01-BBL-03](#a01-bbl-03), [A01-BBL-04](#a01-bbl-04), [A01-KLP-02](#a01-klp-02), [A01-KLP-03](#a01-klp-03), [A01-KLP-04](#a01-klp-04), [A01-SMK-02](#a01-smk-02), [A01-SMK-06](#a01-smk-06), [A01-PRU-02](#a01-pru-02), [A01-PRU-03](#a01-pru-03)

**Agent 99 comparative research:** W02 (Sensor metrology, validity and coherent observations) · W06 (Network observations, readiness and semantic validity). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (4):** [PAD-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L49) · [PAD-09 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md#L51) · [SDK-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L26) · [DF02-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L63). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L86).

<a id="ac07"></a>

### AC07 — Residual heat, outliers and physical protection

**Current conclusion.** Residual stored heat can produce temperature rise after demand stops. Upstream reported overshoot, inferred outlier and rounded/asynchronous UI observations are not raw controller traces. Physical cutoff, stuck-switch, airflow and protective response remain separately unresolved. No filtering, delay, threshold relaxation or regulator tuning justified by these records. Synthetic thermal witnesses show only that residual rise is possible.

**Traceability:** THM-SAF-004, THM-SAF-005, THM-SAF-006, THM-SAF-010, THM-SAF-013, THM-SAF-014; THM-OPEN-002, THM-OPEN-003, THM-OPEN-004. **Acceptance:** OPEN. **Next evidence:** Raw vs displayed observations, sensor ambiguity and residual thermal behavior; physical independent protection and airflow evidence.

**Agent 01 corroborating or complementary records:** [A01-KLP-02](#a01-klp-02)

**Agent 99 comparative research:** W01 (Physical identity, isolation and actuator feedback) · W02 (Sensor metrology, validity and coherent observations). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (9):** [DB01-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L16) · [DB01-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L17) · [DB01-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L22) · [DB01-12 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L23) · [DB02-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L30) · [DB02-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L31) · [DB02-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L32) · [DB03-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L15) · [DF03-12 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L34). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L97).

<a id="ac08"></a>

### AC08 — Independent supervision and regulation boundary

**Current conclusion.** Regulation calculates demand; independent safety supervision owns permission and fault precedence. External printer/advisory observations do not confer physical authority. Verify actual independent implementation and hardware isolation before acceptance; no third-party PID implementation or policy imported.

**Traceability:** THM-SAF-004, THM-SAF-005, THM-SAF-006, THM-SAF-010, THM-SAF-011, THM-SAF-013, THM-SAF-014; THM-OPEN-002, THM-OPEN-004. **Acceptance:** OPEN. **Next evidence:** Demand versus authority, fault precedence and external observation isolation; verify actual independent supervisor and physical isolation.

**Agent 01 corroborating or complementary records:** [A01-BTT-06](#a01-btt-06), [A01-KLP-01](#a01-klp-01)

**Agent 99 comparative research:** W01 (Physical identity, isolation and actuator feedback) · W03 (Control authority, regulation and fault response). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (4):** [DB03-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L14) · [DC01-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L30) · [DF02-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L62) · [DF03-09 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L31). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L113).

<a id="ac09"></a>

### AC09 — Regulation numerics and state integrity

**Current conclusion.** Finite inputs, bounds, state validity, error rejection, derivative configuration, cadence and saturation effects need original implementation tests. Historical review distinguishes disabling derivative from masking its output and the possible effect on anti-windup. Per-step filter coefficients are cadence-dependent. Reject invalid configuration transactionally and distinguish corrupted restored state. No upstream gains, constants or implementation copied.

**Traceability:** THM-SAF-006, THM-SAF-007, THM-SAF-011; THM-OPEN-002, THM-OPEN-003. **Acceptance:** OPEN. **Next evidence:** Finite/nonfinite, state commit on failure, changing bounds and variable cadence; original implementation regression not yet available.

**Agent 01 corroborating or complementary records:** [A01-KLP-01](#a01-klp-01), [A01-KLP-02](#a01-klp-02)

**Agent 99 comparative research:** W03 (Control authority, regulation and fault response). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DC01-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L31) · [DF03-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L24) · [DF03-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L25) · [DF03-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L26) · [DF03-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L27) · [DF03-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L28). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L124).

<a id="ac10"></a>

### AC10 — Matched plant response and comparative performance

**Current conclusion.** Do not infer superior regulation from unmatched plants or software tags. Historical #95: reported PID trial at 55 C had final-five-minute mean 52.64 C, peak-to-peak 4.6 C, 24% within 1 C; later on/off report mean 54.7 C and 92% within 1 C over a different duration/setup. Not a controlled comparison. Five PID subtree identities were unchanged across inspected later snapshots. Require matched plant, disturbances, measurement and workload. R009 dimensionless model: 576 plant cases plus nine filter cases, 294912 simulation steps, not a controller benchmark.

**Traceability:** THM-SAF-006, THM-SAF-010, THM-SAF-011; THM-OPEN-002, THM-OPEN-003, THM-OPEN-006. **Acceptance:** OPEN. **Next evidence:** Matched plant, disturbances, measurement setup and metrics; no winner until controlled comparison.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W03 (Control authority, regulation and fault response) · W10 (Matched resource and performance evidence). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (8):** [DB01-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L18) · [DB02-06 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L34) · [DB02-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L35) · [DF02-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L59) · [DF03-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L23) · [DF03-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L29) · [DF03-08 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L30) · [DF05-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L28). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L137).

<a id="ac11"></a>

### AC11 — Exclusive authority, handoff, stop and re-arm

**Current conclusion.** Maintain exclusive authority, clear source generation, stop intent and explicit re-arm boundaries. Stale session, source changes, restored intent and mutable stop interpretation must not silently restore authority. Advisory inputs and completed print state cannot substitute for a new authorized decision. Abstract witnesses do not establish implementation correctness.

**Traceability:** THM-SAF-008, THM-SAF-009, THM-SAF-011; THM-OPEN-002, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Competing owners, stale session, stop/re-arm identity and fault transitions; independently test actual implementation.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W03 (Control authority, regulation and fault response) · W07 (Trust, authority and privacy). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (7):** [DB01-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L19) · [DB02-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L36) · [DB03-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L21) · [DC01-16 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L45) · [DF02-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L57) · [DF03-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md#L32) · [DF05-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L24). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L152).

<a id="ac12"></a>

### AC12 — Coherent source observations, unknown/explicit off

**Current conclusion.** Missing, incomplete, stale, unknown and explicitly disabled source observations are distinct. Retain provenance, coherence and source epoch. A complete byte message or transport keepalive is not authoritative application state. R017 28/28 synthetic fragment fixtures, seven mutants detected and 255 ordered partitions/1024 fragment comparisons; no actual MQTT parser or provider test. Agent01 owns printer-specific provider semantics.

**Traceability:** THM-SAF-007, THM-SAF-011; THM-OPEN-002, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Missing/incomplete/explicit-off and old/new observations; actual source integration evidence owned by Agent 01.

**Agent 01 corroborating or complementary records:** [A01-BTT-04](#a01-btt-04), [A01-BTT-08](#a01-btt-08), [A01-BBL-01](#a01-bbl-01), [A01-BBL-02](#a01-bbl-02), [A01-BBL-03](#a01-bbl-03), [A01-KLP-03](#a01-klp-03), [A01-KLP-04](#a01-klp-04), [A01-SMK-01](#a01-smk-01), [A01-SMK-02](#a01-smk-02), [A01-SMK-04](#a01-smk-04), [A01-SMK-05](#a01-smk-05), [A01-SMK-06](#a01-smk-06), [A01-SMK-07](#a01-smk-07), [A01-PRU-01](#a01-pru-01), [A01-PRU-02](#a01-pru-02), [A01-PRU-03](#a01-pru-03)

**Agent 99 comparative research:** W06 (Network observations, readiness and semantic validity). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (5):** [DB01-09 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L20) · [DB02-12 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L40) · [DC01-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L40) · [DF02-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L58) · [DF05-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L23). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L166).

<a id="ac13"></a>

### AC13 — Fault persistence versus runtime intent

**Current conclusion.** Separate persisted configuration and fault history from live runtime intent; recovery must preserve coherent generation and safe physical startup. NVS individual-key commit/read and close are distinct; no documented multi-key transaction guarantee. R013 16 symbolic storage outcomes show mixed and invalid possibilities, not actual interruption results. R019 18/18 in-memory configuration fixtures, five mutants detected, 108 executions; no actual NVS/concurrency proof.

**Traceability:** THM-SAF-008, THM-SAF-009, THM-SAF-012; THM-OPEN-002, THM-OPEN-005, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Failed commit, old/mixed generation, readback and reset; real persistence interruption evidence and safe physical startup.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W04 (Persistence, configuration and interrupted recovery). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (4):** [DB01-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L21) · [SDK-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L25) · [SDK13-03 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L25) · [SDK13-04 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L26). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L178).

<a id="ac14"></a>

### AC14 — Non-destructive configuration lifecycle

**Current conclusion.** Validate schema, length, version and whole proposed change before commit; preserve untouched fields and existing valid state on rejection. Non-destructive recovery for storage errors; no automatic erase authorization. Core #6 is invalidated, not a confirmed Wi-Fi migration defect. R019 original patch oracles provide research evidence only; no product schema or recovery operation performed.

**Traceability:** THM-SAF-009, THM-SAF-012; THM-OPEN-005, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Missing/short/corrupt/versioned data and pre-start editing; non-destructive recovery evidence.

**Agent 01 corroborating or complementary records:** None assigned; retain Agent 02 source scope.

**Agent 99 comparative research:** W04 (Persistence, configuration and interrupted recovery). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (3):** [DB03-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L20) · [DC01-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L36) · [SDK13-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L27). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L189).

<a id="ac15"></a>

### AC15 — Authenticated maintenance and image/boot evidence

**Current conclusion.** Separate authenticated maintenance, transfer completion, validation, selected boot partition, running image identity, confirmation and rollback eligibility. OTA end consumes its handle even on failure; progress alone is not proof of activation. Breath #106 reportedly succeeded using another browser; no proven firmware lockout or rollback defect. Preserve actual recovery and boot evidence; no flash, eFuse, OTA or physical operation conducted.

**Traceability:** THM-SAF-001, THM-SAF-009, THM-SAF-012; THM-OPEN-005, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Transfer, validation, authentication, boot selection, running identity and confirmation; actual fallback eligibility and recovery evidence.

**Agent 01 corroborating or complementary records:** [A01-BTT-02](#a01-btt-02), [A01-BTT-08](#a01-btt-08)

**Agent 99 comparative research:** W04 (Persistence, configuration and interrupted recovery) · W05 (Image, boot-chain and update evidence) · W07 (Trust, authority and privacy). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DB01-13 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L24) · [DB02-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L38) · [DC01-15 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L44) · [SDK13-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L29) · [SDK13-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L30) · [SDK13-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L31). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L199).

<a id="ac16"></a>

### AC16 — Transport trust, advisory plane and provisioning

**Current conclusion.** Transport establishment, discovery, provisioning and authorization are separate; advisory and management surfaces require independent trust decisions. mDNS is discovery, not authentication. Do not adopt insecure TLS options. R022/R024/R025 TLS configuration and allocation evidence does not justify reduced authentication or encryption. Official component candidates are not security-certified or admitted product dependencies.

**Traceability:** THM-SAF-011, THM-SAF-012; THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Authorization across surfaces, recovery privilege, advisory observations; independent endpoint and transport trust verification.

**Agent 01 corroborating or complementary records:** [A01-BTT-04](#a01-btt-04), [A01-BBL-05](#a01-bbl-05), [A01-SMK-02](#a01-smk-02), [A01-SMK-07](#a01-smk-07)

**Agent 99 comparative research:** W07 (Trust, authority and privacy). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (5):** [DC01-09 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L38) · [DC01-13 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L42) · [DC01-14 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L43) · [DF05-01 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L20) · [DF05-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L21). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L212).

<a id="ac17"></a>

### AC17 — Reconnect readiness and measured radio profile

**Current conclusion.** Association, IP readiness, connection, application data freshness and source authority must be distinguished. Radio-profile regressions and mesh reports are upstream observations, not a universal policy. PM/default minimum modem sleep do not establish active power mode. Reconnect behavior, deadline impact, actual CPU/APB frequency and power must be measured under matched loads; no energy saving claimed.

**Traceability:** THM-SAF-007, THM-SAF-011; THM-OPEN-006, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Link/service/freshness distinction, repeated loss and bounded resources; measured radio/clock/latency envelope.

**Agent 01 corroborating or complementary records:** [A01-BBL-03](#a01-bbl-03), [A01-BBL-04](#a01-bbl-04), [A01-BBL-05](#a01-bbl-05), [A01-KLP-03](#a01-klp-03), [A01-SMK-06](#a01-smk-06), [A01-SMK-07](#a01-smk-07), [A01-PRU-04](#a01-pru-04)

**Agent 99 comparative research:** W06 (Network observations, readiness and semantic validity) · W08 (Asynchronous resource ownership and retirement). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DB01-16 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L27) · [DB02-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L37) · [DC01-10 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L39) · [DC01-12 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L41) · [DF04-07 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L41) · [DF05-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L22). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L224).

<a id="ac18"></a>

### AC18 — Network resource lifetime and teardown

**Current conclusion.** Retire resource ownership independently from notification success; async HTTP completion can free a handle before returning notification failure. Do not retry a retired handle. MQTT callback restrictions and enqueue/acknowledgement, fragmentation, expiry and teardown are distinct. lwIP pbuf transfer/retain and chain reclamation differ. TLS destroy can free context despite socket-close error; error retrieval clears tracker state. R012 16807 abstract sequences/84035 transitions; R018 17 diagnostic queue fixtures/6 mutants; R021 14 ownership fixtures/5 mutants. These do not test actual allocation, callback routing, scheduling or concurrency. Require real lifecycle and fault-injection evidence.

**Traceability:** THM-SAF-008, THM-SAF-011; THM-OPEN-006, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Partial allocations, lifetime retirement vs notification and stale callbacks; actual SDK concurrency and teardown regression.

**Agent 01 corroborating or complementary records:** [A01-BTT-06](#a01-btt-06), [A01-BTT-07](#a01-btt-07), [A01-BBL-07](#a01-bbl-07), [A01-SMK-03](#a01-smk-03)

**Agent 99 comparative research:** W08 (Asynchronous resource ownership and retirement). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (8):** [DB03-05 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L16) · [DB03-06 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L17) · [DC01-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L35) · [DF04-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L39) · [SDK12-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L37) · [SDK12-05 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L38) · [SDK12-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L39) · [SDK13-06 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L28). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L237).

<a id="ac19"></a>

### AC19 — RAM/stack/queue budgets and workload measurement

**Current conclusion.** Compare resource categories, not binary file size alone. R015 six OEM image accounting and 44 direct task creation sites (30 literal stack requests resolved, 14 unknown) do not measure concurrent RAM. R016–R025 refine selected MQTT, Wi-Fi, lwIP, TCP, pbuf, TLS and crypto allocation evidence; see consolidated quantitative tables below. Distinguish queue item count, payload bytes, capability-specific heap, largest free block, minimum free heap, actual task stack high-water mark, scheduler latency and workload. No historical budget or hardware acceleration setting adopted. No actual product RAM/Flash/CPU/power gain claimed.

**Traceability:** THM-SAF-008, THM-SAF-011; THM-OPEN-006, THM-OPEN-008, THM-OPEN-009. **Acceptance:** OPEN. **Next evidence:** Matched build and workload, capability-specific heap, contiguous block, stack and CPU timing; actual product measurements.

**Agent 01 corroborating or complementary records:** [A01-BTT-05](#a01-btt-05), [A01-BBL-06](#a01-bbl-06), [A01-BBL-07](#a01-bbl-07)

**Agent 99 comparative research:** W08 (Asynchronous resource ownership and retirement) · W10 (Matched resource and performance evidence). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (8):** [DC01-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L32) · [DC01-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L33) · [DF04-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L35) · [DF04-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L36) · [DF04-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L37) · [SDK-08 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L27) · [DF02-08 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L60) · [SDK12-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L36). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L252).

<a id="ac20"></a>

### AC20 — Bounded passive diagnostics and data loss

**Current conclusion.** Diagnostics must be passive, bounded, coherent and explicit about loss, age and ownership. Upstream logging/HTTP failures and resource pressures identify research targets; polling and observation overhead must be measured. Do not present a queue accounting fixture as allocator instrumentation or real leak test. Redact sensitive identifiers and retain provenance.

**Traceability:** THM-SAF-007, THM-SAF-011; THM-OPEN-003, THM-OPEN-006, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Coherent bounded capture, explicit loss and read-only operation; measure probe overhead and concurrency.

**Agent 01 corroborating or complementary records:** [A01-BTT-07](#a01-btt-07), [A01-SMK-03](#a01-smk-03)

**Agent 99 comparative research:** W09 (Diagnostic capture and evidence identity) · W10 (Matched resource and performance evidence). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DC01-05 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L34) · [DF02-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L55) · [DF02-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L56) · [DF04-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L38) · [DF04-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L43) · [DF05-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L26). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L267).

<a id="ac21"></a>

### AC21 — UI truthfulness, capability and cache

**Current conclusion.** Separate UI intent, admitted request, measured state, physical output and capability. Avoid cache/boot mismatch, incorrect stop semantics and stale controls. Incomplete or unsupported data must not be displayed as a verified state. R013 browser outcome corrects prior incident classification; UI retry is not proof of firmware failure or success. Actual independent UI tests remain open.

**Traceability:** THM-SAF-007, THM-SAF-011, THM-SAF-012; THM-OPEN-007, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Unknown product and measured/command distinctions; stable intent, cache and boot identity; actual independent UI regression.

**Agent 01 corroborating or complementary records:** [A01-BBL-01](#a01-bbl-01), [A01-BBL-02](#a01-bbl-02), [A01-BBL-06](#a01-bbl-06), [A01-SMK-01](#a01-smk-01), [A01-SMK-04](#a01-smk-04), [A01-SMK-05](#a01-smk-05), [A01-SMK-06](#a01-smk-06), [A01-PRU-01](#a01-pru-01), [A01-PRU-02](#a01-pru-02), [A01-PRU-03](#a01-pru-03)

**Agent 99 comparative research:** W06 (Network observations, readiness and semantic validity) · W09 (Diagnostic capture and evidence identity). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DB01-15 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L26) · [DB03-02 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L13) · [DC01-17 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L46) · [DF04-06 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L40) · [DF05-06 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L25) · [SDK12-08 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L41). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L280).

<a id="ac22"></a>

### AC22 — Exact build, dependency and artifact provenance

**Current conclusion.** Pin exact SDK, image, compiler, library archive/lock and generated flags. SDK defaults to GNU C++26 in inspected environment; explicitly verify effective GNU C++23 for original probes. R006 standalone cross-object, R012 SDK archive, R018 MQTT archive, R022 explicit Picolibc/Newlib ET_REL, R026 cJSON/WebSocket/mDNS archives are real partial evidence; none is a full product link. Historical upstream CI uses older SDKs and can regenerate locks. See build and dependency evidence below. No replacement implementation or dependency admitted.

**Traceability:** THM-SAF-012; THM-OPEN-009, THM-OPEN-010. **Acceptance:** OPEN. **Next evidence:** Exact SDK/toolchain/image and per-component flag verification; full product link, libc evidence and reproducible artifact provenance open.

**Agent 01 corroborating or complementary records:** [A01-BTT-02](#a01-btt-02), [A01-BTT-03](#a01-btt-03), [A01-BTT-06](#a01-btt-06), [A01-SMK-08](#a01-smk-08), [A01-PRU-04](#a01-pru-04)

**Agent 99 comparative research:** W11 (Configured build, dependency and ABI provenance) · W12 (Evidence admission, independence and acceptance). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (12):** [DB02-11 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md#L39) · [SDK-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L20) · [SDK-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L21) · [SDK-03 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L22) · [SDK-04 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md#L23) · [DF02-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L53) · [DF02-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L54) · [DF02-09 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L61) · [DF02-12 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md#L64) · [DF05-10 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L29) · [SDK12-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L34) · [SDK12-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md#L35). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L293).

<a id="ac23"></a>

### AC23 — Test separation and no-actuator research profiles

**Current conclusion.** Maintain research-only probes without app_main, executable application images, actuation or target operations. Original host and symbolic model checks differ from cross-compile, component archive, relocatable linkage, actual implementation, runtime, and qualified physical testing. Never sum unlike case counts or interpret these as firmware safety acceptance. Explicitly review eventual test profiles and scope boundaries.

**Traceability:** THM-SAF-001, THM-SAF-011, THM-SAF-012; THM-OPEN-001, THM-OPEN-005, THM-OPEN-009, THM-OPEN-010. **Acceptance:** OPEN. **Next evidence:** Keep no-actuator experiment separate; independently verify eventual profile exclusions and actual test tiers.

**Agent 01 corroborating or complementary records:** [A01-BBL-07](#a01-bbl-07)

**Agent 99 comparative research:** W11 (Configured build, dependency and ABI provenance) · W12 (Evidence admission, independence and acceptance). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (3):** [DB01-14 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L25) · [DB03-07 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L18) · [DF05-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md#L27). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L312).

<a id="ac24"></a>

### AC24 — Scope discipline and unverified feature requests

**Current conclusion.** Do not import feature requests or unnecessary modules from the replacement ecosystem. Post-print heat, unverified fan modulation, shared lighting and other unapproved scope remain excluded until explicit owner decision and independent evidence. No adoption of external hardware settings or implementation.

**Traceability:** THM-SAF-010, THM-SAF-011; THM-OPEN-001, THM-OPEN-002, THM-OPEN-007. **Acceptance:** OPEN. **Next evidence:** Unverified fan or post-print features remain excluded pending owner approval and physical capability evidence.

**Agent 01 corroborating or complementary records:** [A01-BTT-04](#a01-btt-04), [A01-SMK-01](#a01-smk-01), [A01-PRU-01](#a01-pru-01)

**Agent 99 comparative research:** W12 (Evidence admission, independence and acceptance). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (3):** [DB03-11 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L22) · [DB03-12 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L23) · [DF04-10 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md#L44). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L322).

<a id="ac25"></a>

### AC25 — Independent provenance, privacy and claim correction

**Current conclusion.** Historical evidence is retained, but superseded classifications are not active defects. Core #6 closed invalid; Breath #106 browser report resolved; R005 expected pad mismatch corrected 14 to 15; R009 equality boundary added; R019/R020 failed comparison methods superseded only by R022 explicit archive extraction; R024 pending superseded by R026 successful compile. R020's narrow TCP literal screen superseded for selected 04.x by Agent00 stage37. Preserve source identity, licensing, privacy and independent original work; do not claim independently staffed clean-room attestation.

**Traceability:** THM-SAF-012; THM-OPEN-010, THM-OPEN-008. **Acceptance:** OPEN. **Next evidence:** Corrected incidents, licensing and independent analyst/implementer review; keep raw third-party implementation and identifiers out of product inputs.

**Agent 01 corroborating or complementary records:** [A01-BTT-01](#a01-btt-01), [A01-BTT-03](#a01-btt-03), [A01-SMK-05](#a01-smk-05), [A01-SMK-08](#a01-smk-08), [A01-PRU-04](#a01-pru-04)

**Agent 99 comparative research:** W07 (Trust, authority and privacy) · W12 (Evidence admission, independence and acceptance). See [section F](#agent99-comparative-findings) for consolidated objectives and original provenance; no duplicate acceptance count.

**Historical Agent 02 source identifiers (6):** [DB01-17 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md#L28) · [DC01-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L37) · [DC01-18 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md#L47) · [DB03-08 (P0)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md#L19) · [SDK13-01 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L23) · [SDK13-02 (P1)](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md#L24). Full individual observations and qualifications: [Agent 02 domain register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/CONSOLIDATED-RESEARCH.md#L332).

<a id="provider-evidence"></a>

## C. Provider and auxiliary evidence — Agent 01

The following preserves all 31 provider-specific technical groups and source links from the canonical Agent 01 research file. References to original numbered sections refer to [Agent 01 Revision 04](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/CONSOLIDATED-RESEARCH.md); all host tests remain non-deployment evidence. Cross-domain associations appear in section B rather than re-stating common conclusions.

### Provider 3 — BIGTREETECH auxiliary ecosystem

#### 3.1 Archive, integrity and provenance

<a id="a01-btt-01"></a>

##### A01-BTT-01 — Organization scope

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-10 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

- The organization catalogue contains 195 distinct names, not file-level coverage. Additional screening includes 38 selected tree requests (37 completed trees and one empty repository) and a separate KNOMI firmware branch.
<a id="a01-btt-02"></a>

##### A01-BTT-02 — Image integrity and archive exception

**Evidence:** STATIC / OPEN · **Shared principle:** A01-ORTAK-10 · **Reference:** [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md).

- The initial 36 auxiliary application images totaled 53,160,624 bytes; the 30 missing SHA-256 calculations were subsequently completed. Fifteen additional images brought the shared historical archive to 57 distinct applications and 87,146,896 bytes: 51 auxiliary and six primary. XOR and embedded SHA-256 matched 57/57, strict image-end boundaries 56/57. The six primary images belong to AGENT 00 and are not counted again.
- The unexplained 5,840 trailing bytes in PandaSensePro 01.00.00.00 form a separate exception. Prefix digest matches; file signature, publisher identity and purpose of the trailing data remain unverified.
- Two combined recovery containers total 3,176,800 bytes; embedded applications match earlier archived applications or verified prefixes and are not new applications. A partition table does not verify physical flashing or rollback. Six release-only packages remain metadata-only.
<a id="a01-btt-03"></a>

##### A01-BTT-03 — Auxiliary code overlap

**Evidence:** STATIC / inference limitation · **Shared principle:** A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

- Directional 64-byte sampling includes SDK code: of 13,855 eligible blocks, 5,548 (40.04%) matched any of five auxiliary references, 8,307 (59.96%) matched none and 791 (5.71%) matched all five. Final multi-candidate algorithm: RGB 5,526, Jetpack 4,570, Lux 4,564, Lungs 1,285, Alarm 866 matches; supersedes RGB 5,525/Jetpack 4,569. These percentages are neither functional equivalence nor the manufacturer-specific application-code proportion.
- RGB Controller on the same C3/IDF5.1.4 combination is the strongest observed reference, followed by Jetpack V2 and Lux RGB. Cooler and Aura variants show lower overlap. No PCB mapping or thermal-control authority follows from this.

#### 3.2 Relevant sources and distinctions

<a id="a01-btt-04"></a>

##### A01-BTT-04 — Functional boundaries of auxiliary products

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-09 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

Vent, Lungs, Status and Knomi network/OTA/UDP/MQTT traces were examined; Vent documentation describes UDP/SSDP discovery. PandaPWR documentation describes command identity, full/partial state and integrity metadata. Bifrost broker traces do not establish a mandatory broker. SensePro schematics and Moonraker sensor mappings do not establish Breath hardware. PandaTouch IDF/PlatformIO display templates are not complete commercial firmware. The KNOMI Arduino firmware branch is open source, but correspondence to current PandaKnomi images remains unverified; separate Moonraker, Wi-Fi, mDNS, OTA, EEPROM and SHT4x functions were examined. Marlin/Klipper thermal supervision, AsyncElegantOTA error states and Pop Station Mini configuration consistency are conceptual references; hardware-specific and automatic-restart behavior is not transferred.

<a id="a01-btt-05"></a>

##### A01-BTT-05 — Asset compression and resource cost

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

Historical GZIP UI calculations: Status plain HTML 283,033 B versus compressed asset 62,952 B, difference 220,081 B; net image difference 205,440 B. Primary Breath 1.0.4→1.0.5 asset difference 170,635 B / image difference 171,216 B (99.66%), historical context only. Independent precompressed streaming assets were studied conceptually; no target heap/CPU measurement.

<a id="a01-btt-06"></a>

##### A01-BTT-06 — Upstream comparison

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07, A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md).

| Fork (at observation) | Ahead | Behind | Research result |
|---|---:|---:|---|
| RepRapFirmware | 1 | 5379 | Selected heater-modeling and independent-supervision concepts |
| Moonraker | 0 | 953 | Protocol behavior; no fork implementation transferred |
| ESP-Protocols | 1 | 673 | Older close-error patch; comparison with later upstream fixes, not runtime equivalence |
| FluidNC | 0 | 914 | Streaming assets and task architecture, not C3 resource measurement |

<a id="a01-btt-07"></a>

##### A01-BTT-07 — Field reports and independent test model

**Evidence:** FIELD REPORT / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04, A01-ORTAK-07 · **Reference:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

Issue #31 reports success at 1536 B and failure at 1792 B; exact boundary unverified. #32 reports successful AP reconnection; #39 mentions support-assisted rollback without a verified package/procedure. Twelve semantically equivalent 316–8192 B ASCII JSON inputs; 56/56 independent model cases. No actual WebSocket, device or hardware test.

<a id="a01-btt-08"></a>

##### A01-BTT-08 — Boundary of primary protocol research

**Evidence:** STATIC / OPEN · **Shared principle:** A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Reference:** [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

Historical primary-protocol reference: earlier 1.x MQTT, HA entity and Moonraker field inventory and 04.x BLE/BIQU Hub differences do not establish physical fault behavior. Proposed S01–S20 verification scenarios were not executed and must not be added to the test total.

Evidence: [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) · [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) · [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) · [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) · [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) · [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

<a id="a01-section-4"></a>

### Provider 4 — Bambu Lab

#### 4.1 Scope and capability matrix

<a id="a01-bbl-01"></a>

##### A01-BBL-01 — Catalogue and model capabilities

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-10 · **Reference:** [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md).

Metadata for 11 repositories; three trees containing 13,327 blobs (Studio 12,478, wiki 847, Handy 2). Wiki infrastructure and Handy tree limitations were recorded. Studio is AGPL-3.0; closed optional networking module not examined. Eighteen model IDs, 42 version-keyed records, base configuration 00.00.00.00. Thirteen chamber, 12 display and eight edit flags; N8 unknown. Two H2C identities remain distinct.

| Model ID | Label | Chamber | Display | Edit | Chamber/Aux fan |
|---|---|---|---|---|---|
| BL-P001 | X1 Carbon | E | E | H | E/E |
| BL-P002 | X1 | E | E | H | E/E |
| C11 | P1P | H | H | H | E/E |
| C12 | P1S | E | H | H | E/E |
| C13 | X1E | E | E | E | E/E |
| N1 | A1 mini | H | H | H | H/H |
| N10 | H3C | E | E | E | E/E |
| N11 | P3C | E | E | H | E/E |
| N2S | A1 | H | H | H | H/H |
| N6 | X2D | E | E | E | E/E |
| N7 | P2S | E | E | H | E/E |
| N8 | N8 | ? | ? | ? | ?/? |
| N9 | A2L | H | H | H | H/H |
| O1C | H2C | E | E | E | E/E |
| O1C2 | H2C | E | E | E | E/E |
| O1D | H2D | E | E | E | E/E |
| O1E | H2D Pro | E | E | E | E/E |
| O1S | H2S | E | E | E | E/E |

E/H/? retain the original presentation codes (E = yes, H = no, ? = unknown). They are selected desktop-source metadata flags only, not market availability, minimum firmware or physical capability. Version-dependent MQTT/AMS flags for X1/X1C, P1 and A-series were examined separately in stage 02/03 evidence. Actual authorized X1 Carbon LAN observation remains unavailable.

#### 4.2 Telemetry and version differences

<a id="a01-bbl-02"></a>

##### A01-BBL-02 — Telemetry sources and state schema

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Reference:** [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md).

- Legacy chamber and newer packed chamber/bed fields were examined together; desktop application prioritizes newer fields. The independent model rejects conflicting same-frame observations. Nozzle identity, chamber, bed, fan gear/airduct and dryer are distinct. Fan gear is not physical RPM. HMS four-part attr and code/severity use separate namespaces; unknown severity remains unknown.
<a id="a01-bbl-03"></a>

##### A01-BBL-03 — Full state, delta and session

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md).

- push_status full/delta baseline and recovery paths differ; missing fields may be inherited from an older snapshot. Recovery-failure counter and resynchronization are visible in source; actual transport ordering guarantees are not assumed. Numeric states 0–11 differ from legacy text labels; completion, error, stop and transitions are distinct.
<a id="a01-bbl-04"></a>

##### A01-BBL-04 — Readiness and receipt time

**Evidence:** CANDIDATE / isolated arithmetic · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- **CANDIDATE:** v01.10.02.64, v02.00.00.95 and pinned Studio source contain inconsistent elapsed-time subtraction direction and microsecond/millisecond comparison in is_info_ready. Isolated arithmetic was verified, not a reproduced full-application fault. parse_json may update receipt time before data validation. Consolidated under shared principles 02–04.
<a id="a01-bbl-05"></a>

##### A01-BBL-05 — Connection and authorization

**Evidence:** STATIC / FIELD REPORT · **Shared principle:** A01-ORTAK-04, A01-ORTAK-08 · **Reference:** [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json).

- Historical desktop connection intervals of 30/15/3/5 seconds are not physical safety time limits. Supported monitoring and manufacturer permissions remain intact. Five field reports in stage 02 distinguish discovery, authorized connection, data baseline and video capability.
<a id="a01-bbl-06"></a>

##### A01-BBL-06 — HMS resource inventory

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07 · **Reference:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- HMS inventory: 378 files / 214,358,669 B (149 JSON, 228 PNG, one JPG). Three JSON files were read for shape/metadata; dictionary contents were not imported. Desktop localization assets, including the Turkish dictionary, are not transferred to the embedded target.

#### 4.3 Host prototype

<a id="a01-bbl-07"></a>

##### A01-BBL-07 — C++23 host projection experiment

**Evidence:** SYNTHETIC / HOST · **Shared principle:** A01-ORTAK-02, A01-ORTAK-07 · **Reference:** [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

Independent C++23 limited-ASCII complete-buffer projection; cJSON and jsmn licensing, allocator and token sources reviewed conceptually without dependency selection. Research bounds: 32 KiB input, depth 12. Not general JSON, Unicode, unknown duplicate-key rejection, streaming parsing, new packed fields, MQTT/TLS or freshness implementation. 288 distinct cases passed in both ASan/UBSan and optimized GCC13.3 builds; 6×10,000 host experiments. Output 24 B, parser 48 B; compiler stack estimates 96/240/32/96 B for separate functions, excluding input buffer and full call stack. No target resource-saving claim.

Evidence: [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) · [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) · [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) · [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) · [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

<a id="a01-section-5"></a>

### Provider 5 — Klipper and Moonraker (upstream)

#### 5.1 Sources and thermal architecture

<a id="a01-klp-01"></a>

##### A01-KLP-01 — Source provenance and thermal layers

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-05, A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md).

Two repositories with 7,987 listed blobs; BIGTREETECH Klipper fork 797 behind, zero ahead in selected upstream comparison. Forty-one source references / 36 distinct paths matched pinned trees, not a full content/semantic audit. Host regulation, heat-rise/error supervision, MCU interval control and scheduled outputs are separate layers. PID derivative/integral limiting, Steinhart-Hart/beta and ADC interpolation reviewed conceptually without transferring calibration or coefficients. A watchdog task is not an independent hardware thermal cutout.

<a id="a01-klp-02"></a>

##### A01-KLP-02 — Observation and numerical-precondition candidates

**Evidence:** CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-07 · **Reference:** [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md).

**Deduplicated static candidates:** (a) stale get_temp may return zero while get_status exposes cached values, potentially affecting heater_fan; (b) truthiness may omit an exact-zero aggregate; (c) ADC reference difference/calibration slope has a nonzero-divisor precondition; (d) host-temperature exceptions may leave cached zero and stop the timer; (e) controller_fan callback count differs from elapsed time; (f) pulse/tachometer and scheduled-output queue bounds/age remain uncertain; (g) isolated amplitude/period arithmetic preconditions in PID calibration. Not reproduced full-application faults. References: klipper-01–04.

#### 5.2 Protocol and time

<a id="a01-klp-03"></a>

##### A01-KLP-03 — Native API and Moonraker subscription

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md).

Native Klipper Unix-socket ETX JSON framing differs from Moonraker WebSocket/HTTP object queries. Request-ID responses may arrive out of order; changed fields, explicit null and full queries differ. Event time is remote monotonic, not physical sample time. Current Moonraker reference describes persistent WebSocket/Unix subscriptions, replacement of previous subscription and cancellation with an empty object; historical HTTP-associated connection notes do not establish current HTTP subscription support. Selected upstream path obtains a new query and filters for the caller; cache exclusions do not erase the caller result. U1 difference recorded once in Section 6.3.

<a id="a01-klp-04"></a>

##### A01-KLP-04 — MCU time, samples and job metadata

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Reference:** [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md).

MCU scheduling/shutdown and 32-bit clock/sequence wrap distinguish half-range ambiguity, reset and rollover. ADC batched sample time, count, overflow and bulk-queue session reset are separate; command acknowledgment does not guarantee reverse-direction sample delivery. Native regression harness requires dictionary/platform tooling and was not executed. Print_stats depends on virtual_sdcard configuration; idle_timeout activity is not a print job, and layer fields are optional. Sensor extrema are since host start, not a time-window statistic. Normalized fan speed and tachometer RPM differ; RPM is null without configured tachometer. 190/190 synthetic records; no actual network/target test.

Evidence: [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) · [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) · [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) · [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-6"></a>

### Provider 6 — Snapmaker

#### 6.1 Model and interface families

<a id="a01-smk-01"></a>

##### A01-SMK-01 — Inventory and model families

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-06, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md).

Catalogue of 42 repositories; stage 01 seven trees with 11,256 blobs; stage 04 six additional trees with 8,602; stage 05 U1 Fluidd 815; stage 09 five additional trees with 2,335. Stage inventories, not a unique-content total. All 65/65 prior source records matched 63 distinct pinned paths / 14 snapshots.

| Family | Source-observed path / toolhead | Important distinction |
|---|---|---|
| Original / Original extended Z | Legacy text serial, single nozzle; laser/CNC options | Authorized physical access and Original LAN support unverified |
| A150/A250/A350 | SM2 legacy and module-dependent SACP | Distinct single/dual nozzles and active laser/CNC toolhead |
| Artisan | SACP TCP/serial, dual zone, different dual-nozzle modules | Second bed zone is not chamber air |
| J1 | SACP IDEX | Separate nozzles; selected enclosure fan/door fields unsupported |
| U1 | Own Klipper/Moonraker/Fluidd variants | Same API naming as upstream, different cache/field behavior |
| Ray | Laser source metadata | Outside FFF scope |

#### 6.2 SACP/SSTP and module observations

<a id="a01-smk-02"></a>

##### A01-SMK-02 — Protocol and temperature-source distinction

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-08 · **Reference:** [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md).

SACP documentation and TS/Java receivers compared with J1/Artisan controller records. The 13-byte SACP header differs from older 8-byte SSTP header; length/checksum/integrity contracts are separate. Scaled-integer temperatures, signed/unsigned target differences and zone/extruder identities pinned in source; no actual packet/ABI validation. Internal SM2 bus uses high-byte-first and tenths-scale measurement; not LAN protocol. J1 has one bed zone with signed target; Artisan conditional second zone, unsigned target and mode suffix. J1 hotend subscription reports each nozzle separately. Placeholder zero without enclosure measurement support is not a measurement. Drybox and motherboard temperatures are distinct sources.

<a id="a01-smk-03"></a>

##### A01-SMK-03 — Framing and result-processing candidates

**Evidence:** CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-04, A01-ORTAK-07, A01-ORTAK-08 · **Reference:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

**CANDIDATE groups:** TS/Java request sequence bounds and zero-ID selection differ; decoding before result gate, unmatched ACKs, bounded time/capacity evidence and pending cleanup remain uncertain. Potential missing minimum-length guard in Java screen receiver; Cura plugin candidates concern integrity checking, fragmented reads and duplicate dispatch conditions. Untested source-level possibilities, not reproduced protocol faults or vulnerability claims. CRC is not authorization. Detailed source identities/data formats are in stage 01/02/04/09 evidence.

<a id="a01-smk-04"></a>

##### A01-SMK-04 — Legacy module and screen states

**Evidence:** STATIC / CANDIDATE · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Reference:** [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md).

SM2 screen coarse status 0 folds multiple states together; 3/4 supply work/pause context; responses may be suppressed during upgrades. Conditional second-nozzle field writing is a candidate. Luban defaults to extruder/IDEX and first bed zone; missing right nozzle converted to zero, module key/index confusion and repeated module arrays are static candidates. Shared ID13/revision heuristics are not device-capability proof. MotherBoardTemperatureInfo reparse/shared mutable reference is a candidate. Fan and door are separate; feedback/sentinels and asymmetric door-validation ranges examined without adopting manufacturer physical settings.

#### 6.3 U1 differences (combined with upstream evidence)

<a id="a01-smk-05"></a>

##### A01-SMK-05 — Scope of U1 variants

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md).

Among 161 selected Klipper Python paths, 24 matched, 103 had different blobs, 34 absent from comparison tree. Among 39 Moonraker paths, eight matched, 26 differed, five absent. GitHub fork metadata false; ancestry unproven. U1 machine_state has 15 distinct numeric states, separating job/maintenance/action; purifier preheat/cooling/hot-chamber and optional external sensor/RPM distinct. ADC current None and calibration metadata do not verify physical power. Stale-temperature/zero behavior is covered by shared principles 02–03, not counted again against Klipper.

<a id="a01-smk-06"></a>

##### A01-SMK-06 — U1 cache and missing fields

**Evidence:** STATIC / FIELD REPORT / CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md).

**Single consolidated cache finding:** covered U1 subscription may return older cached fields with latest global eventtime; config/settings exclusions may cause missing fields. Selected upstream path obtains a new query. U1 issue #5 supports the conditional mechanism as a field report, not reproduced failure. Stage 03, stage 06 and Moonraker contract review corroborate the same finding. Job disconnect→error and string-identity comparison are candidates; system/motion exception namespaces distinct. Fluidd ordinary-update coalescing may leave final pending update waiting without new messages; chart/default, monotonic and wall-clock semantics differ. Missing RPM documentation does not establish runtime RPM absence.

#### 6.4 Original, field reports and release metadata

<a id="a01-smk-07"></a>

##### A01-SMK-07 — Original connection path and field evidence

**Evidence:** STATIC / FIELD REPORT / CANDIDATE · **Shared principle:** A01-ORTAK-01, A01-ORTAK-04, A01-ORTAK-08, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md).

Luban 4.8.2→4.9.0 detector-path change established; timeout binary fallback, short markers and completion are static candidates. Causality of regression #2435 unproven. Port opening, protocol hint and application readiness differ. Numerical validation in Marlin text parser is a candidate; startup/close command sequences not transferred. DHCP/name and model advertisement are not definitive identity. Ten field reports (#1824, #2382, #2435, #2467, #2189, J1 #1, Artisan #1, U1 Moonraker #5, U1 Klipper #15/#18). Preview/live, missing/zero ETA, permission denial/transient connection errors remain distinct. Normal U1 control-binary/PIN authorization preserved.

<a id="a01-smk-08"></a>

##### A01-SMK-08 — Release metadata and documentation limits

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

EN/CN metadata agreement: Artisan V2.8.1_20260626, SM2 V1.21.0_20260213, J1 V2.8.0_20251217. Release metadata is neither binary nor minimum-support proof. Toolhead/firmware metadata and conditional temperature reporting examined. Luban-test: 26 selected paths, nine identical, 17 different, zero unique. 333/333 synthetic model records; no actual network, serial, ABI or device validation.

Evidence: [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) · [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) · [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) · [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) · [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) · [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) · [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) · [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) · [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-7"></a>

### Provider 7 — Prusa

#### 7.1 Provider distinctions and scope

<a id="a01-pru-01"></a>

##### A01-PRU-01 — Catalogue and provider distinctions

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-10 · **Reference:** [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md).

Eighty-six repository names in one catalogue page; five priority trees with 22,082 blobs, two SDK/Connect trees with 7,533, two Slicer/FFF trees with 7,023, two MMU/SL1 trees with 2,438. Selected source scope complete, not full content audit of all 86 repositories. Archive coverage and historical gap managed separately under A01-GAP-01.

| Provider | Observed information | Limitation |
|---|---|---|
| Buddy firmware embedded PrusaLink | Local HTTP status/info/job/storage, active nozzle/bed/fan RPM | Selected status renderer has no chamber or physical sample-age field |
| Python Prusa-Link | MK2.5/MK2.5S/MK3/MK3S/MK3S+; pinned README minimum firmware 3.14.0 | Bridge-specific documentation; not generalizable to modern embedded Link |
| Self-hosted Prusa Connect | Server/driver/device/tool metadata, state/events | Separate provider; not merged with embedded Link |
| Home Assistant | Connect server integration, per-head sensors/state | One printer may appear in two integrations; UI entity is not measurement |
| PrusaSlicer / FFF presets | Host selection and profile catalogue | Presets and connection tests do not establish actual API/firmware support |
| MMU / SL1 | Separate accessory firmware / SLA system image | Not an FFF chamber-data provider |

#### 7.2 API, identity and job state

<a id="a01-pru-02"></a>

##### A01-PRU-02 — Local API, temperature and version semantics

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05 · **Reference:** [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md).

v6.0.0, v6.2.0, v6.3.0, v6.4.0 and pinned Buddy master: 20 path/blob records, 18 distinct pairs; v6.2/v6.3 status renderer and basic_gets identical. Four distinct renderers retain basic fields; flow originates from selected virtual tool in master, active hotend in earlier versions. Optional job/time; invalid remaining time omitted. No job may return HTTP 204; error response is not evidence of no job. Legacy tool0 is physical nozzle zero, status reports active nozzle; multi-nozzle differences may be legitimate. Storage shape Buddy object vs bridge list. **Version server field:** lwIP/network stack in Buddy, package version in Python bridge; same key, different semantics. Connect internal parameters (including some chamber/filtration) do not establish local Link exposure; selected path may substitute zero for missing chamber value. Prusa-Link cache/adaptive cadence merge omitted values; receipt time is not physical sample age.

<a id="a01-pru-03"></a>

##### A01-PRU-03 — Job, tool and server observation identity

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-06 · **Reference:** [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md).

Bridge separates base/print/override states and reported state, plus initial/recovery/ending job identity; external labels do not expose every internal state. Firmware model spelling, normalized profile and aliases distinct; XLP/3.1.1→XL+ source metadata. Historical flat tool model partially superseded by head/feeder tree; selected head differs from loaded slot. Connect SDK timestamp envelope is not physical sample time. Home Assistant null patch may remove path; head-zero fallback is not physical selection proof. Telemetry notifications have no replay offset; durable state cursor does not establish measurement completeness. Printer status, job, accessory, optional storage and UI fallback separate.

#### 7.3 Field and release evidence

<a id="a01-pru-04"></a>

##### A01-PRU-04 — Field reports, releases and profile metadata

**Evidence:** STATIC / FIELD REPORT · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-10 · **Reference:** [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md).

Buddy #4459/#5313 request chamber/filtration telemetry; #5570 reports INDX per-tool identity limitation, #5555/#5193 application connectivity loss. Link #1044 closed by redirection; #1032 delays/BUSY, #1024 missing temperatures, #1036 accessory support. Nine issue bodies and 43 comments returned across six threads; selected comments reviewed. PR #5194 chamber-status proposal unmerged at observation. Link PR #1009/#1080 merge commits in pinned master ancestry but not 0.8.1 tag ancestry; 0.8.2/v0.8.2 refs did not resolve. Merge, release, installed version and actual device result remain distinct. Prusa stage 08: 59/59 earlier path/blob records matched, 51 distinct paths / 10 snapshots. Stage 09 verified seven sources; preset index 413 version lines, first listed profile 2.5.20, minimum slicer 2.9.6, not firmware API minimum. Slicer optional-storage HTTP error tolerance and server-list success do not establish observation success. 124/124 synthetic model records; no device test.

Evidence: [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) · [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) · [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) · [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) · [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) · [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) · [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) · [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) · [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="quantitative-evidence"></a>

## D. Quantitative evidence, tests and corrected historical measurements

### D.1 Agent 01 test ledger

#### A01-VER-01 — Test result ledger

| Area | Test files | Passing synthetic records |
|---|---:|---:|
| BIGTREETECH auxiliary | 1 | 56 |
| Bambu Lab | 3 | 165 |
| Klipper | 4 | 190 |
| Snapmaker | 9 | 333 |
| Prusa | 5 | 124 |
| **Total** | **22** | **868/868** |

Latest verified cumulative CI: [51480056533](https://github.com/decopa-eng/THERMION/actions/runs/51480056533), zero warning lines. Separate stage 04 Bambu host CI: [51467644201](https://github.com/decopa-eng/THERMION/actions/runs/51467644201), 288 distinct cases passed in both configurations. Not 288+288 distinct cases; no combined unique-test total without cross-suite equivalence/deduplication evidence against the 868 records. Earlier 411/744/775/... checkpoints are cumulative. Latest ledger verifies no duplicate test names within each of the 22 files, not semantic uniqueness across suites.

### Agent 02 quantitative and provenance evidence — Quantitative and provenance evidence (consolidated)

#### 1. Upstream identity and dependency lineage

| Source | Pinned identity / result |
|---|---|
| DragonBreath main | `274acfdf8c6f62ed824bed2ef599a38176dcf3dc`, tree `b48964c1f32e00e0c0520e376295302f3f087eb9` |
| DragonCore main | `cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee`, tree `39b6aa9e96dcec03254cd94ca4a36b998092671e` |
| Primary OEM repository | bigtreetech/Panda_Breath, `2b9596864c24d57048f6ae2f8554dceb617c3241` (Agent 00) |
| Core v0.35.2 / v0.36.0 | `13fb3dba9f9f2ee8edf97e9d92dbafd3b9ee447b` / `309a2451f53c5f7aa67bda18274625847352b3cc` |
| Core intermediate commit | `4b24f79e9da316813a1da54388ea16170c2de68b` |
| Core PID subtree | `98881fed5c2ab3b62ea8e7e6b6cf77e955340768`; absent at v0.28.0/v0.28.2, unchanged in inspected later snapshots |
| Core head manifest inventory | 14 components; 14/14 declare MIT and IDF >=5.3; nine version 0.35.3, four 0.1.0, one 0.1.2 |
| Breath head manifest | 11 Core component references, nine v0.36.0 tag and two head commit refs; no exact dependencies.lock filename found in complete tree |
| Core test lock | IDF5.3.1, websocket1.8.0, LED strip2.5.5, mDNS1.11.3; CI regenerated format 2.0.0 to 1.0.0, same resolved versions, regenerated hashes not verified |
| Breath v1.1.22 release CI | IDF5.3.5, websocket1.9.0, mDNS1.16.1; LED strip version not established |

R001 public research: 11 documents and 10 issues. R002 inventory: 61 releases, 137 issue/PR records. R007 Core inventory: 151 tree entries, 14 component directories, 79 issues/PRs, zero releases at that snapshot. These overlapping inventories are not additive counts. Shared OpenVent/DragonBreath/DragonCore lineage is not independent corroboration. R008 exact component and release evidence: [JSON](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/dragon-family-02-evidence.json); R023 [manifest/lock audit](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/dependencies-r023.md). Four Breath releases inspected: v1.1.19 `f311a22c39a3e3aef92d10f0f6c3f2d5d63e02b9`, v1.1.20 `40f2d9f8cda35ade95b8fa81d8aeac7eb2a3b7f2`, v1.1.21 `1a3dd048d76492f5db6d35525b307b228f0a0471`, v1.1.22 `a5d9414a3cbf49f934ad9ec0305f592f07643291`. Three measured upstream app sizes 1168768, 1170512, 1181056 B; partition 1966080 B; free 797312, 795568, 785024 B. Bootloader 21536 B. These upstream image sizes are not a THERMION build or live RAM measurement.

#### 2. Official SDK and reproducible build evidence

SDK6.1.1 pin `051e4c4eb20346e043cdd47bc388fde75ff8af63`; GCC15.2.0 Espressif esp-15.2.0_20251204, toolchain archive SHA256 `ace5aae6afe98f754947be043d40173e2e22ace57754b11a394b7238eefa01cf`; Docker image digest `sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91`. Picolibc manifest version 1.8.10. SDK default GNU C++26; actual probes assert C++23 macro 202302 and effective final flag. Target SDK lwIP gitlink `c6f2f878e7b0f86033214b85547d579be43351e3`, mbedTLS `ce3f3485a121c100f58f36d700cb35b060f6e866`. Official JSON and MQTT moved to managed components in IDF6.0.

| Experiment | Actual outcome | Limitation |
|---|---|---|
| R006 run [51475767351](https://github.com/decopa-eng/THERMION/actions/runs/51475767351) | Host GCC14.2 O0/O2/Os, UBSan no finding; target cross object TEXT32/DATA0/BSS0, no undefined symbols | Standalone cross, not SDK component link. First run 51475704721 failed exact macro with GCC13.3. |
| R012 run [51478734960](https://github.com/decopa-eng/THERMION/actions/runs/51478734960) | 835 Ninja steps; SDK component archive, probe TEXT16/DATA0/BSS0, no undefined symbols | Picolibc configuration only, no final link. |
| R018 run [51483108018](https://github.com/decopa-eng/THERMION/actions/runs/51483108018) | MQTT1.2.0 resolved and built; 1011 actions, probe TEXT6 | Main MQTT archive TEXT19516, excludes separate message/outbox archives. |
| R022 run [51486524137](https://github.com/decopa-eng/THERMION/actions/runs/51486524137) | Distinct explicit Picolibc and Newlib ET_REL objects, map/hash evidence | Not full SDK default linker, no runtime. |
| R026 run [51488389919](https://github.com/decopa-eng/THERMION/actions/runs/51488389919) | cJSON, WebSocket, mDNS exact resolved versions; 1022 actions, probe TEXT6 | Component compile only; no actual product dependencies admitted. |

R019 run 51485127033 failed because default archive lookup selected identical libc; R020 run 51485615813 failed because an executable linker script was injected into the relocatable link. R022 corrected both by explicit archive resolution and ET_REL extraction. Both initial failures remain recorded, not SDK defects.

| R022 explicit partial object | TEXT B | DATA B | BSS B | Sum B |
|---|---:|---:|---:|---:|
| Picolibc | 378 | 0 | 4 | 382 |
| Newlib | 813 | 0 | 0 | 813 |

Same 100 B original probe; 435 B / 53.51% lower TEXT for this two-function experiment only, BSS +4. Newlib retains unresolved __getreent; Picolibc no undefined symbols printed. Picolibc archive SHA256 `586c29ebc3968fabe65aec8253db372b016edf3bf79986e8a87ceed61633d07c`; Newlib `233ba870ed9e95f1f665541be24e4492ace40d41c0f263eaf91adb996d574442`. Map evidence and member identities in [R022 evidence](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent02/libc-r022-evidence.json). No full firmware Flash or RAM saving claim.

| Official managed candidate | Exact resolved version | Archive TEXT | DATA | BSS | Result |
|---|---|---:|---:|---:|---|
| MQTT | 1.2.0 | 19516 | 0 | 0 | R018 PASS (main archive only) |
| cJSON | 1.7.19~2 | 14171 | 12 | 23 | R026 PASS |
| ESP WebSocket Client | 1.9.0 | 12472 | 0 | 0 | R026 PASS |
| mDNS | 1.16.0 | 88869 | 48 | 4150 | R026 PASS |

Observed component lock hashes: MQTT `ffe3c2866ca7c7db72b93ce6103026036ad21f6fa6efe03ae68d054f2cc4e18d`; cJSON `e788323270d90738662d66fffa910bfe1fba019bba087f01557e70c40485b469`; WebSocket `5a1afd42ebf82269a50245fcc163c69e1b71b3c9d920836d8ddcc47cbadac398`; mDNS `b45092fd24df8389889e42e2c23aa9490bd4edf763cf912f3db8a4047733da4d`. Registry lock evidence, not independent package digests. mDNS1.16.1 metadata not retrieved/tested; 1.16.0 selected for experiment, not product. cJSON duplicate keys, first-match lookup, default trailing input handling, unsupported embedded NUL, global allocator hooks require an independent acceptance layer. Archive section sums include members possibly discarded in final link; no runtime budget inferred.

#### 3. Historical OEM resource reconciliation (Agent 00 evidence, Agent 02 cross-audit)

| Version | File B | Mapped flash B | File-backed internal RAM B |
|---|---:|---:|---:|
| 1.0.1 | 1123136 | 1056152 | 66860 |
| 1.0.2 | 1122560 | 1055576 | 66860 |
| 1.0.3 | 1318176 | 1251120 | 66936 |
| 1.0.4 | 1347680 | 1280596 | 66960 |
| 1.0.5 | 1176464 | 1109380 | 66960 |
| 04.00.00.02 | 1233184 | 1153300 | 79772 |

R015: other 4 B each, overhead 120/120/116/120/120/108 B; 6/6 reconcile. 1.0.4→04.x file -114496, flash -127296, internal file-backed RAM +12812. 1.0.4→1.0.5 file -171216, DROM -170424, IROM -792. UI plaintext 212139 vs gzip41504 B correlated (not causal proof). 22 direct task-create sites per selected family, 14/16 known stack requests sum47616/58880 B; 8/6 unknown, no simultaneous stack RAM inference. Nine exact-name matches, four stack changes, NVS priority change, no measured starvation.

| Resource area | Latest selected evidence | Boundary |
|---|---|---|
| MQTT R016 | Historical Bambu/cloud stack+buffer requests 7680/8192 B, buffer sums 4608/4096 B; selected literal objects 432 B; outbox limits 0/8192 | Configuration requests, zero not a finite budget; no peak heap. |
| Wi-Fi R018 | Six images selected static RX10/TX16, dynamic RX32, BA6; illustrative 26×1600=41600 B | Approximate historical requests; no active power mode or actual driver memory. |
| Outbox R018 | 40 B metadata per selected item plus payload, nominal expiry30000 ms | No measured reclamation deadline, not inbound freshness. |
| lwIP R019–R021 | TCPIP mailbox32, stack3584, priority18; selected mailbox storage128+8=136 B; six-slot per-netconn receive mailbox | Excludes control block, allocator, pointed-to objects; no extra task count. |
| TCP R021 | 04.x PCB208 B, selected initial send/receive/advertised receive5760, initial MSS536 | Legacy window initialization and negotiated runtime unresolved. |
| Pbuf R021 | 18 descriptor sizes, four roles corroborated; pool1532=16+1516 B, selected partial-chain cleanup | Not pool counts, reserved memory or leak-free execution. |
| TLS R024 | Six images selected input16717/output4429 B, sum21146; 04.x handshake220+152+592=964, five requests22110 B | Not simultaneous allocation, peak heap or exact cipher/config; conditional reuse. |
| Crypto R025 | Six-image literal totals AES55/SHA43/RSA10/DS24; 04.x linked hardware paths; initial allocator mask2052 = internal+8-bit | Counts not utilization; runtime binding, ECC, actual allocation and CPU/power unknown. |

Official target SDK lwIP defaults (R020) sockets10, TCPIP mailbox32, send/receive5760, TCP RX/accept/UDP RX mailbox6, TCPIP stack3072: defaults only. Target TLS default asymmetric content lengths16384/4096, dynamic buffers disabled, conditional release of certificate/config data requires re-registration before later handshake. Historical selected record overhead333 is compatible with reference arithmetic but exact compiled macros unknown. TLS context retirement and error tracker read/clear, cryptographic DMA and capability allocations need runtime verification. No authentication weakening or historical configuration adopted. R014/R015 PM/timer contracts distinguish actual clock, lock, sleep and callback ownership from requested policy. Evidence files are pinned in section 6.

#### 4. Original research tests and coverage units

All rows are distinct evidence tiers and may overlap conceptually. Do not add unlike coverage units or count reruns as unique firmware tests.

| Stage | Actual research checks | Result / limitation |
|---|---|---|
| R003 | 4096 authority combinations, 198 residual-energy combinations, 20 bias pairs | 3 checks PASS; 96 positive post-off slope witnesses, 8 hidden bias cases |
| R004 | 22 pin IDs, 8 strap combinations, 301 abstract cases | 5 checks PASS; no physical mapping |
| R005 | 4096 histories, 7 divider points, 15 pad pairs | 5 checks PASS; expected mismatch count corrected from 14 to 15 |
| R006 | 32768 event sequences, 163840 transition evaluations per host run; 256 pad inputs and 64 predicates | Host/cross PASS, no hardware |
| R007 | 632 symbolic authority/history/UI cases | 3 checks PASS |
| R009 | 585 thermal/filter cases, 294912 simulation steps | 2 checks PASS; dimensionless, equality grid expanded |
| R010 | 49152 occupancy cases, 270 queue scenarios, 8640 steps | 2 checks PASS; not real allocator/scheduler |
| R012 | 16807 sequences, 84035 transitions | PASS; 5898 retirements, 1966 notify failures, 30117 unowned retire attempts blocked by construction |
| R013 | 16 storage classifications, 64 OTA flag combinations | 2 checks PASS; symbolic only |
| R016 | 23 explicit observation fixtures, 7 selected mutations | 23/23 and 7/7 PASS; 184 executions |
| R017 | 28 explicit byte fragment fixtures, 7 selected mutations | 28/28 and 7/7 PASS; 224 executions; 255 partitions/1024 fragment checks |
| R018 | 17 diagnostic queue fixtures, 6 selected mutations | 17/17 and 6/6 PASS; 119 executions |
| R019 | 18 configuration fixtures, 5 selected mutations | 18/18 and 5/5 PASS; 108 executions |
| R021 | 14 ownership-token fixtures, 5 selected mutations | 14/14 and 5/5 PASS; 84 executions |

R014/R015/R020/R021/R024/R025 arithmetic/traceability reconciliation is not a new firmware test suite. R018/R021 simulated allocation failures are not real allocator fault injection. R021 custom cleanup count does not verify actual domain routing or ABA/reused identities. Mutation detection limited to chosen variants. No production safety claim.

### Agent 02 corrected or superseded records — Corrected or superseded records

| Historical item | Current interpretation |
|---|---|
| Core issue #6 | Closed invalid, comparison artifact; not confirmed Wi-Fi migration defect. |
| Breath issue #106 | Reported successful with another browser; no demonstrated firmware lockout or rollback defect. |
| Upstream PID vs on/off comparison | Unmatched configuration/plant/duration; no winner established. |
| R005 pad mismatch expected 14 | Corrected to 15 and rerun PASS. |
| R009 earlier odd-only grid | Expanded to include exact equality. |
| R014 physical evidence label | Upstream/physical evidence category, not independent THERMION physical validation. |
| R020 unresolved TCP literal screen | Agent00 stage37 included compressed C.LUI; selected 04.x initial values supported, legacy values unresolved. |
| R019/R020 libc experiments | Both FAIL by method; R022 actual distinct explicit archive extraction PASS, not full link. |
| R022 TLS allocation uncertainty | R024 cross-audit six selected record requests, not measured peak; R025 resolves initial allocator binding, not runtime. |
| R024 pending official components | R026 actual log verifies three candidate archives PASS. |
| Prior handoff file | Historical at R021 after blocked update; R022–R026 and this consolidated file provide continuity. No retry of blocked write. |

### Shared CI evidence reconciliation

Agent 02 owns the SDK experiment receipts. Agent 99's existing record also references runs 51478734960, 51483108018, 51485127033, 51485615813, 51486524137 and 51488389919. These are the same run identities, not six additional experiments; the failed R019/R020 methods remain recorded. The independent Agent 99 experimental register is linked in section F, not summed with these results. No tests, builds, device operations or physical measurements were executed by this editorial consolidation.

<a id="open-gates"></a>

## E. Open gates, corrections and evidence responsibilities

### E.1 Canonical safety and acceptance disposition

All 14 draft THM-SAF requirements remain draft and all five P0 deployment gates THM-OPEN-001–005 remain open. THM-OPEN-006–010 remain evidence/admission work; THM-OPEN-011 is outside this research merge. See the authoritative [backlog](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/open-issues.md). Neither the targeted research-complete labels nor the actual isolated compilation results close a product acceptance domain.

| Consolidated open item | Status | Canonical evidence / next responsible evidence |
|---|---|---|
| Historical Prusa stage 02 archive (A01-GAP-01) | ARCHIVE-INCOMPLETE, not a general GitHub write blocker | Authorized verified recovery only; no reconstruction of blocked material |
| Real printer interoperability (A01-GAP-02) | UNVERIFIED | Authorized provider-specific observations and independent review; Agent 01 |
| Target build and runtime (A01-GAP-03, AC19/22/23, THM-OPEN-009) | PARTIAL | Agent 02 R006/R012/R018/R022/R026 isolated evidence exists; full SDK link, runtime and measured resources open |
| Physical safety (A01-GAP-04, THM-OPEN-001–005) | OPEN-P0 | Qualified board, metrology, protection and recovery evidence; no gate closed |
| Prusa 0.8.2 provenance (A01-GAP-05) | PUBLIC-CHANNEL-CHECK-COMPLETE / PROVENANCE-UNRESOLVED | Source-reported release/catalogue/package cross-check; actual authorized artifact/build identity missing |
| Independent clean-room and license admission (A01-GAP-06, AC25, THM-OPEN-010) | OPEN | Mandatory analyst/implementer separation, independently reviewed behavioral handoff, original implementation provenance, licensing and confidentiality; no reference firmware copying or adaptation |

#### A01-GAP-01 — GitHub write capability and Prusa 02 archive

**Distinction:** Later write failures were resolved and subsequent Prusa/consolidated research records committed successfully. No active general GitHub write blocker remains. The original stage 02 write did not complete; no corresponding `prusa-02` file was found in tree `c74bcae705151c35646f10e6622163e110883028`. Earlier [triage record](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent01/blocker-triage-01-evidence.json) documents the same gap. It is not a mandatory prerequisite for new integration work; retained as a historical archival gap. Stage 02 archival recovery requires authorized, verified evidence. Blocked material was not reconstructed, security controls not bypassed, no tests added. Targeted Prusa discovery remains complete.

#### A01-GAP-02 — Actual printer support

Authorized Bambu X1C LAN observation; configured Klipper objects; Snapmaker Original serial and other model/dialect validation; Prusa installed provider/firmware. Acceptance requires actual authorized observations and independent assessment. Source research alone is insufficient.

#### A01-GAP-05 and 06 — Release provenance and clean-room acceptance

**A01-GAP-05 — Distribution provenance follow-up (2026-12-24; static metadata, no artifact execution).** This follow-up complements the existing Prusa stage 08 ancestry record and does not reconstruct the missing stage 02.

| Distribution surface | Observed result |
|---|---|
| [Official GitHub releases API](https://api.github.com/repos/prusa3d/Prusa-Link/releases?per_page=100) | Seven release records returned; newest published stable release is 0.8.1 (2024-07-02T06:47:26Z); no 0.8.2 record in this response. |
| [Official Raspberry Pi Imager catalog](https://prusa3d.github.io/Prusa-Link/prusalink.json) | Both single- and multi-instance image URLs reference 0.8.1, dated 2024-06-28; both compressed download lengths match GitHub asset metadata. |
| [Official Python package listing](https://pypi.org/project/prusalink/) | Latest listed version 0.8.1, published 2024-06-28; two release files, no provenance attestation displayed. |
| [Official repository branches API](https://api.github.com/repos/prusa3d/Prusa-Link/branches?per_page=100) | 22 branches returned; master matches previously pinned `f9c30a56109688ed5669c430b9dd2a595d57adf9`. No branch named 0.8.2 in the response. Tags API request not accepted by connector; no independent claim of exhaustive tag inventory. |
| [Issue 1032](https://github.com/prusa3d/Prusa-Link/issues/1032) | Existing field-report evidence refers to a support-channel 0.8.2 prerelease; this is not public distribution or artifact identity evidence. |

Artifact metadata, not independently calculated hashes:

| Asset | GitHub ID | Compressed bytes | Extracted bytes | Catalog SHA-256 of extracted image |
|---|---:|---:|---:|---|
| prusalink-0.8.1.img.xz | 176501769 | 785930128 | 3448222208 | `cb1ce29d3f9c0363512a699fc414087419b187f917186a91d15fdd9a2720517d` |
| prusalink-multi-instance-0.8.1.img.xz | 176504450 | 789348620 | 3452211712 | `085d5e5f4f57e3878cf6b1b67ab34a782c195243e88169044cae481a8d8db621` |

GitHub asset digest fields were null; the catalog hashes are for the extracted images, not the compressed downloads. PyPI reports SHA-256 `7c27f097df2463cbd22f9a425686c9305061dc7b59f4f00e9f75596b223e32d9` for the 0.8.1 sdist and `49db6774bafbbaf159b56583903256813a15fb080a3c52e591e7faa5bc420659` for the wheel. None of these four payloads was downloaded or executed. Dates describe different publication channels and do not establish a source-to-binary mapping.

**Disposition:** public-channel check complete (three corroborating distribution surfaces; two of two image download-size matches); 0.8.2 provenance remains unresolved. Do not repeat broad searches unless new distribution evidence appears. Do not infer absence of a private prerelease, installed version, or inclusion of the two post-0.8.1 merges. Treat 0.8.2 as an unverified raw version label until an authorized artifact and build identity can be reviewed. No new test count or compatibility certification.

**A01-GAP-06:** Mandatory Independent Clean-Room Firmware and license admission remain governed by THM-OPEN-010. The latest owner decision revokes previous permission to copy or adapt EmberCore/EmberBase implementation. Research remains authorized; only reviewed implementation-neutral evidence may be handed off. No implementation, UI, firmware, coefficients or calibration table transferred by this edit; no deployment.

### A01-VER-02 — Deduplication and correction ledger

| Reconciled duplicate/conflict | Consolidated decision |
|---|---|
| Auxiliary image counts 36/42/57 | Final corpus 57; intermediate counts historical, two recovery containers not new applications |
| Earlier RGB/Jetpack sample counts | Final exact multi-reference counts in Section 3.1; earlier single-candidate calculation not necessarily invalid, but latest method takes precedence |
| Bambu freshness/readiness, Klipper/U1 stale zero, Prusa cache | Shared A01-ORTAK-02/03; provider-specific examples separate |
| U1 cache/missing-field #5 | One finding corroborated by stages 03/06 and Moonraker contract review |
| Provider identity/alias, firmware/minimum/profile | Shared A01-ORTAK-01/10; model lists not runtime support tables |
| Fan request/RPM, second bed zone/dryer/board/chamber | A01-ORTAK-05; naming similarity does not establish physical measurement |
| Earlier "Prusa research not started" and subsequent closure | Previous scope restriction lifted; targeted discovery complete. Archive gap separate from research closure (A01-GAP-01). |
| ESP32 "not verified at all" | Prior isolated cross-object and MQTT component-build evidence exists; full application/runtime remains unverified |
| Source-identity counts | Klipper 41, Snapmaker 65, Prusa 59 are separate audit scopes; cross-references and same paths at different refs do not constitute combined unique-source count |

Source: [research/agent01/traceability-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01-evidence.json) · [research/agent01/prusa-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-ci.json) · [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json) · [research/agent01/prusa-10-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10-evidence.json). Tests were not rerun during consolidation.

<a id="quarantined-agent-99"></a>
<a id="agent99-comparative-findings"></a>

## F. Agent 99 — authorized comparative research and traceability register

**ANALYST RESEARCH AUTHORIZED / CLEAN-ROOM HANDOFF AND PRODUCT VALIDATION OPEN.** The latest owner decision mandates Independent Clean-Room Firmware and revokes direct source reuse and adaptation. The [current Agent 99 master](agent99/RESEARCH-MASTER.md) records the controlling policy; the [pinned historical master](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md) remains the exact source of the 58 comparative clusters below. Agent 99 is source-exposed and must remain in the analyst lane for that material. Independently review implementation-neutral findings before handoff. Historical objectives remain research evidence, not approved product requirements. No code transfer, independently staffed clean-room attestation or product acceptance.

### F.1 Package inventory and existing domain links

The following are the original Agent 99 editorial labels and cross-links. These authorized comparative research associations do not establish new accepted AC findings or duplicate independent test counts. The 42 package-to-domain links and all 25 distinct domains remain traceable to the original source.

| Package | Original subject label | Historical IDs | Clusters | Existing AC links |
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

### F.2 Complete comparative finding register

| Package | Cluster (pinned source row) | Consolidated comparative finding | Independent verification objective | Historical identifiers | Original relationship labels | Disposition |
|---|---|---|---|---|---|---|
| W01 | [M001](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L72) | Logical state is not physical load state | Distinguish demand, attempted transition, command acknowledgement, failed/incomplete effect and independent current/rotation/airflow evidence. Challenge contradictory feedback and a logically successful command with no actual effect; physical isolation and independent protection remain separate. | A99-001 (R001), A99-042 (R003), A99-043 (R003) | original P0; SAF-001/014; SAF-006/013/014 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W01 | [M002](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L73) | Cooling request is not airflow proof | Distinguish cooling demand, output acknowledgement and physical airflow, including unknown and contradictory feedback. Do not infer switching scheme or sensor hardware. | A99-052 (R003) | SAF-006/010/014 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W01 | [M003](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L74) | Maintenance requires independently qualified safety evidence | Treat a maintenance/reset request with missing physical-off evidence as unverified, even when software readiness reports success. | A99-056 (R003) | SAF-001/012/013 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W01 | [M004](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L75) | Board identity is not inferred from a single ambiguous observation | Compare independently established hardware identity across boots and revisions; retain unknown or contradictory states rather than assign physical mapping. | A99-067 (R004) | OPEN-001/003 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M005](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L81) | Smoothing must not hide raw invalidity | Exercise valid, faulted and recovered samples, including faults between valid readings. Preserve raw validity, timestamp and smoothing provenance; a retained displayed value is not new protection evidence. | A99-002 (R001), A99-069 (R004) | original P0; SAF-007 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M006](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L82) | Sensor role and local protection are independent of regulation | Equal cold values cannot identify wiring; remote/process temperature cannot replace verified local protection. Challenge swapped, absent, implausible and contradictory data with independent role mapping. | A99-003 (R001), A99-049 (R003) | original P0; SAF-004/005/007/011 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M007](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L83) | Acquisition progress is not a valid sample | Count attempts, successes, timeouts, invalid arguments, calibration errors, missing values and transport failures separately; never replace absence or failed conversion with zero. | A99-029 (R002), A99-063 (R004) | SAF-007, OPEN-003; SAF-002/003/007 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M008](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L84) | ADC calibration is not full-circuit metrology | Separate voltage and reference-temperature calibration, residuals, component tolerances, gradients and uncertainty. Analyze ideal-divider conditioning independently without adopting reference curves, thresholds or circuit topology. | A99-065 (R004), A99-066 (R004) | OPEN-003; SAF-007, OPEN-003 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M009](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L85) | Range saturation is not valid endpoint evidence | Test outside the independently validated conversion domain; distinguish saturated/out-of-range readings from valid endpoints. | A99-068 (R004) | SAF-002/003/007 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W02 | [M010](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L86) | Calibration and multi-channel time coherence | Associate each raw/derived sample with calibration version and acquisition time; test concurrent calibration changes and individually valid but skewed reads before cross-channel inference. | A99-070 (R004), A99-071 (R004) | SAF-007, OPEN-003; SAF-006/007 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M011](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L92) | Regulation, authorization and independent protection | Separate numeric control output, local protective veto and hardware protection. Invalid/nonfinite output cannot establish safe demand; isolated PID target linkage is not numerical, plant, fault or physical qualification. | A99-004 (R001), A99-051 (R003), A99-060 (R003) | original P0; SAF-007/011; SAF-011, OPEN-002/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M012](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L93) | Retained intent, fault acknowledgement and restart authorization | Distinguish hazard resolution, acknowledgement, fresh user intent, explicit stop, natural completion and interruption across modes. Restored preferences or valid configuration do not themselves permit resume; derive policy independently. | A99-035 (R002), A99-046 (R003), A99-055 (R003), A99-110 (R006) | SAF-009; SAF-009/011 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M013](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L94) | Acknowledgement must not erase a newer hazard | Enumerate orderings of acknowledgement request, new hazard and completion; preserve unresolved newer events. | A99-044 (R003) | SAF-008/011 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M014](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L95) | Stop, task progress and real deadlines | Separate ingress, decision, command, effect, watchdog feed and valid measurements. Model delayed storage/network work, missing completion and independently justified deadline; measure actual physical response later. | A99-047 (R003), A99-048 (R003), A99-073 (R004) | SAF-001/008; SAF-008/011, OPEN-006 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M015](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L96) | Superseded, expired and newly authorized demand | Change source, mode, session and command identity independently; distinguish previous controller state, absent observation, current/expired/superseded intent and competing local/remote events. No inherited precedence or lease rule. | A99-050 (R003), A99-054 (R003) | SAF-007/011; SAF-009/011, OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W03 | [M016](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L97) | Missing, duplicate and delayed events | Challenge timing and event loss, distinguish freshness, logical output and actual cooling; no inherited event-filter timing. | A99-053 (R003) | SAF-007/010 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M017](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L103) | Live state, durable state and safety permission | Challenge failed fault/calibration/config writes, mixed old/new reads and restart. Distinguish live connectivity, current inhibition, source/validity and durable values from authorization; retry alone cannot prove durability. | A99-007 (R001), A99-045 (R003), A99-057 (R003), A99-072 (R004) | original P0; SAF-008/009/012; SAF-009/012; SAF-007/012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M018](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L104) | Non-destructive, repeatable recovery | Exercise missing, corrupt, truncated, unsupported and I/O-failed metadata, ownership and validity checks, repeated interruption and re-entry. Do not mutate uncertain records or assume destructive recovery is safe. | A99-008 (R001), A99-105 (R006), A99-108 (R006) | original P0; SAF-012; SAF-009/012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M019](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L105) | Operation status is not persistence | Separate write return, commit, close and reboot read-back; an error can leave old/new/unknown contents. Generic NVS semantics do not establish atomic multi-key behavior. | A99-102 (R006), A99-103 (R006), A99-107 (R006) | SAF-012, OPEN-005/008; OPEN-008/009; SAF-012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M020](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L106) | Version coherence of related fields | Classify coherent old, coherent new, mixed and unknown pairs; no assumption of reachability or transaction implementation. | A99-104 (R006) | SAF-009/012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M021](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L107) | Factory/reset intent and retained protection | Distinguish authorized default reset, ordinary recovery, immutable factory identity and retention of safety evidence; do not restore intentionally removed data or erase necessary protection records. | A99-109 (R006), A99-115 (R006) | SAF-008/012; OPEN-001/005 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M022](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L108) | Stale persistence and unsafe no-change optimization | Test delayed write outcomes after successive edits and equal logical values with unknown durability; bind durable evidence to exact value/version. | A99-111 (R006), A99-112 (R006) | SAF-012, OPEN-008; OPEN-005/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M023](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L109) | Storage capacity and populated-history initialization | Compare fragmented capacity, actual requested write result and empty/populated storage initialization latency; no free-entry proxy or assumed watchdog timing. | A99-113 (R006), A99-114 (R006) | OPEN-005/009; SAF-008/012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W04 | [M024](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L110) | Host NVS tests are not power-loss qualification | Separate backend mocks, configured target, real flash interruption and product recovery; preserve omitted, failed and nonrepresentative cases. | A99-120 (R006) | OPEN-005/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W05 | [M025](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L116) | Build, transfer, installation and rollback are different milestones | Require distinct artifact identity, transfer completeness, image verification, boot selection, eligible previous image, first boot and reviewed confirmation. A second slot, build or reboot does not prove actual recovery, security state or safe output. | A99-005 (R001), A99-034 (R002), A99-117 (R006), A99-118 (R006) | original P0; SAF-012, OPEN-005; OPEN-005 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W05 | [M026](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L117) | First-boot readiness must be time-coherent | Challenge readiness assembled from incompatible moments; independently establish temporal coherence and physical safety evidence. | A99-119 (R006) | SAF-001/008/012 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M027](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L123) | Connectivity is not fresh valid observation or authority | Model delayed, partial, invalid and absent observations, clock discontinuity, new generation and a live connection without useful status; check age and field validity at use time separately from authority. | A99-006 (R001), A99-094 (R005) | original P0; SAF-007/011 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M028](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L124) | Field-specific age and observation identity | Distinguish periodic status from slow optional/job metadata; test omissions, previous job/configuration, ambiguous identities and delayed auxiliary responses. No inherited common expiry. | A99-010 (R001), A99-097 (R005), A99-098 (R005) | original P1; SAF-007, OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M029](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L125) | Layered readiness and recovery lifecycle | Distinguish configured state, radio association, usable IP and service readiness, initial failure and loss of established service; test delayed address, cancellation, bounded reconnect and user recovery. | A99-011 (R001), A99-082 (R005), A99-083 (R005) | original P1; OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M030](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L126) | Delayed result attribution | Reconfiguration, replacement or cancellation can invalidate old responses; challenge old/new success and failure orderings independently. | A99-015 (R001), A99-086 (R005) | original P1; SAF-007, OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M031](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L127) | Absent, empty, invalid and semantically valid input | Separate empty result/message, absent, unavailable, incomplete, malformed and valid data. Check syntax versus field types/ranges, fractions, nonfinite representations and application semantics; no copied parser/schema. | A99-058 (R003), A99-087 (R005), A99-092 (R005) | SAF-007, OPEN-008; OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W06 | [M032](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L128) | Send/queue success is not consumption | Separate admission, queuing, transmission, transport acknowledgement and consumer application observation; report unavailable evidence. | A99-099 (R005) | OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W07 | [M033](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L134) | Least authority for monitoring and setup | Separate observer, provisioning/recovery and controller scope; multiple observers do not imply multiple controllers. Exercise malformed mock responses and unauthorized operations without live actuation. | A99-009 (R001), A99-017 (R001), A99-033 (R002) | original P1; SAF-011, OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W07 | [M034](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L135) | Integrity, encryption and authenticated identity | Distinguish checksum/corruption detection, encrypted transport, peer authenticity and authority. Parsed wireless observations or legacy compatibility are not security proof; independently examine trust/time/replay requirements. | A99-012 (R001), A99-027 (R001), A99-106 (R006) | original P1; OPEN-005/008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W07 | [M035](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L136) | Retained status is not replayable command authority | Distinguish retained observations from stale/replayed command intent; use public protocol contracts and abstract replay scenarios, no private representation. | A99-016 (R001) | original P1 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W07 | [M036](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L137) | Bounded discovery and data retention | Assess discovery/diagnostic resource cost, intent, privacy and no automatic trust. Logical erase is not physical confidentiality; review retention/backups without handling actual private data. | A99-026 (R001), A99-116 (R006) | original P1; OPEN-008 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M037](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L143) | Fragmentation, bounds and borrowed lifetime | Distinguish complete application messages, partial/non-NUL/oversize input and interrupted delivery. A copied envelope does not preserve pointee lifetime; independently establish ownership and buffer bounds. | A99-013 (R001), A99-036 (R002), A99-093 (R005) | original P1; OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M038](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L144) | Retirement requires more than a status or timeout | Callback return, empty queue, released lock, revoked delivery, impending exit and caller timeout do not prove all admitted work, workers and resources retired. Verify terminal witness, outstanding work and actual cleanup contract. | A99-014 (R001), A99-038 (R002), A99-085 (R005), A99-090 (R005), A99-096 (R005) | original P1; OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M039](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L145) | Admission and terminal event disposition | Successful API/scan admission is not delivery or completed result. Test multiple outstanding operations, allocation refusal, cancellation, pending work and event-specific terminal outcomes. | A99-037 (R002), A99-084 (R005) | OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M040](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L146) | Partial startup and failed cleanup | Inject failure at allocation/configuration boundaries; distinguish synchronous pre-return notification and deferred notification, owner validity, original startup error, cleanup result and repeat initialization. | A99-062 (R004), A99-088 (R005), A99-089 (R005) | SAF-007/008, OPEN-009; OPEN-008/009; OPEN-009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M041](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L147) | Configured execution context and destruction constraints | Check actual selected driver options, task/ISR/cache-disabled contexts, callback restrictions and blocking/ownership boundaries; no assumed private ISR or teardown strategy. | A99-064 (R004), A99-091 (R005) | SAF-008, OPEN-006/009; OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W08 | [M042](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L148) | Reconnect ownership and retained resources | Distinguish provider reconnect, owner replacement and disabled state; account for memory, work, cancellation and retirement after repeated failures. Static/mock evidence is not proof of a real leak. | A99-095 (R005), A99-100 (R005) | OPEN-008/009; OPEN-009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W09 | [M043](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L154) | Bounded, passive diagnostics and loss accounting | Distinguish overwritten, missing, unavailable and lost records; exercise bounded overflow/allocation failure and avoid blocking safety-critical work. | A99-018 (R001) | original P1 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W09 | [M044](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L155) | Boot identity and time discontinuity | Do not aggregate across resets without identity; exercise rollover, time reversal, missing boot and duplicate observations; separate demand from physical energy. | A99-019 (R001), A99-030 (R002) | original P1; OPEN-001/006 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W09 | [M045](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L156) | Running identity and displayed identity | Verify firmware, UI/API and running-image identities independently; handle mismatches and absent fields. | A99-024 (R001) | original P1 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W09 | [M046](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L157) | Observation overhead and deadline evidence | Compare instrumented and uninstrumented profiles, capture overhead and gaps separately from actual deadline misses. | A99-076 (R004) | OPEN-006/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W10 | [M047](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L163) | Feature-equivalent resource comparison under adverse workload | Match configuration, build, workload, boot identity and measurement tier; include concurrent communication and safety activity. Compare distributions and worst observed gaps without sacrificing safety or inventing improvement targets. | A99-023 (R001), A99-040 (R002), A99-081 (R004) | original P1; OPEN-006/009; SAF-008/011, OPEN-006/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W10 | [M048](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L164) | Static sections, heap and stacks are distinct | Measure capability-specific total/minimum/largest free heap, allocation outcomes and actual per-task free stack in startup/reconnect/error/combined workloads, not only configured sizes. | A99-074 (R004), A99-075 (R004) | OPEN-009; OPEN-006/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W10 | [M049](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L165) | Output size is not peak serialization allocation | Measure bounded output, peak allocation and error cleanup independently; a post-serialization length check is not an allocation bound. | A99-077 (R004) | OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W10 | [M050](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L166) | Logical requests are not physical erase counts | Measure actual bytes, erase/GC distribution, wear amplification and part endurance before predicting lifetime; no checkpoint interval or safety delay adopted. | A99-121 (R006) | OPEN-005/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W11 | [M051](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L172) | Declarations, resolved graph and linked provider | Pin SDK/compiler, manifest, lock, effective flags, graph, actual link/map, archive/member identity and SBOM. Generated libc config or default lookup does not prove final linked provider. | A99-021 (R001), A99-078 (R004), A99-079 (R004) | original P1; OPEN-009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W11 | [M052](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L173) | C ABI under actual configured C++23 | Verify public headers, C/C++ linkage and configured target symbols/layout; host assumptions do not qualify target ABI. | A99-039 (R002) | OPEN-009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W11 | [M053](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L174) | Text inventory is not configured reachability | Distinguish text matches, direct and indirect edges, actual link graph and runtime execution; no removal decision from a negative bounded search. | A99-061 (R003) | OPEN-006/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W11 | [M054](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L175) | Historical tests do not qualify a new dependency | Require exact current package, configured graph and matched execution scope; host mocks do not prove selected target behavior. | A99-101 (R005) | OPEN-009/010 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W12 | [M055](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L181) | Complete artifact set is not independent execution proof | Check hashes, provenance, content completeness and actual execution witness. Interrupt publication before/after completion; reject partial, mismatched or self-consistent but unverified captures. | A99-020 (R001), A99-031 (R002), A99-080 (R004) | original P1; OPEN-009, evidence quality; OPEN-009/010 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W12 | [M056](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L182) | Test-tier and outcome accounting | Separate host, sanitizer, target compile/link, runtime and physical stages; planned, executed, PASS, FAIL, BLOCKED, NOT_RUN, SKIPPED and UNKNOWN. Roadmaps and historic approval are not results; preserve failures and missing prerequisites. | A99-022 (R001), A99-028 (R001), A99-032 (R002), A99-041 (R002) | original P1; OPEN-009; OPEN-010, all gates | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W12 | [M057](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L183) | Independent research admission is not deployment acceptance | Require independently sourced traceability, authorized reviewer and scope; keep physical gates and implementation exclusion intact. | A99-025 (R001) | original P1 | RESEARCH AUTHORIZED / VALIDATION OPEN |
| W12 | [M058](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#L184) | Numeric equality is not representation equivalence | Independently distinguish value equivalence, exact serialized representation and field domain semantics; no inherited oracle or corpus. | A99-059 (R003) | OPEN-008/009 | RESEARCH AUTHORIZED / VALIDATION OPEN |

### F.3 Evidence access and limits

[Independent/public contracts and experiment register](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#4-independent-evidence-and-public-contracts) · [Existing CI cross-audit](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#5-actual-ci-and-corrected-findings) · [Independent experiment evidence](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#6-independent-experiment-evidence) · [Acceptance handoff](https://github.com/decopa-eng/THERMION/blob/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc/research/agent99/RESEARCH-MASTER.md#7-measurement-and-acceptance-handoff). Preserve separate provenance. No private source, code, algorithm, schema, pin map, numeric limit, credential, corpus or private file path is imported by this consolidation. All 121 historical questions remain OPEN. The original 12/12 desk-research package review is not implementation admission or physical qualification.

<a id="unified-archive"></a>

## G. Agent 98 — ESP32-C3 / ESP-IDF Deep Research

**Integration note.** This section imports the Agent 98 consolidated thematic findings as a distinct source stream. It does not rewrite Agent 01/02/99 evidence or convert ESP-IDF defaults into THERMION requirements. The 51 original Agent 98 reports and their paired JSON evidence remain canonical for detailed source-level claims; the source hashes and qualifications are retained in the Agent 98 master.

**Admission boundary.** Agent 98 is upstream SDK and ESP32-C3 source-contract research. Its findings are research inputs and optimization hypotheses only. They do not prove THERMION's generated configuration, physical board wiring, sensor accuracy, runtime resource usage, control-loop timing, power-stage safety, production key provisioning or successful OTA recovery. All existing AC01–AC25 acceptance domains and P0 safety gates remain OPEN until their applicable product evidence is independently produced and reviewed.


**Consolidation date:** 2026-12-24  
**Canonical repository:** `decopa-eng/THERMION`  
**Target baseline:** ESP32-C3 / ESP-IDF v6.1.1 source-contract research  
**Coverage:** all Agent 98 report entries found in the canonical `research/README.md` at consolidation time.

### 1. Purpose, scope and evidence rules
This document is the single thematic reading point for all 51 indexed Agent 98 research records. It consolidates each report's canonical finding summary and links directly to its full Markdown report. Detailed structured JSON evidence remains alongside the original reports and is not copied or altered here. Original records are retained as immutable traceability sources.

Thematic grouping is primary-topic classification, not a declaration that each subject is isolated. Network buffers, CPU scheduling, flash cache-off windows, PM locks and storage all interact. Source defaults are not assumed to be THERMION's generated configuration.

Evidence labels used for interpretation: **SOURCE CONTRACT** = pinned upstream implementation/Kconfig/API/documentation; **DERIVED** = arithmetic or interpretation of those contracts; **PRODUCT OPEN** = actual THERMION sdkconfig, ELF/map, hardware, runtime or physical test evidence is still needed.

### 2. Consolidated technical conclusions

####2.1 Firmware size, compiler, ROM and numerical runtime
- C3 revision and silicon capability gates control which ROM symbols and hardware accelerators can be used; symbol presence is not byte savings.
- C3 is RV32IMC with no hardware floating-point F/D unit; software-float helper attribution and 64-bit division calls are optimization candidates only after operand-range, rounding, overflow and numerical-equivalence proofs.
- `-msave-restore`, libc/logging selection, assertions, exceptions/RTTI, stack checks, ROM reuse, IRAM placement and linker/LTO behavior require matched final ELF/map A/B builds. The pinned IDF release's LTO workflow and unavailable ISA extensions must not be assumed.
- No flash-byte or cycle saving is claimed until the independent C++23 firmware baseline is built and measured with the same SDK/toolchain/configuration and workload.

####2.2 Wi-Fi and network resource lifecycle
- Wi-Fi RX/TX/management buffers, AMPDU BA windows, static/dynamic allocation, DMA/internal capability constraints and modem-sleep timing form one coupled resource system.
- Event-loop, ESP-NETIF and TCP/IP mailbox queues serialize callbacks and can propagate latency. DHCP/DNS, TCP PCB windows, mailboxes, pbuf ownership, ARP/ND6, OOSEQ retention and retransmission behavior determine memory peaks beyond simple socket counts.
- TLS/HTTPS certificate and record buffers, MQTT outbox retention and OTA range-download buffers create transient peaks that must be measured under concurrent workloads.
- DTIM/listen interval and modem-sleep alter receive latency; power savings cannot be claimed without RF/current measurements and control/network latency acceptance.

####2.3 CPU, scheduler, timers, interrupts and peripherals
- ESP32-C3 is single-core; Wi-Fi, TCP/IP, event loop, TLS, timers and control tasks contend on CPU0.
- FreeRTOS tick, priority/time-slicing, task stacks, queue/mutex paths, notifications, timer dispatch/backlog and watchdogs define scheduling behavior but do not prove control WCET or jitter.
- GPTimer/GPIO ISR behavior, IRAM/DRAM closure and flash cache-off windows need call-graph and measured latency validation.
- ADC1/ADC2 distinctions, continuous-DMA frame/ring memory and calibration, I2C FIFO/ISR operation and LEDC low-speed/shared-clock behavior are upstream constraints—not measured sensor accuracy or actuator safety.
- PM/DFS lock lifetimes and tickless light-sleep admission interact with Wi-Fi, GPTimer, I2C, LEDC and sensor freshness. Sleep must never make heater output unsafe.

####2.4 Flash, NVS, cryptography, boot and recovery
- Flash erase/write can create cache-off intervals and scheduler/interrupt constraints; erase-yield and write-chunk Kconfig values are trade-offs, not universal latency guarantees.
- NVS is append-oriented with page GC and power-loss recovery for individual key/blob updates. Multi-key application state is not automatically transactional; `nvs_commit()` is a no-op in the inspected v6.1.1 implementation.
- C3 HMAC/eFuse-backed NVS protection is device-bound and requires explicit key-slot provisioning. Changing the selected slot invalidates existing ciphertext; this is not Secure Boot, anti-rollback or erase protection.
- Panic/brownout/reset-reason and core-dump behavior require product partition/configuration validation. Raw keys and full-RAM dumps must never be published.
- OTA image staging, image verification, redundant `otadata`, first-boot rollback confirmation and eFuse anti-rollback are distinct steps. A downloaded image is not a validated, confirmed or safely deployable firmware.

### 3. Full Agent 98 finding register — grouped by primary domain

####1. Optimization strategy, measurement discipline and build profile
- [Agent 98 — Independent optimization research 01](agent98-optimization-research-01.md): ESP-IDF 6.1.1 cross-check, 6,400-byte static-RX experiment, ~25,600-byte static-TX capacity comparison, flash/RAM/CPU/Wi-Fi experiment ranking and matched-profile acceptance contract; desk research only.
- [Agent 98 — CPU, flash and measurement-instrumentation deep dive 03](agent98-cpu-flash-profiling-deep-dive-03.md): reconciles Stage 54 floating-helper workload with ESP32-C3 software-FP contract; defines cycle/time/task/SystemView measurement separation, linker-map/LTO/IRAM/flash experiments and strict numerical/fault acceptance; desk research only.\n- [Agent 98 — Wi-Fi memory and power-management contract deep dive 02](agent98-wifi-memory-power-contracts-02.md): ESP-IDF v6.1.1 Kconfig ranges/defaults, PSRAM-dependent TX selection, DMA/capability heap constraints, DTIM/DFS latency contract and corrected RX/TX experiment boundaries; target measurements remain open.
- [Agent 98 — ESP32-C3 software-float ROM attribution 04](agent98-esp32c3-soft-float-rom-proof-04.md), [structured evidence](agent98-esp32c3-soft-float-rom-proof-04.json): exact Stage 54 ROM symbol resolution, C3 RV32IMC/F=0/D=0 and v6.1.1 capability proof that RVfplib is unavailable; microbenchmark/fixed-point gates remain open.
- [Agent 98 — ESP32-C3 64-bit division cost 05](agent98-esp32c3-64bit-division-cost-05.md), [structured evidence](agent98-esp32c3-64bit-division-cost-05.json): Stage 56's 50 selected per-batch 64-bit division calls mapped to ROM __udivdi3; fixed-point/narrowing caveats and operand-proof/benchmark plan; no timing measurement.
- [Agent 98 — ESP32-C3 revision and release build profile 06](agent98-esp32c3-revision-and-release-build-profile-06.md), [structured evidence](agent98-esp32c3-revision-and-release-build-profile-06.json): ECO3 ROM-linker/secure-boot boundary, development reflash-padding trap, LTO archive/exclusion mechanics and explicit GNU C++23 assertion requirements; no target build or revision change.
- [Agent 98 — C3 ECO ROM symbol delta 07](agent98-c3-eco-rom-symbol-delta-07.md), [structured evidence](agent98-c3-eco-rom-symbol-delta-07.json): exact ESP-IDF v6.1.1 base/ECO3/ECO7 ROM linker inventory and revision/Bluetooth gates; symbol counts are not byte savings; silicon and final-map A/B remain open.
- [Agent 98 — C3 ROM services, CRC and crypto boundary audit 08](agent98-c3-rom-services-crypto-crc-audit-08.md), [structured evidence](agent98-c3-rom-services-crypto-crc-audit-08.json): exact C3 CRC/MD5 ROM aliases, capability-guarded fallback exclusion, NVS/wear-levelling consumers and C3 mbedTLS-ROM unavailability; no THERMION ELF or byte-savings claim.
- [Agent 98 — C3 flash cache critical window and write chunking 09](agent98-c3-flash-cache-critical-window-09.md), [structured evidence](agent98-c3-flash-cache-critical-window-09.json): v6.1.1 256–8192 B write-chunk trade, 32 B staged-buffer path, cache-disabled IRAM/DRAM closure and C3 auto-suspend gates; no target timing or config change.
- [Agent 98 — C3 compiler, linker, logging and C library firmware-size budget 28](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md), [structured evidence](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.json): establishes `-Og`/assertion/exception/RTTI/stack-check defaults, Picolibc size guidance, Log V1/V2 and binary-log trade-offs, documented dynamic log-control savings, error-name lookup cost and ESP32-C3 revision-3 ROM optimization gate; no THERMION byte or cycle gain claimed.
- [Agent 98 — C3 IRAM/DRAM/flash placement, ROM reuse and silicon revision budget 29](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md), [structured evidence](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.json): maps C3 IRAM/DRAM aliases, cache/RTC geometry, static IRAM-to-runtime-heap coupling, cache-off ISR placement constraints, Wi-Fi/flash ROM trade-offs, linker-fragment/LTO caveats and the ECO3/revision-3 ROM + Secure Boot v2 compatibility gate; no THERMION measurement or setting change claimed.
- [Agent 98 — C3 RISC-V save/restore calls, LTO availability and Zcmp gate 30](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md), [structured evidence](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.json): verifies v6.1.1 `-msave-restore` as the actionable RISC-V size candidate with a performance trade-off, confirms LTO workflow is absent from the pinned v6.1.1 Kconfig/docs/build files, and shows Zcmp is gated out by the C3 SoC capability set; no THERMION size/cycle gain claimed.

####2. Wi-Fi, networking, TCP/IP, TLS and MQTT
- [Agent 98 — ESP32-C3 LwIP TCP buffer and memory deep dive 10](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md), [structured evidence](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.json): v6.1.1 per-socket windows/mailboxes, OOSEQ zero-is-unbounded trap, TCP oversize candidates, custom-pbuf ownership and DMA-capability allocator split; runtime traces pending.
- [Agent 98 — TLS, MQTT outbox and HTTPS OTA peak-memory interference 11](agent98-tls-mqtt-ota-peak-memory-11.md): joins TLS record buffers, partial-range OTA (documented ~12 KB RX opportunity), OTA staging allocation and QoS 1/2 outbox lifetime/cap semantics; MQTT source pinned separately to upstream commit and awaiting THERMION component revision reconciliation.
- [Agent 98 — ESP32-C3 Wi-Fi power-save and RX buffer budget 12](agent98-c3-wifi-power-rx-buffer-budget-12.md), [structured evidence](agent98-c3-wifi-power-rx-buffer-budget-12.json): modem-sleep/DTIM/listen-interval contract, persistent static RX ~16 KB baseline, AMPDU BA coupling, finite dynamic RX/OOSEQ admission, TX burst buffers and sleep-beacon IRAM/power trade; hardware measurements remain open.
- [Agent 98 — ESP32-C3 Wi-Fi task-stack and security-feature budget 13](agent98-c3-wifi-task-stack-security-feature-budget-13.md), [structured evidence](agent98-c3-wifi-task-stack-security-feature-budget-13.json): traces WPA3-SAE/OWE-STA defaults to the 6,144 B Wi-Fi task stack branch (+512 B without Newlib nano), proves the 3,072 B alternative requires disabling both security features, and defines init-call/high-water verification; no security or stack change made.
- [Agent 98 — C3 Wi-Fi feature-pruning and security/size matrix 14](agent98-c3-wifi-feature-pruning-security-size-matrix-14.md), [structured evidence](agent98-c3-wifi-feature-pruning-security-size-matrix-14.json): resolves default SoftAP/Enterprise/WPA3/OWE/H2E feature graph, mbedTLS Kconfig dependencies, official size-guide candidates and the distinction between flash pruning and the WPA3/OWE task-stack OR condition; no feature removal or byte saving claimed.
- [Agent 98 — ESP32-C3 effective Wi-Fi capability mask 15](agent98-c3-wifi-feature-capability-mask-15.md), [structured evidence](agent98-c3-wifi-feature-capability-mask-15.json): resolves C3 hardware-supported FTM/GCMP versus disabled defaults, parent-gated FTM, BSS Max Idle and 802.11k/v dependencies, and derives pristine v6.1.1 default feature mask 0x0CA1; not asserted as THERMION runtime mask.
- [Agent 98 — C3 Wi-Fi scan lifetime and reconnect budget 16](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md), [structured evidence](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.json): bounded AP-result retention, one-time driver-result release, single-record retrieval, unsupported concurrent scans, connection-priority scan starvation and conditional roaming source groups; no THERMION heap/size delta claimed.
- [Agent 98 — C3 event-loop queue, payload lifetime and network callback budget 17](agent98-c3-event-loop-queue-payload-lifecycle-17.md), [structured evidence](agent98-c3-event-loop-queue-payload-lifecycle-17.json): default 32-entry sys_evt queue, heap-copied event payload lifetime, queue overflow/error semantics, sequential callback serialization, event-task stack derivation and profiling counters; THERMION callsites/runtime measurements remain open.
- [Agent 98 — C3 DHCP, DNS and TCP/IP IPC lifecycle 18](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md), [structured evidence](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.json): proves synchronous ESP-NETIF-to-tcpip IPC wait behavior, DHCP-start DNS clearing/global resolver semantics, 32-entry TCPIP mailbox, DNS/mDNS defaults, DHCP ARP/ACD trade-offs and restore-last-IP NVS behavior; THERMION runtime measurements remain open.
- [Agent 98 — C3 TCP PCB, window and mailbox budget 19](agent98-c3-tcp-pcb-window-mailbox-budget-19.md), [structured evidence](agent98-c3-tcp-pcb-window-mailbox-budget-19.json): maps per-socket 5,760 B send/receive windows, 6-entry TCP/accept mailboxes, 16-connection ceilings, OOSEQ RX-pbuf retention, MSS/oversize and retransmission timers; derives capacity bounds without claiming boot-time reservations or measured savings.
- [Agent 98 — C3 PBUF, fragmentation, ARP and ND6 memory audit 20](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md), [structured evidence](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.json): resolves libc/MEMP allocation policy, outgoing-fragmentation versus incoming-reassembly defaults, reassembly-cap semantics, ARP multi-packet queueing, IPv6 ND6 queue/cache and loopback pbuf retention; PBUF_POOL_SIZE and exact ARP queue length intentionally left unresolved pending vendored-header proof.
- [Agent 98 — C3 Wi-Fi CPU priority, watchdog and thermal-control scheduling budget 21](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md), [structured evidence](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.json): records documented task priority ladder (Wi-Fi 23, ESP Timer 22, event 20, TCP/IP 18), C3 single-core constraint, 100 Hz tick, IWDT/TWDT defaults and control deadline stress protocol; no product timing violation or priority change claimed.
- [Agent 98 — C3 TLS/mbedTLS and HTTPS OTA RAM, flash and security budget 24](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md), [structured evidence](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.json): resolves asymmetric 16 KB RX/4 KB TX defaults and documented 12 KB/connection saving, dynamic-buffer trade-offs, TLS 1.3 peer-certificate dependency, full/common certificate-bundle build footprint, partial 4 KB OTA range-download RX saving and strict verification guardrails; no THERMION runtime gain claimed.
- [Agent 98 — C3 Wi-Fi buffer ownership, AMPDU windows and modem power-save budget 25](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md), [structured evidence](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.json): maps persistent static RX, bounded dynamic RX/TX, management buffers, AMPDU BA windows, CSI/IRAM memory-region trade-offs and MIN/MAX modem power-save timing; no product runtime saving or latency result claimed.
- [Agent 98 — C3 Wi-Fi/LwIP PBUF pool, RX ownership and TX copy/reference audit 27](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md), [structured evidence](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.json): pins esp-lwip gitlink and closes upstream defaults (16 PBUF_POOL objects, 3 queued packets per unresolved ARP peer, 30 global ARP queue records), resolves the IPv4/dual-stack reassembly pool inequality, and traces RX buffer release plus copy-versus-reference Wi-Fi TX selection; generated product macros/runtime occupancy remain open.
- [Agent 98 — C3 TCP/IP windows, mailboxes, OOSEQ retention and retransmission budget 35](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md), [structured evidence](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.json): derives the 5,760 B send/receive windows, per-socket and global mailboxes, active-connection peak envelope, 16-connection/32-Wi-Fi-RX OOSEQ cap interaction, TCP oversize, close-state/retransmission and IPv4/IPv6 size trade-offs from pinned lwIP source; all product runtime occupancy and endpoint requirements remain open.
- [Agent 98 — C3 event loop, Wi-Fi/netif queueing and callback budget 36](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md), [structured evidence](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.json): verifies the 32-entry `sys_evt` queue, priority-20 CPU0 dispatch and effective stack budget, serialized callback latency, inline-versus-heap event payload ownership, 4-byte ISR payload limit, queue-full semantics, O(n) handler lookup and ESP-NETIF registration-order contract; no THERMION runtime WCET or memory result claimed.
- [Agent 98 — C3 Mbed TLS, HTTPS and OTA peak-memory/security budget 37](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md), [structured evidence](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.json): verifies asymmetric 16 KB RX/4 KB TX TLS defaults and documented 12 KB/connection saving, dynamic-buffer lifecycle, certificate-bundle and cross-signed transient costs, peer-cert retention, TLS role/session-ticket options, HTTP 512 B buffers and the 1 KB HTTPS OTA buffer versus 64 KB Range chunk distinction; no THERMION runtime peak or security coverage claim.
- [Agent 98 — C3 Wi-Fi AMPDU, IRAM, modem-sleep and cross-layer queue budget 40](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md), [structured evidence](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.json): adds the C3 RX BA-window bound, TCP-per-stream/Wi-Fi pool alignment, shared Wi-Fi/lwIP RX-reference lifetime, modem-sleep DTIM/listen-interval receive latency, active/broadcast wait timers and Wi-Fi IRAM trade-offs to stages 25–27; exact C3 runtime IRAM savings and product RF/current/latency remain unmeasured.

####3. Runtime memory, scheduler, timers and peripherals
- [Agent 98 — C3 capability heap, Wi-Fi DMA allocation and measurement-bias audit 26](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md), [structured evidence](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.json): pins Wi-Fi adapter internal callbacks to 8-bit+DMA+internal memory, proves free-total versus largest-block and per-region low-water semantics, and documents intrusive heap-tracing/task-tracking overhead plus a clean P0/D1/D2 measurement protocol; no THERMION runtime result claimed.
- [Agent 98 — C3 ADC sampling, DMA buffering and PWM output peripheral budget 31](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md), [structured evidence](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.json): verifies ADC1-only digital-controller support and ADC2 instability warning, internal-DMA allocation/overflow semantics for continuous ADC, ADC calibration boundaries, C3 LEDC timer/channel/resolution limits and MCPWM SoC-capability exclusion; no sensor accuracy or actuator safety claim is made without hardware validation.
- [Agent 98 — C3 DFS, PM locks, light-sleep and timer-continuity budget 32](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md), [structured evidence](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.json): resolves PM/DFS defaults, recursive lock semantics, Wi-Fi/GPTimer APB lock intervals, DFS-sensitive timer sources, SYSTIMER task-vs-ISR dispatch, overdue callback replay/skip behavior, tickless-idle and experimental peripheral power-down constraints; no THERMION power or timing result claimed.
- [Agent 98 — C3 I2C sensor bus, buffer ownership, ISR and PM budget 33](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md), [structured evidence](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.json): verifies single C3 I2C controller and 400 kHz ceiling, synchronous default versus experimental queued async mode, copied descriptors but caller-owned payloads, ISR callback/cache-off IRAM rules, PM clock-lock behavior and lack of C3 I2C sleep retention; no THERMION bus latency or sensor accuracy claim.
- [Agent 98 — C3 FreeRTOS scheduler, task stack and watchdog budget 34](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md), [structured evidence](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.json): records the 100 Hz tick, byte-based task stack units, idle/timer stack defaults, canary/watchpoint trade-offs, idle-task memory reclamation, TWDT idle starvation detection, IWDT timing constraints and bounded software-timer callback rules; no THERMION runtime timing or stack result claimed.
- [Agent 98 — C3 GPTimer, GPIO ISR, IRAM and cache-off control-loop budget 41](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md), [structured evidence](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.json): verifies APB/XTAL GPTimer sources and PM lock lifecycle, ISR auto-reload/callback execution, default driver-IRAM versus disabled cache-safe/control-IRAM modes, C3 GPTimer retention exclusion, GPIO per-pin ISR table/serial dispatch, internal-memory placement and 32-line single-core interrupt constraints; no THERMION ISR timing or physical safety claim.
- [Agent 98 — C3 heap capabilities, fragmentation, allocation placement and diagnostic-overhead budget 42](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md), [structured evidence](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.json): verifies multi-heap/TLSF capability selection, startup malloc internal-memory policy, smallest-heap-first ordering, DMA/internal/32-bit restrictions, D/IRAM overlapping statistics, largest-block vs total-free fragmentation semantics, allocation-failure/ISR rules and poisoning/trace measurement overhead; no THERMION runtime heap result claimed.
- [Agent 98 — C3 ADC one-shot, continuous DMA, calibration and hardware-monitor budget 43](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md), [structured evidence](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.json): verifies ADC2 one-shot/DMA instability and ADC1-only production boundary, C3 12-bit/4-byte/611–83,333 Hz constraints, five internal DMA frames plus ring/descriptor RAM formula, pool-overflow freshness semantics, ISR/cache/PM-lock behavior, C3 eFuse curve-fitting calibration and two hardware filters/monitors; no product sensor accuracy or sampling-jitter result claimed.
- [Agent 98 — C3 LEDC PWM clocking, sleep, fade and output-control budget 44](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md), [structured evidence](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.json): verifies four timers/six low-speed channels/14-bit ceiling, common clock-source constraint, APB/RC_FAST/XTAL behavior, duty-update timing and endpoint overflow rule, no-PM-lock light-sleep behavior, unsupported register-retention mode, LEDC control-function IRAM scope and nonblocking fade-stop semantics; no THERMION waveform or power-stage safety measurement claimed.
- [Agent 98 — C3 I2C master FIFO, async queue, IRAM, clock and bus-recovery budget 45](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md), [structured evidence](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.json): verifies one-controller C3 topology, FIFO/ISR rather than DMA transfer path, sync descriptor/buffer ownership, async three-queue + per-slot command-array RAM scaling and experimental/error-reporting limits, default ISR-in-IRAM versus disabled cache-safe behavior, XTAL/RC_FAST and PM-lock source nuance, SCL timeout/glitch filtering and 9-clock open-drain bus-clear fallback; no product bus timing/electrical recovery result claimed.
- [Agent 98 — C3 FreeRTOS scheduling, stack accounting, runtime telemetry and watchdog budget 46](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md), [structured evidence](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.json): verifies single-core preemptive/time-sliced scheduling, 100 Hz default tick and 25 priorities, byte-based task stack allocations and C3 RISC-V `StackType_t=uint8_t` high-water units, canary/watchpoint behavior, runtime-stat instrumentation defaults, IWDT 300/800 ms defaults and 5 s TWDT all-subscriber feed semantics; no THERMION runtime/WCET/stack result claimed.
- [Agent 98 — C3 PM/DFS lock lifecycles, tickless light-sleep and peripheral integration budget 47](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md), [structured evidence](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.json): verifies PM/DFS opt-in defaults, three reference-counted lock classes, internal RTOS max-frequency lock, transaction-vs-enable lifetime of I2C/SPI/GPTimer/Wi-Fi/MCPWM locks, tickless sleep admission bounded by peripheral vetoes and next ESP Timer alarm, RTOS tick compensation and C3 GPIO wake pulse sampling constraints; no product sleep/current improvement claimed.

####4. Flash, persistence, cryptography, boot and recovery
- [Agent 98 — C3 SPI flash/OTA cache-window and control-latency budget 22](agent98-c3-flash-ota-cache-window-control-budget-22.md), [structured evidence](agent98-c3-flash-ota-cache-window-control-budget-22.json): documents task suspension during built-in flash writes, 8 KiB write-chunk/cache-disable boundary, erase-yield defaults, C3 auto-suspend silicon capability versus chip/bootloader qualification, OTA begin/write/end erase/alignment behavior and control-continuity test gates; no runtime timing gain claimed.
- [Agent 98 — C3 NVS RAM, initialization, wear and commit semantics 23](agent98-c3-nvs-ram-init-wear-commit-23.md), [structured evidence](agent98-c3-nvs-ram-init-wear-commit-23.json): records official ~22 KiB/MB and ~5.5 KiB/1k-key RAM estimates, ~0.5 s/1k-key initialization, append-only wear model and 126× erase-frequency note for single-entry types, current nvs_commit no-op, page reclamation, erase verification and factory-data partitioning; THERMION storage inventory remains open.
- [Agent 98 — C3 SPI flash, NVS, OTA erase scheduling and cache-blackout/wear budget 38](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md), [structured evidence](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.json): verifies cache-off/task-suspension semantics, erase-yield/write-chunk defaults, absence of C3 auto-suspend capability, NVS append/126× erase amortization/4 KiB page and no-op commit semantics, plus known-size versus sequential OTA erase timing and 16-byte flash-encryption tail handling; no THERMION blackout or wear result claimed.
- [Agent 98 — C3 Secure Boot v2, image verification, OTA rollback and anti-rollback budget 39](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md), [structured evidence](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.json): verifies ECO3+ RSA-3072 Secure Boot v2 capability, 3 eFuse trust slots, 64 KiB secure padding + 4 KiB signature sector, OTA verification allocation path, rollback state machine, C3's 16-bit monotonic anti-rollback budget, strict ota_0/ota_1-only layout and irreversible interaction between confirmation and fallback eligibility; no THERMION boot-time or RAM measurement claimed.
- [Agent 98 — C3 panic, brownout, reset-reason and core-dump recovery budget 48](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md), [structured evidence](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.json): verifies C3 ROM reset mapping and retained RTC reason-hint lifecycle, reverse-order software shutdown handlers, default panic print/reboot and cache-off/IRAM trade-off, brownout reset/log truncation, core dumps disabled by default, RISC-V stack-sanity/fake-stack recovery, ELF/SHA256 flash/UART dump sizing/encryption and 10-second panic RTC-WDT budget; no board recovery or output-safe-state measurement claimed.
- [Agent 98 — C3 NVS append atomicity, power-loss recovery, wear and flash-yield budget 49](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md), [structured evidence](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.json): verifies 4 KiB/126-entry append pages, write-new-before-erase-old primitive replacement, dual-generation blob/index-last recovery, FREEING page GC recovery, `nvs_commit()` no-op and absence of multi-key transaction atomicity, 126× primitive-only wear reduction scope, NVS XTS-AES tamper limitations, erase verification defaults and C3 single-core cache-off/flash-yield constraints; no product power-cut/retention result claimed.
- [Agent 98 — C3 NVS HMAC/eFuse key provisioning, credential protection and rotation budget 50](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md), [structured evidence](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.json): verifies C3 HMAC capability, default HMAC scheme plus invalid `-1` key-ID build guard, six 256-bit eFuse key slots/HMAC_UP purpose, one-time random root provisioning and separate runtime E/T derivation, no `nvs_keys` partition for HMAC scheme, address-relative 32-byte XTS units and temporary write-buffer cost, device-bound key mismatch/rotation/RMA implications and derived-key RAM hygiene; no eFuse was read or burned.
- [Agent 98 — C3 OTA slot atomicity, rollback, anti-rollback and update-recovery budget 51](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md), [structured evidence](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.json): verifies inactive-slot erase/write/image verification before selector switch, redundant 2×4 KiB `otadata` sequence+CRC update, PENDING_VERIFY→VALID/ABORTED rollback state machine, pending-state protection of rollback target, C3 16-bit eFuse secure-version floor and anti-rollback interaction, signed-update versus Secure Boot/transport layers, OTA resume caller obligations and 9-second bootloader RTC-WDT/64 KiB bootloader bounds; no firmware was flashed and no eFuse was changed.

### 4. Product-level work still open
The upstream research does not close the THERMION product gates. The canonical backlog remains authoritative:

| Gate | Required evidence |
|---|---|
| THM-OPEN-001 (P0) | PCB revision, GPIO-to-load mapping, active levels, reset/ROM/brownout/partial-power behavior |
| THM-OPEN-002 (P0) | Complete heater/fan control flow, mutually exclusive/required states, persistent fault/re-arm behavior and measured shutdown latency |
| THM-OPEN-003 (P0) | Actual NTC topology, independent calibration, tolerances, per-channel validity and stale/invalid/fault handling |
| THM-OPEN-004 (P0) | Independent physical thermal cutoff, stuck-switch fault, power isolation and protective-earth assessment |
| THM-OPEN-005 (P0) | Actual partition table, bootloader, Secure Boot/eFuse, flash/NVS encryption, OTA rollback and recovery |
| THM-OPEN-006 (P1) | Indirect call graph, callback consumers, full function boundaries and measured task/control timing |
| THM-OPEN-007 (P1) | Physical button/LED function map and hardware-revision differences |
| THM-OPEN-008 (P1) | Authentication, protocol freshness, complete event consumption and durable migration semantics |
| THM-OPEN-009 (P1) | Exact GNU C++23 toolchain, SDK/library compatibility and measured Flash/RAM/CPU results |
| THM-OPEN-010 (P1) | Independent clean-room analyst/implementer separation, neutral handoff review and provenance/licensing acceptance |
| THM-OPEN-011 (P2) | Approved logo asset integration and small-size variant |

### 5. Required evidence before optimization claims
For each candidate, record exact IDF/toolchain/submodule revisions, generated sdkconfig, C3 silicon revision, partition table, build ID, linker map and ELF. Compare baseline/candidate with the same workload and instrumentation.

Required measures: final image/partition bytes; static and peak internal RAM by capability; largest free block and low-water marks; per-task stack high-water; CPU cycles/WCET and release jitter; ISR/critical-section maximum duration; flash erase/write/cache-off intervals; Wi-Fi RX/TX memory, latency and current; sensor sample age; PWM frequency/duty/update latency; reset/rollback behavior; and physical safe-state evidence.

Diagnostic builds and production timing builds must be reported separately. Static Kconfig defaults, theoretical memory envelopes and source-level candidates are not measured THERMION results.

### 6. Source inventory and traceability
- Indexed Agent 98 Markdown entries: 51.
- Unique stage numbers discovered: 51.
- Stage numbers not represented by an indexed report: none.
- Original reports and their paired JSON evidence remain in `research/`; this master does not overwrite or delete them.
- Detailed source hashes and code-level citations remain in each source report's evidence manifest.
- The canonical backlog is [research/open-issues.md](open-issues.md).

### 7. Original report links
- Stage 01: [`agent98-optimization-research-01.md`](agent98-optimization-research-01.md)
- Stage 02: [`agent98-wifi-memory-power-contracts-02.md`](agent98-wifi-memory-power-contracts-02.md)
- Stage 03: [`agent98-cpu-flash-profiling-deep-dive-03.md`](agent98-cpu-flash-profiling-deep-dive-03.md)
- Stage 04: [`agent98-esp32c3-soft-float-rom-proof-04.md`](agent98-esp32c3-soft-float-rom-proof-04.md)
- Stage 05: [`agent98-esp32c3-64bit-division-cost-05.md`](agent98-esp32c3-64bit-division-cost-05.md)
- Stage 06: [`agent98-esp32c3-revision-and-release-build-profile-06.md`](agent98-esp32c3-revision-and-release-build-profile-06.md)
- Stage 07: [`agent98-c3-eco-rom-symbol-delta-07.md`](agent98-c3-eco-rom-symbol-delta-07.md)
- Stage 08: [`agent98-c3-rom-services-crypto-crc-audit-08.md`](agent98-c3-rom-services-crypto-crc-audit-08.md)
- Stage 09: [`agent98-c3-flash-cache-critical-window-09.md`](agent98-c3-flash-cache-critical-window-09.md)
- Stage 10: [`agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md`](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md)
- Stage 11: [`agent98-tls-mqtt-ota-peak-memory-11.md`](agent98-tls-mqtt-ota-peak-memory-11.md)
- Stage 12: [`agent98-c3-wifi-power-rx-buffer-budget-12.md`](agent98-c3-wifi-power-rx-buffer-budget-12.md)
- Stage 13: [`agent98-c3-wifi-task-stack-security-feature-budget-13.md`](agent98-c3-wifi-task-stack-security-feature-budget-13.md)
- Stage 14: [`agent98-c3-wifi-feature-pruning-security-size-matrix-14.md`](agent98-c3-wifi-feature-pruning-security-size-matrix-14.md)
- Stage 15: [`agent98-c3-wifi-feature-capability-mask-15.md`](agent98-c3-wifi-feature-capability-mask-15.md)
- Stage 16: [`agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md`](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md)
- Stage 17: [`agent98-c3-event-loop-queue-payload-lifecycle-17.md`](agent98-c3-event-loop-queue-payload-lifecycle-17.md)
- Stage 18: [`agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md`](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md)
- Stage 19: [`agent98-c3-tcp-pcb-window-mailbox-budget-19.md`](agent98-c3-tcp-pcb-window-mailbox-budget-19.md)
- Stage 20: [`agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md`](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md)
- Stage 21: [`agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md`](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md)
- Stage 22: [`agent98-c3-flash-ota-cache-window-control-budget-22.md`](agent98-c3-flash-ota-cache-window-control-budget-22.md)
- Stage 23: [`agent98-c3-nvs-ram-init-wear-commit-23.md`](agent98-c3-nvs-ram-init-wear-commit-23.md)
- Stage 24: [`agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md`](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md)
- Stage 25: [`agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md`](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md)
- Stage 26: [`agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md`](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md)
- Stage 27: [`agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md`](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md)
- Stage 28: [`agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md`](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md)
- Stage 29: [`agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md`](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md)
- Stage 30: [`agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md`](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md)
- Stage 31: [`agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md`](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md)
- Stage 32: [`agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md`](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md)
- Stage 33: [`agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md`](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md)
- Stage 34: [`agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md`](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md)
- Stage 35: [`agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md`](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md)
- Stage 36: [`agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md`](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md)
- Stage 37: [`agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md`](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md)
- Stage 38: [`agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md`](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md)
- Stage 39: [`agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md`](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md)
- Stage 40: [`agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md`](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md)
- Stage 41: [`agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md`](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md)
- Stage 42: [`agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md`](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md)
- Stage 43: [`agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md`](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md)
- Stage 44: [`agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md`](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md)
- Stage 45: [`agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md`](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md)
- Stage 46: [`agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md`](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md)
- Stage 47: [`agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md`](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md)
- Stage 48: [`agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md`](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md)
- Stage 49: [`agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md`](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md)
- Stage 50: [`agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md`](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md)
- Stage 51: [`agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md`](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md)

### 8. Integrity and limitations
This master was assembled from the canonical research index summaries, not from an exhaustive byte-for-byte import of all 51 report bodies. It preserves every indexed Agent 98 finding summary and links the full original report for detailed evidence. The original reports and JSON evidence are the authority for exact source excerpts, values and uncertainty. This consolidation is not a new test run, product audit, build result, physical validation, safety acceptance or declaration that research is complete.


## H. Unified pinned source inventory

One archive row per exact path/blob pair, preserving the source-reported pinned archive inventories. Original evidence files and per-agent handoffs remain unchanged. A path/blob count is not proof of semantic uniqueness or exhaustive file-content review. Agent 99 source links are authorized comparative research references; private artifacts remain confidential.

| Original pinned source | Git blob | Agent inventory |
|---|---|---|
| [research/agent01/blocker-triage-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01-evidence.json) | `577ace00a13f02b0da43d859dbac1f1d28ae2c1c` | 01 |
| [research/agent01/blocker-triage-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01.md) | `9339c62ac5e1e7feef12224c01e179d0cd2c3844` | 01 |
| [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json) | `34849dac0d076e2289b6e5dd8f8b0cb97526395d` | 01 |
| [research/agent01/klipper-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-ci.json) | `14baf677ba223d98e9f221d362ef3c1d69f90bbb` | 01 |
| [research/agent01/klipper-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-evidence.json) | `069962f079c447dd1f44578eb7728195b39f4559` | 01 |
| [research/agent01/klipper-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-tests.json) | `0f1ad8e04150c8106d12c0f55c619db34692ab40` | 01 |
| [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) | `7d15aac5fb1d5c8d1654e2ea997c7a0e6c4d4299` | 01 |
| [research/agent01/klipper-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-ci.json) | `6c955314d7c86d56991d5509a40924b697ae14c8` | 01 |
| [research/agent01/klipper-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-evidence.json) | `8d6f917762712fe917e5149b6bf2dc2ef30b4b31` | 01 |
| [research/agent01/klipper-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-tests.json) | `9497cb8b5fa4300653aee89d9496b1b9fe7cbc06` | 01 |
| [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) | `84a21cab4a0a61b75c413560b7647c88efbd3cf8` | 01 |
| [research/agent01/klipper-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-ci.json) | `792bf2397da997d60c1bcfec8672a45342f02277` | 01 |
| [research/agent01/klipper-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-evidence.json) | `c4d8839c33388cf9c9a6b3b148fe9133d7170a44` | 01 |
| [research/agent01/klipper-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-tests.json) | `195dbc3d14ba18bd05f1829dc2333ed92fbc4989` | 01 |
| [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) | `a8e9ff4ad63b105b6b8673327db45f9d9dfaea68` | 01 |
| [research/agent01/klipper-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-ci.json) | `0ce9caa664d7ad77f38a1a48910d23ca9e272abc` | 01 |
| [research/agent01/klipper-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-evidence.json) | `981effa1f6b29c87b1c5dc72acda0acb7d09577e` | 01 |
| [research/agent01/klipper-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-tests.json) | `1cf63f37e9422795cff61fb44e68f1377da11d4b` | 01 |
| [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) | `d8e27eecb69789f9ffd7dab1326f24d94072a45d` | 01 |
| [research/agent01/moonraker-contract-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01-evidence.json) | `8de298cde197f3bae60059698ec567583f367584` | 01 |
| [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) | `72fe68e4a0adba37d252c574b0b3058cd86b8bf2` | 01 |
| [research/agent01/provider-metadata-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01-evidence.json) | `96a8d1ed59464df7ef0499660e5042314999dd14` | 01 |
| [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md) | `4be9360f87996cc0c77c8644b59eb61a1e74d1ea` | 01 |
| [research/agent01/prusa-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-ci.json) | `5fd76306a46a3293aee36c5adb9ec03b410fa173` | 01 |
| [research/agent01/prusa-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-evidence.json) | `f7272a831e29ebd65e30c64fbe15b3756de26801` | 01 |
| [research/agent01/prusa-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-tests.json) | `d3245596501350764a047d2875cb4deb734f1165` | 01 |
| [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) | `ed0d30d002d09a6eb7e94d49d09f9d83794d3805` | 01 |
| [research/agent01/prusa-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-ci.json) | `6f22c6faf53c67099b0bb55fa185b851d5c9226e` | 01 |
| [research/agent01/prusa-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-evidence.json) | `0ccd507a904a4e3c757d7ddd5976680d6868fa95` | 01 |
| [research/agent01/prusa-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-tests.json) | `195aa17e0d7e121db029f162750d4a10ca314b0c` | 01 |
| [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) | `d8ecddc9d400c4f533d2b4ae36112dc746810630` | 01 |
| [research/agent01/prusa-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-ci.json) | `1babcceda73b30a55d7f937b93360fca2687eb89` | 01 |
| [research/agent01/prusa-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-evidence.json) | `37e4e1868e282592704209403c29adccf73dcd8c` | 01 |
| [research/agent01/prusa-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-tests.json) | `643f144c7268c5ff75f1fd17dfb9383cc603d9d0` | 01 |
| [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) | `23556b9ede5e5e69ebbd481c7c4eb32c4860cc29` | 01 |
| [research/agent01/prusa-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-ci.json) | `a0fd193d3555cbb4ecd5b22b0a1849eb8e486b45` | 01 |
| [research/agent01/prusa-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-evidence.json) | `38c5eed930edbabf23a2575c6cf36ae76aec15ac` | 01 |
| [research/agent01/prusa-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-tests.json) | `e740ba7c992addab91a3b434b9617f9d1f848a3c` | 01 |
| [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) | `b69e42a473d7f4ee791c43583b8b77067d4f2f2b` | 01 |
| [research/agent01/prusa-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-ci.json) | `41c954ca7e34f088309c44d884f8a85142266f09` | 01 |
| [research/agent01/prusa-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-evidence.json) | `aa415fe9f68b70be53d1bfb608bd83a8696fa5ce` | 01 |
| [research/agent01/prusa-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-tests.json) | `4de22007dab61b9faa922e59837ebf221d5bd636` | 01 |
| [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) | `bd36589098f780e2bebf50c7a27c4dded72d3281` | 01 |
| [research/agent01/prusa-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07-evidence.json) | `caf24d0b8f5353a9af6306e7df103ae75ddedd70` | 01 |
| [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) | `572ea2eed562bbfd07fbbf435e942a9636c4bcb8` | 01 |
| [research/agent01/prusa-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08-evidence.json) | `9db6222ff969ebbfccc109329e3a962a36c8d7c1` | 01 |
| [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) | `8cb3d2fdb76f63b3e65fedef3841d1da2fa8d2e1` | 01 |
| [research/agent01/prusa-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09-evidence.json) | `45ab924152cfa74cc76e0804c53568322ab7a0af` | 01 |
| [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) | `d5e046de0fc93ff4c3fe953e90bd655aa78d7af0` | 01 |
| [research/agent01/prusa-10-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10-evidence.json) | `c34137cbfe605978ca6a80745201a514a874ec15` | 01 |
| [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) | `e68ff5ba0b5b42438510caa63d4ad2ead2e79d81` | 01 |
| [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) | `5a0d14e66ad0eebc9c1152a9fcdde510544b82fc` | 01 |
| [research/agent01/snapmaker-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-ci.json) | `27ea875a1139ad3866f6779bd0da62567f7053aa` | 01 |
| [research/agent01/snapmaker-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-evidence.json) | `a3fbd7292dcec68ef15d7230947dabedbd149320` | 01 |
| [research/agent01/snapmaker-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-tests.json) | `2a014181015e488501e6a8cd9d62d368cf65d3e4` | 01 |
| [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) | `e27149e46bb64fce50ec95d24d14543b4058f5e4` | 01 |
| [research/agent01/snapmaker-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-ci.json) | `67dde3a6334672e14dde9572c1fbe7f4c3a653c1` | 01 |
| [research/agent01/snapmaker-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-evidence.json) | `dd3f383afd852fd5947e5627ac1464f04fd0bac7` | 01 |
| [research/agent01/snapmaker-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-tests.json) | `81e33a0cd309a37b51fcb9df643d78ec486b88d9` | 01 |
| [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) | `a137cfd86e2b398b774ac401b97a3ecbd741fc36` | 01 |
| [research/agent01/snapmaker-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-ci.json) | `a9ed115d6874dbeff334b5c03fa3e83555edb0bf` | 01 |
| [research/agent01/snapmaker-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-evidence.json) | `ec5795bc198925ef6c878c45cc8aa68a3c9bb0ae` | 01 |
| [research/agent01/snapmaker-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-tests.json) | `e16d529f7756aca733e04b804d2a4e801890f248` | 01 |
| [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) | `1023f8f0a72736a627fc109b90faa5d6302c3ed3` | 01 |
| [research/agent01/snapmaker-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-ci.json) | `8c58706bcb8e72307e1ab5a2306798b30e7de830` | 01 |
| [research/agent01/snapmaker-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-evidence.json) | `a0acde10dc504227163809272569f6cfa784cc1e` | 01 |
| [research/agent01/snapmaker-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-tests.json) | `9ef2da8f17b08adc0ac2d2ab802168d3f9bcb3b8` | 01 |
| [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) | `a94c8f3607c12ca14de56f86dea3676f9c43aee0` | 01 |
| [research/agent01/snapmaker-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-ci.json) | `e9fd24ace099ff8476c3fbe3c2eea5a6e112fd96` | 01 |
| [research/agent01/snapmaker-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-evidence.json) | `0f7e8c2b709d0ee88336148540fc1d485f0ca85f` | 01 |
| [research/agent01/snapmaker-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-tests.json) | `a2ab41c8ccd479525169dd9bdd4852add0fb60cd` | 01 |
| [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) | `1872e22f321bce2069b0b7c9b4290e3eff6d3ef6` | 01 |
| [research/agent01/snapmaker-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-ci.json) | `f385d57be6ec62c7afe8069698a81fdfa8ab5079` | 01 |
| [research/agent01/snapmaker-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-evidence.json) | `12fdf0a3ff1c60f65762b87107e40bf9f6500a4e` | 01 |
| [research/agent01/snapmaker-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-tests.json) | `1cb66f879b11c72b87a0dfc94e49d38c5bb87df0` | 01 |
| [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) | `3fb7efd5b9193ac0cf0ca776c31655bb71f19dc2` | 01 |
| [research/agent01/snapmaker-07-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-ci.json) | `c50e053e60215556780119461299d02f6120cc61` | 01 |
| [research/agent01/snapmaker-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-evidence.json) | `e153da0c4e8255554fb425844f4f1d88b6dff9d7` | 01 |
| [research/agent01/snapmaker-07-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-tests.json) | `3c647a2aee0402283f8a30e1d762398619796991` | 01 |
| [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) | `47e28eada88f86cf656c44036a612f8af2c2b4b8` | 01 |
| [research/agent01/snapmaker-08-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-ci.json) | `1c9df70428e69c243d72de9c5fb5d9bd31e3bdbc` | 01 |
| [research/agent01/snapmaker-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-evidence.json) | `5054b724fe7997495a1116459f5ec37a6085968a` | 01 |
| [research/agent01/snapmaker-08-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-tests.json) | `c9030bab040cc945499ca42c336973921c0b0ab8` | 01 |
| [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) | `47cc139a289e3bfb96a88e177e2961d37e877f90` | 01 |
| [research/agent01/snapmaker-09-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-ci.json) | `e312967455ff0ef88155f63736d122098ee75c74` | 01 |
| [research/agent01/snapmaker-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-evidence.json) | `2cf9ce401fb3da94cd44453d19f166099c29b9cf` | 01 |
| [research/agent01/snapmaker-09-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-tests.json) | `2671d67b1c22a0dcaa8a20887cd59d4424706ab0` | 01 |
| [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) | `9502c8879a768c50b68e0b2193484b3b792d3e07` | 01 |
| [research/agent01/traceability-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01-evidence.json) | `34988fe54338c590281e2457b25c2dda05f9cfa4` | 01 |
| [research/agent01/traceability-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01.md) | `961d444fd11ef09c36c08d3116b2c95d2374ba8f` | 01 |
| [research/agent02/acceptance-index-01.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/acceptance-index-01.json) | `1ada49ed7b4bc8e32bdd702cfccc2634f566ef40` | 02 |
| [research/agent02/acceptance-matrix-01.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/acceptance-matrix-01.md) | `3684083f1c89a7d4f0542427e015e1a4f745b5b9` | 02 |
| [research/agent02/components-r024-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r024-evidence.json) | `f4d49016fca444e0eff5709744e2c9b0ae6fb160` | 02 |
| [research/agent02/components-r024.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r024.md) | `fbc7bc0b0281504f6b506e89ed80bb74d94d5abf` | 02 |
| [research/agent02/components-r026-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r026-evidence.json) | `724fb140066de7356497af568b81388c88ce3a61` | 02 |
| [research/agent02/components-r026.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r026.md) | `e1c1ffec8a88313e04963d7ea6a7957f552ad4ec` | 02 |
| [research/agent02/config-r019-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/config-r019-model.js) | `00f6789ff01d1b2f5d503b1136cbcc0fb44d90cb` | 02 |
| [research/agent02/config-r019-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/config-r019-results.json) | `b5391ad71fe190262f9e9ae9afea9c9f4c2fd928` | 02 |
| [research/agent02/config-r019.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/config-r019.md) | `4a209de3c94bd01b5f2f5596d1a067c29a734f22` | 02 |
| [research/agent02/crypto-r025.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/crypto-r025.md) | `a1ce9a67eb9ab5502a2587b98dffcd0e44776b71` | 02 |
| [research/agent02/dependencies-r023.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dependencies-r023.md) | `d7238ef9c3ad4b1d86a1d7a2b7e4bcd078cefaff` | 02 |
| [research/agent02/dragon-family-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02-evidence.json) | `5da5210d54c2f68700e9c0a79dd341a77ee656c1` | 02 |
| [research/agent02/dragon-family-02.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-02.md) | `d7b395aa6730e8d3ee4fa80fd15d57561003b6d5` | 02 |
| [research/agent02/dragon-family-03-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03-model.js) | `ec843cdb0824dff51db5e96aec8cf2c9f4de4368` | 02 |
| [research/agent02/dragon-family-03-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03-results.json) | `c5bfa638bfddfb23db2a0740e15b97b5fb592e95` | 02 |
| [research/agent02/dragon-family-03.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-03.md) | `48204dd84ccecb1c3e6e620113cbe7e1ff701613` | 02 |
| [research/agent02/dragon-family-04-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04-model.js) | `62435b5f5ffca4fc4a8a909f44ddbd84c5c90df3` | 02 |
| [research/agent02/dragon-family-04-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04-results.json) | `cf0b7fa2a3258414cdb92680d84053b36d871534` | 02 |
| [research/agent02/dragon-family-04.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-04.md) | `471e55b2fa60fdff670a54b8e839b6d39360b0f8` | 02 |
| [research/agent02/dragon-family-05.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragon-family-05.md) | `6a907c481934b5b9e1f37fa9dcec8307a0f0afbc` | 02 |
| [research/agent02/dragonbreath-01.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-01.md) | `e6da60476a17737641de7c8a317f97f47809b079` | 02 |
| [research/agent02/dragonbreath-02.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-02.md) | `5ab549cde3596982b2766c5899ee941792ca156e` | 02 |
| [research/agent02/dragonbreath-03-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03-model.js) | `205475d5cadf1d4049c37f32b37b5f9886833a1d` | 02 |
| [research/agent02/dragonbreath-03-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03-results.json) | `a5327f0758027901d4a84365487a2b63e70d1737` | 02 |
| [research/agent02/dragonbreath-03.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragonbreath-03.md) | `7bbbd73a7965fd926291193e874a481972d6fc29` | 02 |
| [research/agent02/dragoncore-01-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01-model.js) | `203a584fb0f00a593f9b7339fe33e754ca5aa55b` | 02 |
| [research/agent02/dragoncore-01-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01-results.json) | `a411cd05138af08e42ebcec7d69828df1f9c660c` | 02 |
| [research/agent02/dragoncore-01.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/dragoncore-01.md) | `685a9b056f6ffa192525ed030f5311e03bb1bf38` | 02 |
| [research/agent02/fragment-r017-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/fragment-r017-model.js) | `6b5279f0e4be0ed1988228ef7690455ae91ddb12` | 02 |
| [research/agent02/fragment-r017-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/fragment-r017-results.json) | `6a06093b09c7a77aebd15820dbce6c5d4d9f0b3b` | 02 |
| [research/agent02/fragment-r017.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/fragment-r017.md) | `b3d4b7e21bf0698dd4185889ab92f3aca214a6de` | 02 |
| [research/agent02/HANDOFF.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/HANDOFF.md) | `ae59728af30bf03fb2b7d7867ec6f87af272e8fb` | 02 |
| [research/agent02/libc-r020.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/libc-r020.md) | `d87f642f89ab57f4132c1d9d04c1e7e8c5670fe1` | 02 |
| [research/agent02/libc-r022-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/libc-r022-evidence.json) | `3390b0cda227a1dce8f16190f2423fa5d6797e22` | 02 |
| [research/agent02/libc-r022.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/libc-r022.md) | `e285faf6c55f0a8da5d75513eb535efde8a26441` | 02 |
| [research/agent02/observation-r016-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/observation-r016-model.js) | `54cea6260ab67d585ac67eb593077b43fa70b658` | 02 |
| [research/agent02/observation-r016-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/observation-r016-results.json) | `9435bb72096920c5596e8a731bd5351b64f471b7` | 02 |
| [research/agent02/observation-r016.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/observation-r016.md) | `b3cd0c64cec01c2c59023d4f492c7d7d30d1a312` | 02 |
| [research/agent02/ownership-r021-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/ownership-r021-model.js) | `01af3ccf810df1162ed1f4967e71400496d0f210` | 02 |
| [research/agent02/ownership-r021-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/ownership-r021-results.json) | `5d1ed365a27ac1fbcd4841b964f12a141f17a15d` | 02 |
| [research/agent02/ownership-r021.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/ownership-r021.md) | `f6c42eef52b59f3a4677db7daa274798235b478c` | 02 |
| [research/agent02/pin-audit-01.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-01.md) | `f20872c849710e4e735c4178a6ce8303636dea21` | 02 |
| [research/agent02/pin-audit-02-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02-model.js) | `8615e5c6d6d9cf4b59f308d0b416281ece4c81e0` | 02 |
| [research/agent02/pin-audit-02-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02-results.json) | `ad6ac2941512c414fcc24f1f3d98e31a5f8926f3` | 02 |
| [research/agent02/pin-audit-02.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-02.md) | `11fc992bf0798b65445a789324f2aee06cbabc7d` | 02 |
| [research/agent02/pin-audit-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-model.js) | `eea0812723af6a0def8eed3669e617033296d85c` | 02 |
| [research/agent02/pin-audit-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/pin-audit-results.json) | `05a13c95102e1b1774618e205dc731211e280790` | 02 |
| [research/agent02/resource-r015-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/resource-r015-evidence.json) | `8512569b4d3792010c5b60c2c65d5aeb24aa0f5e` | 02 |
| [research/agent02/resource-r015.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/resource-r015.md) | `658ad87a183ce98cdb619f82f3aec82f2d9348da` | 02 |
| [research/agent02/resource-r018-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/resource-r018-evidence.json) | `27c33bd42702609e0b7c34fa70b032b2bc30eff3` | 02 |
| [research/agent02/resource-r018-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/resource-r018-model.js) | `66c77a26bc35b1a801f9e2a6f5ec216e4fadd966` | 02 |
| [research/agent02/resource-r018.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/resource-r018.md) | `cd58cb6ff8e383e2688c59ec4fb5e46f3e5e4a3e` | 02 |
| [research/agent02/sdk-r006-ci.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006-ci.json) | `43d8cec15210984493e7ecc52b76747902709a17` | 02 |
| [research/agent02/sdk-r006-contract.cpp](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006-contract.cpp) | `a18171d1eb4841dda86547a54344134edc590506` | 02 |
| [research/agent02/sdk-r006.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r006.md) | `02a72f0dc565ae70335c017aab70a0662bafb399` | 02 |
| [research/agent02/sdk-r012-evidence.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012-evidence.json) | `65fb00650769e82bab508c88995d5247613b8749` | 02 |
| [research/agent02/sdk-r012-lifecycle-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012-lifecycle-model.js) | `1dc9f425295d5b60287e67251ba6a7785f4ab7df` | 02 |
| [research/agent02/sdk-r012.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r012.md) | `99e05e1baf902d9acbbf37eea9caa55a1c1d1bf2` | 02 |
| [research/agent02/sdk-r013-evidence-model.js](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013-evidence-model.js) | `0f033e7b348868e176464577ed01da74487d9e79` | 02 |
| [research/agent02/sdk-r013-results.json](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013-results.json) | `f5818fcd51526bb6d5e6d2601fb9fe475122f01c` | 02 |
| [research/agent02/sdk-r013.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/sdk-r013.md) | `e0edb82017f163b31fd64a838cdf1897e1775008` | 02 |
| [research/agent99/R001-intake.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R001-intake.md) | `fd8f5a5096e8e9e3a14f4e7524798b90f1e86f79` | 99 |
| [research/agent99/R002-pinned-evidence.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R002-pinned-evidence.md) | `fcdf71f217e0d71ffbd15f65727f933b78e8f8f7` | 99 |
| [research/agent99/R003-thermal-authority.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R003-thermal-authority.md) | `5c771aaf10c270280d6e4ea814ec886226623e7a` | 99 |
| [research/agent99/R004-measurement-resources.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R004-measurement-resources.md) | `d475a645ba9fc9b833c00fd43b2c8c06e79b70b7` | 99 |
| [research/agent99/R005-network-lifetime.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R005-network-lifetime.md) | `aa0f0190c3309b96ee3da7d10cef85f69f1033e2` | 99 |
| [research/agent99/R006-persistence-ota.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R006-persistence-ota.md) | `630235a089aa4e217c0d80f36ec1c20c1dda5ad2` | 99 |
| [research/agent99/R007-consolidation-diagnostics.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R007-consolidation-diagnostics.md) | `1b5cd902200db5862d36aa234d289167fe410b9b` | 99 |
| [research/agent99/R008-admission-performance.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R008-admission-performance.md) | `9352bd208a4ffaa4933ff9226af8c31ef53fe6bd` | 99 |
| [research/agent99/R009-provenance-measurement.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R009-provenance-measurement.md) | `983c6dae7c32543398fbb22fa6ccaada43564539` | 99 |
| [research/agent99/R010-link-evidence.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R010-link-evidence.md) | `01d91b7f4d007ca1d39b8c701714d3a9e1020a8e` | 99 |
| [research/agent99/R011-libc-provider-evidence.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R011-libc-provider-evidence.md) | `3aa9c464b893e4202fcaf742c0f3c6dfbf49a0db` | 99 |
| [research/agent99/R012-linker-script-isolation.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R012-linker-script-isolation.md) | `14586592d2193f0b2d80abb094ef441234e06de7` | 99 |
| [research/agent99/R013-riscv-symbol-evidence.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R013-riscv-symbol-evidence.md) | `b3c92cb536809256d80ad84e22d1e8cb2cb26b98` | 99 |
| [research/agent99/R014-research-closure.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R014-research-closure.md) | `8ff588b9b5730bebd93b9d4e10afbf76f29a6033` | 99 |
| [research/agent99/R015-closure-delta.md](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent99/R015-closure-delta.md) | `24004ccd753c5dc1e89caf822085fbf9634d83c6` | 99 |
| [research/auxiliary-final-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-evidence.json) | `85cf8ad5e3e5b6bb21f3a8a93523e4a9196a7e84` | 01 |
| [research/auxiliary-final-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-tests.json) | `0ac3fd8d5366c909ec2637ade92d1c75e733d368` | 01 |
| [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) | `cf630cedc316d06d84b5ae0c265b7ea1a015ffef` | 01 |
| [research/bambulab-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-evidence.json) | `8d3d0338827a8d2697dc4635a125666528ea3753` | 01 |
| [research/bambulab-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-tests.json) | `4700818a4d4e94ae5b83e8ceabc9eecc34b41b48` | 01 |
| [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) | `3f72ed85c58c10f6ea3a9e8c2abe338ada6705de` | 01 |
| [research/bambulab-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-ci.json) | `0c82cc814e5e678a0463d332987202841cd81801` | 01 |
| [research/bambulab-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-evidence.json) | `6d4e7554473e4451ee0a3d5714b33aae48365d18` | 01 |
| [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json) | `6969d85b54f5b26c8ba44d9df1158f8dfdfd670b` | 01 |
| [research/bambulab-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-tests.json) | `5210bee1a749cebc2cdd607e0111a80367bc4c6f` | 01 |
| [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) | `c44c422cfe70e8d59c0f02b2815449573b082238` | 01 |
| [research/bambulab-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-ci.json) | `80f5bfcf16b479feff199d43c3d57801d616f170` | 01 |
| [research/bambulab-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-evidence.json) | `f504c410a08f0aeaca057063edfa7da672ad2ca5` | 01 |
| [research/bambulab-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-tests.json) | `62e307906a71951bfc25e8a6f7da04281d762ef5` | 01 |
| [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) | `50d6e9296098b40db53ed025e5ba66851aefa48a` | 01 |
| [research/bigtreetech-catalog.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bigtreetech-catalog.json) | `ecc56df974c9370fa9593b4b786a85f43687d4fd` | 01 |
| [research/expansion-01-c3-comparison.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-c3-comparison.json) | `13ce1e3e13032a71a40972452ca2bb99ccb53c3b` | 01 |
| [research/expansion-01-images.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-images.json) | `a0bf26e481071f3b0c066ed13ed2b6b978ca12c0` | 01 |
| [research/expansion-01-screening.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-screening.json) | `f0227e5d0bb011c51cda094c9c5159ef2ec3a693` | 01 |
| [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) | `8192cbfc172503e53c0378d7946dab7ea999068d` | 01 |
| [research/expansion-02-code-overlap.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-code-overlap.json) | `d1f7f3f82b3523082f7b03c0cefc6b927bf32cbf` | 01 |
| [research/expansion-02-issues.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-issues.json) | `3ebb58275d6e8454342e1b276ed7cad690793459` | 01 |
| [research/expansion-02-recovery.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-recovery.json) | `b310d3c7c007b2cfa34de10be616b4ed6717766a` | 01 |
| [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) | `36052fc26423e0f1fbe79dbc7fd45c8dbc5f5526` | 01 |
| [research/fixtures/moonraker-response-lengths.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/fixtures/moonraker-response-lengths.json) | `c41ae221da228fbdd703ccaddbd61ca4dd191787` | 01 |
| [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md) | `9bfd5a28adeaf5cbfd31362decfafb010cdc4689` | 01 |
| [research/related-integrity/manifest.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/manifest.json) | `49bdfa998ae33060db1c902b6a97fe65afef6202` | 01 |
| [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) | `a6d52ea8cba43b93248df5478cda3f963fcfe686` | 01 |
| [research/related-products.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.json) | `afe9a160240a96a4f931f357faa3a818e5c3e662` | 01 |
| [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) | `8720f17b5bf827d35ef4523c8e6ecf0f9c1da010` | 01 |

## I. Agent 00 — primary Panda Breath OTA, MQTT and NVS reverse engineering

### I.1 Scope and immutable source identity

This section integrates the Agent 00 post-catalogue OTA/MQTT/NVS investigation, Stages 134–141, into the unified reading point. It supplements, but does not replace, the [Agent 00 primary catalogue](agent00-primary-catalogue.md), original stage reports, structured evidence, verifier scripts or CI receipts. The earlier THM-* identifier corpus and its archival accounting remain governed by that catalogue.

All eight stages analyze the same pinned firmware:

- Repository: https://github.com/bigtreetech/Panda_Breath
- Commit: 2b9596864c24d57048f6ae2f8554dceb617c3241
- Image: Firmware/04.00.00.02/panda_breath_04.00.00.02.bin
- SHA-256: a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207
- Public SDK/API comparison baseline where used: ESP-IDF v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. This is a contract comparator, not proof of the vendor firmware's exact build configuration.

The evidence level is static image inspection, cross-reference recovery, call-flow reconstruction and immutable-image GitHub Actions verification. A passing checker verifies encoded static assertions only; it is not runtime execution, live MQTT observation, flash durability, power-cut recovery, board qualification or product acceptance.

### I.2 Stages 134–139 — OTA publish correlation and admission-state lifecycle

| Stage | Consolidated finding | Boundary / remaining limit | Detailed record |
|---:|---|---|---|
| 134 | The OTA queue worker and the second MQTT callback share client-handle slot 0x3fc962e0. The worker passes that handle to esp_mqtt_client_publish; the callback-registration path stores the created client handle in the same slot. The publish-return ID is retained and compared with MQTT_EVENT_PUBLISHED.msg_id; the matching path copies a completion-context token to 0x3fc9dd7c. | Local publish/event-ID correlation does not prove broker receipt, server-side semantic acceptance, durable remote processing or a physical update. The logical identity of the second client is not assigned solely from this slot. | [Report](ota-worker-puback-id-correlation.md) · [evidence](ota-worker-puback-id-correlation-evidence.json) · [CI](agent00-stage134-ci-result.json) |
| 135 | The OTA coordinator reads previous_result_puback at 0x3fc9de2e and, when nonzero, enters the 64-ID ota_status_seq allocator at 0x4200ff08. Allocator failure, including the exclusive 2^53 representability ceiling or NVS reservation-write failure, clears the flag and sets a separate marker. | The allocator result and admission byte are distinct from the Stage 134 pending MQTT message-ID token. The flag is not itself a packet capture or broker witness. | [Report](puback-guard-sequence-reservation-link.md) · [evidence](puback-guard-sequence-reservation-link-evidence.json) · [CI](agent00-stage135-ci-result.json) |
| 136 | The separate inhibit byte 0x3fc9de20 has two observed stores and one observed load: it is set on sequence-reservation failure, cleared after successful NVS reservation, and read by the OTA control loop. Re-arm of previous_result_puback is gated by this inhibit byte plus other state. | 0x3fc9de20 and 0x3fc9de2e are distinct variables with different transitions. Auxiliary bytes retain neutral descriptions unless their meaning is independently resolved. | [Report](puback-guard-rearm-lifecycle.md) · [evidence](puback-guard-rearm-lifecycle-evidence.json) · [CI](agent00-stage136-ci-result.json) |
| 137 | The Boolean setter 0x42011a6e has one direct JAL caller found, at 0x42007682. That caller normalizes helper 0x420e7cc0's return as (return == 1) before passing it to the setter. The setter writes the Boolean to 0x3fc9de2e and creates/starts the named periodic ota_guard timer, statically reconstructed as one second. | The launcher's internal implementation and possible indirect callsites remain open. At this caller, the Boolean comes from the launch helper's exact-success result, not from MQTT_EVENT_PUBLISHED. No live timer execution is claimed. | [Report](puback-setter-ota-guard-timer.md) · [evidence](puback-setter-ota-guard-timer-evidence.json) · [CI](agent00-stage137-ci-result.json) |
| 138 | On the setter's nonzero path, firmware opens app_nvs, erases the legacy ota_journal key (erase, not value migration), commits that erase when successful, and reads ota_journal_v2. It scans four 568-byte records (2,272 bytes) within a 2,288-byte BLOB. Invalid state/fields, selected NVS sequence-read errors or out-of-range sequences clear previous_result_puback; NVS_NOT_FOUND is a narrow exception when no invalid-record marker is set. | Journal validation, key absence, NVS errors and physical flash durability are separate. No power-cut recovery or flash-wear claim is inferred. | [Report](ota-journal-puback-clear-validation.md) · [evidence](ota-journal-puback-clear-validation-evidence.json) · [CI](agent00-stage138-ci-result.json) |
| 139 | A second OTA command/reconciliation routine requires a compound gate: auxiliary state at 0x3fc9de34, synchronization object at 0x3fc9de40, helper-state byte at 0x3fc9de2c, previous_result_puback at 0x3fc9de2e and non-null ota_guard handle at 0x3fc9de18. It distinguishes ota_unavailable from ota_busy and performs a four-plus-one journal reconciliation flow. | This routine consumes but does not set/clear the flag in its decoded body. Auxiliary state and synchronization-object semantics remain neutral where not independently resolved. | [Report](ota-command-puback-compound-gate.md) · [evidence](ota-command-puback-compound-gate-evidence.json) · [CI](agent00-stage139-ci-result.json) |

#### I.2.1 Critical semantic distinction: previous_result_puback is not a broker-PUBACK witness

The strongest supported interpretation is narrower than the variable name:

1. Stage 134 identifies a local MQTT publish-return / MQTT_EVENT_PUBLISHED.msg_id correlation path and a separate completion-context token.
2. Stages 135–139 show previous_result_puback used as an OTA admission/state byte, cleared by sequence or journal failures, re-armed under other state gates, and consumed by another command gate.
3. Stage 137 traces the unique direct setter caller to a generic worker launcher invoked with callback 0x4200a64a and worker name nvs. Its return is normalized to true only when exactly 1.
4. Stage 140 decodes that callback as an NVS persistence worker.

Therefore the Boolean supplied to the setter on the unique direct caller path is an NVS-worker launch-success result, not proof that the broker sent a PUBACK. The MQTT event-ID correlation path remains a separate statically demonstrated mechanism. These stages do not equate the worker-launch Boolean, event msg_id, local completion token, an MQTT PUBACK packet, server semantic acceptance and durable remote processing.

### I.3 Stage 140 — NVS worker launch origin and exact persisted payload inventory

The callback begins at 0x4200a64a; its exact image string is nvs at 0x3c0f4030. The parent path calls generic helper 0x420e7cc0 with that callback/name and raw launch metadata. The return is normalized as (return == 1) at 0x42007652–0x42007656, then passed to setter 0x42011a6e, which stores it at 0x3fc9de2e.

The worker invokes common NVS BLOB writer 0x4200a1f4 for nine direct writer calls and one helper-mediated call. Exact key/value/length arguments reconstructed at the callsites:

| NVS key | Key address | Value source | Length | Path |
|---|---:|---:|---:|---|
| wifi_info | 0x3c0f4054 | 0x3fc946b0 | 228 B | direct |
| hotspot_ip | 0x3c0f4060 | 0x3fc9dc8c | 4 B | direct |
| bambu_mqtt_info | 0x3c0f4088 | 0x3fc95fa8 | 169 B | direct |
| ha_mqtt_info | 0x3c0f4098 | 0x3fc96104 | 146 B | direct |
| ui_info | 0x3c0f40a8 | 0x3fc9dc88 | 4 B | direct |
| moonraker_info | 0x3c0f40b0 | 0x3fc94278 | 132 B | direct |
| device_auth | 0x3c0f406c | 0x3fc96198 | 290 B | direct |
| ntc_bit | 0x3c0f4080 | 0x3fc9dcb4 | 4 B | direct |
| sign | 0x3c0f4078 | stack-local 4-byte value 0x20261115 | 4 B | direct |
| panda_breath | 0x3c0f4034 | 0x3fc94a44 | 36 B | helper 0x4200a266 → writer |

The adjacent image string ce_auth at 0x3c0f4070 is not observed as a key argument in these ten writer paths and is intentionally excluded. The writer target is the same common BLOB writer independently used by the 8-byte ota_status_seq record. The callback revisits its pending state after calling wait helper 0x42007894 with literal argument 1000. Neither the worker name nor this static write inventory assigns unproven semantics to raw payloads.

Canonical detailed record: [Stage 140 report](nvs-worker-puback-guard-origin.md) · [structured evidence](nvs-worker-puback-guard-origin-evidence.json) · [verifier](../tools/verify_agent00_nvs_worker_puback.py) · [workflow](../.github/workflows/agent00-stage140-nvs-worker-puback.yml) · [successful CI receipt](agent00-stage140-ci-result.json).

### I.4 Stage 141 — pending-state producer and dirty-bit consumer

The shared NVS pending word is at 0x3fc9dd44; the adjacent notification byte is at 0x3fc9dd40. Producer helper 0x4200a3ce performs two distinct operations:

- ANDI x15,x10,0x70 tests incoming marker bits 16, 32 and 64. If any is present, it writes byte value 1 to 0x3fc9dd40. This is a mask test, not a numeric threshold.
- It loads the current pending word, executes compressed C.OR, and stores the result back. In neutral behavioral notation: pending |= incoming_marker.

A whole executable-segment direct-JAL scan finds 19 direct producer callsites (18 linking JALs and one tail JAL):

| Marker value | Count | Direct callsites |
|---:|---:|---|
| 2 | 3 | 0x4200a9d2, 0x4200acfc, 0x4200ad2c |
| 8 | 9 | 0x42009354, 0x4200b5fa, 0x4200edfe, 0x4200ef82, 0x4200efe4, 0x4200f06e, 0x4200f10a, 0x4200f784, 0x4200f96e |
| 16 | 2 | 0x4200b7ae, 0x4200d594 |
| 64 | 1 | 0x4200c296 |
| 128 | 1 | 0x4200e210 |
| 256 | 2 | 0x42015478, 0x420154bc |
| 1024 | 1 | 0x4201559e (tail JAL, rd=x0) |

The worker at 0x4200a64a consumes eleven masks in this exact order. For each bit, it tests (pending & mask) != 0; after the corresponding work it clears that bit with pending &= ~mask, then stores the updated word:

| Mask | Persistence/follow-on action | Clear expression |
|---:|---|---|
| 1 | wifi_info (228 B) and hotspot_ip (4 B) BLOB writes | pending &= ~1 |
| 2 | bambu_mqtt_info (169 B) BLOB write | pending &= ~2 |
| 512 | ha_mqtt_info (146 B) BLOB write | pending &= ~512 |
| 4 | ui_info (4 B) BLOB write | pending &= ~4 |
| 128 | moonraker_info (132 B) BLOB write | pending &= ~128 |
| 8 | helper 0x4200a266 writes panda_breath (36 B) | pending &= ~8 |
| 1024 | device_auth (290 B) BLOB write | pending &= ~1024 |
| 256 | ntc_bit (4 B) BLOB write | pending &= ~256 |
| 16 | sign (4 B) BLOB write | pending &= ~16 |
| 32 | follows helper 0x420150e2, which reaches wait helper 0x42007894 with literal argument 2000 | pending &= ~32 |
| 64 | if the bit is set, clears it and calls helper 0x4200059a; if clear, returns to the 1000 wait point | pending &= ~64 |

This confirms a producer/consumer dirty-bit state machine at machine-code level. The direct producer values observed (2, 8, 16, 64, 128, 256, 1024) do not include all worker-consumed masks (1, 4, 32, 512). This is an evidence-coverage gap, not proof that these other values are impossible: indirect calls or other initializers may exist. The business meaning of 0x3fc9dd40 and helper 0x4200059a remains unresolved.

Canonical detailed record: [Stage 141 report](nvs-pending-marker-producers-and-worker-sweep.md) · [structured evidence](nvs-pending-marker-producers-and-worker-sweep-evidence.json) · [verifier](../tools/verify_agent00_nvs_pending_marker_sweep.py) · [workflow](../.github/workflows/agent00-stage141-nvs-pending-marker.yml) · [successful CI receipt](agent00-stage141-ci-result.json).

### I.5 Wait-path and timing limits

The NVS worker's outer pass supplies literal 1000 to wait helper 0x42007894. The mask-32 follow-on supplies literal 2000 through wrapper 0x420150e2. The helper path includes an internal veneer/dispatch through 0x420e7566 and IRAM address 0x4038aa3e. Static disassembly shows separate zero/nonzero branches and internal state/polling paths, but the available evidence does not establish a public vTaskDelay, xQueueReceive, esp_timer, millisecond, FreeRTOS-tick or microsecond contract for these exact vendor callsites. Therefore these values remain raw integers; no polling interval, latency budget, CPU duty cycle or energy estimate is inferred. Helper 0x4200059a is also not assigned a task-delete, worker-stop or cleanup API name.

### I.6 Unified interpretation, clean-room boundary and open questions

Supported, implementation-neutral observations for independent review:

1. The OTA queue worker uses a shared MQTT client-handle slot; local publish IDs are compared with published-event IDs before a completion-context token is updated.
2. The previous_result_puback admission byte is set by a Boolean derived from the exact-success return of a generic worker launcher on the unique direct caller path found. That launcher receives the nvs callback/name tuple.
3. The NVS callback writes the ten exact BLOB key/value/length tuples listed above through a common writer and one helper-mediated path.
4. The pending-state word is OR-updated by marker producers and consumed by eleven ordered ANDI tests. Processed bits are cleared using complementary masks.
5. The adjacent notification byte is set only when an incoming marker intersects 0x70; its business meaning remains unresolved.
6. Journal validation and sequence reservation failures can clear the PUBACK-named admission byte; a separate inhibit byte gates re-arm.
7. A second OTA command path requires a compound group of state bytes/handles and performs a five-entry reconciliation flow.

Open questions remain explicit:

- Is there an indirect producer or initializer for masks 1, 4, 32 or 512?
- What are the full semantics and consumer set of 0x3fc9dd40?
- What is the real API contract and time unit for 0x42007894 and its 1000/2000 arguments?
- What does helper 0x4200059a do on the mask-64 path?
- What internal object, queue or scheduler primitive does generic launcher 0x420e7cc0 use? No standard xTaskCreate signature is asserted.
- Under what runtime conditions does the launcher return exactly 1, and can that result change after launch?
- Does a real device emit a broker-visible PUBACK for the correlated publish ID, and does a remote application/server acknowledge semantic processing?
- How does the NVS BLOB writer report, retry or recover write/commit failures under contention, reset or power interruption?
- How do concurrent producers interact with the worker's bit clear/store sequence? No race-freedom or lost-update guarantee is inferred from static code.

This is reverse-engineering evidence, not an approved THERMION implementation specification. Any future handoff must be independently authored, implementation-neutral and reviewed under the mandatory Independent Clean-Room Firmware policy, with all hardware, safety, security, provenance, privacy and acceptance gates preserved.

### I.7 Stage 142 — official V1.0.5 image format, OTA route and unresolved USB placement

The official Panda Breath repository contains a V1.0.5 directory with exactly two files: \`panda_breath_v1.0.5.bin\` (1,176,464 bytes; Git blob SHA-1 \`80483ad1f35841b8c7c95ceea85f2ceb532d6612\`) and a 73-byte version note stating that the release adds P3C binding support based on V1.0.4 functionality. The inspected official Releases endpoint is empty; no V1.0.5 bootloader, partition-table binary, merged factory image or USB flash manifest appears in that directory.

The BIN parses as an ESP image:
- Magic \`0xE9\`, six segments, DIO mode byte \`0x02\`, entry point \`0x40380438\`, chip-ID field \`5\` (ESP32-C3).
- Segment load addresses/lengths: \`0x3c0e0020/222632\`, \`0x3fc8da00/11204\`, \`0x40380000/28284\`, \`0x42000020/886748\`, \`0x40386e7c/27472\`, and \`0x50000010/4\`.
- Successful immutable-image verification: [Stage 142 CI](agent00-stage142-ci-result.json).

The file offset \`0x8000\` within this standalone application image is not the absolute flash offset \`0x8000\`. The ESP-IDF partition table is a separate flash-layout artifact; its absence from an application-only BIN is not evidence that the image is corrupt. Equally, the application's own header and load addresses do not reveal which absolute app/OTA partition offset is active on a particular device.

BIGTREETECH's [official Panda Breath guide](https://bttwiki.com/Panda_Breath.html) documents the V1.0.x web-UI update flow: Settings → Firmware OTA Update → select the \`.bin\` file → wait for completion and automatic restart. Restore Factory Settings is a separate UI action. The inspected guide does not provide a USB serial flash offset. Thus the evidence-supported method for a compatible V1.0.x device is the product's own OTA updater; USB/esptool placement remains unresolved without a vendor flash map, factory bundle or read-only target partition-table evidence.

The recommended default is preserve settings: do not invoke Restore Factory Settings, NVS erase or global flash erase as part of an ordinary upgrade. The public guide does not guarantee preservation of every individual NVS key/schema, so no stronger claim is made. Before using OTA, read the current firmware version from Settings and verify the device is on the compatible V1.0.x track. Do not downgrade or cross from a distinct 04.00.00.02 firmware family without explicit vendor compatibility evidence.

#### I.7.1 THERMION USB Flasher safeguard correction

Review of both THERMION USB Flasher generations found an unsafe convenience default: the first BIN's address field was prefilled with \`0x10000\`. Both interfaces have now been changed to start with a blank address. The newer UI's image-row collection also preserves rows with a missing address so that validation rejects the plan rather than silently dropping that BIN. Regression tests explicitly reject a missing address. The tool still supports explicit user-supplied multi-image plans; it does not infer a product's flash map. Windows runner verification is recorded in the subsequent build runs; physical USB flashing remains untested.

Detailed evidence: [Stage 142 report](panda-breath-v1-0-5-image-and-usb-flash-boundary.md) · [structured evidence](panda-breath-v1-0-5-image-and-usb-flash-boundary-evidence.json) · [verifier](../tools/verify_agent00_v105_image_boundary.py) · [workflow](../.github/workflows/agent00-stage142-v105-image-boundary.yml) · [successful CI receipt](agent00-stage142-ci-result.json).

Open USB requirements remain: vendor-provided V1.0.5 absolute flash manifest, complete matching factory package, or a safe read-only dump of the actual device partition table and bootloader metadata with recovery plan. Until then no USB address is authorized by evidence.

### I.8 Stage 143 — product-specific V1.x USB slot map cross-check

The independent DragonBreath project publishes a stock Panda Breath partition table and explicitly says it is byte-identical to stock, confirmed on firmware 1.0.3 and 1.0.4:

| Partition | Offset | Size |
|---|---:|---:|
| NVS | 0x9000 | 0x5000 |
| OTA data | 0xE000 | 0x2000 |
| app0 / ota_0 | 0x10000 | 0x1E0000 |
| app1 / ota_1 | 0x1F0000 | 0x1E0000 |
| SPIFFS | 0x3D0000 | 0x2F000 |
| coredump | 0x3FF000 | 0x1000 |

The V1.0.5 application image (1,176,464 bytes) fits either 1,966,080-byte application slot. Its release note says the firmware adds P3C binding based on V1.0.4 functionality. This gives a strong product-specific continuity case for the same V1.x offsets, but the available public evidence still lacks a direct V1.0.5 device partition-table dump.

For an actual device whose partition table confirms the V1.x layout, the application addresses are app0 0x10000 and app1 0x1F0000. A write to app0 alone may not become active if otadata selects app1. A slot-aware operation must inspect the boot metadata or, after a verified full backup and confirmed layout, deliberately populate both application slots with the same verified image. Preserve bootloader, partition table, OTA metadata and NVS; do not global-erase for an ordinary app replacement.

This map must not be projected onto 04.00.00.02. The official guide treats 4.x as a distinct firmware family, and the independent project reports that restoring a 4.x unit to stock V1.x may require a complete older V1.0.4 backup; app-only flashing was not confirmed in its test. For 4.x or unknown layouts, first read the entire 4 MiB flash, then inspect the actual partition table and OTA data; a matching complete factory image may be required.

Detailed record: [Stage 143 report](panda-breath-v1x-usb-slot-map-crosscheck.md) · [structured evidence](panda-breath-v1x-usb-slot-map-crosscheck-evidence.json).

## J. Editorial integrity and completion

- 3/3 canonical master sources retrieved at the same pinned snapshot; exact source blob identities verified.
- 25/25 AC domains with one primary synthesis each; 151/151 Agent 02 historical identifiers present once in their primary domain source-link list.
- 31/31 Agent 01 provider-specific groups reproduced, all 10 shared principle IDs cross-mapped, all six open-item IDs preserved.
- 12/12 Agent 99 packages, 58/58 comparative finding summaries and independent verification objectives, 121/121 historical identifiers and all 42 existing package-to-domain links retained. Research quarantine removed; no raw private code or implementation transferred.
- 120/120 Agent 01, 61/61 Agent 02, 15/15 Agent 99 archived path/blob entries represented; 196 distinct path/blob pairs. Counts refer to the respective source inventories, not new independent verification of all archived payloads.
- No historical evidence files deleted or overwritten; the current policy and canonical masters were updated; no new test execution, code implementation, device operation, physical safety closure or claim of actual product compatibility. The latest mandatory clean-room policy supersedes the prior reference-code reuse permission.
- This is the unified reading and evidence-navigation point for Agents 00, 01, 02, 98 and 99, including the bounded Agent 00 OTA/MQTT/NVS extension in section J and authorized comparative findings. Agent 00's earlier primary catalogue, full historical archive and individual detailed reports remain separately authoritative; section J does not duplicate or overwrite that archival corpus.

