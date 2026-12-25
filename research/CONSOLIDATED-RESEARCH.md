# THERMION — Unified Research and Evidence Catalogue

**Document:** THM-RESEARCH-MASTER · **Revision:** 08 · **Date:** 2026-12-25  
**Scope:** Agents 00, 01, 02, 98 and 99 · **Language:** Technical English  
**Pinned source snapshot:** [`d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc`](https://github.com/decopa-eng/THERMION/tree/d7b76a44b1fd2165427cc053aa5bb0bfe4f8a3bc)  
**Current inventory snapshot:** `1b6554d11a9c50ed2daf06710a7459ee06b28a08` (see Sections K–P)  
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



## K. Complete primary research coverage — Agent 00, thematic extension

Audit snapshot: `1b6554d11a9c50ed2daf06710a7459ee06b28a08`. The earlier master used links to the separate primary catalogue and supplement; direct coverage was incomplete. This section integrates the domain-level conclusions, supersession ledger and evidence boundaries from the primary catalogue, plus the remaining source-index observations grouped by subject. These are historical analyst findings, not admitted specifications. Later sections and individual receipts control if an older index entry says a result is pending. Repeated findings are not counted as new experiments. Raw reference implementation is not imported.

### K.1 Primary domain synthesis, reconciliation and measured evidence

#### 1. Current domain conclusions

| Domain | Current evidence, not product acceptance | Existing gates |
|---|---|---|
| A. Primary image and provenance | Six official applications, 7,321,200 bytes; all six file/internal digests and XOR checked; 36 segment fingerprints and 30 directed exact-block comparisons. Header size is a declaration, not installed Flash; no secure-boot authenticity. Keep 04.x a separate analysis family. No source or binary reuse. | THM-OPEN-005,006,010 |
| B. Thermal request, fault and safety control | Two-stage policy/request/IRQ handoff; selected sensor-status and elapsed supervision paths clear requests. Conditional mode-disable setter, notification word, update busy word, operation count and physical feedback are distinct. No universal fault latch, physical off or shutdown-time proof. Vendor comparison constants are observations, never approved limits. | THM-OPEN-001,002,003,004,006 |
| C. Sensor acquisition, calibration and freshness | Two selected ADC channels, separate calibration gates and five-sample averaging; table invariants corroborated for six images without reproducing tables. Raw classification, calibrated value, loop timestamp, validity and coherent publication are not interchangeable. Physical roles, calibrated accuracy and sample age remain unverified. | THM-OPEN-003,002,006 |
| D. Startup, interrupts, reset and independent physical protection | All six selected BSS clear ranges contain prior logical requests; five legacy local control entries register IRQ before output configuration; selected 04.x reverses that order and checks errors. GPIO latch, output enable, pad/load state and sensor-ready state are distinct. Watchdog/brownout paths are static; independent cutoff and actual revision remain unproven. | THM-OPEN-001,002,003,004,006 |
| E. Operating modes, local inputs and indicators | Mode selection and enable fields are separate. Selected 04.x input timer/list, 10-ms nominal observation window, pending vs published events and update-generation suppression are evidenced. Deferred defaults/restart linkage and indicator mapping are not complete factory-reset semantics or physical LED behavior. | THM-OPEN-001,002,007,008 |
| F. Printer telemetry, AUTO freshness and public protocol boundaries | Bambu and Moonraker field projection, session state and selected AUTO consumer traced; both selected threshold operands use target temperature. Klipper-associated alternate record is not proof of a live connection. Retry/discovery/connection timers are not per-field expiry. Network authentication, complete producer coverage and stale behavior open. | THM-OPEN-002,006,008 |
| G. BLE provisioning and radio lifecycle | Selected GATT bounds, callback staging, host/controller lifecycle and cleanup evidence. Normal shutdown, complete authenticated lifecycle and actual resource reclaim remain open. No private credential extraction or cloud impersonation. | THM-OPEN-006,008,010 |
| H. OTA integrity, journal and recovery | Application digest, journal CRC/bounds, selected mark-valid and rollback invocation are distinct from actual security policy and physical isolation. Stage 64 full-file screen found three raw magic hits, zero plausible standard records. No installed partition/eFuse/bootloader evidence; no deployment. | THM-OPEN-001,002,004,005,008 |
| I. Persistent schema, deferred writes and migration | Selected legacy payload sums 429/429/565/711/719 B and 04.x 1021 B; six distinct expected markers. 255 direction/key cases, 285 abstract interruption prefixes and 570 abstract publication cases demonstrate model boundaries only. Per-key commit is not a multi-key transaction; actual migration and durable intent remain open. | THM-OPEN-002,005,008 |
| J. Network and crypto resource lifecycle | Selected task stacks and MQTT buffers, Wi-Fi requests, pbuf/TCP and TLS allocation paths; all six selected TLS record requests total 21,146 B per setup path, not measured peak. Revised mailbox requests 220/116 B include queue control. Crypto lock/DMA lifetime and actual simultaneous contexts open. | THM-OPEN-006,008,009 |
| K. Heap, SRAM and power budget | Selected capability routing, TLSF/coalescing/realloc, SRAM alias and startup reclaim contracts; no free-heap/fragmentation benchmark. Nominal clock-query and Wi-Fi power-save paths do not prove runtime frequency, current consumption or safe power-state choice. | THM-OPEN-001,006,009 |
| L. Scheduler, timers and synchronization | Selected ready-list, ISR context, tick replay, timer backlog, notifications, queue/mutex and Event Group paths. Nominal tick 1 kHz; actual control period, starvation, latency, cache-disabled closure and full CFG not measured. Timeout bitmap review concern is not a reproduced fault. | THM-OPEN-002,006,009 |

#### 2. Supersession and reconciliation ledger

Retain original Git history. Use the current attribution instead of superseded historical wording. Cross-reference both records where a later pass refines rather than contradicts.

| Ref | Historical record | Current authority | Reconciliation |
|---|---|---|---|
| C01 | observations.md / THM-RE-001 | primary-fingerprints.md / THM-BIN-001; hardware-protection-partition-boundary.md / THM-OTA-012 | Header speed nibble F means divider one; replace early 80 MHz wording. Actual clock unmeasured. |
| C02 | observations.md / THM-RE-012 | stage-07-thermal-timing.md; stage-08-architecture.md; stage-09-delay-refinement.md | 500 is a tick argument; nominal tick established later; no measured period. |
| C03 | ble-app-auto-cross-version.md / THM-NET-006 | mqtt-event-projection.md / THM-NET-013 | Both selected threshold operands are target, not actual. |
| C04 | netconn-pbuf-resource.md / THM-RES-020 | tcp-pbuf-allocation.md / THM-RES-021–022 | Earlier literal screen missed C.LUI; selected 04.x initial 5760 B established, not legacy runtime windows. |
| C05 | lwip-mailbox-resource.md / THM-RES-014 | queue-mutex-resource.md / THM-RES-078 | Earlier 136 B was an incomplete subtotal; 220 B core and 116 B receive mailbox are calculated requests including queue control. |
| C06 | sensor-publication-coherency.md (historical IDs 005–008) | thermal-fault-routing.md registry correction; current SENS-009–012 | Stage 24 retains SENS-005–008; stage 57 uses SENS-009–012. |
| C07 | button-mode-cross-version.md / THM-UI-004 | button-event-lifetime.md / THM-UI-008 | Suppression tracks update busy generation, not demonstrated mode change. |
| C08 | button-event-lifetime.md initial CI failure | 1dca2fe691f0766b57087f1c3add0a2bb6581f06 | Compressed-LUI decoder fixed; final successful run preserved. |
| C09 | hardware-protection-partition-boundary.md historical THM-OTA-011 | current THM-OTA-013 | Stage 27 THM-OTA-011 retains distinct boot-comparison identity. Stage 64 partition screen renumbered only; CI and evidence unchanged. |
| C10 | task-resource-inventory.md | primary-fingerprints.md; manifest.json | Per-image overhead, not constant. 1.0.4 plaintext 212139 B versus 1.0.5 uncompressed 212141 B are different version measurements; compression correlation is not attribution. |
| C11 | mode-ota-cross-version.md / THM-OTA-001 | update-admission-lifetime.md; thermal-fault-routing.md | Software guard acknowledgment is not proof of physical off or permission to re-arm. Mode ordinal zero is not independently verified physical off. |
| C12 | ota-integrity-cross-version.md unresolved mark-valid/rollback | ota-recovery-validation.md; reset-recovery.md | Selected invocation resolved; actual bootloader/eFuse/rollback configuration remains unknown. |

#### 3. Verification accounting (last observed completed run)

[Run 51513093976](https://github.com/decopa-eng/THERMION/actions/runs/51513093976), job 159198949337, exact verified commit c8bf6e2c5d20ec7fcece859605508521106a4fec; prior result [Stage 69](agent00-stage69-ci-result.json). Count the latest cumulative suite once, not the sum of historical runs.

| Evidence class | Count | Meaning |
|---|---:|---|
| Static anchor/image groups | 174 | Selected metadata/operand/control-transfer checks, not exhaustive CFG |
| Synthetic/abstract cases | 5222 | Independent arithmetic and requirements models, not vendor execution |
| Nominal entry arithmetic groups | 6 | Storage accounting model, not measured Flash |
| Total counted checks/cases/groups | 5402 | All passed in the cited prior run |
| Physical tests in that suite | 0 | No deployment or physical acceptance |

This Stage 70 pass audits the existing results and source registry. It does not claim a new primary CI run or new firmware tests.

#### 4. Residual evidence and stop criteria

The [shared backlog](open-issues.md) is authoritative; all five P0, five P1 and one P2 items remain open. Prioritize new evidence over repeated negative scans.

| Gate | Current missing evidence | Recommended next discriminator (not authorization) |
|---|---|---|
| 001 | Actual PCB revision, physical output/polarity and reset/partial-power state | Manufacturer schematic or qualified isolated inspection and documented electrical measurement |
| 002 | Complete request ownership, persistent fault/re-arm and actual shutdown latency | Independent requirements review and non-energized simulated fault/ownership tests; physical acceptance separately |
| 003 | Actual NTC topology, independent calibration and per-channel coherent validity | Independently characterized safe sensor fixtures; no copied table |
| 004 | Independent thermal cutoff, stuck-switch and protective isolation | Qualified inspection of actual protective parts and circuit independence |
| 005 | Installed partition/bootloader/eFuse and recovery evidence | Authorized read-only metadata acquisition when separately approved; no flash or reset operation in this stage |
| 006 | Indirect CFG, callback consumers and measured timing | Targeted unresolved application-specific traces; stop repeating already exhausted direct-address scans |
| 007 | Actual button/indicator mapping by revision | Manufacturer mapping or safe isolated verification |
| 008 | Authentication, protocol freshness, full event consumption and durable migration | Authorized local protocol fixtures, exact schema/semantic validation, independent fault models |
| 009 | Exact C++23 toolchain/build compatibility and measured RAM/Flash/CPU | Separate independently authored SDK build baseline when implementation gates permit |
| 010 | Independent staffing, reviewed neutral handoff and provenance/licensing | Explicit independent review and attestation before implementation transfer |
| 011 | Logo import and small-size variant | Approved asset retrieval and review |

No percentage of firmware completeness inferred from these counts. No production thresholds, GPIO mapping, reference code, calibration table, private schema or vendor assets approved. No target execution, hardware access, deployment or physical gate closure.



### K.2 Primary stages 71–116, supplemental lifecycle and resource synthesis

#### Stage 107 — Primary research catalogue supplement and bounded desk-research handoff

Agent 00 / 2026-12-24. Pinned repository snapshot 24b6dbe07467fb4b2dd0bca6235158e87b4624eb. This supplements the [Stage 70 primary master catalogue](agent00-primary-catalogue.md) without changing its 68 historical reports or the cross-agent master. [Machine-readable supplement](agent00-primary-supplement-evidence.json). 36 additional stage reports, 71–106, indexed once by Git blob identity. Combined catalogue coverage: 104 distinct report files. Editorial inventory, not 104 independent discoveries or proof of exhaustive reverse engineering.

#### Consolidated reading order

##### Event and lifecycle (stages 71, 72)

Selected producer/bounded provenance confirmed; consumer and clear unresolved, no repeat negative scan.

- 71: [local-action-record-ownership](local-action-record-ownership.md)
- 72: [local-action-address-provenance](local-action-address-provenance.md)

##### Drying and mode semantics (stages 73, 74, 75, 76, 77, 78, 79, 80, 81)

Six-image duration/restore and selected reporting paths; physical restart, durable outcome and safe authorization remain open.

- 73: [drying-session-lifetime](drying-session-lifetime.md)
- 74: [drying-cross-version](drying-cross-version.md)
- 75: [drying-material-cancellation](drying-material-cancellation.md)
- 76: [drying-legacy-profile](drying-legacy-profile.md)
- 77: [mode-change-recovery](mode-change-recovery.md)
- 78: [mode-restore-rearm](mode-restore-rearm.md)
- 79: [fault-work-gate-acceptance](fault-work-gate-acceptance.md)
- 80: [legacy-fault-report-durability](legacy-fault-report-durability.md)
- 81: [legacy-dirty-producers](legacy-dirty-producers.md)

##### Transport and admission (stages 82, 83, 84, 85, 86, 89, 90)

Selected ownership, reconnect, parser and certificate construction; correlated acknowledgments, end-to-end auth, field expiry and actual cleanup remain open.

- 82: [legacy-websocket-lifetime](legacy-websocket-lifetime.md)
- 83: [legacy-websocket-shutdown](legacy-websocket-shutdown.md)
- 84: [cloud-mqtt-session-lifetime](cloud-mqtt-session-lifetime.md)
- 85: [mqtt-reconnect-lifetime](mqtt-reconnect-lifetime.md)
- 86: [source-field-freshness](source-field-freshness.md)
- 89: [mqtt-tls-verification](mqtt-tls-verification.md)
- 90: [ble-parser-admission](ble-parser-admission.md)

##### Logical outputs and restart (stages 87, 88)

Logical mirrors and restart intents are not physical load feedback; no deployment authorization.

- 87: [gpio-request-mirror](gpio-request-mirror.md)
- 88: [restart-output-admission](restart-output-admission.md)

##### Resource and scheduling (stages 91, 92, 93, 94, 95, 96, 97, 98)

Static image/heap/stack accounting and selected scheduler lifetimes; measured resource residency, timing and product build remain open.

- 91: [static-sram-budget-cross-version](static-sram-budget-cross-version.md)
- 92: [heap-telemetry-largest-fit](heap-telemetry-largest-fit.md)
- 93: [task-termination-reclaim](task-termination-reclaim.md)
- 94: [task-creation-rollback-ownership](task-creation-rollback-ownership.md)
- 95: [task-initialization-admission](task-initialization-admission.md)
- 96: [task-context-tls-boundary](task-context-tls-boundary.md)
- 97: [task-stack-target-contract](task-stack-target-contract.md)
- 98: [primary-resource-ledger](primary-resource-ledger.md)

##### Target C++23 TLS and runtime ABI (stages 99, 100, 101, 102, 103, 104, 105, 106)

Five ET_REL profiles and one explicit partial link verified; final link and real concurrency/failure behavior open. Stage 106 CI last checked in progress.

- 99: [task-cpp23-tls-object-experiment](task-cpp23-tls-object-experiment.md)
- 100: [task-tls-cleanup-lifetime](task-tls-cleanup-lifetime.md)
- 101: [task-cpp23-destructor-provider](task-cpp23-destructor-provider.md)
- 102: [task-tls-archive-attribution](task-tls-archive-attribution.md)
- 103: [task-tls-placement-compatibility](task-tls-placement-compatibility.md)
- 104: [task-tls-residual-dependencies](task-tls-residual-dependencies.md)
- 105: [task-tls-first-use-publication](task-tls-first-use-publication.md)
- 106: [task-tls-return-flow](task-tls-return-flow.md)

#### Evidence accounting and residual gates

Latest verified cumulative primary suite [51571791065](https://github.com/decopa-eng/THERMION/actions/runs/51571791065): 7,477 counted groups/cases (510 OEM static, 8 public SDK source, 6,953 synthetic/abstract, 6 arithmetic); five independently compiled ET_REL object profiles and one explicit one-member partial link tracked separately. Stage 105 abstract model executed connector-side, Stage 106 replay/return-register inspection [51574677122](https://github.com/decopa-eng/THERMION/actions/runs/51574677122) last observed in progress. Do not add historical counts or count pending tests as successful. No physical test performed.

| Outstanding discriminator | Why not closed |
|---|---|
| THM-OPEN-006 | Complete CFG, indirect-call reachability and measured timing not established. Avoid duplicate bounded negative scans. |
| THM-OPEN-008 | Selected network/parser contracts not end-to-end authorization or field freshness. |
| THM-OPEN-009 | Exact isolated C++23/Picolibc object feasibility established, not final product link or runtime resource baseline. |
| THM-OPEN-010 | Independent staffing, reviewed neutral handoff and admission still open. |
| THM-OPEN-001–005 | Physical revision, protection, calibrated sensing and installed boot/security evidence remain open. |

The Stage 104–105 first-use/ownership concerns are source/abstract evidence, not reproduced runtime faults. No independent implementation code, physical action, final product configuration, or measured savings. After the pending return-flow receipt, prioritize distinct acceptance evidence, not further equivalent TLS or raw-offset scans. The existing shared backlog remains authoritative; no gate closed by this editorial audit. Independent Clean-Room Firmware mandatory.

#### Verified Stage 106 result

[Run 51574677122](https://github.com/decopa-eng/THERMION/actions/runs/51574677122), job 159401622076, exact head 24b6dbe07467fb4b2dd0bca6235158e87b4624eb: SUCCESS. Logs confirm 24/24 abstract ownership combinations and archive inspection PASS. Both archive members have identical SHA-256 ead442a5a43a83bcf26693d157ceb60cdbda509bd2d79fc372e1364d171421ad. [Actual receipt](agent00-stage106-ci-result.json).

| Selected call | Section-relative call offset | First fallthrough overwrite offset |
|---|---:|---:|
| pthread_key_create | 0x2a | 0x32 |
| pthread_once | 0x24 | 0x2c |
| pthread_setspecific | 0x5e | 0x66 |

The three recognized immediate overwrites of a0 without an observed intervening read corroborate the selected source-level status handling concerns. This is actual compiled member evidence, not a whole-function CFG, final application provider proof, or target reproduction of either failure. Primary cumulative suite remains 7,477; count this distinct replay (24 cases) and three archive observations separately. No runtime savings or physical P0 closure.

#### Stage 115 catalogue update

Conditional heap free metric comparison and Stage114 deterministic CI replay correction: [Stage 115 report](heap-api-cross-metric.md). No actual runtime mismatch established.

**Stage 114 runner closure:** corrected run 51580943461 succeeded with 726/726 largest-free and 12/12 summed-metric combinations. See [receipt](agent00-stage114-ci-result.json). Stage 115 conditional API semantics is separately covered in [heap-api-cross-metric.md](heap-api-cross-metric.md).

#### Stage 116 catalogue update

Selected OTA journal writer and sequence ordering evidence, with CI receipt: [Stage 116 report](ota-journal-write-order.md), [run result](agent00-stage116-ci-result.json). Durable commit and atomicity remain unresolved.


### K.3 Additional directly indexed source reports, organized by subject

#### Sensors, thermal behavior and safety

- [Stage 56 — ADC calibration arithmetic](adc-calibration-arithmetic.md), [evidence](adc-calibration-arithmetic-evidence.json): selected constructor/callback, allocations, term workload and independent raw-count envelope.
- [Stage 55 — ADC calibration and cross-version filter](adc-calibration-cross-version.md), [evidence](adc-calibration-cross-version-evidence.json): six-image table checks, legacy filter layout, selected ADC configuration and repeatable host verification.
- [Stage 54 — ADC filter and workload](adc-filter-workload.md), [evidence](adc-filter-workload-evidence.json): selected driver lock path, rolling mean, bounded lookup, sample validity boundary and static floating-helper workload.
- [Stage 74 — Cross-version drying](drying-cross-version.md), [evidence](drying-cross-version-evidence.json): five legacy countdowns, terminal/disabled behavior and selected presets.
- [Stage 76 — Legacy profile attribution](drying-legacy-profile.md), [evidence](drying-legacy-profile-evidence.json): legacy numeric branch mapping and independent time-accounting examples.
- [Stage 75 — Drying material and cancellation](drying-material-cancellation.md), [evidence](drying-material-cancellation-evidence.json): canonical profile mapping, explicit start parameter ownership and stop/reset boundaries.
- [Stage 73 — Drying session lifetime](drying-session-lifetime.md), [evidence](drying-session-lifetime-evidence.json): selected timebase, duration units, fractional elapsed boundary and completion reporting.
- [Stage 79 — Fault work gate and proposed re-arm acceptance](fault-work-gate-acceptance.md), [evidence](fault-work-gate-acceptance-evidence.json): five legacy fault-to-record links and finite independent acceptance model.
- [Stage 80 — Legacy fault report and durability](legacy-fault-report-durability.md), [evidence](legacy-fault-report-durability-evidence.json): selected flag consumers, reporting priority and separate dirty-word persistence.
- [Stage 57 — Sensor publication coherency](sensor-publication-coherency.md), [evidence](sensor-publication-coherency-evidence.json): selected error/abort contract, gated publication and independent coherency model.
- [Stage 23 — Sensor status and sample-age readiness](sensor-status-freshness.md), [evidence](sensor-status-freshness-evidence.json): direct status dataflow in two families, state-dependent publication, local timestamp consumer and idle readiness boundary.
- [Stage 07: thermal arithmetic and task timing](stage-07-thermal-timing.md): ROM symbol validation, vTaskDelay identification across all six images, task registration and GPIO19 reference-selection evidence.
- [Thermal control and timing](thermal-control-cross-version.md), [structured evidence](thermal-control-evidence.json): request handoff, six 104/11999 comparison anchors, five 59999 anchors, and 04.x event-driven policy bridge.
- [Stage 58 — Thermal fault routing](thermal-fault-routing.md), [evidence](thermal-fault-routing-evidence.json): selected conditional mode-disable, notification and request-clear paths; Stage 57 ID collision corrected.

#### Image, boot, update and persistence

- [Stage 107 — Primary catalogue supplement](agent00-primary-supplement.md): stages 71–106 grouped, 36 additional reports pinned, outstanding gates preserved.
- [Agent 98 — Panda Breath ESP32-C3 flash corruption and stock-layout recovery audit 52](agent98-panda-breath-stock-layout-recovery-audit-52.md), [structured evidence](agent98-panda-breath-stock-layout-recovery-audit-52.json): validates exact Panda 1.0.5 app0 and Panda 1.0.4 app1 images in the 4 MiB backup; identifies EmberCore overwrite ranges and missing boot/partition/NVS/OTA metadata; audits DragonBreath's stock-layout partition table and retrieves a successful ESP-IDF v5.3.5 bootloader/partition CI artifact; recovery remains gated on read-only eFuse and board-revision checks; no device writes performed.
- [Stage 64 — Hardware protection and partition boundary](hardware-protection-partition-boundary.md), [evidence](hardware-protection-partition-boundary-evidence.json): manufacturer claims classified, independent physical cutoff unproven, full-file partition signature screen and header limits.
- [Interrupt and persistence cross-version analysis](irq-persistence-cross-version.md) — selected interrupt/event and persistence relationships; distinguish static evidence from measured latency and durability. See the primary catalogue for provenance.
- [Stage 77 — Mode change and recovery](mode-change-recovery.md), [evidence](mode-change-recovery-evidence.json): selected admission return contract, change flag consumption and fault recovery boundary.
- [Operating modes and OTA control coordination](mode-ota-cross-version.md), [structured evidence](mode-ota-evidence.json): mode identity and enable fields, 04.x command validation, GPIO21 decision paths and software update guard handshake.
- [Stage 68 — NVS cross-version migration boundary](nvs-cross-version-migration.md), [evidence](nvs-cross-version-migration-evidence.json): selected legacy record inventory, length changes and startup marker comparison.
- [Stage 69 — NVS migration fault model](nvs-migration-fault-model.md), [evidence](nvs-migration-fault-model-evidence.json): pinned upstream contract, directional metadata comparison, abstract fault boundaries and entry estimates.
- [Stage 25 — NVS restore and restart boundary](nvs-restore-error.md), [evidence](nvs-restore-error-evidence.json): 04.x ntc_bit restore, cross-family error cleanup, deferred-write result and strict OTA read distinction, selected mode normalization.
- [Stage 67 — NVS schema and deferred write](nvs-schema-deferred-write.md), [evidence](nvs-schema-deferred-write-evidence.json): selected key/length inventory, worker mask order, producer boundary and synchronous configuration path.
- [Stage 131 — OTA payload to outbound up/ack queue](ota-ack-queue-trace.md): direct OTA caller route-key/payload handoff into the common staging routine; maps to the seventh topic slot (up/ack), verifies per-message 2048-byte, four-record and 6144-byte aggregate bounds. MQTT publish/PUBACK remain open.
- [Stage 129 — OTA JSON envelope and message identity](ota-envelope-builder.md): versioned ack envelope, conditional payload/reply_to, ten-iteration RNG-register-backed msg_id generator and signed-i64 /1000-to-double timestamp transform; entropy and timestamp semantics remain bounded.
- [Stage 126 — OTA event JSON field contracts](ota-event-schema-validation.md): strcmp-selected ota_upgrade and ota_device_status schemas, JSON node type tags, and nested components.hw0003 validation.
- [Stage 127 — OTA protocol generation delta](ota-generation-delta.md): compares 1.0.1–1.0.5 with 04.00.00.02; separates generic pushall sequence_id from the new ota_status_seq/ota_device_status mechanism and corrects legacy ota_journal provenance.
- [Primary image and OTA integrity](ota-integrity-cross-version.md), [structured evidence](ota-integrity-evidence.json): six image boundaries, digest comparison, four-iteration journal CRC and recovery-path limits.
- [Stage 118 — OTA journal helper xrefs](ota-journal-helper-xrefs.md): 25 helper callsites and exact journal/status key arguments; backend identity unresolved.
- [Stage 123 — OTA journal schema and CRC integrity](ota-journal-schema-integrity.md): ESP32-C3 ROM fingerprint, 4×568-byte journal slots, magic/version/CRC32-LE validation, missing-key vs corruption handling, status/progress admission.
- [Stage 116 — OTA journal write order](ota-journal-write-order.md): separate sequence update and journal-writer ordering; replay pending.
- [OTA MQTT publication boundary](ota-mqtt-publish.md) — selected application queue to QoS 1 publication path; broker and semantic acknowledgement remain unverified (Stage 132).
- [Stage 121 — Conditional OTA NVS entry budget](ota-nvs-2288-entry-budget.md): conditional 2,288-byte BLOB entry geometry, partition API write shape and fragmentation arithmetic; actual backend/length binding unresolved.
- [Stage 119 — Target-version NVS contract](ota-nvs-533-target-contract.md): ESP-IDF 5.3.3 signed release baseline for firmware reporting 5.3.3-dirty; API address mapping remains unresolved.
- [Stage 122 — OTA NVS API ABI binding](ota-nvs-api-abi-binding.md): strong binary/source correlation for NVS open/set_blob/get_blob/erase_key/commit/close, exact 2,288-byte and 8-byte BLOB lengths, separate application and NVS internal lock scopes.
- [Stage 117 — OTA NVS blob transaction](ota-nvs-blob-transaction.md): pinned SDK write-through, versioned BLOB ordering and startup repair; firmware helper mapping remains conditional.
- [Stage 120 — v5.3.3 NVS PageManager recovery](ota-nvs-page-manager-recovery.md): sequence-ordered duplicate resolution, legacy blob fallback and interrupted page compaction recovery; source-only, CI pending.
- [OTA read validation and first-boot confirmation](ota-recovery-validation.md), [structured evidence](ota-recovery-validation-evidence.json): read CRC, record bounds and history consistency, state query and mark-valid wrapper.
- [Stage 125 — OTA sequence to JSON status event](ota-sequence-event-trace.md): traces the 64-bit persisted ID through `__floatundidf`, JSON number property `sequence`, and `ota_device_status` event builder. The <2^53 ceiling preserves exact integer values through double serialization.
- [Stage 124 — OTA sequence high-water reservation](ota-sequence-reservation.md): 64-ID persistent block reservation, volatile +1 cursor, 64-bit carry/ceiling, reboot gap/no-reuse behavior, and 3 high-level caller sites.
- [Stage 128 — OTA task-result fallback schema](ota-task-result-schema.md): unnamed third validator branch, required field types, FAILED 22-code allow-list, conditional message/component_code rules, component_sn rejection guard, and CONFIRMED reuse of device-status metadata checks.
- [Primary segment fingerprints and IROM overlap](primary-fingerprints.md), [evidence](primary-fingerprints-evidence.json), [offline verifier](../tools/verify_primary_fingerprints.py): 36 segment digests, 15 pairwise comparisons, four directed independent repeats.
- [Stage 98 — Integrated primary resource ledger](primary-resource-ledger.md): six-image baseline, conditional task/MQTT/TLS, Wi-Fi/outbox and CPU accounting; no runtime measurement.
- [Stage 27 — Reset reason and OTA rollback invocation](reset-recovery.md), [evidence](reset-recovery-evidence.json): normalized reset classifier, recovery diagnostic dataflow, selected rollback call and distinct boot timer comparisons.
- [Stage 24 — Thermal state persistence and dual-loop readiness](thermal-state-persistence.md), [evidence](thermal-state-persistence-evidence.json): routing-associated state dirty mask/NVS paths in both families, legacy read-back, second timestamp writer and readiness failure label.

#### Hardware, lifecycle, authority and local control

- [Stage 110 — Observation publication acceptance](auto-observation-acceptance.md): independent abstract test oracle and Stage109 CI receipt.
- [Stage 111 — Observation ordering](auto-observation-order.md): partial-field supersession and epoch retirement oracle; Stage 110 CI closure.
- [Stage 30 — Brownout and shutdown callback lifecycle](brownout-shutdown.md), [evidence](brownout-shutdown-evidence.json): five-field initial BOD configuration, interrupt and reset path, five-slot shutdown registry and bounded caller screen.
- [Stage 65 — Button event lifetime](button-event-lifetime.md), [evidence](button-event-lifetime-evidence.json): selected periodic timer/list, millisecond sampling window, pending/publication and corrected busy-generation suppression.
- [Stage 17 — button events and mode outputs](button-mode-cross-version.md), [structured evidence](button-mode-evidence.json), [Ajan 00 continuity](../AGENT-00-HANDOVER.md).
- [Stage 62 — Control startup order](control-startup-order.md), [evidence](control-startup-order-evidence.json): five legacy entry sequences, six common output configuration records and selected 04.x readiness boundary.
- [Stage 63 — GPIO driver and interrupt service](gpio-driver-service.md), [evidence](gpio-driver-service-evidence.json): selected register contract, 176 B table request, registration/rollback and pending status dispatch.
- [Stage 87 — GPIO request mirror provenance](gpio-request-mirror.md), [evidence](gpio-request-mirror-evidence.json): six-image post-call reload and 04.x logical idle mirror origins.
- [Stage 47 — Interrupt context and scheduler resume](interrupt-context-resume.md), [evidence](interrupt-context-resume-evidence.json): selected ISR stack transition, hardware stack monitoring, pending-ready migration and deferred tick replay.
- [Stage 28 — Interrupt watchdog and external event observation](interrupt-watchdog-event.md), [evidence](interrupt-watchdog-event-evidence.json): IWDT startup/tick-hook stages, bounded timestamp reference screen, request/cache/mirror distinction.
- [GPIO7 timing and initialization](irq-timing-cross-version.md), [structured evidence](irq-timing-evidence.json): six rising-edge setups, timer and 18.18 ms split, ISR allocation and initialization differences.
- [Stage 72 — Bounded address provenance](local-action-address-provenance.md), [evidence](local-action-address-provenance-evidence.json): branch-following and call-preserved register screen, explicit negative-evidence limits.
- [Stage 66 — Local action and indicator](local-action-indicator.md), [evidence](local-action-indicator-evidence.json): selected reset-to-defaults request chain, bounded record producer and logical indicator transitions.
- [Stage 71 — Local action record ownership](local-action-record-ownership.md), [evidence](local-action-record-ownership-evidence.json): bounded producer, static ring span, adjacent word distinction and negative-evidence limits.
- [Stage 78 — Mode restore and re-arm boundary](mode-restore-rearm.md), [evidence](mode-restore-rearm-evidence.json): six-image record containment, five legacy work gates and 04.x selected normalization.
- [Stage 60 — Notification producer inventory](notification-producer-inventory.md), [evidence](notification-producer-inventory-evidence.json): fixed-mask wrappers, selected fetch-OR-like contract, bounded address search and explicit negative-evidence limits.
- [Stage 29 — RTC watchdog lifecycle and restart/panic boundary](rtc-watchdog-lifecycle.md), [evidence](rtc-watchdog-lifecycle-evidence.json): restart and panic RTC paths, registered startup release initializer, watchdog domains and physical limits.
- [Stage 09: bounded control-flow and NTC invariants](stage-09-control-flow.md), [structured evidence](stage-09-control-flow.json), [offline analysis tool](../tools/analyze_control_flow.cjs).
- [Stage 45 — Startup heap registration and reclaim](startup-heap-reclaim.md), [evidence](startup-heap-reclaim-evidence.json): runtime ROM reservation, selected region subtraction/merging, heap descriptors and deferred registration.
- [Stage 61 — Startup request initialization](startup-request-initialization.md), [evidence](startup-request-initialization-evidence.json): six-image BSS range operands, prior request containment, selected RTC zero-span and physical reset boundary.
- [Stage 26 — Startup watchdog and output initialization](startup-watchdog.md), [evidence](startup-watchdog-evidence.json): six-image initial TWDT configuration, reference scope, startup calls and checked GPIO init ordering.
- [Stage 50 — Direct notifications and stack watermark](task-notification-resource.md), [evidence](task-notification-resource-evidence.json): selected TCB notification fields, ISR wakeup and pending-ready routing, bounded callers and stack fill scan.

#### Network, security and interoperability

- [Stage 20 — AUTO alternate source and network timer separation](auto-source-freshness.md), [structured evidence](auto-source-freshness-evidence.json): Klipper-associated record and retained Moonraker configuration, three distinct timing comparisons, teardown path and unresolved freshness.
- [Stage 19 — BLE application handoff and AUTO telemetry bridge](ble-app-auto-cross-version.md), [structured evidence](ble-app-auto-evidence.json): callback registration, two TX staging regions, selected cleanup paths, masked field transfer and AUTO consumer.
- [Stage 22 — BLE host/controller lifecycle](ble-lifecycle.md), [evidence](ble-lifecycle-evidence.json): SDK wrapper matching, controller state transitions, host exit and bounded cleanup-reference search.
- [Stage 90 — BLE parser admission](ble-parser-admission.md), [evidence](ble-parser-admission-evidence.json): selected repeated operation-state checks, typed lookup and rejection ownership.
- [04.x BLE provisioning transport](ble-provisioning-cross-version.md), [structured evidence](ble-provisioning-evidence.json): direct GATT table, bounds, MTU-aware pending path and seven GAP events.
- [Stage 84 — Cloud MQTT session lifetime](cloud-mqtt-session-lifetime.md), [evidence](cloud-mqtt-session-lifetime-evidence.json): selected admission, subscription counter and teardown ownership.
- [Stage 39 — Crypto hardware and initial allocator binding](crypto-allocator-resource.md), [evidence](crypto-allocator-resource-evidence.json): six-image register-base screen, selected AES/SHA hardware paths, legacy RSA register evidence and TLS initial capability binding.
- [Stage 40 — Shared crypto locks and GDMA allocation](crypto-gdma-lock.md), [evidence](crypto-gdma-lock-evidence.json): shared AES/SHA lock, nested candidate, lazy channel pair, retry and selected cleanup.
- [Stage 42 — Capability-aware heap and TLSF](heap-tlsf-resource.md), [evidence](heap-tlsf-resource-evidence.json): checked calloc, priority-based heap selection, selected free/minimum accounting and TLSF linkage.
- [Stage 82 — Legacy WebSocket ownership](legacy-websocket-lifetime.md), [evidence](legacy-websocket-lifetime-evidence.json): selected report serialization, per-client asynchronous copies and release boundaries.
- [Stage 83 — Legacy WebSocket allocation and shutdown](legacy-websocket-shutdown.md), [evidence](legacy-websocket-shutdown-evidence.json): selected internal byte-capability allocation, conditional failure hook and stop wait.
- [Stage 35 — lwIP core thread and mailbox resources](lwip-mailbox-resource.md), [evidence](lwip-mailbox-resource-evidence.json): six-image TCPIP parameters, 04.x queue allocation/error cleanup, thread wrapper linkage and TLS evidence limits.
- [Stage 21 — MQTT events, projection lifecycle and AUTO correction](mqtt-event-projection.md), [evidence](mqtt-event-projection-evidence.json): pinned SDK event ABI, fragment checks, reset range, ten numeric mask transfers and corrected threshold operands.
- [Stage 109 — MQTT finalization lifecycle](mqtt-finalization-lifecycle.md): selected reject result, clearing and publication boundary; Stage 108 CI receipt.
- [Stage 108 — MQTT fragment lifecycle](mqtt-fragment-lifecycle.md): selected result/reset/ownership boundaries, replay pending.
- [Stage 33 — MQTT memory and lifecycle](mqtt-memory-lifecycle.md), [evidence](mqtt-memory-lifecycle-evidence.json): selected two client buffer/stack/outbox configurations, dynamic task arguments, allocation and teardown paths.
- [Stage 132 — OTA up/ack queue consumer to ESP-MQTT publish](mqtt-publish-queue-consumer.md): traces worker-context client-handle load, channel-3 `up/ack` topic selection, QoS 1 / retain 0 publish ABI, ROM `strlen`/`memmove`, internal publish/outbox/write path, and pinned ESP-MQTT source contract; network delivery remains unproven.
- [Stage 85 — MQTT reconnect and task exit](mqtt-reconnect-lifetime.md), [evidence](mqtt-reconnect-lifetime-evidence.json): selected configuration, manual/automatic wait and outbox cleanup order.
- [Stage 89 — MQTT TLS verification](mqtt-tls-verification.md), [evidence](mqtt-tls-verification-evidence.json): selected verification fields, public SDK callback contract and independent acceptance boundary.
- [Stage 130 — MQTT topic namespace and ESP-MQTT provenance](mqtt-topic-namespace.md): seven firmware-derived device/<serial>/<direction>/<channel> topics, separate report/request literals, exact ESP-MQTT submodule revision and MQTT source contracts; OTA publish/client/QoS mapping remains open.
- [Stage 36 — netconn and pbuf ownership](netconn-pbuf-resource.md), [evidence](netconn-pbuf-resource-evidence.json): six-slot receive queue attribution, reference-counted free/ref pairing and bounded TCP literal screen.
- [Printer telemetry normalization](printer-telemetry-cross-version.md), [structured evidence](printer-telemetry-evidence.json): six Bambu tables, two state mappings, Moonraker request and detailed response normalization.
- [Stage 86 — Source field freshness](source-field-freshness.md), [evidence](source-field-freshness-evidence.json): selected report marker, publication markers and AUTO admission boundary.
- [Stage 96 — RISC-V context and TLS boundary](task-context-tls-boundary.md): selected alignment, TLS extent candidates, frame reservation, Stage 95 CI correction and new replay.
- [Stage 99 — C++23 target TLS object experiment](task-cpp23-tls-object-experiment.md): independent five-profile compiler witness, CI pending.
- [Stage 102 — TLS archive attribution](task-tls-archive-attribution.md): exact target provider candidate and one-member ET_REL experiment, runner pending.
- [Stage 100 — Task TLS cleanup lifetime](task-tls-cleanup-lifetime.md): selected pre-delete hook, target lifecycle boundaries and Stage 99 strict compiler correction.
- [Stage 105 — TLS first-use publication](task-tls-first-use-publication.md): CAS scope, returning allocation failures and abstract ownership model.
- [Stage 103 — TLS placement and compatibility](task-tls-placement-compatibility.md): Stage 102 actual provider closure and pinned linker contracts.
- [Stage 104 — TLS residual dependency ledger](task-tls-residual-dependencies.md): 17-symbol source attribution and bounded initialization ordering witness.
- [Stage 106 — TLS return-flow evidence](task-tls-return-flow.md): verified historical relocation chain and new focused archive inspection/model replay pending.
- [Stage 37 — TCP PCB and pbuf allocation](tcp-pbuf-allocation.md), [evidence](tcp-pbuf-allocation-evidence.json): corrected mixed-width screen, selected 04.x initial TCP fields, 18 descriptor sizes and pbuf allocation cleanup.
- [Stage 38 — TLS record and handshake allocation](tls-record-allocation.md), [evidence](tls-record-allocation-evidence.json): six-image record allocation sizes and cleanup, 04.x handshake requests and allocator dispatch.
- [Stage 34 — Wi-Fi and MQTT outbox resources](wifi-outbox-resource.md), [evidence](wifi-outbox-resource-evidence.json): six-image initial Wi-Fi buffer configuration, illustrative resource estimate, per-item outbox allocation and expiry.

#### Memory, CPU, timing and SDK

- [Stage 31 — CPU clock and Wi-Fi power saving](clock-power-saving.md), [evidence](clock-power-saving-evidence.json): six-image ROM clock query, APB distinction, two-family update references and five legacy power-save diagnostic references.
- [Stage 41 — ECP curve metadata and GDMA release boundary](ecc-curve-resource.md), [evidence](ecc-curve-resource-evidence.json): six-image 12-entry curve tables, 04.x lookup paths, C3 capability distinction and bounded release screening.
- [Stage 49 — ESP Timer dispatch and backlog](esp-timer-dispatch.md), [evidence](esp-timer-dispatch-evidence.json): selected object sizing, named creation sites, task dispatch, ordered deadlines, periodic policy and deferred deletion.
- [Stage 114 — Heap aggregate accounting](heap-aggregate-accounting.md): multi-region largest-fit and summed free/minimum metrics; Stage113 CI closure.
- [Stage 115 — Heap API cross-metric semantics](heap-api-cross-metric.md): conditional get_free_size vs info total_free accounting and Stage114 checker correction.
- [Stage 112 — Heap diagnostic accounting](heap-diagnostic-accounting.md): target source contracts and abstract aggregation review; Stage111 CI closure.
- [Stage 113 — Heap monitor lifetime](heap-monitor-lifetime.md): observer cost, region identity and Stage112 CI closure.
- [Stage 43 — TLSF coalescing and realloc](heap-realloc-coalescing.md), [evidence](heap-realloc-coalescing-evidence.json): selected two-sided merge, free-list/bitmap updates, realloc ownership and accounting.
- [Stage 92 — Heap telemetry and largest fit](heap-telemetry-largest-fit.md), [evidence](heap-telemetry-largest-fit-evidence.json): selected capability aggregation, per-region block walk and fit provenance.
- [Stage 52 — Mutex timeout and Event Group](mutex-timeout-event-group.md), [evidence](mutex-timeout-event-group-evidence.json): selected timeout adjustment, bitmap review concern, 36-byte group allocation, 24 application bits and event lifecycle.
- [Stage 51 — Queue and mutex resource paths](queue-mutex-resource.md), [evidence](queue-mutex-resource-evidence.json): selected 84-byte queue structure, mailbox request arithmetic, semaphore/mutex ownership and priority inheritance.
- [Stage 46 — Scheduler selection and stack sentinel](scheduler-selection.md), [evidence](scheduler-selection-evidence.json): selected tick deferral, bitmap priority selection, equal-priority time slicing and stack checks.
- [Stage 44 — SRAM aliases and cache boundary](sram-cache-boundary.md), [evidence](sram-cache-boundary-evidence.json): six-image region tables and physical intervals, 04.x reservations and selected cache/IRQ closure concern.
- [Stage 91 — Six-image static SRAM budget](static-sram-budget-cross-version.md), [evidence](static-sram-budget-cross-version-evidence.json): selected legacy reservation tables, BSS and comparable static baseline.
- [Stage 48 — SYSTIMER and hardware tick catch-up](systimer-tick.md), [evidence](systimer-tick-evidence.json): six-image literal inventory, selected 04.x snapshot/conversion, one-shot/periodic separation and hardware tick replay.
- [Stage 101 — C++ TLS destructor provider](task-cpp23-destructor-provider.md): exact compiler source, conditional ownership, official SDK test intent and Stage 100 verified CI receipt.
- [Stage 94 — Dynamic task creation and rollback](task-creation-rollback-ownership.md): selected stack/TCB allocations, second-failure release, ready admission and conditional site arithmetic; connector verification, CI pending.
- [Stage 53 — Task delay and timeout accounting](task-delay-timeout.md), [evidence](task-delay-timeout-evidence.json): selected relative delay, delayed-list wrap, remaining-wait accounting and application-loop timing boundary.
- [Stage 95 — Task initialization and admission](task-initialization-admission.md): stack fill/alignment, name and priority bounds, handle publication and ready-list admission; Stage 94/95 replay registered, CI pending.
- [Stage 32 — Task creation and resource inventory](task-resource-inventory.md), [evidence](task-resource-inventory-evidence.json): 44 direct task-create sites, selected stack requests and six-image flash/RAM category deltas.
- [Stage 97 — Target stack and TLS contract](task-stack-target-contract.md): pinned public SDK source checks, frame and configuration arithmetic; runner pending.
- [Stage 93 — Task termination and reclamation](task-termination-reclaim.md), [evidence](task-termination-reclaim-evidence.json): selected task disposal, ownership and watermark callers.

#### Other primary evidence

- [Stage 81 — Legacy dirty producers](legacy-dirty-producers.md), [evidence](legacy-dirty-producer-evidence.json): 158 direct sites, 65 mode-bit sites and corrected expiry attribution.
- [Stage 133 — Previous OTA result PUBACK admission guard](previous-result-puback-admission-guard.md): traces the `previous_result_puback` rejection branch to a shared global state byte and records all observed set/clear sites; the MQTT callback/message-ID writer relationship remains open.
- [Stage 88 — Restart and output admission](restart-output-admission.md), [evidence](restart-output-admission-evidence.json): restart coordination getter, selected status outcomes and additional GPIO intent.
- [Stage 08: scheduling, resource allocation and SDK pinning](stage-08-architecture.md) and [structured evidence](stage-08-evidence.json): 36 segments, 18 task calls, nominal tick period corroborated in six images, and official SDK tag resolution.
- [Stage 09 delay-call reconciliation](stage-09-delay-refinement.md): revalidated six 500-tick anchors, clarified direct-only CFG metric.
- [Stage 11 — resolved PC-relative calls, task decomposition and ROM cross-check](stage-11-resolved-cfg.md), [CFG](stage-11-resolved-cfg.json), [button callee evidence](stage-11-button-callees.json), [ROM and resources](stage-11-rom-resources.json). Bounded static observations; no P0 closure.
- [Stage 59 — Update admission lifetime](update-admission-lifetime.md), [evidence](update-admission-lifetime-evidence.json): selected operation counter, busy generation, guard acknowledgement and unresolved notification consumer.

## L. Agent 98 extended independent SDK/resource research

The earlier Section G contains the separate 51-stage ESP32-C3/SDK source-contract screen. The following adds the R001–R062 experimental workstream and RP01–RP12 residual closure. These are distinct stage namespaces; do not add their test counts or assume equal scopes.

### L.1 R001–R060 technical synthesis and acceptance boundaries

#### 2. Foundational research R001–R037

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

R037's actual official SDK closeout, run [51538157953](https://github.com/decopa-eng/THERMION/actions/runs/51538157953), job 159280339100, includes 11 compile operations, two archives, eight relocatable links, nineteen header checks, and separately renewed R022 reproducibility evidence. Those historical observations resolve bounded source/compile questions; final linked placement, startup, actual task behavior, effective clock conversion and hardware qualification are not thereby accepted. The [R037 receipt](agent98/R037-closeout-evidence.json) remains authoritative for the precise scope and individual results. Earlier independent reproduction corrections (R002, R007, R009 and R022) must be preserved; never treat an older superseded provenance statement as a new successful test.

#### 3. Optimization evidence R038–R055

| Stage | Research | Consolidated decision evidence |
|---|---|---|
| [R038](agent98/R038-wifi-resource-baseline.md) | Wi-Fi buffer/window and IRAM configuration | Five actual SDK configurations; bounded model static RX 10→6, dynamic RX/TX caps 32→12, TCP TX/RX 5760→2880 B. Capacity and throughput arithmetic only; no measured heap or RF gain. |
| [R039](agent98/R039-wifi-archive-placement.md) | Wi-Fi section placement | Two actual SDK archives; six selected executable section families total 39,958 input bytes. Placement and logging inputs are not retained image or RAM deltas. |
| [R040](agent98/R040-wifi-dependency-inventory.md) | Archive dependencies and extraction | Seven archives, 109 members, 14 candidate cross-archive edges; host ordering witness. Potential symbol graph is not a retained runtime call graph. |
| [R041](agent98/R041-bounded-payload-storage.md) | Bounded FIFO storage | Fixed versus equal-capacity arena versus reduced arena; 634 B isolated object reduction for reduced capacity accompanied by 245,744 more rejected pushes per host profile. Compare equal service, not reduced work. |
| [R042](agent98/R042-fifo-stack-codegen.md) | FIFO stack and code | Official Os/O2 code 964/1382 B and known nested local frames 64/32 B before external memcpy. No task stack or runtime bound. |
| [R043](agent98/R043-memcpy-provider.md) | Memory-copy provider | Actual source/ROM configuration selection evidence; optimized isolated memcpy object 212 executable B including anchor. No final provider resolution. |
| [R044](agent98/R044-memory-group-inventory.md) | Memory/string provider group | Seven isolated SDK objects, 1084 executable input B; assembly stack unknown, strncpy imports memset. No group-wide retained delta. |
| [R045](agent98/R045-pm-lock-residency.md) | CPU and Wi-Fi PM constraints | Ownership counter and interval-union witness; no measured clock residence or power. |
| [R046](agent98/R046-wifi-scan-ownership.md) | Wi-Fi scans and result ownership | Bounded scan-opportunity model and residual record accounting; explicit cleanup success and reconnect competition must be verified on target. |
| [R047](agent98/R047-runtime-measurement.md) | CPU runtime-stat validity | Wrap, deferred accounting and time-vs-cycle witnesses; do not interpret modeled counts as actual CPU utilization. |
| [R048](agent98/R048-runtime-stats-cost.md) | Runtime-stat instrumentation cost | Actual off/U32/U64 SDK inputs 11436/12804/12942 executable B; enabled status record 36/40 B. No measured instrumentation overhead. |
| [R049](agent98/R049-counter-formatting.md) | Full-width diagnostic formatting | Host capacity, truncation, conversion and nominal payload witness; no wire schema or target libc performance decision. |
| [R050](agent98/R050-tcp-backpressure.md) | TCP partial writes | 48 actual Linux loopback sessions, exact delivery; cursor progress and admission distinct from application acknowledgement. |
| [R051](agent98/R051-socket-readiness.md) | TCP readiness and completion | Actual Linux loopback readiness/timeouts, half-close and connect SO_ERROR witness; no target error semantics equivalence asserted. |
| [R052](agent98/R052-tcp-wait-cost.md) | TCP waiting CPU cost | Actual matched host receiver-thread time, select 96.91% lower than busy retry in the sampled host workload. Not a target savings estimate. |
| [R053](agent98/R053-descriptor-readiness-cost.md) | Descriptor readiness costs | 4.8 million actual host queries; descriptor count and extent matter. Host poll result does not transfer to IDF's poll-via-select. |
| [R054](agent98/R054-vfs-source-audit.md) | VFS ABI and allocation | Actual four configurations, 64 FD_SETSIZE and 8-byte fd_set unchanged; source-only conditional semaphore cleanup concern. |
| [R055](agent98/R055-vfs-dispatch-ownership.md) | VFS dispatch input inventory | Actual three-unit executable sums 8818/7370 B mixed/socket-only; other allocated 804/1164 B. Abstract ownership witness, no reproduced SDK leak. |

The nine successful SDK jobs were rechecked in R056; their status and the 22 evidence receipt readbacks remain separate from any actual new compile or replay. The results support candidate investigations, not production flag selection. Raw input bytes, retained image bytes, static reservations, heap, per-task stacks, CPU time, cycles and RF delivery are distinct measurement domains.

#### 4. Final cross-agent and admission updates

| Stage | Decision evidence |
|---|---|
| [R056](agent98/R056-optimization-closeout.md) | Bounded desk closeout: 18 stages, 64 stage files, nine workflows; 22 JSON receipts parsed and 19 selected aggregate assertion groups reconciled. |
| [R057](agent98/R057-transition-recheck.md) | R054-FIND-001 persists as a conditional source concern in three inspected SDK revisions; no reproduced leak. |
| [R058](agent98/R058-cross-agent-admission.md) | Historical OEM resource ledger reconciled with independent product admission domains; no actual product budgets inferred. |
| [R059](agent98/R059-final-receipt-preflight.md) | Optional metadata preflight, 171 synthetic shape checks, zero admissions. Stage 99/100 successful existing job receipts reconciled. |
| [R060](agent98/R060-provider-reconciliation.md) | Stage 102 explicit TLS registration provider partial link reconciled: 496 executable B, 296 other allocated PROGBITS B, 17 NOBITS B; 17 residual names. Not final link or runtime RAM. |
| R061 (this document) | Full pinned stage manifest and prior reference identity reconciliation; new Agent 00 Stage 105 stored-data reconciliation, below. |

##### Stage 105 and 106 — specific new receipt update

[Stage 105 report](agent98/../task-tls-first-use-publication.md), blob 5de61fa9b316669c66cb9ae7c3ee885944c457b6; exact Stage 105 [first-use receipt](agent98/../task-tls-first-use-evidence.json), blob 08a3ee7a31c2b592290ea99336b594c6f72afadf, is the source used here. Four executed aggregate assertion groups passed: distinct 24 case identities, exact recorded statistics, checked-model release accounting, and successful-publication status consistency. Recomputed counts: 24 Cartesian combinations, two successful publication combinations, ten allocated-node/nonpublication witnesses, ten success-without-publication witnesses, zero unowned nodes after the abstract checked-release policy. These are stored-model counts, including masked counterfactuals, not observed target paths or reproduced leaks. Agent 00 owns the original tests. No new SDK model execution, source transfer or product change occurred.

[Stage 106](agent98/../task-tls-return-flow.md), blob bbee09d1bf32a8a00e5ef7d5b0a03f6414a18d48, reports historical relocation reconciliation and a planned bounded return-register inspection. Its result is not present in the pinned tree. The attempted direct workflow-run listing endpoint was rejected by the connector; no current completion status or outcome is asserted. Agent 00 owns this investigation; do not duplicate it. The conditional findings THM-A00-FIND-104-01 and THM-A00-FIND-105-01 concern publication/cleanup ownership if the actual independent runtime uses the relevant provider, not proven target faults. Keep distinct from the conditional VFS finding R054-FIND-001.

#### 5. Optimization decision order and remaining receipts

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



### L.2 Stage-by-stage historical finding register

Selected substantive summary lines from [Agent 98 handoff](agent98/HANDOFF.md); exact reports, artifacts and full historical context are preserved in the inventory below. Historical pending states are not current acceptance states. R062 verifies the outstanding Stage 106 receipt within its limited scope.

- **5. R001 — Virtual target feasibility and clean-room handoff** — Original abstract handoff classification: 1024 combinations, 1 eligible for further review, 1023 ineligible; 10/10 omitted-predicate mutants distinguished. Not actual approval, security validation, or independent staffing attestation.
- **6. R002 — Reproducibility, crash confidentiality and cross-domain lifetime** — Core-dump research: ten candidate review questions (CR01–CR10), including default-disabled configuration, mandatory crashed task stack/register capture when enabled, optional full DRAM data, checksum vs confidentiality, partition and ELF identity, crash stack, retention and diagnostics budget. No actual dump or device access.
- **7. R003 — Thermal observability and diagnostic sampling blind spots** — 128 exact periodic event phase/width combinations: 92 misses at the selected fixed sample phase. Independent event counting versus sparse samples, reset and data-loss semantics require distinct evidence. No measured field failure rate or actual deadline proof.
- **8. R004 — Resource measurement and bounded diagnostic evidence** — Original contiguity model: 4096 layouts, 24576 layout/request comparisons; all largest-run/window oracle checks agreed. Total-free-only false feasibility 10432, boundary-ignoring false feasibility 884 (overlapping counts). Two-region minimum model: 4096 histories, 1680 strict inequalities, 2416 equalities. Generic diagnostic queue: 12288 capacity/history pairs and 73728 interval conservation/oracle checks, 10028 loss histories and 5180 ending empty despite loss. These are invented finite examples, not field rates or actual allocator/trace tests.
- **9. R005 — Image footprint and update-slot capacity** — Four original GNU C++23 x86_64 host executables ran successfully. A 61440-byte increase in zero-initialized array size changed BSS but not ELF length; the equivalent nonzero initialized growth changed data and flat-file length. Stripping debug metadata reduced ELF file length by 2928 B in each case. Host-only, not ESP32 RAM or Flash measurements. Raw readelf listing not retained. Eighty abstract asymmetric-slot capacity tuples, twenty at-least-one-fit but not both-fit witnesses.
- **10. R006 — Link reachability, registration and optimization** — Seven corrected local GCC 14.2.0 / GNU ld 2.44 x86_64 link profiles, 28 translation-unit compilations, seven actual runs with expected outputs. Separate sections alone left ELF byte-identical; GC removed 8224 B of data in the ordinary synthetic profile and 24608 B in whole-archive synthetic profile while preserving the intended constructor marker in the latter. LTO reduced text 75 B and 79 B in the respective matched profiles. Arbitrary arrays deliberately amplify differences; not product savings. Initial symbol-substring assertion failure corrected and full suite rerun; map files not retained. Host ISO C++23 dialect, no cross compiler available locally.
- **11. R007 — RV32IMC compiler-generated dependencies and cache-off closure** — Static dependency witnesses: 64-bit divide helper; 32/64-bit atomic helper calls and warnings; dynamic local static guard acquire/release; virtual table and read-only lookup references beyond annotated code section; thread-local storage relocations. Alternate no-thread-safe-static compilation changed synchronization semantics, removing guard calls and reducing input code by 12 B in this fixture. Not a recommended production optimization. No final provider or placement closure, target runtime, timing, actual RAM/Flash savings or physical validation.
- **12. R008 — Static relocation graph and indirect-call evidence** — Twelve fixture classifications across two profiles: six distinct root fixtures, three external witnesses, two unknown and one no-external-edge-observed per profile. A register-indirect call has no outgoing symbolic edge; indirect-call labels were manually derived from actual disassembly, not automatically detected by the scanner. Data pointer traversal reveals an external provider. No external edge observed does not imply safety. Invented section labels are not real physical addresses.
- **13. R009 — Instruction-aware indirect-transfer screening** — Per profile: six unresolved register-indirect witnesses, two return patterns, two unresolved symbolic pairs, one direct jump pattern and four no-selected-transfer cases. Automatic encoding screen replaces fixture-specific manual labels for these controlled cases only. First comparison failed because a local jump's raw word differed with relaxation; corrected to compare selected semantic evidence, retaining raw encodings. No general ELF/ISA/CFG qualification or cache-off safety proof.
- **14. R010 — Persistent-write demand, storage ageing and recovery evidence** — Original invented noncritical-preference model: 6561 distinct histories across five policies, 32805 policy/history runs, 262440 completed-interval cut observations; all oracle and final-boundary checks passed. Abstract write counts 52488/34992/17496/8748/4374 respectively. Coalescing trades write demand for stale preferences; not authorization to delay critical records. Sixteen payload-size examples and eighteen workload arithmetic cases. No actual flash writes, erase counts, endurance prediction or interrupted-write tests.
- **16. R011 — Official compiler cross-validation result** — R007: default GCC research code 170 B vs prior Clang 190 B; both atomic helper functions 10 B shorter each, same named undefined helpers. Alternate GCC no-thread-safe-static code 156 B, guard remains 8 B (Clang 1 B in its alternate profile). No flag recommendation or product savings. R008: 12/12 fixture classifications; identical six-edge graphs to prior Clang/LLD. R009: 30/30 classifications and 3/3 decoder boundary rejections; labels match prior Clang; one raw local-jump encoding difference retained. These repeat the same controlled fixtures, not new independent hazards.
- **17. R012 — SDK runtime-provider provenance and experiment launch** — [Workflow](agent98/../../.github/workflows/agent98-r012-sdk-providers.yml), commit ff3105ca12a714fba61d038fa5852c663b28cca0, blob 0aefdb929c1cec166b2d88401a432738d282e6bb. One standard free public Ubuntu runner using the pinned official SDK container, original R007 source, selected SDK archives and explicit ld -r only. [Run 51502743343](https://github.com/decopa-eng/THERMION/actions/runs/51502743343), job 159165055021: setup, checkout and source preparation PASS; SDK provider step in progress at last observation. No completed result, archive measurement, or partial-link success claimed yet. Re-read actual conclusion/logs before recording measured evidence. No product firmware, OEM decompilation, device operation, physical gate closure, code reuse or standards survey. A98-001 excluded.
- **18. R013 — Measured SDK provider resolution and transitive dependencies** — Five targeted helper definitions resolved: two guard functions in libcxx.a, two atomic helpers in libesp_libc.a, wide division in libgcc.a. Actual map lists 13 extracted members, no discarded input sections. Picolibc supplies five transitively extracted members. Probe TEXT/DATA/BSS 220/4/16 B, partial 10193/4/36 B; delta 9973/0/20 B. Not final footprint, individual helper cost or runtime memory. Twelve residual symbols (intentional seed plus eleven newly visible platform dependencies) explicitly retained and classified. No stub providers, actual final ROM selection or cache-off closure.
- **19. R014 — Helper attribution and residual-symbol ambiguity** — [English report](agent98/R014-helper-attribution.md), [evidence](agent98/R014-evidence.json). Reprocessed R013's actual thirteen first-extraction records: 9 guard-triggered, 2 atomic32-triggered, 2 wide-division-triggered rows. This is first-trigger attribution only, not a complete dependency graph or cost partition. Actual x86_64 GCC14.2/GNU ld2.44 local method check: eight ET_REL outputs across four masks/two link modes plus a separate two-object relocation inspection. Crucial observation: after root-GC discarded helper_b and its undefined-target relocation, nm -u still listed unknown_dependency. Residual symbol-table presence must not be mistaken for a retained reference. No host binary hash or target extrapolation.
- **20. R015 — Measured feature subsets and shared helper costs** — All-feature TEXT 10169 -> 3402 B (6767 B, 66.55% removed by root GC in this fixture), BSS 32 -> 28 B; DATA zero. Atomic32-only 6732 -> 84 B, atomic64-only 6736 -> 120 B, both 6768 -> 200 B. Eight single-width profiles lose the extra unrequested atomic helper under GC. First post-run validation incorrectly demanded exact helper equality in both modes; corrected to requested subset for extract and exact equality for GC, before writing. No runner failure. All 16 extraction arrays and nm undefined arrays match across modes, not proof of retained relocation references.
- **21. R016 — Retained relocation inventory and symbol-table ambiguity** — Actual local Clang17/LLD RV32IMC experiment: [root](agent98/R016-root.S), [provider](agent98/R016-provider.S), two input objects, two ET_REL links, readelf cross-check, three malformed-input rejections. Ordinary link: one allocated-reference name and one nonalloc-only name; root GC removes both undefined names, drops helper_b relocation, retains a nonallocated R_RISCV_32 with null symbol and zero addend. Five -> three total records. This differs from historical GNU host symbol retention and is not a GNU target result. Three local source blob identities match remote exactly; actual SHA256 values preserved.
- **22. R017 — Measured official SDK retained undefined-reference inventory** — Atomic single-width profiles 188 -> 2 named references, both widths 188 -> 4; two distinct interrupt-mask/restore names remain. Guard 21 -> 18 references with ten names unchanged; all-feature 209 -> 22 references, twelve names unchanged. Actual retained CALL_PLT references confirm platform dependencies, not runtime counts, complete reachability, physical addresses or timing. No final SDK link, OEM decompilation, firmware, device operation, product policy change, standards survey or P0 closure.
- **23. R018 — Cross-version persistence and rollback compatibility** — **Evidence correction:** historical R007 Clang execution claim lacked verified provenance. Exact published source actually compiled locally in R018, source Git blob and SHA256 matched; both object SHA256 values and complete numerical profiles match, 20/20 function sizes match. [Verified rerun](agent98/R007-clang-verification.json) supersedes historical local execution claim. R007 report and JSON explicitly marked; old values retained for audit. R011 official GCC run remains separate and its numeric Clang comparisons now have actual rerun support. No historical execution inferred retroactively.
- **24. R019 — Time-domain and tick-conversion boundaries** — Actual local GCC14.2 x86_64 C++23 arithmetic probe: 8000/8000 narrow-vs-masked oracle checks, 1998 exact-quotient differences corresponding to overflowing intermediate products, 1999 positive inputs yield zero (includes ordinary rounding). Eight selected boundary observations per rate, potentially repeated. At 1000 Hz, 4294968 ms converts to zero under the narrow arithmetic model rather than 4294968 ticks. Source Git blob matches executed file; exact SHA256 and executable SHA256 logged. Not actual SDK target preprocessing or a demonstrated product defect. No executable published.
- **25. R020 — Floating-point validity predicates and compiler assumptions** — Ordinary O2, Os and LTO, plus fast-math with finite-only assumption disabled, admit 12 sampled NaNs through negated outside-range predicate. Finite-only and fast-math profiles falsely classify all 14 nonfinite patterns as finite; inputs intentionally violate assumed finite domain. Ordered interval, combined predicate and widened int32-range predicate match oracle in this sample, not general relaxed-math guarantees. No invalid float-to-int conversion performed; no FENV, trap, target numeric or physical accuracy claim. No flags selected or changed in product.
- **26. R021 — Numeric validation code generation and compiler assumptions** — Six pinned SDK source records and prior R016 generated command reviewed. Outer command explicitly -Os, no explicit math option, but unexpanded toolchain response file prevents claiming full effective flags. Four observed comparison helper names declared in C3 ROM libgcc script; conditional ROM script selection and actual provider remain open. Guessed RVFP script path was not found; no content claim.
- **27. R022 — Binary layout and equal-length compatibility witnesses** — Actual JS comparison of 27 measured records/descriptors: 729 ordered pairs, 476 length mismatches, 253 equal length, 117 sampled-value matches and 136 sampled-value mismatches. Independently repeated in local Python against original result.json; identical totals and wrong-field counts (mode 125, validity 136). Counts include repeated profiles and self-pairs; not probabilities or comprehensive schema proof. No invalid typed reads.
- **28. R023 — Mixed-language ABI and linker acceptance boundaries** — [Host report](agent98/R023-mixed-language-abi.md), [actual host evidence](agent98/R023-evidence.json), [bilingual fixture](agent98/R023-cross-language.h), [caller fixture](agent98/R023-caller.cpp). Actual local GCC/g++14.2 x86_64: six C23/C++23 fixture compiles, thirty member checks, three separate caller compiles, nine GNU ld2.44 ET_REL links and empty undefined sets in all nine. Same-mode C/C++ layouts match (base 32 B, short enum 24 B, packed 18 B). All six mixed-mode combinations link despite incompatible sampled raw fields; one packed-caller/base-provider witness crosses the object boundary by six bytes based on static load range. No mismatched pointer dereference or execution. Exact fixture blobs verified against local git hash-object; observed hashes preserved.
- **29. R024 — Snapshot coherency, sequence wrap and buffer reuse** — Actual JS execution: 36 single-writer profiles, 56,170 schedule-policy evaluations, 13,021 accepted, 5,466 accepted mixed labels, 43,149 rejected. Single-writer even/equal with no possible full counter cycle produced no mixed acceptance in this model; four publications with modulus 8 yield 104 mixed accepts; equal-only ignores in-progress odd token. Two-slot index recheck permits 21 mixed accepts for two publications and 315 for four due to slot reuse. Counter widths and generation values are invented, not product settings.
- **30. R025 — Progress, priority inversion and retained inheritance** — Actual JS execution: 23,040 single-CPU abstract schedule-policy evaluations (4,608 each). Completed by invented deadline: continuous spin 0, same-priority yield 0, blocking without inheritance 2,160, ideal inheritance 3,312, periodic retry 1,005. Independent arithmetic aggregate check matches all five. Blocking profiles omit initial failed-attempt overhead, retry charges each attempt; no real API performance comparison. Strict priority, one ready holder, sole high-priority reader, no new arrivals/interrupts, dimensionless slots. Separate 3,072 retained-inheritance comparisons: 576 additional observer deadline misses under stated assumptions; independently recalculated. Total 26,112 model evaluations, repeated configurations counted, not physical tests or probabilities.
- **31. R026 — Notification loss, class isolation and obsolete acknowledgements** — Actual JS model: 6,561 histories x three policies = 19,683 evaluations, 78,732 identity-conservation/capacity checks. Each policy sees 17,496 synthetic fault arrivals. Shared drop-new and overwrite-oldest both drop 7,776 faults, with different first counterexample identities; illustrative reserved/fault-priority policy drops 2,709 but increases normal drops from 7,776 to 13,582. Fault-only overload remains; pending and delivered distinct. No actual workload or probability inferred.
- **32. R027 — Boot identity reuse and retained evidence boundaries** — Actual JS: 720 identity-policy evaluations; 240 per policy. Status-only 120 exposures / 108 with incorrect evidence; readback-only 80 / 56; checked readback plus assumed complete external history 12 / 0. Independent combinatorial recalculation matches. Historical prefix model yields 28 reused candidates among 40 counter/history/modulus combinations, including counter regression without wrap. History is an assumed oracle, not an available implementation. Immediate readback does not prove durability; deliberately independent status/readback states may be unreachable in actual SDK.
- **33. R028 — Diagnostic allocation failure and re-entry evidence** — Actual local GCC14.2 C++23 -O0, -O2 and -O1 UBSan builds and runs, all exit zero with identical stdout. Exact published source Git blob matches local; binary hashes recorded. 600 distinct policy inputs, 1,800 executions across profiles, 8,100 root notifications; simulated allocation-budget failures, not real OOM. Per profile each policy has 900 root events: unguarded/guarded diagnostic allocation saves 220, drops 680; nested calls 3,850/550, fixture ceiling 550/0; preallocated model saves 350, drops 550, no nested calls. Arithmetic independently verified. Single-threaded, depth-8 fixture ceiling only, no actual stack exhaustion, real allocator or scheduler. UBSan scoped to executed fixture.
- **34. R029 — Partial construction, resource release and termination boundaries** — Actual local GCC14.2/Clang17 host builds: eight profiles (exception on/off, ordinary and UBSan), 32 subprocesses, 72 acquisition/init cases and 24 termination cases. Source blobs and SHA256 verified; real successful malloc(16)/free calls with deterministic pre-allocation refusal injection, not actual OOM. 168 acquisitions/168 releases, reverse order confirmed. 20 incomplete throwing constructions skip enclosing destructor but clean up acquired subobjects; explicit status failure after construction invokes enclosing destructor. Four UBSan builds, 16 processes, no diagnostic reported. Exact output groups, exit status and executable hashes retained. File sizes not isolated exception overhead because enabled source includes extra fixture code.
- **35. R030 — Static initialization and translation-unit ordering** — Actual local GCC14.2 and Clang17 x86_64 C++23, O0/Os, dynamic/constinit scalar provider, three translation units: 24 compiles, 16 links, 16 executions, all expected-output checks pass. Same objects linked in two orders per group. Four of eight dynamic runs observe zero in consumer despite final producer value 37; eight constant-provider runs observe 37. Four dynamic producer objects have init_array, four constant producer objects do not; eight consumer objects have init_array. All five published source blobs match exact executed sources. 16 distinct object hashes and 16 distinct executable hashes. No undefined typed access, LTO or target final link. Host size observations not target Flash savings.
- **36. R031 — Constructor extraction, retention and priority ordering** — Actual local Clang/LLD17 RV32IMC/ILP32 GNU C++23 -Os: final exact harness rerun 3 compiles, 2 reversed-order archives, 14 ET_REL links and 14 header checks. All four source blobs and local SHA256 identities verified. Ordinary four profiles omit both initializers; explicit anchor four retain only a (priority 300); whole six retain both a/b (including sorted profiles). GC removes unused functions and unrooted anchors. Ten distinct output hashes, 16 initializer-target relocations, 10 profiles with intentionally unresolved research_observe. No final closure.
- **37. R032 — Integer range arithmetic and premature narrowing** — Actual local GCC14.2/Clang17 x86_64 C++23, Os and UBSan: four builds/runs, all exit zero and identical output. Each enumerates 16,777,216 exhaustive u8 triples and 4,096 selected u32 triples; 67,125,248 repeated input evaluations and 134,283,264 candidate predicate comparisons across profiles. Premature u8 narrowing accepts 5,592,320 incorrect cases/profile, wrapped u32 accepts 768/profile; promoted u8 and three exact u32 candidates match oracle on tested domains. Independent combinatorial/BigInt counts match. Defined unsigned wrap is not a UBSan violation. No signed-overflow execution or pointer/array operations.
- **38. R033 — Signed rounding and cumulative quantization** — Actual GCC14.2/Clang17 host Os and UBSan: four compile/run profiles identical stdout, all exit zero. Per profile 2,097,408 bounded-grid plus 187 selected boundary pairs, positive denominator only, four candidate rounding modes match independent widened oracle; 8,390,380 repeated input evaluations and 33,561,520 candidate checks. Grid differences trunc/floor 1,023,604, trunc/nearest-even 1,015,576, nearest-away/even 11,196; 22,272 half ties. These are semantic differences, not failures. No signed undefined division executed. Error numerator totals not normalized quotient bias.
- **39. R034 — Official SDK rounding codegen and constant divisor specialization** — New actual local GCC14.2/Clang17 constant-divisor host four profiles, including two UBSan, all exit zero: 1,310,800 repeated input evaluations, 5,243,200 predicate-to-oracle comparisons. Five invented positive divisors 2/3/8/10/256, full signed 16-bit numerator domain and four int32 edge inputs; not exhaustive int32. Two actual generic Clang RV32IMC ET_REL Os/O2 objects identical SHA256, 2,940 B each, no external undefined symbols, no executable/program headers. Ten constant functions omit DIV/REM; trunc sizes 10/20/12/22/12 B versus runtime 6 B; nearest-even 44/60/60/70/62 B versus runtime 52 B. No target latency or Flash savings inferred. Official SDK constant-specialization not measured. No product policy, coefficients, PID, actual hardware execution, new OEM decoding, firmware, deployment, standards survey or P0 closure. Independent Clean-Room Firmware mandatory.
- **40. R035 — Official constant-divisor optimization and wide-domain rounding boundaries** — Ten constant functions: GCC Os 304 B, ten DIV and five REM; O2 420 B, zero DIV/REM (116 B / 38.16% increase). All 14 functions total 418/534 B; unchanged variable subset 114 B. Generic Clang prior constant subset 372 B and no DIV/REM; actual retained local R034 source and object hashes rechecked. Generic versus official is not compiler-only comparison. R034 official constant compile-only gap closed. No final-image size, cycle or energy improvement inferred.
- **41. R036 — Mixed signedness, mathematical ordering and domain validation** — Actual local GCC14.2/Clang17 host Os and nonrecovering UBSan builds/runs, all four exit zero, identical stdout, empty stderr. Exhaustive 65,536 signed/unsigned 8-bit pairs match promoted int oracle; signed 16-bit grid x16 selected uint32 bounds = 1,048,576 pairs and 21 signed int32 values x16 bounds = 336 pairs. Across profiles 4,457,792 repeated input evaluations, 25,436,032 candidate function evaluations. Ordinary mixed comparison matches explicit unsigned cast; per profile 426,125 false rejects against mathematical ordering and 98,323 false accepts against separate nonnegative-domain predicate (do not combine as unique failures). Sign-aware, widened and host std::cmp_less agree with mathematical oracle; explicit domain predicate agrees with its own oracle. Independent interval/BigInt counts match. No exhaustive int32 claim; defined conversions can be semantically wrong despite UBSan silence.
- **42. R037 — Bounded close-out and owner-directed optimization priorities** — Owner instruction dated 2026-12-24: finish existing research before focusing especially on firmware size, RAM, CPU and Wi-Fi optimizations; all four are very important. [Close-out and priority register](agent98/R037-closeout-optimization-priorities.md), [actual evidence](agent98/R037-closeout-evidence.json), [harness](agent98/R037-sdk-closure.py). Pinned inventory R001–R036: 36 distinct stages, 38 reports, 42 stage-named JSON records. Prior research remains intact. Do not confuse file inventory or bounded offline closure with exhaustive product acceptance.
- **43. R038 — Wi-Fi/lwIP resource envelopes and configuration baseline** — Actual official free public run 51539539757 job 159284850983 SUCCESS, head caef2d537d01bc07419be23c4f9ccefcfe8e9043, normalized log 114,042 chars. Five real SDK reconfigurations, not builds. Base static RX/dynamic RX/dynamic TX 10/32/32, dynamic TX type, TCP windows each 5760 B, Wi-Fi IRAM flags y/y. Bounded 6/12/12, windows 2880 B. Static-TX 10 RX/16 static TX and no active dynamic TX count. IRAM-off changes two flags; combined bounded + IRAM-off. Generated changed-key counts 0/10/10/4/14 including aliases. All AMPDU RX/TX enabled, BA 6/6, MSS1440, TCP mailbox6, max sockets10; selected WPA3 and WiFi crypto on, security-name key checks unchanged, not security proof. All five model profiles cross-match actual generated counts. No application entry, ELF or BIN.
- **44. R039 — Measured Wi-Fi archive input sections and conditional placement** — Conditional source-rule arithmetic across sixteen combinations of general/RX/sleep/extra IRAM flags, sixteen partition checks and four independent delta checks: general+RX on/on vs off/off, holding sleep/extra fixed, affects 27,436 B candidate input with sleep off or 18,060 B with sleep on. Extra flag does not alter this difference. This is not actual generated placement or measured heap/RAM savings; other archives and esp_wifi source-function noflash mappings excluded. Six log maximum-level placement rows reconcile 44,176 B; level 3 to 4 maps 16,197 B additional input to flash-rodata candidates, not final footprint or authorization to reduce diagnostics. Actual section retention, GC, alignment, cache timing, CPU, Wi-Fi, RSSI, heap and final image remain unmeasured. R039 bounded inventory scope closed; all four optimization lanes remain high priority. No new OEM decoding, firmware build, target executable, deployment, hardware action, safety waiver or P0 closure. Independent Clean-Room Firmware mandatory.
- **45. R040 — SDK Wi-Fi archive dependency screening and retention boundaries** — Actual local original x86_64 GCC14.2 and ld2.44: four compiles, three archives, three ET_REL links; ordered and reversed-grouped leave only ext undefined, reversed ungrouped leaves b/ext/shared strong and optional weak undefined. All entry zero/program headers zero; hashes and actual symbol results retained. Weak-only can become defined via a member extracted for another required symbol. Host witness not actual target retention. No product settings, firmware, physical CPU/RAM/RF measurement, new OEM decoding, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **46. R041 — Bounded FIFO payload storage and copy-work trade-offs** — Actual generic Clang17 RV32IMC ET_REL Os/O2, two object hashes, zero entry/program headers, one undefined memcpy, NOBITS objects 1036/1042/402 B. Static wrapper+method symbol sums Os 290/500/536 B, O2 240/474/514 B. Counters included, not final linked Flash or CPU cycles; caller buffers/Stats excluded from object sizes. No concurrency, actual network, official SDK link, product capacity/policy, new OEM decoding, physical measurement, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **47. R042 — Official FIFO code size and nested stack-frame evidence** — Official free public run 51547023734 job 159309578496 SUCCESS, head 3a879d501d5f3c2e97cf25071ad97655c60486de; normalized log 113,284 chars. Pinned SDK/container and source/harness markers checked. GCC15.2, GNU++23, Picolibc, base Os and appended O2; response files unexpanded. Two ET_REL compiles; six NOBITS object observations 1036/1042/402 B per profile, 13 static stack entries all agree with 32 B direct SP decrements. Os wrapper pairs 206/354/362 B plus one shared 42 B helper =964 B; O2 278/528/576 B =1382 B (+418 B / 43.36%). Os 10 helper sites and one memcpy relocation; O2 zero helper and ten memcpy sites. Known nested frame subtotal at external copy 64/32 B excluding memcpy, caller and asynchronous/task context. Not measured task stack, CPU, heap or final Flash savings. No official final link, product parameters, new OEM decoding, actual network or physical measurement, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **48. R043 — C3 memory-copy provider selection and static cost** — Official free public run 51551667030 job 159324974912 SUCCESS, head eebfbd6fbd0d135e2ca9d4586111171c114119e8; normalized log 60,752 chars. Two actual C3 Picolibc SDK reconfigurations: enabled/disabled source entries 1/0, forced memcpy anchor marker yes/no, ROM script marker no/yes. One actual generated GNU C23 provider ET_REL compile, outer project Os then source O2; -fstack-usage added. ELF32 RISC-V, entry/program headers zero; memcpy 210 B and anchor 2 B, allocated executable input 212 B, no undefined names, empty data/BSS, two reported zero static frames. No provider disassembly/SP audit or ROM runtime evidence. R042 six NOBITS section alignment observations all 4; no universal pointer alignment conclusion. Conditional known R042 local subtotal including this exact compiled provider remains 64/32 B, not actual task-stack measurement. No final provider resolution, linked image, full group cost, real heap/CPU/RF, production flags, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **49. R044 — Complete C3 memory/string provider group resource inventory** — Seven actual SDK ET_REL compiles, six C and one assembly, seven headers and per-object section/symbol reconciliations. Main symbols memcpy/memmove/strcmp/strcpy/memcmp/strncmp/strncpy 210/204/278/90/60/114/116 B, 1,072 B sum, 12 B reported anchors, 1,084 B actual allocated executable input, other allocated bytes zero. Assembly zero-size anchor not proof of no instructions. Twelve C static frame records (11 zero, strncpy 32 B); strcmp assembly stack unknown. Only strncpy imports memset, actual resolution and stack unknown. R043 memcpy source SHA and primary symbol size match. Input inventory is not actual linked IRAM/Flash saving, generic help estimate not directly comparable. No final link/placement, actual heap/CPU/Wi-Fi timing, new OEM decoding, firmware, target execution, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **50. R045 — CPU and Wi-Fi PM lock residency accounting** — Actual JS model: 36 intervals x36 intervals x256 radio masks =331,776 histories, 2,654,208 slots. Counter matches membership; independent bitmask partition per history. Correct CPU-max/APB-only/free demand 1,708,032/473,088/473,088 slots; Boolean misses 365,568 max-demand slots, falsely free 182,784; 172,032 histories with false low. Summed durations double-count 503,808 overlap slots. Radio-only misses 854,016 constrained radio-inactive slots. Independent interval arithmetic reproduces aggregate counts. Dimensionless invented domain, not real frequency/sleep residency, measured CPU load, field probability, Wi-Fi performance or energy. No SDK build this round, no new OEM decoding, target execution, production settings, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **51. R046 — Wi-Fi scan admission and result ownership; bounded total progress index** — [Optimization progress baseline](agent98/OPTIMIZATION-PROGRESS.md), blob 97f16f2ed0f184f6d4c1ea17c1b6395c8605c1fb: provisional analyst-defined fixed 16 equal-count evidence checkpoints across OPT-FW/RAM/CPU/WIFI; 8/16 (50%) evidenced, two bounded source/static checkpoints per lane. Complete links/runtime/acceptance open. Not whole project completion, measured savings, work-time estimate or owner-approved schedule. Denominator frozen absent documented scope change; no safety waiver. Independent Clean-Room Firmware mandatory.
- **52. R047 — CPU runtime measurement validity and accounting boundaries** — Actual JS 2632 finite counter pairs (moduli 8/16/32); short guard mismatches 28/120/496, short modulo zero, long modulo ambiguity 64/256/1024. 256 invented two-task schedules x36 windows =9216; 8230 per-task mismatches, aggregate under/equal/over 5102/2598/1516. 256 elapsed-vs-cycle share arithmetic cases, maximum difference 17.1569 percentage points in selected grid. No actual kernel execution, CPU or RF measurement. Initial GitHub write conflict refreshed, exact model reran identically and committed. Fixed optimization index remains 8/16 (50%); strengthens CPU-01/02 without closing new checkpoint. No production configuration, firmware, hardware, deployment, or P0 closure. Independent Clean-Room Firmware mandatory.
- **53. R048 — Official FreeRTOS runtime-statistics instrumentation cost** — [English report](agent98/R048-runtime-stats-cost.md), [actual SDK evidence](agent98/R048-evidence.json), [harness](agent98/R048-runtime-stats.py). Six pinned public SDK references; official free public run 51556572805 job 159341134609 SUCCESS, head a84bbd416a06b42975abfece2fa73de532ef2b58, normalized log 187,002 chars. Three effective C3 Picolibc size/unicore configs off/U32/U64; enabled both ESP timer, trace/formatting. Six SDK tasks.c/port.c and two original C++23 ABI witness ET_REL compiles; eight headers, no final link. Executable input sums 11436/12804/12942 B, NOBITS 2228/2236/2244 B, other allocated PROGBITS 3123/3232/3232 B. U64 versus U32 +138 executable B, +8 NOBITS B, not linked/runtime delta. Switch symbol sizes 222/278/326 B; state API 246/250 B and port counter 18/8 B enabled, two globals 4/8 B each. Actual enabled TaskStatus_t size 36/40 B, alignment 4/8, counter offset24 both, width4/8. Off layout unmeasured; harness comment corrected in report: type declared independent of trace, API conditional. Full TCB size unmeasured. Source formatter allocation and narrow formatting caveat; raw width not proof of display accuracy. No actual overhead or runtime correctness claim. Fixed 8/16 (50%) optimization index unchanged. No final image, physical CPU/RAM/Wi-Fi measurement, production configuration, new OEM decoding, target execution, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **54. R049 — Bounded full-width counter formatting and diagnostic payload accounting** — Nominal decimal+separator/fixed-eight-byte accounting: mixed sample 588,904/606,272 B; 10,000 generated wide values 203,985/80,000 B. Domain-dependent, not real traffic or wire-format choice. Actual firmware retention, RAM, CPU timing and Wi-Fi measurements open. Fixed optimization index remains 8/16 (50%); no new linked/runtime checkpoint. No new OEM decoding, production settings, target execution, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **55. R050 — TCP partial writes and bounded service accounting** — [English report](agent98/R050-tcp-backpressure.md), [actual host evidence](agent98/R050-evidence.json), [original fixture](agent98/R050-loopback.py). Pinned SDK lwIP guide and three prior project records screened. Actual Linux IPv4 loopback, 24 combinations x2 repeats, 48 sessions, 262144 B each, 12,582,912 accepted and received bytes with exact payload hashes. Requested Linux SO_SNDBUF 4096/16384/65536 B, readbacks 8192/32768/131072 B, offer caps 16384/65536 B, TCP_NODELAY off/on and send budgets 1/8. Total 1258 send calls, 538 positive (108 partial), 720 would-block, 34 partial sessions and 42 would-block sessions. Exact cursor, payload, EOF and conservation checks pass. 43,992,714 offered bytes include repeated attempts, not transmitted bytes. 1/8 budgets equal delivered payload and aggregate turns814 each, send calls530/728 and would-block264/456; not timing or CPU measurements. Maximum logical accepted-minus-read 253952 B, not actual heap. Readiness-wait path not exercised (zero select waits). No real RF, target lwIP, concurrent control, reconnect, actual CPU/RAM, product settings, OEM decoding, firmware or deployment. Fixed optimization evidence coverage 8/16 (50%) unchanged. Independent Clean-Room Firmware mandatory.
- **56. R051 — Socket readiness, connection completion and orderly half-close** — [English report](agent98/R051-socket-readiness.md), [actual host evidence](agent98/R051-evidence.json), [readiness fixture](agent98/R051-readiness.py), [connect fixture](agent98/R051-connect.py). Two pinned SDK public source references. Actual Linux loopback, four profiles x3 repeats, twelve 1 MiB sessions; 12 initial receive would-block and read timeouts, 12 send saturation would-block and writable timeouts, 1761 recovery select calls, 507 total send calls including 105 partial and 12 blocked, 12,582,912 received bytes with exact hashes, orderly forward EOF and reverse 276 bytes/EOF. Pre-drain admitted bytes not heap; no CPU timing. Separate 24 nonblocking connections: all EINPROGRESS then writable, 12 success and 12 ECONNREFUSED via SO_ERROR, second SO_ERROR zero in all. Host-only clearing/errno observation, not target proof. R050 readiness coverage gap closed locally. No reset, exceptional descriptor, TLS, concurrent teardown, real reconnect, RF or physical measurements. Fixed 8/16 (50%) optimization index unchanged. No production settings, new OEM decoding, firmware, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **57. R052 — Measured host TCP waiting cost and latency trade-offs** — [English report](agent98/R052-tcp-wait-cost.md), [actual host evidence](agent98/R052-evidence.json), [original fixture](agent98/R052-wait-cost.py). Three pinned SDK references: socket select vs poll, conditional VFS socket-only optimization, lifetime restrictions; no setting changed. Actual local Linux/Python TCP loopback: busy retry, requested 1 ms sleep retry, requested 5 ms select; 20/50 ms producer delay x64/4096 B x5 repeats per mode, 60 sessions, fixed shuffled order. All payload/EOF checks passed, 41,600 B per mode. Measured receiver-thread CPU totals busy/sleep/select 722.076/48.392/22.289 ms; elapsed totals 726.310/737.977/716.753 ms. Select 96.91% less receiver CPU in this host sample, not target savings. Receive calls 430759/629/40; would-block 430719/589/0; select calls160, timeouts120. First observation median 0.080/0.903/0.339 ms measured from producer pre-send timestamp, not network RTT; maxima 0.291/1.868/1.441 ms. Actual local rows and independently reconciled counts retained. No affinity, controlled clock, GIL isolation, target timing, real RF, final linked image, production policy, new OEM decoding, deployment or P0 closure. Fixed optimization index remains 8/16 (50%). Independent Clean-Room Firmware mandatory.
- **58. R053 — Descriptor budget and readiness-query cost** — [English report](agent98/R053-descriptor-readiness-cost.md), [actual host evidence](agent98/R053-evidence.json), [original C17 fixture](agent98/R053-descriptor-cost.c). Six pinned SDK references. VFS mixed peripheral/socket select vs socket-only lwIP, default 10 socket limit, FD_SETSIZE minus configured sockets determines offset; port requires MAX_FDS and FD_SETSIZE >= socket count and offset >=6, stricter than generic help example. Pending-close cleanup loop extent under table lock; no measured target cost or assumption that all select calls invoke it. IDF poll delegates to select, unlike Linux benchmark. Actual local GCC14.2 O2 Linux AF_UNIX socketpair, 4 counts x3 bases x2 ready states x2 methods x5 batches x20000 calls =240 batches, 4,800,000 readiness queries, 2,400,000 positive expected results, all assertions pass. Observed maxfd base+count-1, maximum991. Thread CPU batch medians retain setup, assertion and syscall work; poll lower in 23/24 matched host cells, not target ranking. Raw CSV, source and executable SHA256, 240 exact batch times and independent reconciliation retained. No actual target ABI, config, final link, RF, target CPU/RAM, production policy, new OEM decoding, firmware, deployment or P0 closure. Fixed optimization index remains 8/16 (50%). Independent Clean-Room Firmware mandatory.
- **59. R054 — VFS descriptor ABI and select allocation ownership** — R054-FIND-001: conditional source-only cleanup concern in pinned SDK vfs_calls.c: local semaphore ownership after later driver-args allocation failure, early return lacks explicit deletion. No reproduced leak, target reachability or fault-injection proof; requires controlled validation. Source also establishes captured VFS upper-bound allocation and descriptor extent/result reconstruction loops; no measured runtime cost. No product config, actual CPU/heap/RF, new OEM decoding, firmware, deployment or safety gate closure. Fixed optimization evidence coverage 8/16 (50%) unchanged. Independent Clean-Room Firmware mandatory.
- **60. R055 — VFS dispatch resource inventory and allocation ownership** — R054-FIND-001: three pinned SDK source references, actual abstract JS ownership model, nine owner/path combinations x2 policies, 18 conservation checks. Explicit source cleanup leaves one locally owned semaphore unaccounted for on second allocation failure; abstract complete cleanup zero. This is not actual SDK fault injection or reproduced leak. Descriptor pending-close/driver callback side effects and allocator capabilities require validation. No production config, patch, target execution, new OEM decoding, hardware measurement, deployment or P0 closure. Fixed optimization evidence coverage 8/16 (50%) unchanged. Independent Clean-Room Firmware mandatory.
- **61. R056 — Bounded optimization desk-research closeout** — [Consolidated English closeout and acceptance handoff](agent98/R056-optimization-closeout.md), [structured evidence manifest](agent98/R056-closeout-evidence.json). Pinned baseline 943003a4247fcebed7c4761e05b0902af04fb661. All 18 stages R038–R055 indexed by Git blob: 18 reports, 22 receipts, 24 reproducer/source files (64 stage files), nine workflows. All 22 JSON receipts parsed, 19 selected aggregate assertion groups rechecked, nine historical SDK jobs queried again and remain completed/success; workflow/harness identities match. Not new builds or replay of historical tests. Initial oversized retrieval recovered with smaller batches. Individual evidence limitations preserved.
- **62. R057 — Final transition recheck and upstream VFS ownership follow-up** — Desk/static phase remains closed 8/8; fixed total optimization evidence coverage 8/16 (50%). FW-03/04, RAM-03/04, CPU-03/04 and WIFI-03/04 require actual admitted product or target receipts. No generic repeated research, unmeasured gains, device operation, deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **63. R058 — Cross-agent resource evidence admission bridge** — Fixed 8/16 (50%) optimization evidence coverage, desk/static 8/8 closed. No independent product build tree found at pinned baseline; all eight linked/runtime receipts, applicable safety review and authorization remain required. No production config, new OEM decoding, device operation, deployment, measured savings or P0 closure. Independent Clean-Room Firmware mandatory.
- **64. R059 — Final receipt preflight and cross-agent TLS evidence update** — Eight open acceptance checkpoints and 38 artifact-role assignments covered by optional metadata intake aid. Actual synthetic self-tests: 8 structurally complete shapes, 163 rejected shapes, 171 total, zero admissions. No artifact content or digest verification, reference authentication, measurement or safety acceptance. Proposed matching convention, not new owner policy. Fixed 8/16 (50%) optimization evidence index; desk/static 8/8. No qualifying new product link, authorized device runtime or fault-injection receipt. No deployment or P0 closure. Independent Clean-Room Firmware mandatory.
- **65. R060 — Cross-agent TLS provider evidence reconciliation** — THM-A00-FIND-104-01 remains conditional source/abstract concern, distinct from R054-FIND-001. No reproduced race or runtime proof, product setting, firmware, new OEM decoding, measured savings or safety closure. Fixed desk/static 8/8, overall optimization evidence coverage 8/16 (50%); actual independent product link and authorized target receipts remain required. Independent Clean-Room Firmware mandatory.
- **66. R061 — Consolidated research and final handoff** — [Single consolidated English research record](agent98/CONSOLIDATED-RESEARCH.md), blob 7e8084411112d6136be5bf88d5f85fc6a7fb1a7a. Pinned baseline 24b6dbe07467fb4b2dd0bca6235158e87b4624eb; 60 contiguous stages, 215 files (62 Markdown, 69 JSON, 84 other) and 18 workflows indexed at immutable revision. All 102 prior pinned file references match. No fresh replay or full independent content audit implied. Four new aggregate assertion groups rechecked Agent 00 Stage105's stored 24 Cartesian cases and conditional ownership counts; no original test duplication. Stage106 result absent at pinned baseline; direct workflow listing rejected, outcome unverified.

### L.3 Residual RP01–RP12 closure and obligations

12/12 bounded residual desk dispositions complete; external PCB evidence, actual provider compatibility and all product/physical gates remain open. See [RP12 closure](agent98/RP12-final-research-closure.md), [residual plan](agent98/RESIDUAL-RESEARCH-PLAN.md) and the pinned inventory. 

#### Neutral independent obligations

| Concern | Required behavior/evidence | Remaining dependency |
|---|---|---|
| Architecture and ownership | Explicit ownership, transitions, error paths and confidence; distinguish observations from unresolved targets | Agent 00 primary analysis, missing indirect targets and consumers |
| GPIO and startup | Exclusive lifecycle authority distinct from reservation/warning/API success; safe startup and release evidence | Actual board, wiring, pin roles, boot and partial power; isolated validation |
| Sensors and thermal authority | Validity, identity, freshness, uncertainty, coherence and independent supervision; retired completion cannot regain authority | Physical calibration, plant response, independent protection and validated control behavior |
| Timing and diagnostics | Bound progress, loss and service under relevant shared-resource workloads; distinguish indication and delivery from physical effect | Runtime timing, backlog, interrupt and failure evidence |
| Networking | Transport and per-field freshness are distinct; explicit ownership and completion/teardown outcomes; preserve local authority | Authorized device interoperability and runtime security/fault validation |
| Storage and OTA | Separate compatibility, handle consumption, durable state, boot confirmation and rearm | Actual partition/bootloader/security identity, interruption and rollback validation |
| Toolchain and resources | Verify effective configuration, ABI and final providers; equal-work comparisons with matched builds, peak residency and service outcomes | Independent implementation, full link and measured Flash/RAM/CPU/Wi-Fi |
| Independent review | Verify provenance, licensing, permitted inputs, analyst/implementer independence, reviewed requirements and actual acceptance | Independent staffing/attestation and owner/reviewer decisions |

Preserved governance identities: spec/requirements.md d61d4888be0675be96f0f6cd45b8d0635c8597b9; research/open-issues.md 930b8a34398fa278dad442b1351d976de7852d0a. All applicable safety and P0 conditions remain open; no draft requirement is silently promoted. No adopted OEM source, private schema, calibration, production configuration or international standards/certification survey.

The old optimization acceptance index remains **8/16 (50%)**, with 8/8 desk/static subset; this is not the RP plan percentage. Prior agent results are retained, not re-counted as new executions. New research requires a concrete unanswered question or changed evidence, not repetition of completed desk packages. Owner instruction to defer firmware development until research review/completion remains in force.


### L.4 Separate recovery incident and source boundary

The physical recovery report [Audit 52](agent98-panda-breath-stock-layout-recovery-audit-52.md) documents the historical 4 MiB dump, application-only images erroneously written at the flash base, corrupted boot/table and persistent metadata, later slot-specific image evidence, and a guarded recovery feasibility assessment. The report records the owner-confirmed V1.0 board, prior eFuse readback (secure boot and flash encryption disabled, download restriction not set), recovery kit provenance and PowerShell 5.1 error-handling correction. The immediate incident was subsequently reported resolved by the owner on 2026-12-25. This is historical analyst evidence, not an executable flashing instruction, confirmed post-recovery firmware identity, or closure of THM-OPEN-005. No raw firmware, dump, calibration data or new binary is imported.

## M. Cross-module engineering implications (not an admitted implementation specification)

| Research domain | Independent engineering contract to review | Required evidence |
|---|---|---|
| GPIO, reset, power and actuator ownership | Exclusive output authority; typed hardware identities; safe mock profile until qualified board evidence | Isolated board and failure evidence, THM-OPEN-001/002/004 |
| Sensor acquisition and regulation | Explicit validity/age/epoch and uncertainty; control algorithm cannot bypass supervisor | Calibrated sensors, matched plant and fault tests |
| State and commands | Single authority arbiter, explicit STOP/re-arm, invalidation of obsolete generations | Host state tests, target timing and actual local-control continuity |
| Network and printer adapters | Transport ownership and per-field freshness separate; no network actuator authority | Provider observations, malformed/adverse-load tests |
| Storage, updates and boot | Versioned persistent data and transactional lifecycle; distinct durable vs transient state | Full partition/boot map, interrupted-write/rollback evidence |
| SDK, Flash, RAM, CPU, Wi-Fi | Explicit component dependencies and resource budgets; matched full-link/runtime acceptance | Eight remaining fixed optimization receipts |
| User interface and diagnostics | Read-only snapshots and validated commands; honest capability/unknown indicators | UI and protocol contract tests, bounded passive diagnostics |
| Clean-room and modularity | Independently reviewed neutral contracts; no private implementation transfer; no claim that shared resources are unaffected | Role/provenance review, isolated component tests and full integration regressions |

Owner requires a fully modular architecture; see [modular architecture](../spec/MODULAR-ARCHITECTURE.md). This is an engineering design direction, not a claim of implemented isolation.

## N. Complete current research archive inventory

Pinned snapshot: [1b6554d11a9c50ed2daf06710a7459ee06b28a08](https://github.com/decopa-eng/THERMION/tree/1b6554d11a9c50ed2daf06710a7459ee06b28a08). Recursive Git tree was non-truncated. **909 research files, 359 Markdown documents, 550 other evidence/reproducer/fixture files.** Each row records its exact Git blob SHA-1 and size at the pinned snapshot. Relative links navigate current files; use the pinned snapshot to recover immutable versions. This register includes the input version of this master itself, not its newly generated blob. It complements, rather than replaces, older pinned registers that preserve historical revisions. Path and blob coverage is complete; this is not a claim that every raw payload was individually reread or that all test evidence was re-executed. Original evidence remains authoritative; keep it for reproduction. Analysts only unless independently reviewed and sanitized for handoff.

### root — 489 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [AGENT98-CONSOLIDATED-RESEARCH.md](AGENT98-CONSOLIDATED-RESEARCH.md) | `5095161139e45d58aca4e2410621774665b5dda6` | 41272 |
| [CONSOLIDATED-RESEARCH.md](CONSOLIDATED-RESEARCH.md) | `ccf45700641c1fd76c8f3a384e954d2de96d54e6` | 269335 |
| [README.md](README.md) | `ec152eb8561c81887b4daf2e5e68a13b50b62636` | 72431 |
| [adc-calibration-arithmetic-evidence.json](adc-calibration-arithmetic-evidence.json) | `2111f51228f781fd04733c71f50dbf2f12b80b7b` | 4645 |
| [adc-calibration-arithmetic.md](adc-calibration-arithmetic.md) | `4de720e874d6a7344e456310f0b2d9fbea246d7e` | 4552 |
| [adc-calibration-cross-version-evidence.json](adc-calibration-cross-version-evidence.json) | `d637cd05dd8b966d9b176ea4d1583d82ea91bbec` | 4577 |
| [adc-calibration-cross-version.md](adc-calibration-cross-version.md) | `e52f3b435135b6f76f46f515abeb6f16b5e1ec66` | 4137 |
| [adc-filter-workload-evidence.json](adc-filter-workload-evidence.json) | `253a518a29716196a0a88ed13c2da647eebd8729` | 6582 |
| [adc-filter-workload.md](adc-filter-workload.md) | `0a9e197fc4778c9160efd5e342c28d36a6bb242c` | 5489 |
| [agent00-primary-catalogue-evidence.json](agent00-primary-catalogue-evidence.json) | `84f6828cd8d3e6a6f2bc605da160187f127b27c3` | 31828 |
| [agent00-primary-catalogue.md](agent00-primary-catalogue.md) | `8862802a07540c663a5d20fc7abe680b913f794d` | 35683 |
| [agent00-primary-supplement-evidence.json](agent00-primary-supplement-evidence.json) | `f63439b880279e2d5740504ea7b9fba8a307fd98` | 7735 |
| [agent00-primary-supplement.md](agent00-primary-supplement.md) | `c01449fc67621ebf4ffcd871dc0bafb84ebfeba8` | 7846 |
| [agent00-stage100-ci-result.json](agent00-stage100-ci-result.json) | `ed94d110c2d8f7cce82bafbe61853845d5ae891d` | 496 |
| [agent00-stage102-provider-ci-result.json](agent00-stage102-provider-ci-result.json) | `352a93c952e558812cf8c53ff36c61c7421e673d` | 10300 |
| [agent00-stage106-ci-result.json](agent00-stage106-ci-result.json) | `3f5ef8039cebd75038a38b9f18c149fcca1dd9b6` | 1546 |
| [agent00-stage108-ci-result.json](agent00-stage108-ci-result.json) | `7dc1fdda86df1ccd5e8a767da30676a729f0f5e8` | 515 |
| [agent00-stage109-ci-result.json](agent00-stage109-ci-result.json) | `dc1195a170c9cf5685c350cea4cf22fff63f1507` | 403 |
| [agent00-stage110-ci-result.json](agent00-stage110-ci-result.json) | `f517a56a4c8cd06df782167b55886b890fdc2eb9` | 383 |
| [agent00-stage111-ci-result.json](agent00-stage111-ci-result.json) | `cb1822d9a423403abb6cec0962aa0c82eea00711` | 336 |
| [agent00-stage112-ci-result.json](agent00-stage112-ci-result.json) | `77b66f86ec624017240c276e199003b6aa1d330c` | 290 |
| [agent00-stage113-ci-result.json](agent00-stage113-ci-result.json) | `04380330be437b278078675f65a60d28567288af` | 294 |
| [agent00-stage114-ci-result.json](agent00-stage114-ci-result.json) | `ac675b8070cac8d6d13b0cac3e9e7a51ef1f51d7` | 861 |
| [agent00-stage114-initial-ci-result.json](agent00-stage114-initial-ci-result.json) | `2c5b975be62e188d3f8bc7d44d1fd035934b65ec` | 353 |
| [agent00-stage116-ci-result.json](agent00-stage116-ci-result.json) | `0a8cb1015a8f43c4d4cc40e0365372ec61338e9d` | 881 |
| [agent00-stage117-ci-result.json](agent00-stage117-ci-result.json) | `73deedd5c491e96e3329b3d6206b5b189378c987` | 839 |
| [agent00-stage117-extension-ci-result.json](agent00-stage117-extension-ci-result.json) | `0e3bf963727a71aaf775b17eee8f9a78c68cc8b2` | 380 |
| [agent00-stage119-ci-result.json](agent00-stage119-ci-result.json) | `9d73454c149bd3957db8965f6470f6726358667f` | 406 |
| [agent00-stage120-ci-result.json](agent00-stage120-ci-result.json) | `3d1247f4644ad5a694feb54c98f57a0314bf99f3` | 477 |
| [agent00-stage121-ci-result.json](agent00-stage121-ci-result.json) | `511c5c9e2a1afdf827fdaa09cdccc13160c41863` | 577 |
| [agent00-stage122-ci-result.json](agent00-stage122-ci-result.json) | `de5a2dcfbbdf7f84ef65bf40778983e967c31e58` | 460 |
| [agent00-stage123-ci-result.json](agent00-stage123-ci-result.json) | `32e2d520f603fa0488752178db9286d0fc21303c` | 715 |
| [agent00-stage124-ci-result.json](agent00-stage124-ci-result.json) | `7fdeb24954cc172fc0cb8c5d48f1906753595333` | 653 |
| [agent00-stage125-ci-result.json](agent00-stage125-ci-result.json) | `a0721d935ee634a6bc4f807d5b8200b0a2f7f878` | 494 |
| [agent00-stage126-ci-result.json](agent00-stage126-ci-result.json) | `1e473de8ca295fab2aaace4a33affb59293ac7c1` | 566 |
| [agent00-stage127-ci-result.json](agent00-stage127-ci-result.json) | `820c82e7b53fc00e82bbce7a10d4d5679e0e0b00` | 576 |
| [agent00-stage128-ci-result.json](agent00-stage128-ci-result.json) | `5cecbe3d7de3cc4fd4b9fdb930da92a7dfdb8fe9` | 859 |
| [agent00-stage129-ci-result.json](agent00-stage129-ci-result.json) | `ed08a3c6adf66d100140f551c272b63f90730db8` | 861 |
| [agent00-stage130-ci-result.json](agent00-stage130-ci-result.json) | `8822924ea4bbb33266e7c8915280b6cb529a610b` | 1078 |
| [agent00-stage131-ci-result.json](agent00-stage131-ci-result.json) | `99066e123354bb7fa035ee2e4136fd81cd6c1484` | 1060 |
| [agent00-stage132-ci-result.json](agent00-stage132-ci-result.json) | `35e6bae496b7707cdf4a81d4c0e9338fb1c49837` | 887 |
| [agent00-stage133-ci-result.json](agent00-stage133-ci-result.json) | `66322121eb7b4d7dd08074b6582b11d87fc299d9` | 1206 |
| [agent00-stage134-ci-result.json](agent00-stage134-ci-result.json) | `2d573aafda3b8c3f858bde94b4f597195cd3e4f6` | 1474 |
| [agent00-stage135-ci-result.json](agent00-stage135-ci-result.json) | `3f0f563564a82bd4e21f8bdf05167c54b6b584e3` | 1255 |
| [agent00-stage136-ci-result.json](agent00-stage136-ci-result.json) | `0c0e9d461b577ebcf966828393416d36da2c7cf6` | 1101 |
| [agent00-stage137-ci-result.json](agent00-stage137-ci-result.json) | `b5658f9c37eb734dedcad9adf2259cc88a109102` | 1320 |
| [agent00-stage138-ci-result.json](agent00-stage138-ci-result.json) | `78e92c2a30bfe01e75b6d587922e39530e327fe1` | 1551 |
| [agent00-stage139-ci-result.json](agent00-stage139-ci-result.json) | `c3a2edc77f796cc2900c20668d18ebae250d79d9` | 1522 |
| [agent00-stage140-ci-result.json](agent00-stage140-ci-result.json) | `7850aa07f20458f01f08c05f04725a262d492594` | 1209 |
| [agent00-stage141-ci-result.json](agent00-stage141-ci-result.json) | `5ad59bf23d9e4d7fad126dd029dde087ea8caac3` | 1295 |
| [agent00-stage142-ci-result.json](agent00-stage142-ci-result.json) | `2f4486fc35b1e55ab5cd1d5e9b43d671dd6f613c` | 1188 |
| [agent00-stage55-ci-result.json](agent00-stage55-ci-result.json) | `a1ab601fe5ae07e23c1a05321c9749ed544a32f0` | 601 |
| [agent00-stage56-ci-result.json](agent00-stage56-ci-result.json) | `65a431f62dfa27f70af4297a42761a48b3ba158e` | 632 |
| [agent00-stage57-ci-result.json](agent00-stage57-ci-result.json) | `513b3805b287f2ec85774a7069efdb991fa59247` | 780 |
| [agent00-stage58-ci-result.json](agent00-stage58-ci-result.json) | `f2c9703d10d62b312f5a903ab7426f8afbb3816a` | 771 |
| [agent00-stage59-ci-result.json](agent00-stage59-ci-result.json) | `f4d2233a5db3ce5a9d77abfb0f86eaba264acb96` | 822 |
| [agent00-stage60-ci-result.json](agent00-stage60-ci-result.json) | `9e58d6295825dd3afd57ff5a4963e481151ca3b4` | 956 |
| [agent00-stage61-ci-result.json](agent00-stage61-ci-result.json) | `78b40cdde0c5c5193ebf0b0b2a77b15215700d7b` | 1037 |
| [agent00-stage62-ci-result.json](agent00-stage62-ci-result.json) | `aff682d8bcb7807ae17c994ef7cf00c644fe71b1` | 1044 |
| [agent00-stage63-ci-result.json](agent00-stage63-ci-result.json) | `9f8b6025848e19a306a1525310c7131876dde949` | 1130 |
| [agent00-stage64-ci-result.json](agent00-stage64-ci-result.json) | `6980475b794b75d273e1e219d574e8b66aee425d` | 1177 |
| [agent00-stage65-ci-result.json](agent00-stage65-ci-result.json) | `1df837b92d3f5165a9e51ae62803399595054d13` | 1409 |
| [agent00-stage66-ci-result.json](agent00-stage66-ci-result.json) | `dd099b0e8dc1359acf4cb9ec394b1866f65a9ae7` | 1336 |
| [agent00-stage67-ci-result.json](agent00-stage67-ci-result.json) | `e29a147fff14a5e989421501a9c0f382fde8b610` | 1486 |
| [agent00-stage68-ci-result.json](agent00-stage68-ci-result.json) | `b3517e01594d2f68df783513d6c6d54bb76eed08` | 1614 |
| [agent00-stage69-ci-result.json](agent00-stage69-ci-result.json) | `c390f04f003cf1285970771778c3ccbabb05891c` | 1927 |
| [agent00-stage71-ci-result.json](agent00-stage71-ci-result.json) | `2d17506050b948d01faa3b5de196962fc0d6b3c7` | 1949 |
| [agent00-stage72-ci-result.json](agent00-stage72-ci-result.json) | `9a2193dcfaafa87206a70adcddd05fdff19b8700` | 2120 |
| [agent00-stage73-ci-result.json](agent00-stage73-ci-result.json) | `ce1e1c5a74e63219ba665b2b07fd1c150598cb85` | 2211 |
| [agent00-stage74-ci-result.json](agent00-stage74-ci-result.json) | `af4c93277698903d770fcb841f64684133042bb8` | 2349 |
| [agent00-stage75-ci-result.json](agent00-stage75-ci-result.json) | `365531544525cb624a6547a08136ee0c66b4c7bb` | 2431 |
| [agent00-stage76-ci-result.json](agent00-stage76-ci-result.json) | `40d61de22691995963dc064a52c33d84416f8c97` | 2566 |
| [agent00-stage77-ci-result.json](agent00-stage77-ci-result.json) | `f542c890635ab02f79a656f0d9457cf1ad30b517` | 2651 |
| [agent00-stage78-ci-result.json](agent00-stage78-ci-result.json) | `1dfc1bd53ead366857171d89aec2723f60f1b109` | 2695 |
| [agent00-stage79-ci-result.json](agent00-stage79-ci-result.json) | `7096a51928bbe3daf41ee6e23a4b8451aba537c2` | 2907 |
| [agent00-stage80-ci-result.json](agent00-stage80-ci-result.json) | `ca61d2b0ef0d4a757d7da9fb3b25ae3ebd177290` | 2981 |
| [agent00-stage81-ci-result.json](agent00-stage81-ci-result.json) | `62039bfe9c23f7d2a5cb4be8d5d1ee3c695bd57e` | 3038 |
| [agent00-stage82-ci-result.json](agent00-stage82-ci-result.json) | `beaa551970296a56f4089032a78348ae21b025fa` | 3105 |
| [agent00-stage83-ci-result.json](agent00-stage83-ci-result.json) | `a3bc2f206a1b17397c20be84be4360051e8998aa` | 3199 |
| [agent00-stage84-ci-result.json](agent00-stage84-ci-result.json) | `713fb418cfabdea065baca8e3f4c1d3dedd4abf7` | 3262 |
| [agent00-stage85-ci-result.json](agent00-stage85-ci-result.json) | `79d43d01f4fbffe9b55be6185c1bceb2e741a6c2` | 3331 |
| [agent00-stage86-ci-result.json](agent00-stage86-ci-result.json) | `07e36631ba3e9c5009520374a2d03856b9c3f449` | 3395 |
| [agent00-stage87-ci-result.json](agent00-stage87-ci-result.json) | `5425add5c104bb14269e0256d3861b55f37b0ddd` | 3452 |
| [agent00-stage88-ci-result.json](agent00-stage88-ci-result.json) | `822a90d1237b2317cfab07e68ab0d482461eb2be` | 3516 |
| [agent00-stage89-ci-result.json](agent00-stage89-ci-result.json) | `556804333a88952f2fd6389dc15c17ab094a4359` | 3596 |
| [agent00-stage90-ci-result.json](agent00-stage90-ci-result.json) | `b59fcba975a5f0bc512ec877d6553b71c0dec87a` | 3666 |
| [agent00-stage91-ci-result.json](agent00-stage91-ci-result.json) | `09ceec144cce2e972d0640def3a2fadb9b32c783` | 3725 |
| [agent00-stage92-ci-result.json](agent00-stage92-ci-result.json) | `72eefdf9210f10d7f8e02578c91749037f8004d0` | 3802 |
| [agent00-stage93-ci-result.json](agent00-stage93-ci-result.json) | `049a5f1b1c643ec0d78b331031a13b6757c40cc3` | 3895 |
| [agent00-stage95-ci-result.json](agent00-stage95-ci-result.json) | `3c4ba112f9c918ea3f4c08e2c5200ead0ea5fce3` | 808 |
| [agent00-stage96-ci-result.json](agent00-stage96-ci-result.json) | `2062b073d484949dfe46dfe44d5f3093dd958010` | 366 |
| [agent00-stage97-ci-result.json](agent00-stage97-ci-result.json) | `e215f49da95c38e1d3d62f899edd7e858973ed95` | 508 |
| [agent00-stage99-tls-ci-result.json](agent00-stage99-tls-ci-result.json) | `e315e9161b3269745fa6cbe03fd63125880b037b` | 4572 |
| [agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.json](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.json) | `5391bb3d84faf45ab6036c6e0d9f8cff05a86da6` | 6588 |
| [agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md) | `65e0db212647728598066b262aa61a5ed41ac713` | 24128 |
| [agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.json](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.json) | `d9f76b6d865ba36cfecc921a4fbea143e28a9f0b` | 3789 |
| [agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md) | `888ad853bee6e466b0210312af13a249e9d0582a` | 18082 |
| [agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.json](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.json) | `740c48ef7adc286f4df4eead64fb667752de4932` | 3765 |
| [agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md) | `b1f8f2259d4cb320c04aa3103af48863edee6e7e` | 13803 |
| [agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.json](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.json) | `7858f28281a269b211cf4c006eb9fa514afc7465` | 3931 |
| [agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md) | `d1dc51f718c61cfab12259c8ac9a0af931d2dd43` | 17610 |
| [agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.json](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.json) | `8d366ca06c32c6b994d41bf91bd945ffdd6d9e51` | 3825 |
| [agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md) | `265dd8b5fa9d7be00d824850beaee53ed89a8a69` | 16697 |
| [agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.json](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.json) | `85e37428dd7adb396674e850c26999f8f64e7508` | 2858 |
| [agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md) | `939894c6f7ea66b9034eb570931697314789d2cb` | 16164 |
| [agent98-c3-eco-rom-symbol-delta-07.json](agent98-c3-eco-rom-symbol-delta-07.json) | `72c1493bf7519e095f6eb583a15006df47fd6f0b` | 2648 |
| [agent98-c3-eco-rom-symbol-delta-07.md](agent98-c3-eco-rom-symbol-delta-07.md) | `4174e3a6ccaad97805c6631e7e2872278dd69b86` | 11354 |
| [agent98-c3-event-loop-queue-payload-lifecycle-17.json](agent98-c3-event-loop-queue-payload-lifecycle-17.json) | `dcb3de71a78d5b7a22524bda0441247f4661ddd8` | 3058 |
| [agent98-c3-event-loop-queue-payload-lifecycle-17.md](agent98-c3-event-loop-queue-payload-lifecycle-17.md) | `231627d8ee3ffcc5715a548f593a2b04bcaa1e89` | 14084 |
| [agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.json](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.json) | `233c841b768ed1908343398d88f6737e789f6cc5` | 4009 |
| [agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md) | `b9164e404f9396adcf8c636c268e57af1301f41b` | 18008 |
| [agent98-c3-flash-cache-critical-window-09.json](agent98-c3-flash-cache-critical-window-09.json) | `a9a7048c9b04475d77c778368cee339d5b4ed0ba` | 2615 |
| [agent98-c3-flash-cache-critical-window-09.md](agent98-c3-flash-cache-critical-window-09.md) | `13fbe2c87cf85aa8612f7157664dda021e379af7` | 12396 |
| [agent98-c3-flash-ota-cache-window-control-budget-22.json](agent98-c3-flash-ota-cache-window-control-budget-22.json) | `56b388b46eba1c10a06d17b0f09e70a5e530059a` | 2252 |
| [agent98-c3-flash-ota-cache-window-control-budget-22.md](agent98-c3-flash-ota-cache-window-control-budget-22.md) | `a0c37567f36dc6033b3b4f79d21fbaaf118e8880` | 12373 |
| [agent98-c3-freertos-scheduler-stack-watchdog-budget-34.json](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.json) | `7a87058e2652ac636dd4f5c7c1499406eafa6106` | 3424 |
| [agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md) | `73dbda272a43a7eae12d5ecfef4cff3eeb7d915f` | 17031 |
| [agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.json](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.json) | `f0e3f903a68061d6833ef6dc6abbe3fc6648edc3` | 5621 |
| [agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md) | `9425bb5f6aab1c367eafda04f8abd6b43044c032` | 19671 |
| [agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.json](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.json) | `1b30352999744b21747a1ae3eb543d8715ccfd3b` | 4289 |
| [agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md) | `068eedf06fac1a0641f4bd47f89f8915a089f9f5` | 22953 |
| [agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.json](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.json) | `55ef873f033589a635f79847917b51502f3ff7ea` | 5608 |
| [agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md) | `1d9cc1288d8bbca90a849822e1b430e20397c31f` | 21309 |
| [agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.json](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.json) | `53f698b3d7ad565512e464e5bef02ecb40b375ab` | 6384 |
| [agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md) | `b6b55573e69288ca53fa69e5963c34c90d6138e9` | 22958 |
| [agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.json](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.json) | `035fdf94babaa1c036f4db5af24a6ef6c7271234` | 3711 |
| [agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md) | `c928afa743fc6ce321c5a3bddec958695cd17fcc` | 18064 |
| [agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.json](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.json) | `18a20810bb4dc4c8549c1f4d08ea862e0cd5d36e` | 2818 |
| [agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md) | `497b493bdcb5201a631e8850368d676f8dfb8a71` | 15638 |
| [agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.json](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.json) | `6d74608f1e27e001f5b871da482be4364b8d8ec3` | 4318 |
| [agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md) | `20b9d03a4799f5e13cc1266260d69fea6feb1d0d` | 19696 |
| [agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.json](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.json) | `cead39d3c314a4e04d1f92940a2e46b79cb8f3e2` | 2520 |
| [agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md) | `f1642f3ab61f0427c5d0c4e7816314873b5e1dc9` | 13906 |
| [agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.json](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.json) | `47a80194cf4df1f95397c954e009b41f947cde6c` | 5106 |
| [agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md) | `41e456f0e0652f489118e6884d45cd92f14377ae` | 19107 |
| [agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.json](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.json) | `c55454327dfcf63afa043df741e2840819c8c826` | 5932 |
| [agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md) | `6cd07b0dae1e3634c29bb7d192117ebe631c1be8` | 23792 |
| [agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.json](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.json) | `56b7ce576359df9657ff7aa7248de67e19f291bc` | 5478 |
| [agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md) | `e3819c7284210f2a504cfd1396e8c62efe4c57ee` | 20599 |
| [agent98-c3-nvs-ram-init-wear-commit-23.json](agent98-c3-nvs-ram-init-wear-commit-23.json) | `28ecce34140ba2c72992dd7452b363f8f4b7e7a8` | 2487 |
| [agent98-c3-nvs-ram-init-wear-commit-23.md](agent98-c3-nvs-ram-init-wear-commit-23.md) | `f539cf58ec06f81e204d9ab52dee5f0c69603af0` | 11533 |
| [agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.json](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.json) | `f4d70ec64dce2333a7f24b34e4a32bf921b1dbdb` | 6800 |
| [agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md) | `c7477a91e9e4634ac71cc8b83077ed4abcb13676` | 21976 |
| [agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.json](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.json) | `894f9eb7c4aa7351a1a145fb550cf5ed9d73106f` | 5937 |
| [agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md) | `5d4e01dd2574a667a2de4265434ba1e41c5f8c3d` | 21517 |
| [agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.json](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.json) | `e8cdc5515d146752d030d253aa3ec332fe67d93f` | 1856 |
| [agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md) | `efe992caa831e3428f206b9ed4c421380ba96442` | 14405 |
| [agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.json](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.json) | `91ab1bc96c276afff28758bcd8022a3f914b75c1` | 5902 |
| [agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md) | `e7462860006ae19e613475a3626a7131491cefc6` | 22756 |
| [agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.json](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.json) | `a0ed59cc9cf71951aea48831dd79f4333b81f690` | 2078 |
| [agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md) | `13566307d72c3d85feca36a2897af271169ba5a5` | 10553 |
| [agent98-c3-rom-services-crypto-crc-audit-08.json](agent98-c3-rom-services-crypto-crc-audit-08.json) | `c3bc12bddecae77992c150563f88382b3d5c8d29` | 2757 |
| [agent98-c3-rom-services-crypto-crc-audit-08.md](agent98-c3-rom-services-crypto-crc-audit-08.md) | `3104d82918e76a53119ffd97f5a7f6e869b6e00d` | 13418 |
| [agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.json](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.json) | `cccc96bdcc051a7afac117cab5a1faf4fd9f663b` | 5945 |
| [agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md) | `5603ebe1daaa46b2cb4580cb146dc9337e4f8cce` | 23985 |
| [agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.json](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.json) | `a50652570ea8f3b0a179d0a86eec72e035a3731e` | 4559 |
| [agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md) | `f61deda66ef03fdc985636acd3994e729ce3028d` | 21541 |
| [agent98-c3-tcp-pcb-window-mailbox-budget-19.json](agent98-c3-tcp-pcb-window-mailbox-budget-19.json) | `c63dae8efb71228949134ac0daa92dce65de0133` | 2312 |
| [agent98-c3-tcp-pcb-window-mailbox-budget-19.md](agent98-c3-tcp-pcb-window-mailbox-budget-19.md) | `2888b916167afe009e362302566836162a07fc47` | 13456 |
| [agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.json](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.json) | `7f0871939b2c10bd612cc9ea0ec47aeb4454c0ed` | 4922 |
| [agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md) | `440887264dfad0527d1dd8defa52de777cb6f330` | 21376 |
| [agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.json](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.json) | `ff805fc882434e850f0a0c75ca892e18373f52c9` | 4217 |
| [agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md) | `62887020a5112bdd6a3dec10778341649c4efce1` | 14445 |
| [agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.json](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.json) | `7cef68815cbd3a321edb2a4ef1aee7dc8b8ebf3a` | 4736 |
| [agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md) | `4179d7cdccefc82885ee595d8d0ae4952113f080` | 19922 |
| [agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.json](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.json) | `8100eb29ec8d8082a5940d9232d7869e0a3eb55f` | 3436 |
| [agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md) | `1202f5fa385cc6213cdfbdbace0b1da40b3fc840` | 15447 |
| [agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.json](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.json) | `b733e68a593999a45d4e5dc004eafee4c39616dc` | 2516 |
| [agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md) | `c7ac30397c0ebb9fbf3fc282f752df7963e3f3aa` | 11790 |
| [agent98-c3-wifi-feature-capability-mask-15.json](agent98-c3-wifi-feature-capability-mask-15.json) | `479fdca10928727704be536275407eb31ccac257` | 1910 |
| [agent98-c3-wifi-feature-capability-mask-15.md](agent98-c3-wifi-feature-capability-mask-15.md) | `0462cb1244403681aa5da23ffb5eb6c1a9b926f6` | 5771 |
| [agent98-c3-wifi-feature-pruning-security-size-matrix-14.json](agent98-c3-wifi-feature-pruning-security-size-matrix-14.json) | `4eac73444b6c5ab3e5831fe4e2ac3767c9bd34eb` | 2357 |
| [agent98-c3-wifi-feature-pruning-security-size-matrix-14.md](agent98-c3-wifi-feature-pruning-security-size-matrix-14.md) | `0db4847545394019853fa32fbe93e5732cbd3e86` | 14920 |
| [agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.json](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.json) | `681fe7ee8e68d95715e9f04f6f81a8f9a78acd7a` | 4354 |
| [agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md) | `9794e163de33f7cff95edc4d125adf358d2372e2` | 18342 |
| [agent98-c3-wifi-power-rx-buffer-budget-12.json](agent98-c3-wifi-power-rx-buffer-budget-12.json) | `33d969ee4769e413e92f9bf9b48b143b30926f53` | 2546 |
| [agent98-c3-wifi-power-rx-buffer-budget-12.md](agent98-c3-wifi-power-rx-buffer-budget-12.md) | `fb53c026070651cb0f3d833dc4ea57e94e459c8b` | 18845 |
| [agent98-c3-wifi-scan-lifetime-reconnect-budget-16.json](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.json) | `a1bb486af48b50afc4de08d7dabdcaf73b173950` | 2442 |
| [agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md) | `13d941a7887cb39da997d9f4d0242bad009266f8` | 5196 |
| [agent98-c3-wifi-task-stack-security-feature-budget-13.json](agent98-c3-wifi-task-stack-security-feature-budget-13.json) | `9d98a3ab148de626313914638e49b2384f225fba` | 2201 |
| [agent98-c3-wifi-task-stack-security-feature-budget-13.md](agent98-c3-wifi-task-stack-security-feature-budget-13.md) | `a8c1ae660ceee761adc21cf8477299a3dbeeb8d7` | 11199 |
| [agent98-cpu-flash-profiling-deep-dive-03.md](agent98-cpu-flash-profiling-deep-dive-03.md) | `86718afa769d416674a1f9420f94453a64b19f49` | 25411 |
| [agent98-esp32c3-64bit-division-cost-05.json](agent98-esp32c3-64bit-division-cost-05.json) | `73590f1519e11970893f3fc726f8d02eeea04319` | 1613 |
| [agent98-esp32c3-64bit-division-cost-05.md](agent98-esp32c3-64bit-division-cost-05.md) | `9b3b8f93acd4a54152231a0a548e534481921b2d` | 10362 |
| [agent98-esp32c3-revision-and-release-build-profile-06.json](agent98-esp32c3-revision-and-release-build-profile-06.json) | `2a61d9eb5aa4c9b5c700a86798e65c357526e1e7` | 2070 |
| [agent98-esp32c3-revision-and-release-build-profile-06.md](agent98-esp32c3-revision-and-release-build-profile-06.md) | `cecb52156a8fd19fb582d519cbedc9634cef0c16` | 16802 |
| [agent98-esp32c3-soft-float-rom-proof-04.json](agent98-esp32c3-soft-float-rom-proof-04.json) | `03726143e4191ad7468cddb82abfadbe0e07f087` | 3495 |
| [agent98-esp32c3-soft-float-rom-proof-04.md](agent98-esp32c3-soft-float-rom-proof-04.md) | `5e076dbe0788fc954df7052cd48c40286f14db3b` | 11767 |
| [agent98-optimization-research-01.md](agent98-optimization-research-01.md) | `9d8eb2989f2dff3fdc671e68bf9ccff6196b5f62` | 16836 |
| [agent98-panda-breath-stock-layout-recovery-audit-52.json](agent98-panda-breath-stock-layout-recovery-audit-52.json) | `ea8bba7a1dcff0f657c7ca86dab1f23d5043a1e6` | 4106 |
| [agent98-panda-breath-stock-layout-recovery-audit-52.md](agent98-panda-breath-stock-layout-recovery-audit-52.md) | `ad8b9e21a0e962b0e97c2e8dbde6509e03fbde25` | 11843 |
| [agent98-tls-mqtt-ota-peak-memory-11.json](agent98-tls-mqtt-ota-peak-memory-11.json) | `fc60b71eaad75bc8a69fcf3d8bcfb7f48866d9af` | 3162 |
| [agent98-tls-mqtt-ota-peak-memory-11.md](agent98-tls-mqtt-ota-peak-memory-11.md) | `921a9e4a896afff461e7a97e78e64553e3d109ac` | 16977 |
| [agent98-wifi-memory-power-contracts-02.md](agent98-wifi-memory-power-contracts-02.md) | `3268465028e914e38594cffb8635999ac2d71c50` | 18619 |
| [auto-observation-acceptance-evidence.json](auto-observation-acceptance-evidence.json) | `7210c917b6eb89e5f8122df9b8cc5c72f038b43d` | 29761 |
| [auto-observation-acceptance.md](auto-observation-acceptance.md) | `314402f69c55bb6c6a9069cc09e91306bfdd6ae8` | 3385 |
| [auto-observation-order-evidence.json](auto-observation-order-evidence.json) | `aaf631eedefcb2cf5031ee2c35bc206d48b915a9` | 2808 |
| [auto-observation-order.md](auto-observation-order.md) | `d86dbba1246aadfb202665132a5c828516f403dc` | 3920 |
| [auto-source-freshness-evidence.json](auto-source-freshness-evidence.json) | `9241379ffbb5645634e6508157f15a77a86ffa57` | 4266 |
| [auto-source-freshness.md](auto-source-freshness.md) | `6337be58aee9d1fc39ad8ab0e22250b8c3cb4111` | 4356 |
| [auxiliary-final-evidence.json](auxiliary-final-evidence.json) | `85cf8ad5e3e5b6bb21f3a8a93523e4a9196a7e84` | 5364 |
| [auxiliary-final-tests.json](auxiliary-final-tests.json) | `0ac3fd8d5366c909ec2637ade92d1c75e733d368` | 6404 |
| [auxiliary-final.md](auxiliary-final.md) | `cf630cedc316d06d84b5ae0c265b7ea1a015ffef` | 4243 |
| [bambulab-01-evidence.json](bambulab-01-evidence.json) | `8d3d0338827a8d2697dc4635a125666528ea3753` | 6792 |
| [bambulab-01-tests.json](bambulab-01-tests.json) | `4700818a4d4e94ae5b83e8ceabc9eecc34b41b48` | 2777 |
| [bambulab-01.md](bambulab-01.md) | `3f72ed85c58c10f6ea3a9e8c2abe338ada6705de` | 4625 |
| [bambulab-02-ci.json](bambulab-02-ci.json) | `0c82cc814e5e678a0463d332987202841cd81801` | 1405 |
| [bambulab-02-evidence.json](bambulab-02-evidence.json) | `6d4e7554473e4451ee0a3d5714b33aae48365d18` | 11442 |
| [bambulab-02-field-reports.json](bambulab-02-field-reports.json) | `6969d85b54f5b26c8ba44d9df1158f8dfdfd670b` | 2789 |
| [bambulab-02-tests.json](bambulab-02-tests.json) | `5210bee1a749cebc2cdd607e0111a80367bc4c6f` | 4222 |
| [bambulab-02.md](bambulab-02.md) | `c44c422cfe70e8d59c0f02b2815449573b082238` | 5606 |
| [bambulab-03-ci.json](bambulab-03-ci.json) | `80f5bfcf16b479feff199d43c3d57801d616f170` | 796 |
| [bambulab-03-evidence.json](bambulab-03-evidence.json) | `f504c410a08f0aeaca057063edfa7da672ad2ca5` | 8241 |
| [bambulab-03-tests.json](bambulab-03-tests.json) | `62e307906a71951bfc25e8a6f7da04281d762ef5` | 7067 |
| [bambulab-03.md](bambulab-03.md) | `50d6e9296098b40db53ed025e5ba66851aefa48a` | 3952 |
| [bigtreetech-catalog.json](bigtreetech-catalog.json) | `ecc56df974c9370fa9593b4b786a85f43687d4fd` | 6742 |
| [ble-app-auto-cross-version.md](ble-app-auto-cross-version.md) | `75b195cd9c8a843407066cd93da801e10eb227a5` | 6332 |
| [ble-app-auto-evidence.json](ble-app-auto-evidence.json) | `38b78d014f10357ed8bfe74c352041c610512655` | 6908 |
| [ble-lifecycle-evidence.json](ble-lifecycle-evidence.json) | `d52ca428c3d2742797f9a90c44627afdbdb31f3e` | 4167 |
| [ble-lifecycle.md](ble-lifecycle.md) | `f22af2b2965a1ee56957fff2c8758264a1313052` | 4384 |
| [ble-parser-admission-evidence.json](ble-parser-admission-evidence.json) | `f089127d71b428ea8c9042a3588e40ebeba06a23` | 3426 |
| [ble-parser-admission.md](ble-parser-admission.md) | `fd33fc568c3e5674999ccb8e688cc6795f88c479` | 4268 |
| [ble-provisioning-cross-version.md](ble-provisioning-cross-version.md) | `1408582d287301b85b29de1ec03f6fbe55b489b1` | 6083 |
| [ble-provisioning-evidence.json](ble-provisioning-evidence.json) | `c6e13a813986d7c859df9b5ad0c0749ece9f70f8` | 6773 |
| [brownout-shutdown-evidence.json](brownout-shutdown-evidence.json) | `33762b0c8601521f1267b2aae28944ed946d7138` | 5118 |
| [brownout-shutdown.md](brownout-shutdown.md) | `12cf6d52b633b0a0834d2d121e9afa4840550735` | 5125 |
| [button-event-lifetime-evidence.json](button-event-lifetime-evidence.json) | `1481d95f4f5211abc13c38948fc5b8d29e72bee5` | 5745 |
| [button-event-lifetime.md](button-event-lifetime.md) | `27ccbf6b80cd2e2859960017d7a516c7243f2125` | 5628 |
| [button-mode-cross-version.md](button-mode-cross-version.md) | `88eae3c685098f5f878f40e2dc5c4f1789417c95` | 5588 |
| [button-mode-evidence.json](button-mode-evidence.json) | `411c8fb2210f8e89c535fefbaf91ca5911ed2241` | 11624 |
| [clock-power-saving-evidence.json](clock-power-saving-evidence.json) | `06eba8509ac2aafb15ce60d5df91cc8a5b02306e` | 6454 |
| [clock-power-saving.md](clock-power-saving.md) | `dd0442e54e0f0cbc2e5f438c59a097a1bf90c164` | 4695 |
| [cloud-mqtt-session-lifetime-evidence.json](cloud-mqtt-session-lifetime-evidence.json) | `fd3a1a2a1106d95ae0b13f7ae863550ced36c277` | 3586 |
| [cloud-mqtt-session-lifetime.md](cloud-mqtt-session-lifetime.md) | `c658882f839a6a7d001c61d092532abc231d1971` | 4809 |
| [control-startup-order-evidence.json](control-startup-order-evidence.json) | `28a48ce625e1766f694d735dcef8d37f26a3ba28` | 7912 |
| [control-startup-order.md](control-startup-order.md) | `9acabb3fc02cb55953f9858846542155944f438a` | 5277 |
| [crypto-allocator-resource-evidence.json](crypto-allocator-resource-evidence.json) | `9a1e9165da37164a22eab2ad80c267a68583e08f` | 6382 |
| [crypto-allocator-resource.md](crypto-allocator-resource.md) | `817f629993f9b748771ca03475fd91e792520df1` | 5306 |
| [crypto-gdma-lock-evidence.json](crypto-gdma-lock-evidence.json) | `e167f47b581ab7bf5a52193fbc44a5c7468c603d` | 4689 |
| [crypto-gdma-lock.md](crypto-gdma-lock.md) | `ab3417d8057fb7037816497d810493375f29335e` | 4329 |
| [drying-cross-version-evidence.json](drying-cross-version-evidence.json) | `53dc87bc37953d22c75a36458d44a767e84edf05` | 10660 |
| [drying-cross-version.md](drying-cross-version.md) | `52738ac668f1e6814d4c584aa862133a2a28ad9d` | 4346 |
| [drying-legacy-profile-evidence.json](drying-legacy-profile-evidence.json) | `7ff3245fbba344afcad37721d1e82fab86453dae` | 8350 |
| [drying-legacy-profile.md](drying-legacy-profile.md) | `99c52bc73423828ac345bb22954e46bb70c5c22d` | 3959 |
| [drying-material-cancellation-evidence.json](drying-material-cancellation-evidence.json) | `d8a4f60a661ae37480212906d1744a3d2c22df0c` | 4852 |
| [drying-material-cancellation.md](drying-material-cancellation.md) | `1fff90b06d9df8c9a93948c9912abde19eb738b8` | 4907 |
| [drying-session-lifetime-evidence.json](drying-session-lifetime-evidence.json) | `13d81dd41b13d061649bf23aca621f20c28dfb10` | 3917 |
| [drying-session-lifetime.md](drying-session-lifetime.md) | `d5e7af1e17786bffc80625fd6acb6e6d4a305963` | 4459 |
| [ecc-curve-resource-evidence.json](ecc-curve-resource-evidence.json) | `160f68cdeaddc3c8fa743ccb91b7c3dd2abe5059` | 19151 |
| [ecc-curve-resource.md](ecc-curve-resource.md) | `7dc55fa6d34dd6567748254d117ecb5213da685a` | 5380 |
| [esp-timer-dispatch-evidence.json](esp-timer-dispatch-evidence.json) | `05e48dd43cec6ef73dcaf93c028115690bff6310` | 6677 |
| [esp-timer-dispatch.md](esp-timer-dispatch.md) | `7d0dc18bd8211764d6c98532c2e6a8a888e921b1` | 5342 |
| [expansion-01-c3-comparison.json](expansion-01-c3-comparison.json) | `13ce1e3e13032a71a40972452ca2bb99ccb53c3b` | 2324 |
| [expansion-01-images.json](expansion-01-images.json) | `a0bf26e481071f3b0c066ed13ed2b6b978ca12c0` | 22472 |
| [expansion-01-screening.json](expansion-01-screening.json) | `f0227e5d0bb011c51cda094c9c5159ef2ec3a693` | 14128 |
| [expansion-01.md](expansion-01.md) | `8192cbfc172503e53c0378d7946dab7ea999068d` | 4783 |
| [expansion-02-code-overlap.json](expansion-02-code-overlap.json) | `d1f7f3f82b3523082f7b03c0cefc6b927bf32cbf` | 2450 |
| [expansion-02-issues.json](expansion-02-issues.json) | `3ebb58275d6e8454342e1b276ed7cad690793459` | 5239 |
| [expansion-02-recovery.json](expansion-02-recovery.json) | `b310d3c7c007b2cfa34de10be616b4ed6717766a` | 6242 |
| [expansion-02.md](expansion-02.md) | `36052fc26423e0f1fbe79dbc7fd45c8dbc5f5526` | 4613 |
| [fault-work-gate-acceptance-evidence.json](fault-work-gate-acceptance-evidence.json) | `ab889b4e90931f02d858dacefbc5fe94f4f60f11` | 8635 |
| [fault-work-gate-acceptance.md](fault-work-gate-acceptance.md) | `62ff06fab5a6ac38fca5f71f3b3789b819b0e824` | 4479 |
| [gpio-driver-service-evidence.json](gpio-driver-service-evidence.json) | `d553636c91ae0b1476801571104aa5e769ca9a33` | 4075 |
| [gpio-driver-service.md](gpio-driver-service.md) | `f00b53f398e486e0562ef7135b5bd4273d8f72ef` | 4443 |
| [gpio-request-mirror-evidence.json](gpio-request-mirror-evidence.json) | `b280ab90ccc7820565de8917415f2a2dee147099` | 8835 |
| [gpio-request-mirror.md](gpio-request-mirror.md) | `4d380d4d4e144b593a6d9f816457563b8f3aec6a` | 4155 |
| [hardware-protection-partition-boundary-evidence.json](hardware-protection-partition-boundary-evidence.json) | `324928857f08c8d2141f8f9f66c4d0950134f421` | 5022 |
| [hardware-protection-partition-boundary.md](hardware-protection-partition-boundary.md) | `bb60acdf16037c19320d1a74281d0be5d0c2336e` | 5198 |
| [heap-aggregate-accounting.md](heap-aggregate-accounting.md) | `baa4f7d7fcbcf575281e495c27cce60cadb5eed3` | 3852 |
| [heap-aggregate-evidence.json](heap-aggregate-evidence.json) | `e93a252703a9d53e5eacf4a3b2e3acf5584b1e4f` | 125248 |
| [heap-api-cross-metric-evidence.json](heap-api-cross-metric-evidence.json) | `56f38eec497671369984ad578a1021c22a634609` | 991 |
| [heap-api-cross-metric.md](heap-api-cross-metric.md) | `170e655aa4a19f54f84b706585bcf3a64a0964e0` | 3585 |
| [heap-diagnostic-accounting-evidence.json](heap-diagnostic-accounting-evidence.json) | `3fe4c80711426fbe9a85f1e198be3e705c09a8f1` | 20613 |
| [heap-diagnostic-accounting.md](heap-diagnostic-accounting.md) | `760ecf9e630de690c7098ce36c6dc037cf483377` | 5493 |
| [heap-monitor-lifetime-evidence.json](heap-monitor-lifetime-evidence.json) | `72698fa3daf0b3e91d4275b9b8130392c0001c03` | 8015 |
| [heap-monitor-lifetime.md](heap-monitor-lifetime.md) | `886a9544e47eb777366e366a6a1e2f7e69036932` | 4792 |
| [heap-realloc-coalescing-evidence.json](heap-realloc-coalescing-evidence.json) | `1e0636860d693256ff16e2a371bef98f46bc7fcb` | 4635 |
| [heap-realloc-coalescing.md](heap-realloc-coalescing.md) | `ae2a807b5b85c50e845f6d5eb78c87fa3d736cf4` | 4696 |
| [heap-telemetry-largest-fit-evidence.json](heap-telemetry-largest-fit-evidence.json) | `8807ce4f5c32e123319702314fc046beb771d83e` | 4084 |
| [heap-telemetry-largest-fit.md](heap-telemetry-largest-fit.md) | `a294888446bf000766ba4e1dd5fc8d371a05db5c` | 4527 |
| [heap-tlsf-resource-evidence.json](heap-tlsf-resource-evidence.json) | `e61cf6e797b6efea000bf6bea019cdcf88610061` | 5489 |
| [heap-tlsf-resource.md](heap-tlsf-resource.md) | `28de1b3f9ae2341ea42861fbc87781fe3ddb663d` | 5549 |
| [interrupt-context-resume-evidence.json](interrupt-context-resume-evidence.json) | `2f0f78572a2256112b60f4a356121dfa6e106d13` | 4289 |
| [interrupt-context-resume.md](interrupt-context-resume.md) | `db6e1d12f05a2693177abba3c785ba3e9ec9c52c` | 4870 |
| [interrupt-watchdog-event-evidence.json](interrupt-watchdog-event-evidence.json) | `8036a8ef717f9566835ea39c87821d14be45c1a0` | 4363 |
| [interrupt-watchdog-event.md](interrupt-watchdog-event.md) | `7d43ab0ddbcd43f4d7502da057a91888fbe4e5f3` | 4921 |
| [irq-persistence-cross-version.md](irq-persistence-cross-version.md) | `fb33f818d7a6875a5cf07cfd040aecc7218be7f7` | 5925 |
| [irq-persistence-evidence.json](irq-persistence-evidence.json) | `5bd39f96c51ffd3464f12995c69681587423d472` | 18581 |
| [irq-timing-cross-version.md](irq-timing-cross-version.md) | `44bee7e0278e4c4084cdfa816e171977ba887219` | 7533 |
| [irq-timing-evidence.json](irq-timing-evidence.json) | `f1f2a747ffff35aab24c36dbaea252294f9e0a40` | 10070 |
| [legacy-dirty-producer-evidence.json](legacy-dirty-producer-evidence.json) | `f39a04dc48ab3716516d3f7e9aa0195cbc1ab249` | 7370 |
| [legacy-dirty-producers.md](legacy-dirty-producers.md) | `bbfaa2e97f79ef1e70b5a535a24f821b6ae2d04a` | 3039 |
| [legacy-fault-report-durability-evidence.json](legacy-fault-report-durability-evidence.json) | `238114f160aa0d48d3921f865f17b54ea8895c7c` | 12919 |
| [legacy-fault-report-durability.md](legacy-fault-report-durability.md) | `8d37816136f8c8788837aa67c84542486dc477f3` | 4309 |
| [legacy-websocket-lifetime-evidence.json](legacy-websocket-lifetime-evidence.json) | `20d8f0ffaefc4b9b212a8cc6064dd5a9fccba542` | 12260 |
| [legacy-websocket-lifetime.md](legacy-websocket-lifetime.md) | `c0d8acba3a3ab9f13c41dd5b47c4f6fe833fc2db` | 5362 |
| [legacy-websocket-shutdown-evidence.json](legacy-websocket-shutdown-evidence.json) | `a58588a006199d4740c8c3f7af81a3f15508c946` | 6743 |
| [legacy-websocket-shutdown.md](legacy-websocket-shutdown.md) | `9c95949c7b6786a2bd876e6eddb1374c5d007c64` | 4714 |
| [local-action-address-provenance-evidence.json](local-action-address-provenance-evidence.json) | `820b39954e3097fff0bcc5a89225b6055b425975` | 3256 |
| [local-action-address-provenance.md](local-action-address-provenance.md) | `5a294c29927b5c5d36d5cb44cb21da10730c1ac7` | 3782 |
| [local-action-indicator-evidence.json](local-action-indicator-evidence.json) | `f3286442b7f0b85f56a2f6fe301e79748408f8ff` | 4808 |
| [local-action-indicator.md](local-action-indicator.md) | `513306716c02a42fbda86a25a5ad29ee3596211b` | 4391 |
| [local-action-record-ownership-evidence.json](local-action-record-ownership-evidence.json) | `85468e0854f0ec34c9ef84808920c4f0251a3941` | 3474 |
| [local-action-record-ownership.md](local-action-record-ownership.md) | `3a7421e06d80807197527cc782bf9557beaa2e5c` | 4351 |
| [lwip-mailbox-resource-evidence.json](lwip-mailbox-resource-evidence.json) | `872595547571023f2a8891b182b34ab9efe918f5` | 6358 |
| [lwip-mailbox-resource.md](lwip-mailbox-resource.md) | `b214f0bc5d553b62ca84807caa9bfe01dc2fd9d1` | 5009 |
| [manifest.json](manifest.json) | `d0927bd5ed78df922bf1bbc8a67e9d0d3d7ff713` | 4973 |
| [mode-change-recovery-evidence.json](mode-change-recovery-evidence.json) | `15ccf0f833f832b421a8537e60ba3ef4e31841ad` | 3808 |
| [mode-change-recovery.md](mode-change-recovery.md) | `1d52583a5afb8418db9e23a438be3800958c45c5` | 4128 |
| [mode-ota-cross-version.md](mode-ota-cross-version.md) | `c22b4d13fc9fa04fffbeaa67821de771aa6fa2fc` | 6673 |
| [mode-ota-evidence.json](mode-ota-evidence.json) | `36481949b8d801296f34af284091c4cb23d295ca` | 5622 |
| [mode-restore-rearm-evidence.json](mode-restore-rearm-evidence.json) | `6d250b24e9af185f00df182645e4a59237674bdb` | 7407 |
| [mode-restore-rearm.md](mode-restore-rearm.md) | `3f4e076d277a89dded0f6f228a285e26ed7d3d8a` | 5012 |
| [mqtt-event-projection-evidence.json](mqtt-event-projection-evidence.json) | `d69826540976fe0d585eeec896b55e40e59ec7b8` | 7201 |
| [mqtt-event-projection.md](mqtt-event-projection.md) | `a3b20d87d45e7d3b815a44034c566269fff77c24` | 3865 |
| [mqtt-finalization-evidence.json](mqtt-finalization-evidence.json) | `12f6a2d476a531d95adf96f1c796336fac0c514c` | 487 |
| [mqtt-finalization-lifecycle.md](mqtt-finalization-lifecycle.md) | `34f5a45801fa7c9c7d62a8466f25859574d46148` | 3539 |
| [mqtt-fragment-lifecycle-evidence.json](mqtt-fragment-lifecycle-evidence.json) | `b719828bc50286a23a89e43ea0f620a163094093` | 617 |
| [mqtt-fragment-lifecycle.md](mqtt-fragment-lifecycle.md) | `95bcdf7dbb8d56d9cd385c786bb9eb87b1cc6002` | 3716 |
| [mqtt-memory-lifecycle-evidence.json](mqtt-memory-lifecycle-evidence.json) | `d4284cc358b48b66c172664a034f961ff9e18b38` | 5537 |
| [mqtt-memory-lifecycle.md](mqtt-memory-lifecycle.md) | `2981b145997a792ecca45929df8630c068babe2e` | 5158 |
| [mqtt-publish-queue-consumer-evidence.json](mqtt-publish-queue-consumer-evidence.json) | `2b447b3e75dd537f6e81f85c171cea9dceb36f31` | 5377 |
| [mqtt-publish-queue-consumer.md](mqtt-publish-queue-consumer.md) | `1fe3a6cbbb58003b0b3b1e87a9a4047f7fd04692` | 7312 |
| [mqtt-reconnect-lifetime-evidence.json](mqtt-reconnect-lifetime-evidence.json) | `0c6f972b455ae33e82182b20727bbe15bd733948` | 4905 |
| [mqtt-reconnect-lifetime.md](mqtt-reconnect-lifetime.md) | `2220aeda2d1e09021fe491b9cbfcc18b6fd01ab4` | 4623 |
| [mqtt-tls-verification-evidence.json](mqtt-tls-verification-evidence.json) | `6f2fa1b69733940ab5e8c12fbff98f770eba03c8` | 4992 |
| [mqtt-tls-verification.md](mqtt-tls-verification.md) | `4333813fd94c6042fd9786a5a61030f4ceffba90` | 4051 |
| [mqtt-topic-namespace-evidence.json](mqtt-topic-namespace-evidence.json) | `5645f39ac6561929d972a9271c48bf5d0de7e7fd` | 6562 |
| [mqtt-topic-namespace.md](mqtt-topic-namespace.md) | `c92430151fdf9e6319480bc8e188bce7ef40cfb1` | 5762 |
| [mutex-timeout-event-group-evidence.json](mutex-timeout-event-group-evidence.json) | `14627c804305232de588a8856dc0af9c3f6dd21f` | 6364 |
| [mutex-timeout-event-group.md](mutex-timeout-event-group.md) | `968bae44212f3c9d06dc69f5978c09b5388a5064` | 5965 |
| [netconn-pbuf-resource-evidence.json](netconn-pbuf-resource-evidence.json) | `eb1d941b8a45ee5d83941cc121d7df8380b96888` | 3883 |
| [netconn-pbuf-resource.md](netconn-pbuf-resource.md) | `ebc4caae974afb8cbec2c0a77fc689f01cfd300c` | 5051 |
| [notification-producer-inventory-evidence.json](notification-producer-inventory-evidence.json) | `71af3a79a0d141333245a535582192dc911baad3` | 4265 |
| [notification-producer-inventory.md](notification-producer-inventory.md) | `56f92d8e84af5e244aba9f162240c0bc4ec88a59` | 4042 |
| [nvs-cross-version-migration-evidence.json](nvs-cross-version-migration-evidence.json) | `e7b18bd49969fcbc381a988907cf984c2f31fb00` | 14034 |
| [nvs-cross-version-migration.md](nvs-cross-version-migration.md) | `52c8318e9ea47e933f8915773b52f517c8b62aad` | 5037 |
| [nvs-migration-fault-model-evidence.json](nvs-migration-fault-model-evidence.json) | `91fd08c0a9a5af706741942954a4169840d51894` | 3252 |
| [nvs-migration-fault-model.md](nvs-migration-fault-model.md) | `69bc915d5290bb35380917e963eb727ff1efbf21` | 6074 |
| [nvs-pending-marker-producers-and-worker-sweep-evidence.json](nvs-pending-marker-producers-and-worker-sweep-evidence.json) | `a48ed66248a3f0d894bb3a45489afd226eae3c7e` | 15188 |
| [nvs-pending-marker-producers-and-worker-sweep.md](nvs-pending-marker-producers-and-worker-sweep.md) | `9c30bbff27a4749201b17afbc2c9ad641253ec70` | 6179 |
| [nvs-restore-error-evidence.json](nvs-restore-error-evidence.json) | `d5d3aa1986c9f05904d1bb5fa1f36a5295151f58` | 4042 |
| [nvs-restore-error.md](nvs-restore-error.md) | `7847d08912434e4e505bc47f72d936e45c88261f` | 4731 |
| [nvs-schema-deferred-write-evidence.json](nvs-schema-deferred-write-evidence.json) | `5ab661038a904d50f9bb56b786fa6fe4a2e03af5` | 9090 |
| [nvs-schema-deferred-write.md](nvs-schema-deferred-write.md) | `c864a6caf5c1a0e65d1688bd3c0b60c92b3fe82a` | 5039 |
| [nvs-worker-puback-guard-origin-evidence.json](nvs-worker-puback-guard-origin-evidence.json) | `bfdec8f639cd8092028fd3fc558ef9f5b8390080` | 5485 |
| [nvs-worker-puback-guard-origin.md](nvs-worker-puback-guard-origin.md) | `7d3880e62459d0ff70fa6962d7345d9f14cc28e2` | 5406 |
| [observations.md](observations.md) | `be65ba6702834fd4ef322eea37f3f4ed334be3e5` | 5812 |
| [open-issues.md](open-issues.md) | `930b8a34398fa278dad442b1351d976de7852d0a` | 1892 |
| [ota-ack-queue-trace-evidence.json](ota-ack-queue-trace-evidence.json) | `da3013559294292767b4cf7fc34197fc0efb27c6` | 5341 |
| [ota-ack-queue-trace.md](ota-ack-queue-trace.md) | `8ad8b0c78a27bbc5b804824b6bb574cbe6adc236` | 4189 |
| [ota-command-puback-compound-gate-evidence.json](ota-command-puback-compound-gate-evidence.json) | `2af056bba307e9f823a38e609964b4eedcfbf173` | 7877 |
| [ota-command-puback-compound-gate.md](ota-command-puback-compound-gate.md) | `5925528c2e35e9623486357acfc2632f2cf0620d` | 6879 |
| [ota-envelope-builder-evidence.json](ota-envelope-builder-evidence.json) | `9fe74587d24eda232032b624e03e4efdf80889ff` | 3638 |
| [ota-envelope-builder.md](ota-envelope-builder.md) | `803342ec58bb3677b5fc8079f464534ff9930357` | 4798 |
| [ota-event-schema-validation-evidence.json](ota-event-schema-validation-evidence.json) | `1fae4384fb34a0c86ef8732bde69331cf5950385` | 3466 |
| [ota-event-schema-validation.md](ota-event-schema-validation.md) | `400cae015b94b8fdbb9296f07f6c4142d6222716` | 4317 |
| [ota-generation-delta-evidence.json](ota-generation-delta-evidence.json) | `47d4e2ecdd61c07abe23d34af2cc616a8aae9d20` | 3065 |
| [ota-generation-delta.md](ota-generation-delta.md) | `13abdf8fa7632bdfd29b8c9922cdf8f9b08fd954` | 3949 |
| [ota-integrity-cross-version.md](ota-integrity-cross-version.md) | `369c6007e22553c4e06aa0257b049dfddde33db0` | 5991 |
| [ota-integrity-evidence.json](ota-integrity-evidence.json) | `bd2b07f0000334e095c7640bd8f8a136d4fcb353` | 7688 |
| [ota-journal-helper-xref-evidence.json](ota-journal-helper-xref-evidence.json) | `9db75a30058bc534af88a93bbc4cb659ebf63992` | 2035 |
| [ota-journal-helper-xrefs.md](ota-journal-helper-xrefs.md) | `db47e11dbf27b6fa6d84f5d63a70233e788a683f` | 5416 |
| [ota-journal-order-evidence.json](ota-journal-order-evidence.json) | `54cc70ec755bfb5f10053ad8310f4b431e889baa` | 817 |
| [ota-journal-puback-clear-validation-evidence.json](ota-journal-puback-clear-validation-evidence.json) | `0fbcb6d52ea6319e11317ec70c0c8630dcbb1678` | 7808 |
| [ota-journal-puback-clear-validation.md](ota-journal-puback-clear-validation.md) | `0a02afe7590c3c1b6ca98487f70620ac52176c54` | 7641 |
| [ota-journal-schema-integrity-evidence.json](ota-journal-schema-integrity-evidence.json) | `2a608cecdec8383232956fa52471b7150d995171` | 4020 |
| [ota-journal-schema-integrity.md](ota-journal-schema-integrity.md) | `53998a3b16a20e223ad13601dc04ecd73b068ffd` | 5945 |
| [ota-journal-write-order.md](ota-journal-write-order.md) | `5339263207e41190e257636744da6e13650d7a0e` | 3868 |
| [ota-mqtt-publish-evidence.json](ota-mqtt-publish-evidence.json) | `ee07a0929c6758bb74d877ee64598d0cae3e240c` | 2298 |
| [ota-mqtt-publish.md](ota-mqtt-publish.md) | `e58eec548d8f2e879bfa9fdfa33089e89812b3c2` | 2813 |
| [ota-nvs-2288-entry-budget-evidence.json](ota-nvs-2288-entry-budget-evidence.json) | `a2f4d0d770f52e8529a3951a17f80318ffd0e6b1` | 8794 |
| [ota-nvs-2288-entry-budget.md](ota-nvs-2288-entry-budget.md) | `b183156592df667b13dc4e98f7cef0c466717030` | 4336 |
| [ota-nvs-533-contract-evidence.json](ota-nvs-533-contract-evidence.json) | `6e59cf46cdc05fd52729c3fbe115a64142d98dc7` | 1890 |
| [ota-nvs-533-target-contract.md](ota-nvs-533-target-contract.md) | `7cc628e78093ef7cd613a0daa10608e94394a880` | 4733 |
| [ota-nvs-api-abi-binding-evidence.json](ota-nvs-api-abi-binding-evidence.json) | `1a5c1f5e38d6c6bca56b485f4b26627d8e936c2a` | 4353 |
| [ota-nvs-api-abi-binding.md](ota-nvs-api-abi-binding.md) | `c5bbad12f177e94448c99877f83dd437f9feb5aa` | 6207 |
| [ota-nvs-blob-transaction-evidence.json](ota-nvs-blob-transaction-evidence.json) | `5ecccf4149410228139906ba97f5fe4fab30e519` | 4069 |
| [ota-nvs-blob-transaction.md](ota-nvs-blob-transaction.md) | `263ec952c45660dcbbbe1ff5c2856fe6f4b3ec30` | 7927 |
| [ota-nvs-page-manager-recovery-evidence.json](ota-nvs-page-manager-recovery-evidence.json) | `bfdaf09504917a553b585bc39065947c7240ceaf` | 2068 |
| [ota-nvs-page-manager-recovery.md](ota-nvs-page-manager-recovery.md) | `f416fb008533e3169a8fc9aaad2f1cb4a53f3cee` | 3721 |
| [ota-recovery-validation-evidence.json](ota-recovery-validation-evidence.json) | `6a3eddb695b85965ff88a0613b3baf35119bbbdf` | 5857 |
| [ota-recovery-validation.md](ota-recovery-validation.md) | `d5094966300fedd8298f5c098bcd17baa971c39e` | 5959 |
| [ota-sequence-event-trace-evidence.json](ota-sequence-event-trace-evidence.json) | `e96c573bb8d479a59a00eae95c22bcdd87db7d5e` | 2671 |
| [ota-sequence-event-trace.md](ota-sequence-event-trace.md) | `5bdfdd35856409f43ee3799763102123ab6df962` | 5080 |
| [ota-sequence-reservation-evidence.json](ota-sequence-reservation-evidence.json) | `71e1654e7dbb37c781c0db93ac2462e1a6311cf5` | 3839 |
| [ota-sequence-reservation.md](ota-sequence-reservation.md) | `9d37eb187fab31f563347cd53d1054e87ec01785` | 5471 |
| [ota-task-result-schema-evidence.json](ota-task-result-schema-evidence.json) | `230d7af94fc1bfd1e9cb7289332ecb8e4a114c52` | 4981 |
| [ota-task-result-schema.md](ota-task-result-schema.md) | `f7657643a96e632b25f73d1d240d77ce1bbe8bce` | 4394 |
| [ota-worker-puback-id-correlation-evidence.json](ota-worker-puback-id-correlation-evidence.json) | `ec0978902f9f4f28fd7342cec6dc8503953e36c0` | 4287 |
| [ota-worker-puback-id-correlation.md](ota-worker-puback-id-correlation.md) | `fd025105569048447b354e9447933d6bfd8505ae` | 4929 |
| [panda-breath-v1-0-5-image-and-usb-flash-boundary-evidence.json](panda-breath-v1-0-5-image-and-usb-flash-boundary-evidence.json) | `e255cf866b2272790f28529201f3c389b8c28e0a` | 3517 |
| [panda-breath-v1-0-5-image-and-usb-flash-boundary.md](panda-breath-v1-0-5-image-and-usb-flash-boundary.md) | `c6f577b557e2d227e736e00d10e853dc6db79a56` | 6721 |
| [panda-breath-v1x-usb-slot-map-crosscheck-evidence.json](panda-breath-v1x-usb-slot-map-crosscheck-evidence.json) | `6f61da9b4dfc5d95f1c11f9c989ccadc89cb5537` | 2328 |
| [panda-breath-v1x-usb-slot-map-crosscheck.md](panda-breath-v1x-usb-slot-map-crosscheck.md) | `1bbfa31373c4d18198341f2b13e5e2db88a60dc9` | 4172 |
| [previous-result-puback-admission-guard-evidence.json](previous-result-puback-admission-guard-evidence.json) | `369854496c9298ff94e105ae540c7a53a6404e77` | 3053 |
| [previous-result-puback-admission-guard.md](previous-result-puback-admission-guard.md) | `aaa11a02ad6483783d210335b663cbc1aaddfa89` | 4095 |
| [primary-fingerprints-evidence.json](primary-fingerprints-evidence.json) | `5e735a57bfd5de8c9812854439488c6a19be7845` | 17085 |
| [primary-fingerprints.md](primary-fingerprints.md) | `deb6e117d1649b1fc2aa11b68bbc617e1e0b7a77` | 4562 |
| [primary-resource-ledger-evidence.json](primary-resource-ledger-evidence.json) | `149b572fd39b1da099a4b93721175a2ada2a5447` | 3731 |
| [primary-resource-ledger.md](primary-resource-ledger.md) | `9d7febc22d90cb9f254d6589494dfe35b6880c91` | 7709 |
| [printer-telemetry-cross-version.md](printer-telemetry-cross-version.md) | `b396f306b45991162d852bee41551d1d01f33e77` | 5280 |
| [printer-telemetry-evidence.json](printer-telemetry-evidence.json) | `4427d440a6f83c98fa08ea5ecf14b48607b6b5e2` | 7592 |
| [protocol-observations.md](protocol-observations.md) | `9bfd5a28adeaf5cbfd31362decfafb010cdc4689` | 2755 |
| [puback-guard-rearm-lifecycle-evidence.json](puback-guard-rearm-lifecycle-evidence.json) | `0829be331aab5796bcd10940831b0911b5e6257d` | 3658 |
| [puback-guard-rearm-lifecycle.md](puback-guard-rearm-lifecycle.md) | `a287f17d6371b78ebba14880af1080998405ea33` | 4668 |
| [puback-guard-sequence-reservation-link-evidence.json](puback-guard-sequence-reservation-link-evidence.json) | `7ba1577fdb7fd732b657110d9e2b3d96f1c14e77` | 3712 |
| [puback-guard-sequence-reservation-link.md](puback-guard-sequence-reservation-link.md) | `30bcdfc783dd4bfa1d8bc5c309f1f2a0dee9bc4f` | 5025 |
| [puback-setter-ota-guard-timer-evidence.json](puback-setter-ota-guard-timer-evidence.json) | `fc2d7bf2905861677faccaacc98d1b0599c63245` | 7197 |
| [puback-setter-ota-guard-timer.md](puback-setter-ota-guard-timer.md) | `f3d042427e24d4254fa2b61d0f135d89f9382205` | 6453 |
| [queue-mutex-resource-evidence.json](queue-mutex-resource-evidence.json) | `7ee4a65850e72de54563eb3303ce373293886ca9` | 6214 |
| [queue-mutex-resource.md](queue-mutex-resource.md) | `06afd9629a442e8bd4d058df5a18ff890c8350da` | 5199 |
| [related-products.json](related-products.json) | `afe9a160240a96a4f931f357faa3a818e5c3e662` | 18587 |
| [related-products.md](related-products.md) | `8720f17b5bf827d35ef4523c8e6ecf0f9c1da010` | 4738 |
| [reset-recovery-evidence.json](reset-recovery-evidence.json) | `16c9da44324033a5ff3c089150fc89ce1a97bb88` | 5729 |
| [reset-recovery.md](reset-recovery.md) | `bf7a9b670904fc43637cc1d58bd2819eade921f1` | 4867 |
| [restart-output-admission-evidence.json](restart-output-admission-evidence.json) | `9293efd84f152e060dbfc6e78d699e175ef0e4ac` | 3128 |
| [restart-output-admission.md](restart-output-admission.md) | `863e320eb9fc47a651971d539a0a34700d457cec` | 4050 |
| [rtc-watchdog-lifecycle-evidence.json](rtc-watchdog-lifecycle-evidence.json) | `2920487d836d82fb9729489079a45fa43de919f0` | 4135 |
| [rtc-watchdog-lifecycle.md](rtc-watchdog-lifecycle.md) | `feb970e0e88676fb5ba5b5ef9aa6ad99bae1f7d1` | 4770 |
| [scheduler-selection-evidence.json](scheduler-selection-evidence.json) | `00f3505f7f3e08b1407cca4f3a01263deb8eb389` | 4131 |
| [scheduler-selection.md](scheduler-selection.md) | `713874bbd2468738c3ef1979fcd03e65f779014c` | 4731 |
| [sensor-publication-coherency-evidence.json](sensor-publication-coherency-evidence.json) | `c7d0fdbab691b1ab1cff1e87a9492762ac682f4c` | 5617 |
| [sensor-publication-coherency.md](sensor-publication-coherency.md) | `3fa4b19057c7ee01e8a9d78af512b93ed13d064a` | 4736 |
| [sensor-status-freshness-evidence.json](sensor-status-freshness-evidence.json) | `a5f6727ea0ad6e459ceddddeb615c8cfb59295f4` | 5918 |
| [sensor-status-freshness.md](sensor-status-freshness.md) | `23329cfcdd076f0a13923b2d10e01c1d0e5fc913` | 4800 |
| [source-field-freshness-evidence.json](source-field-freshness-evidence.json) | `3c3dad859c5f7d4d46ffa10d14859e93540ab641` | 4015 |
| [source-field-freshness.md](source-field-freshness.md) | `7e2bfaf13936e8c4c6d42ec15c2d4ff16ad2dca6` | 4446 |
| [sram-cache-boundary-evidence.json](sram-cache-boundary-evidence.json) | `623fd438a5f865738f79093c3d9da3d503102961` | 15130 |
| [sram-cache-boundary.md](sram-cache-boundary.md) | `bea88002436d788db3e892fac57c6eb2a45ce6eb` | 5616 |
| [stage-07-thermal-timing.md](stage-07-thermal-timing.md) | `3cf200b996d8ab100649dd1291606389dd942314` | 4903 |
| [stage-08-architecture.md](stage-08-architecture.md) | `ec022f1d9ee43dc668c6a57ee6e121197c7e0841` | 5992 |
| [stage-08-evidence.json](stage-08-evidence.json) | `ebdd2963d62b024e6e6c2ef7e1ec0c8bf88bf9fe` | 13807 |
| [stage-09-control-flow.json](stage-09-control-flow.json) | `8deb2a9878877580a7395a16df5cd1017d5c8287` | 21695 |
| [stage-09-control-flow.md](stage-09-control-flow.md) | `6e1f768d4a82d76037cd5420f4be0e9a16d637e2` | 3680 |
| [stage-09-delay-refinement.md](stage-09-delay-refinement.md) | `e585794e42fced1c11eac499d7f7c18670079674` | 1641 |
| [stage-11-button-callees.json](stage-11-button-callees.json) | `85826348929e3aca58ad507a42e9daeaecc86ddf` | 1231 |
| [stage-11-resolved-cfg.json](stage-11-resolved-cfg.json) | `32c2abd922874a2ab36bfc21170c00873d39910e` | 96770 |
| [stage-11-resolved-cfg.md](stage-11-resolved-cfg.md) | `e6e16183197ed0c87fc9339cab4cb99caa0cddbc` | 6019 |
| [stage-11-rom-resources.json](stage-11-rom-resources.json) | `a351c500abfe266d1eba137490291d1b569c6973` | 8379 |
| [startup-heap-reclaim-evidence.json](startup-heap-reclaim-evidence.json) | `d7ca08dccea072c2ef1fece1157953ec9e1146b5` | 4871 |
| [startup-heap-reclaim.md](startup-heap-reclaim.md) | `9ccc269d0e3b79669881a81e678af38d1c08588d` | 5233 |
| [startup-request-initialization-evidence.json](startup-request-initialization-evidence.json) | `3883619ff7f9d28ac90bff9b785f3700e6a40c88` | 6994 |
| [startup-request-initialization.md](startup-request-initialization.md) | `c36aaee269bdb6f2037bc42ef38372de67f5d1a2` | 4195 |
| [startup-watchdog-evidence.json](startup-watchdog-evidence.json) | `cc05a58082abc7694d9628a9ad96ad6404a36b9a` | 7754 |
| [startup-watchdog.md](startup-watchdog.md) | `1878aaa2ac9dc76c31e98191826d9eb147af088d` | 4830 |
| [static-sram-budget-cross-version-evidence.json](static-sram-budget-cross-version-evidence.json) | `c9aa8376ccdc758786b640ffff2a147513ea7fa3` | 6511 |
| [static-sram-budget-cross-version.md](static-sram-budget-cross-version.md) | `13e06bd3de8056e3685eca357ff3a0d968a158b2` | 4186 |
| [systimer-tick-evidence.json](systimer-tick-evidence.json) | `cf7697c75cd7489e77f09546a3e92f1063846de5` | 5860 |
| [systimer-tick.md](systimer-tick.md) | `90da78878ff1e35b42b177e69487fcb554dcb713` | 4791 |
| [task-context-tls-boundary.md](task-context-tls-boundary.md) | `1811cb563c77b0e30984fbcfafbf3f1c602c90b1` | 3652 |
| [task-cpp23-destructor-provider.md](task-cpp23-destructor-provider.md) | `9424612ab9824ff6643292fa8b72855f6d930b36` | 6409 |
| [task-cpp23-tls-object-experiment.md](task-cpp23-tls-object-experiment.md) | `5e688ede418a977535c9ad6a28cb38057441d73c` | 4212 |
| [task-creation-rollback-ownership.md](task-creation-rollback-ownership.md) | `b5ee86539f4e247c9b42dcd5b799466047a1198d` | 5268 |
| [task-delay-timeout-evidence.json](task-delay-timeout-evidence.json) | `c75037f0c0312563296d4f8d4f7a5cfe2494b172` | 7009 |
| [task-delay-timeout.md](task-delay-timeout.md) | `4e4dac415935b983206dfa73ba9ae80006de31ee` | 4659 |
| [task-initialization-admission.md](task-initialization-admission.md) | `ceb0b4a5c83027c929dcc01a3ecc18d4c51917e0` | 4126 |
| [task-notification-resource-evidence.json](task-notification-resource-evidence.json) | `c5ceee0f3724cc76ad87e9725b0f14c9629a875f` | 3884 |
| [task-notification-resource.md](task-notification-resource.md) | `7665c0f57ba0531c7b21a7f9337aec979d164675` | 4479 |
| [task-resource-inventory-evidence.json](task-resource-inventory-evidence.json) | `6b52c1d6ffbfddbafc2a6fdeb35ef3246be98704` | 11082 |
| [task-resource-inventory.md](task-resource-inventory.md) | `aeb0b6c106675f2bbe6cb0fd060676ab06d9ed44` | 4108 |
| [task-stack-target-contract-evidence.json](task-stack-target-contract-evidence.json) | `ea0c85136991a53485abafa53e5ce69fb1a8906c` | 1442 |
| [task-stack-target-contract.md](task-stack-target-contract.md) | `e7e4d1ab3b51198ec4879f4cdc3dd40812ad8d71` | 4070 |
| [task-termination-reclaim-evidence.json](task-termination-reclaim-evidence.json) | `f37dd490d4f5c58c7189c927d68aec94241a279a` | 3614 |
| [task-termination-reclaim.md](task-termination-reclaim.md) | `72ea3d05b059f5be4a3962e1395a25ca56367ac2` | 4197 |
| [task-tls-archive-attribution.md](task-tls-archive-attribution.md) | `e2025cf546970a6f01c5046e03a766dd614f0874` | 2837 |
| [task-tls-cleanup-lifetime.md](task-tls-cleanup-lifetime.md) | `6f1eb2e65d32a58bc150a882d5f181e2dbcfbc31` | 4963 |
| [task-tls-first-use-evidence.json](task-tls-first-use-evidence.json) | `08a3ee7a31c2b592290ea99336b594c6f72afadf` | 7766 |
| [task-tls-first-use-publication.md](task-tls-first-use-publication.md) | `5de61fa9b316669c66cb9ae7c3ee885944c457b6` | 5191 |
| [task-tls-placement-compatibility.md](task-tls-placement-compatibility.md) | `b845aed5ece1a10140d6b0ca46929989bf5912b1` | 5137 |
| [task-tls-placement-evidence.json](task-tls-placement-evidence.json) | `f62554bd93f049fb10c12c99ad865e80a54c2704` | 2224 |
| [task-tls-residual-dependencies-evidence.json](task-tls-residual-dependencies-evidence.json) | `06746685c02f37f333f8f3313709e77927517a22` | 3433 |
| [task-tls-residual-dependencies.md](task-tls-residual-dependencies.md) | `d150bfaacafee90b8c8d122765cc94d9cb1c59a0` | 6155 |
| [task-tls-return-flow-evidence.json](task-tls-return-flow-evidence.json) | `1c010cbc76f530ce3198c510830674e6d512b5a6` | 2090 |
| [task-tls-return-flow.md](task-tls-return-flow.md) | `5ca3dc45ae978423a0eea90d2e87c5ca5bf05b12` | 3940 |
| [tcp-pbuf-allocation-evidence.json](tcp-pbuf-allocation-evidence.json) | `03c739521d964a0a499854fbbbc4a9d38d8abf04` | 6782 |
| [tcp-pbuf-allocation.md](tcp-pbuf-allocation.md) | `ed7af78918fd6af22ec63824a7a377b38e28b483` | 4873 |
| [thermal-control-cross-version.md](thermal-control-cross-version.md) | `c36339586f6ff51eb6c889a54f91e4c61381e374` | 8341 |
| [thermal-control-evidence.json](thermal-control-evidence.json) | `5c88a1ced2e6bbd84d50ba8db56ec957a5b62e3a` | 8574 |
| [thermal-fault-routing-evidence.json](thermal-fault-routing-evidence.json) | `fe7de3b5651a865e5ff0fc5e02f1dcf076a5ee6a` | 4607 |
| [thermal-fault-routing.md](thermal-fault-routing.md) | `adcfd935556bce3f10a9dc4668c4d0e615e8e3ff` | 4801 |
| [thermal-state-persistence-evidence.json](thermal-state-persistence-evidence.json) | `6df2dcaf37d9f32bdd2ca0fbe37f3b1db7ce7e6d` | 4767 |
| [thermal-state-persistence.md](thermal-state-persistence.md) | `6e26fb660171f85c4fa3500d622f97b9f81cdc5f` | 3884 |
| [tls-record-allocation-evidence.json](tls-record-allocation-evidence.json) | `3280c52a5611e722e0c782192e50cd67f824f1a6` | 8650 |
| [tls-record-allocation.md](tls-record-allocation.md) | `f28d9e8c04b9278f40ebd302b092cefb0e057ff7` | 5482 |
| [update-admission-lifetime-evidence.json](update-admission-lifetime-evidence.json) | `bc1e31dcaf21168e14b2de4d29040a6c57a9d127` | 4289 |
| [update-admission-lifetime.md](update-admission-lifetime.md) | `5ced6f52206418151bcd0d36cc0e799da8c29b0d` | 4457 |
| [wifi-outbox-resource-evidence.json](wifi-outbox-resource-evidence.json) | `55fc077b714791f98d1203e67e575b8e38d5b6a8` | 27853 |
| [wifi-outbox-resource.md](wifi-outbox-resource.md) | `be4bdcf5d33e2c8e58291205cd6572304e7975b5` | 5525 |

### agent01 — 94 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [agent01/CONSOLIDATED-RESEARCH.md](agent01/CONSOLIDATED-RESEARCH.md) | `1b8a72fea3a12e5f84c1b5754f20873147c664c8` | 82448 |
| [agent01/HANDOFF.md](agent01/HANDOFF.md) | `722423baa4876ea3ca22d6a52b4f39ba0cfac038` | 12060 |
| [agent01/README.md](agent01/README.md) | `5a0d14e66ad0eebc9c1152a9fcdde510544b82fc` | 2618 |
| [agent01/blocker-triage-01-evidence.json](agent01/blocker-triage-01-evidence.json) | `577ace00a13f02b0da43d859dbac1f1d28ae2c1c` | 3389 |
| [agent01/blocker-triage-01.md](agent01/blocker-triage-01.md) | `9339c62ac5e1e7feef12224c01e179d0cd2c3844` | 2967 |
| [agent01/ci-04.json](agent01/ci-04.json) | `34849dac0d076e2289b6e5dd8f8b0cb97526395d` | 2104 |
| [agent01/klipper-01-ci.json](agent01/klipper-01-ci.json) | `14baf677ba223d98e9f221d362ef3c1d69f90bbb` | 491 |
| [agent01/klipper-01-evidence.json](agent01/klipper-01-evidence.json) | `069962f079c447dd1f44578eb7728195b39f4559` | 5777 |
| [agent01/klipper-01-tests.json](agent01/klipper-01-tests.json) | `0f1ad8e04150c8106d12c0f55c619db34692ab40` | 3512 |
| [agent01/klipper-01.md](agent01/klipper-01.md) | `7d15aac5fb1d5c8d1654e2ea997c7a0e6c4d4299` | 3396 |
| [agent01/klipper-02-ci.json](agent01/klipper-02-ci.json) | `6c955314d7c86d56991d5509a40924b697ae14c8` | 326 |
| [agent01/klipper-02-evidence.json](agent01/klipper-02-evidence.json) | `8d6f917762712fe917e5149b6bf2dc2ef30b4b31` | 6928 |
| [agent01/klipper-02-tests.json](agent01/klipper-02-tests.json) | `9497cb8b5fa4300653aee89d9496b1b9fe7cbc06` | 5694 |
| [agent01/klipper-02.md](agent01/klipper-02.md) | `84a21cab4a0a61b75c413560b7647c88efbd3cf8` | 5495 |
| [agent01/klipper-03-ci.json](agent01/klipper-03-ci.json) | `792bf2397da997d60c1bcfec8672a45342f02277` | 310 |
| [agent01/klipper-03-evidence.json](agent01/klipper-03-evidence.json) | `c4d8839c33388cf9c9a6b3b148fe9133d7170a44` | 6033 |
| [agent01/klipper-03-tests.json](agent01/klipper-03-tests.json) | `195dbc3d14ba18bd05f1829dc2333ed92fbc4989` | 2159 |
| [agent01/klipper-03.md](agent01/klipper-03.md) | `a8e9ff4ad63b105b6b8673327db45f9d9dfaea68` | 5128 |
| [agent01/klipper-04-ci.json](agent01/klipper-04-ci.json) | `0ce9caa664d7ad77f38a1a48910d23ca9e272abc` | 318 |
| [agent01/klipper-04-evidence.json](agent01/klipper-04-evidence.json) | `981effa1f6b29c87b1c5dc72acda0acb7d09577e` | 11181 |
| [agent01/klipper-04-tests.json](agent01/klipper-04-tests.json) | `1cf63f37e9422795cff61fb44e68f1377da11d4b` | 2317 |
| [agent01/klipper-04.md](agent01/klipper-04.md) | `d8e27eecb69789f9ffd7dab1326f24d94072a45d` | 3098 |
| [agent01/moonraker-contract-01-evidence.json](agent01/moonraker-contract-01-evidence.json) | `8de298cde197f3bae60059698ec567583f367584` | 4882 |
| [agent01/moonraker-contract-01.md](agent01/moonraker-contract-01.md) | `72fe68e4a0adba37d252c574b0b3058cd86b8bf2` | 4151 |
| [agent01/provider-metadata-01-evidence.json](agent01/provider-metadata-01-evidence.json) | `96a8d1ed59464df7ef0499660e5042314999dd14` | 3274 |
| [agent01/provider-metadata-01.md](agent01/provider-metadata-01.md) | `4be9360f87996cc0c77c8644b59eb61a1e74d1ea` | 2738 |
| [agent01/prusa-01-ci.json](agent01/prusa-01-ci.json) | `5fd76306a46a3293aee36c5adb9ec03b410fa173` | 282 |
| [agent01/prusa-01-evidence.json](agent01/prusa-01-evidence.json) | `f7272a831e29ebd65e30c64fbe15b3756de26801` | 12759 |
| [agent01/prusa-01-tests.json](agent01/prusa-01-tests.json) | `d3245596501350764a047d2875cb4deb734f1165` | 2065 |
| [agent01/prusa-01.md](agent01/prusa-01.md) | `ed0d30d002d09a6eb7e94d49d09f9d83794d3805` | 4635 |
| [agent01/prusa-03-ci.json](agent01/prusa-03-ci.json) | `6f22c6faf53c67099b0bb55fa185b851d5c9226e` | 274 |
| [agent01/prusa-03-evidence.json](agent01/prusa-03-evidence.json) | `0ccd507a904a4e3c757d7ddd5976680d6868fa95` | 5215 |
| [agent01/prusa-03-tests.json](agent01/prusa-03-tests.json) | `195aa17e0d7e121db029f162750d4a10ca314b0c` | 1370 |
| [agent01/prusa-03.md](agent01/prusa-03.md) | `d8ecddc9d400c4f533d2b4ae36112dc746810630` | 4015 |
| [agent01/prusa-04-ci.json](agent01/prusa-04-ci.json) | `1babcceda73b30a55d7f937b93360fca2687eb89` | 274 |
| [agent01/prusa-04-evidence.json](agent01/prusa-04-evidence.json) | `37e4e1868e282592704209403c29adccf73dcd8c` | 7895 |
| [agent01/prusa-04-tests.json](agent01/prusa-04-tests.json) | `643f144c7268c5ff75f1fd17dfb9383cc603d9d0` | 1754 |
| [agent01/prusa-04.md](agent01/prusa-04.md) | `23556b9ede5e5e69ebbd481c7c4eb32c4860cc29` | 2709 |
| [agent01/prusa-05-ci.json](agent01/prusa-05-ci.json) | `a0fd193d3555cbb4ecd5b22b0a1849eb8e486b45` | 274 |
| [agent01/prusa-05-evidence.json](agent01/prusa-05-evidence.json) | `38c5eed930edbabf23a2575c6cf36ae76aec15ac` | 2448 |
| [agent01/prusa-05-tests.json](agent01/prusa-05-tests.json) | `e740ba7c992addab91a3b434b9617f9d1f848a3c` | 1772 |
| [agent01/prusa-05.md](agent01/prusa-05.md) | `b69e42a473d7f4ee791c43583b8b77067d4f2f2b` | 1966 |
| [agent01/prusa-06-ci.json](agent01/prusa-06-ci.json) | `41c954ca7e34f088309c44d884f8a85142266f09` | 274 |
| [agent01/prusa-06-evidence.json](agent01/prusa-06-evidence.json) | `aa415fe9f68b70be53d1bfb608bd83a8696fa5ce` | 4613 |
| [agent01/prusa-06-tests.json](agent01/prusa-06-tests.json) | `4de22007dab61b9faa922e59837ebf221d5bd636` | 1464 |
| [agent01/prusa-06.md](agent01/prusa-06.md) | `bd36589098f780e2bebf50c7a27c4dded72d3281` | 4051 |
| [agent01/prusa-07-evidence.json](agent01/prusa-07-evidence.json) | `caf24d0b8f5353a9af6306e7df103ae75ddedd70` | 5701 |
| [agent01/prusa-07.md](agent01/prusa-07.md) | `572ea2eed562bbfd07fbbf435e942a9636c4bcb8` | 3632 |
| [agent01/prusa-08-evidence.json](agent01/prusa-08-evidence.json) | `9db6222ff969ebbfccc109329e3a962a36c8d7c1` | 19560 |
| [agent01/prusa-08.md](agent01/prusa-08.md) | `8cb3d2fdb76f63b3e65fedef3841d1da2fa8d2e1` | 2360 |
| [agent01/prusa-09-evidence.json](agent01/prusa-09-evidence.json) | `45ab924152cfa74cc76e0804c53568322ab7a0af` | 5002 |
| [agent01/prusa-09.md](agent01/prusa-09.md) | `d5e046de0fc93ff4c3fe953e90bd655aa78d7af0` | 4315 |
| [agent01/prusa-10-evidence.json](agent01/prusa-10-evidence.json) | `c34137cbfe605978ca6a80745201a514a874ec15` | 6162 |
| [agent01/prusa-10.md](agent01/prusa-10.md) | `e68ff5ba0b5b42438510caa63d4ad2ead2e79d81` | 4713 |
| [agent01/snapmaker-01-ci.json](agent01/snapmaker-01-ci.json) | `27ea875a1139ad3866f6779bd0da62567f7053aa` | 322 |
| [agent01/snapmaker-01-evidence.json](agent01/snapmaker-01-evidence.json) | `a3fbd7292dcec68ef15d7230947dabedbd149320` | 14501 |
| [agent01/snapmaker-01-tests.json](agent01/snapmaker-01-tests.json) | `2a014181015e488501e6a8cd9d62d368cf65d3e4` | 2878 |
| [agent01/snapmaker-01.md](agent01/snapmaker-01.md) | `e27149e46bb64fce50ec95d24d14543b4058f5e4` | 7578 |
| [agent01/snapmaker-02-ci.json](agent01/snapmaker-02-ci.json) | `67dde3a6334672e14dde9572c1fbe7f4c3a653c1` | 313 |
| [agent01/snapmaker-02-evidence.json](agent01/snapmaker-02-evidence.json) | `dd3f383afd852fd5947e5627ac1464f04fd0bac7` | 7541 |
| [agent01/snapmaker-02-tests.json](agent01/snapmaker-02-tests.json) | `81e33a0cd309a37b51fcb9df643d78ec486b88d9` | 2934 |
| [agent01/snapmaker-02.md](agent01/snapmaker-02.md) | `a137cfd86e2b398b774ac401b97a3ecbd741fc36` | 6647 |
| [agent01/snapmaker-03-ci.json](agent01/snapmaker-03-ci.json) | `a9ed115d6874dbeff334b5c03fa3e83555edb0bf` | 313 |
| [agent01/snapmaker-03-evidence.json](agent01/snapmaker-03-evidence.json) | `ec5795bc198925ef6c878c45cc8aa68a3c9bb0ae` | 45836 |
| [agent01/snapmaker-03-tests.json](agent01/snapmaker-03-tests.json) | `e16d529f7756aca733e04b804d2a4e801890f248` | 3037 |
| [agent01/snapmaker-03.md](agent01/snapmaker-03.md) | `1023f8f0a72736a627fc109b90faa5d6302c3ed3` | 6008 |
| [agent01/snapmaker-04-ci.json](agent01/snapmaker-04-ci.json) | `8c58706bcb8e72307e1ab5a2306798b30e7de830` | 313 |
| [agent01/snapmaker-04-evidence.json](agent01/snapmaker-04-evidence.json) | `a0acde10dc504227163809272569f6cfa784cc1e` | 6411 |
| [agent01/snapmaker-04-tests.json](agent01/snapmaker-04-tests.json) | `9ef2da8f17b08adc0ac2d2ab802168d3f9bcb3b8` | 2617 |
| [agent01/snapmaker-04.md](agent01/snapmaker-04.md) | `a94c8f3607c12ca14de56f86dea3676f9c43aee0` | 5445 |
| [agent01/snapmaker-05-ci.json](agent01/snapmaker-05-ci.json) | `e9fd24ace099ff8476c3fbe3c2eea5a6e112fd96` | 313 |
| [agent01/snapmaker-05-evidence.json](agent01/snapmaker-05-evidence.json) | `0f7e8c2b709d0ee88336148540fc1d485f0ca85f` | 5775 |
| [agent01/snapmaker-05-tests.json](agent01/snapmaker-05-tests.json) | `a2ab41c8ccd479525169dd9bdd4852add0fb60cd` | 2921 |
| [agent01/snapmaker-05.md](agent01/snapmaker-05.md) | `1872e22f321bce2069b0b7c9b4290e3eff6d3ef6` | 5274 |
| [agent01/snapmaker-06-ci.json](agent01/snapmaker-06-ci.json) | `f385d57be6ec62c7afe8069698a81fdfa8ab5079` | 313 |
| [agent01/snapmaker-06-evidence.json](agent01/snapmaker-06-evidence.json) | `12fdf0a3ff1c60f65762b87107e40bf9f6500a4e` | 22210 |
| [agent01/snapmaker-06-tests.json](agent01/snapmaker-06-tests.json) | `1cb66f879b11c72b87a0dfc94e49d38c5bb87df0` | 1833 |
| [agent01/snapmaker-06.md](agent01/snapmaker-06.md) | `3fb7efd5b9193ac0cf0ca776c31655bb71f19dc2` | 3260 |
| [agent01/snapmaker-07-ci.json](agent01/snapmaker-07-ci.json) | `c50e053e60215556780119461299d02f6120cc61` | 280 |
| [agent01/snapmaker-07-evidence.json](agent01/snapmaker-07-evidence.json) | `e153da0c4e8255554fb425844f4f1d88b6dff9d7` | 5276 |
| [agent01/snapmaker-07-tests.json](agent01/snapmaker-07-tests.json) | `3c647a2aee0402283f8a30e1d762398619796991` | 2303 |
| [agent01/snapmaker-07.md](agent01/snapmaker-07.md) | `47e28eada88f86cf656c44036a612f8af2c2b4b8` | 3604 |
| [agent01/snapmaker-08-ci.json](agent01/snapmaker-08-ci.json) | `1c9df70428e69c243d72de9c5fb5d9bd31e3bdbc` | 282 |
| [agent01/snapmaker-08-evidence.json](agent01/snapmaker-08-evidence.json) | `5054b724fe7997495a1116459f5ec37a6085968a` | 6475 |
| [agent01/snapmaker-08-tests.json](agent01/snapmaker-08-tests.json) | `c9030bab040cc945499ca42c336973921c0b0ab8` | 2250 |
| [agent01/snapmaker-08.md](agent01/snapmaker-08.md) | `47cc139a289e3bfb96a88e177e2961d37e877f90` | 3758 |
| [agent01/snapmaker-09-ci.json](agent01/snapmaker-09-ci.json) | `e312967455ff0ef88155f63736d122098ee75c74` | 282 |
| [agent01/snapmaker-09-evidence.json](agent01/snapmaker-09-evidence.json) | `2cf9ce401fb3da94cd44453d19f166099c29b9cf` | 7444 |
| [agent01/snapmaker-09-tests.json](agent01/snapmaker-09-tests.json) | `2671d67b1c22a0dcaa8a20887cd59d4424706ab0` | 2214 |
| [agent01/snapmaker-09.md](agent01/snapmaker-09.md) | `9502c8879a768c50b68e0b2193484b3b792d3e07` | 4044 |
| [agent01/telemetry_projection.cpp](agent01/telemetry_projection.cpp) | `e8b24c0f3ada720c68b2191140798807890d624a` | 5742 |
| [agent01/test_projection.py](agent01/test_projection.py) | `adb7449ac2b7e088c3bb055c4a67981b7f4f630a` | 3139 |
| [agent01/traceability-01-evidence.json](agent01/traceability-01-evidence.json) | `34988fe54338c590281e2457b25c2dda05f9cfa4` | 12225 |
| [agent01/traceability-01.md](agent01/traceability-01.md) | `961d444fd11ef09c36c08d3116b2c95d2374ba8f` | 5487 |

### agent02 — 62 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [agent02/CONSOLIDATED-RESEARCH.md](agent02/CONSOLIDATED-RESEARCH.md) | `8dcadac2a434e9a3cd51cb2cf7a98ed651a14807` | 119896 |
| [agent02/HANDOFF.md](agent02/HANDOFF.md) | `ae59728af30bf03fb2b7d7867ec6f87af272e8fb` | 28086 |
| [agent02/acceptance-index-01.json](agent02/acceptance-index-01.json) | `1ada49ed7b4bc8e32bdd702cfccc2634f566ef40` | 29348 |
| [agent02/acceptance-matrix-01.md](agent02/acceptance-matrix-01.md) | `3684083f1c89a7d4f0542427e015e1a4f745b5b9` | 11849 |
| [agent02/components-r024-evidence.json](agent02/components-r024-evidence.json) | `f4d49016fca444e0eff5709744e2c9b0ae6fb160` | 1875 |
| [agent02/components-r024.md](agent02/components-r024.md) | `fbc7bc0b0281504f6b506e89ed80bb74d94d5abf` | 5736 |
| [agent02/components-r026-evidence.json](agent02/components-r026-evidence.json) | `724fb140066de7356497af568b81388c88ce3a61` | 1244 |
| [agent02/components-r026.md](agent02/components-r026.md) | `e1c1ffec8a88313e04963d7ea6a7957f552ad4ec` | 2416 |
| [agent02/config-r019-model.js](agent02/config-r019-model.js) | `00f6789ff01d1b2f5d503b1136cbcc0fb44d90cb` | 2996 |
| [agent02/config-r019-results.json](agent02/config-r019-results.json) | `b5391ad71fe190262f9e9ae9afea9c9f4c2fd928` | 8115 |
| [agent02/config-r019.md](agent02/config-r019.md) | `4a209de3c94bd01b5f2f5596d1a067c29a734f22` | 6810 |
| [agent02/crypto-r025.md](agent02/crypto-r025.md) | `a1ce9a67eb9ab5502a2587b98dffcd0e44776b71` | 3594 |
| [agent02/dependencies-r023.md](agent02/dependencies-r023.md) | `d7238ef9c3ad4b1d86a1d7a2b7e4bcd078cefaff` | 7329 |
| [agent02/dragon-family-02-evidence.json](agent02/dragon-family-02-evidence.json) | `5da5210d54c2f68700e9c0a79dd341a77ee656c1` | 9003 |
| [agent02/dragon-family-02.md](agent02/dragon-family-02.md) | `d7b395aa6730e8d3ee4fa80fd15d57561003b6d5` | 12499 |
| [agent02/dragon-family-03-model.js](agent02/dragon-family-03-model.js) | `ec843cdb0824dff51db5e96aec8cf2c9f4de4368` | 2022 |
| [agent02/dragon-family-03-results.json](agent02/dragon-family-03-results.json) | `c5bfa638bfddfb23db2a0740e15b97b5fb592e95` | 1949 |
| [agent02/dragon-family-03.md](agent02/dragon-family-03.md) | `48204dd84ccecb1c3e6e620113cbe7e1ff701613` | 11102 |
| [agent02/dragon-family-04-model.js](agent02/dragon-family-04-model.js) | `62435b5f5ffca4fc4a8a909f44ddbd84c5c90df3` | 1926 |
| [agent02/dragon-family-04-results.json](agent02/dragon-family-04-results.json) | `cf0b7fa2a3258414cdb92680d84053b36d871534` | 787 |
| [agent02/dragon-family-04.md](agent02/dragon-family-04.md) | `471e55b2fa60fdff670a54b8e839b6d39360b0f8` | 11144 |
| [agent02/dragon-family-05.md](agent02/dragon-family-05.md) | `6a907c481934b5b9e1f37fa9dcec8307a0f0afbc` | 8407 |
| [agent02/dragonbreath-01.md](agent02/dragonbreath-01.md) | `e6da60476a17737641de7c8a317f97f47809b079` | 9176 |
| [agent02/dragonbreath-02.md](agent02/dragonbreath-02.md) | `5ab549cde3596982b2766c5899ee941792ca156e` | 12836 |
| [agent02/dragonbreath-03-model.js](agent02/dragonbreath-03-model.js) | `205475d5cadf1d4049c37f32b37b5f9886833a1d` | 2317 |
| [agent02/dragonbreath-03-results.json](agent02/dragonbreath-03-results.json) | `a5327f0758027901d4a84365487a2b63e70d1737` | 1033 |
| [agent02/dragonbreath-03.md](agent02/dragonbreath-03.md) | `7bbbd73a7965fd926291193e874a481972d6fc29` | 9768 |
| [agent02/dragoncore-01-model.js](agent02/dragoncore-01-model.js) | `203a584fb0f00a593f9b7339fe33e754ca5aa55b` | 2189 |
| [agent02/dragoncore-01-results.json](agent02/dragoncore-01-results.json) | `a411cd05138af08e42ebcec7d69828df1f9c660c` | 877 |
| [agent02/dragoncore-01.md](agent02/dragoncore-01.md) | `685a9b056f6ffa192525ed030f5311e03bb1bf38` | 11945 |
| [agent02/fragment-r017-model.js](agent02/fragment-r017-model.js) | `6b5279f0e4be0ed1988228ef7690455ae91ddb12` | 5409 |
| [agent02/fragment-r017-results.json](agent02/fragment-r017-results.json) | `6a06093b09c7a77aebd15820dbce6c5d4d9f0b3b` | 11394 |
| [agent02/fragment-r017.md](agent02/fragment-r017.md) | `b3d4b7e21bf0698dd4185889ab92f3aca214a6de` | 7110 |
| [agent02/libc-r020.md](agent02/libc-r020.md) | `d87f642f89ab57f4132c1d9d04c1e7e8c5670fe1` | 6963 |
| [agent02/libc-r022-evidence.json](agent02/libc-r022-evidence.json) | `3390b0cda227a1dce8f16190f2423fa5d6797e22` | 2901 |
| [agent02/libc-r022.md](agent02/libc-r022.md) | `e285faf6c55f0a8da5d75513eb535efde8a26441` | 6103 |
| [agent02/observation-r016-model.js](agent02/observation-r016-model.js) | `54cea6260ab67d585ac67eb593077b43fa70b658` | 4255 |
| [agent02/observation-r016-results.json](agent02/observation-r016-results.json) | `9435bb72096920c5596e8a731bd5351b64f471b7` | 3840 |
| [agent02/observation-r016.md](agent02/observation-r016.md) | `b3cd0c64cec01c2c59023d4f492c7d7d30d1a312` | 6503 |
| [agent02/ownership-r021-model.js](agent02/ownership-r021-model.js) | `01af3ccf810df1162ed1f4967e71400496d0f210` | 3616 |
| [agent02/ownership-r021-results.json](agent02/ownership-r021-results.json) | `5d1ed365a27ac1fbcd4841b964f12a141f17a15d` | 8728 |
| [agent02/ownership-r021.md](agent02/ownership-r021.md) | `f6c42eef52b59f3a4677db7daa274798235b478c` | 5302 |
| [agent02/pin-audit-01.md](agent02/pin-audit-01.md) | `f20872c849710e4e735c4178a6ce8303636dea21` | 12845 |
| [agent02/pin-audit-02-model.js](agent02/pin-audit-02-model.js) | `8615e5c6d6d9cf4b59f308d0b416281ece4c81e0` | 2830 |
| [agent02/pin-audit-02-results.json](agent02/pin-audit-02-results.json) | `ad6ac2941512c414fcc24f1f3d98e31a5f8926f3` | 2151 |
| [agent02/pin-audit-02.md](agent02/pin-audit-02.md) | `11fc992bf0798b65445a789324f2aee06cbabc7d` | 9913 |
| [agent02/pin-audit-model.js](agent02/pin-audit-model.js) | `eea0812723af6a0def8eed3669e617033296d85c` | 2550 |
| [agent02/pin-audit-results.json](agent02/pin-audit-results.json) | `05a13c95102e1b1774618e205dc731211e280790` | 3309 |
| [agent02/resource-r015-evidence.json](agent02/resource-r015-evidence.json) | `8512569b4d3792010c5b60c2c65d5aeb24aa0f5e` | 4188 |
| [agent02/resource-r015.md](agent02/resource-r015.md) | `658ad87a183ce98cdb619f82f3aec82f2d9348da` | 7956 |
| [agent02/resource-r018-evidence.json](agent02/resource-r018-evidence.json) | `27c33bd42702609e0b7c34fa70b032b2bc30eff3` | 10511 |
| [agent02/resource-r018-model.js](agent02/resource-r018-model.js) | `66c77a26bc35b1a801f9e2a6f5ec216e4fadd966` | 3162 |
| [agent02/resource-r018.md](agent02/resource-r018.md) | `cd58cb6ff8e383e2688c59ec4fb5e46f3e5e4a3e` | 5302 |
| [agent02/sdk-r006-ci.json](agent02/sdk-r006-ci.json) | `43d8cec15210984493e7ecc52b76747902709a17` | 2457 |
| [agent02/sdk-r006-contract.cpp](agent02/sdk-r006-contract.cpp) | `a18171d1eb4841dda86547a54344134edc590506` | 4148 |
| [agent02/sdk-r006.md](agent02/sdk-r006.md) | `02a72f0dc565ae70335c017aab70a0662bafb399` | 8038 |
| [agent02/sdk-r012-evidence.json](agent02/sdk-r012-evidence.json) | `65fb00650769e82bab508c88995d5247613b8749` | 1653 |
| [agent02/sdk-r012-lifecycle-model.js](agent02/sdk-r012-lifecycle-model.js) | `1dc9f425295d5b60287e67251ba6a7785f4ab7df` | 1504 |
| [agent02/sdk-r012.md](agent02/sdk-r012.md) | `99e05e1baf902d9acbbf37eea9caa55a1c1d1bf2` | 8468 |
| [agent02/sdk-r013-evidence-model.js](agent02/sdk-r013-evidence-model.js) | `0f033e7b348868e176464577ed01da74487d9e79` | 1753 |
| [agent02/sdk-r013-results.json](agent02/sdk-r013-results.json) | `f5818fcd51526bb6d5e6d2601fb9fe475122f01c` | 2495 |
| [agent02/sdk-r013.md](agent02/sdk-r013.md) | `e0edb82017f163b31fd64a838cdf1897e1775008` | 9761 |

### agent98 — 241 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [agent98/CONSOLIDATED-RESEARCH.md](agent98/CONSOLIDATED-RESEARCH.md) | `2a3d06165d6cdd6f9d12b42f5732ef51e68a82e4` | 62934 |
| [agent98/HANDOFF.md](agent98/HANDOFF.md) | `ac2896e8d4373d880035c2d615e5106082ba354a` | 113617 |
| [agent98/OPTIMIZATION-PROGRESS.md](agent98/OPTIMIZATION-PROGRESS.md) | `97f16f2ed0f184f6d4c1ea17c1b6395c8605c1fb` | 5018 |
| [agent98/R001-evidence.json](agent98/R001-evidence.json) | `51ddc3f545b067f8398fb19c85da04d4b4036430` | 2340 |
| [agent98/R001-virtual-target-clean-room.md](agent98/R001-virtual-target-clean-room.md) | `c11b01920c5cfcebf24f51879b1f2c77dcc94586` | 11052 |
| [agent98/R002-evidence.json](agent98/R002-evidence.json) | `04937ce3a0310d0904217e182db64b7cbba5fd55` | 9681 |
| [agent98/R002-host-repro-verification.json](agent98/R002-host-repro-verification.json) | `7db6487421298e1d7f781603040bc2aa30a5b8d5` | 5804 |
| [agent98/R002-host-repro.py](agent98/R002-host-repro.py) | `9a7d1f41d5ed1c29c86c40f3d15bc3a9f12d78d3` | 2534 |
| [agent98/R002-repro-crash-lifetime.md](agent98/R002-repro-crash-lifetime.md) | `f3d4ba60553406920da489379582f67fe19b9ecf` | 13970 |
| [agent98/R003-evidence.json](agent98/R003-evidence.json) | `bd7f1c4c49e4137a3733e0a28babce8d6ff8fcff` | 5039 |
| [agent98/R003-observation-model.js](agent98/R003-observation-model.js) | `78227daad2db17a6001d44c1a05901df6a143730` | 4069 |
| [agent98/R003-thermal-observability.md](agent98/R003-thermal-observability.md) | `91b0a54ef9da1180ae1575658a2491e86e2ad9d2` | 9191 |
| [agent98/R004-evidence.json](agent98/R004-evidence.json) | `8f4ad18813510bf5b9e2b80f03a06b2c3f5c3103` | 4239 |
| [agent98/R004-resource-measurement.md](agent98/R004-resource-measurement.md) | `c6a3155f9206b51f8ff6fdb4f8a18bfbb31383ad` | 10236 |
| [agent98/R004-resource-observation.js](agent98/R004-resource-observation.js) | `3f136b787fb8bacbf68318de850b0dc38f0cf100` | 3294 |
| [agent98/R005-evidence.json](agent98/R005-evidence.json) | `030665b2c6fc695a68da2aad578bee6706e78f0a` | 10112 |
| [agent98/R005-host-footprint.py](agent98/R005-host-footprint.py) | `f21d9ad6bc54aa2e36f537bd47d0c50992bba7b5` | 1544 |
| [agent98/R005-image-capacity.md](agent98/R005-image-capacity.md) | `3b67adb08574be0eafd6e62e4aa5b88f51382b71` | 11909 |
| [agent98/R006-evidence.json](agent98/R006-evidence.json) | `4c0fc2b9b6f0463cb115bca127585f578081f8c5` | 5925 |
| [agent98/R006-host-link-probe.py](agent98/R006-host-link-probe.py) | `66e28798c03b7a894091c868d276a346bfce9813` | 3203 |
| [agent98/R006-link-reachability.md](agent98/R006-link-reachability.md) | `f312c43407666aaebac5c86f0e01fc80d1c8e0ab` | 9585 |
| [agent98/R007-cache-closure.md](agent98/R007-cache-closure.md) | `2c3f59e337521b502c4705de9c1276f23d69f6a7` | 12409 |
| [agent98/R007-clang-verification.json](agent98/R007-clang-verification.json) | `9f1c4888e0186e9e27445cb81dfb029a79b52330` | 3357 |
| [agent98/R007-evidence.json](agent98/R007-evidence.json) | `c31a3f057fcee3dac6b9b4d8a394bf04e0f9726e` | 5027 |
| [agent98/R007-rv32-probe.cpp](agent98/R007-rv32-probe.cpp) | `c5ea74c8b259f88a8eae09f9754160d65048a76e` | 1002 |
| [agent98/R008-evidence.json](agent98/R008-evidence.json) | `c9d84347e998de0f3624aece0e101d57dc657626` | 7740 |
| [agent98/R008-providers.cpp](agent98/R008-providers.cpp) | `f242f4de04b0a5af89b9a9f39f8cdd0ebe0f4e8e` | 428 |
| [agent98/R008-relocation-graph.md](agent98/R008-relocation-graph.md) | `fad78bf7dfa71886b4f63b21326505952bce4d0a` | 7925 |
| [agent98/R008-roots.cpp](agent98/R008-roots.cpp) | `8f2d2e314fd8a0d5bc8e2faadc7469304aba8d60` | 736 |
| [agent98/R008-scan.py](agent98/R008-scan.py) | `9813a962a31caab244b435d15b56feb93f7202dc` | 2848 |
| [agent98/R009-branches.S](agent98/R009-branches.S) | `beeed3926f91ba99f43eaca99f982c861468d4d3` | 1110 |
| [agent98/R009-clang-verification.json](agent98/R009-clang-verification.json) | `ddfd7eb619b4140316e5331a7ce82191aa2f8ec0` | 2818 |
| [agent98/R009-evidence.json](agent98/R009-evidence.json) | `2bb8731e9b8b3637711be3895341cea63b3cf268` | 12963 |
| [agent98/R009-indirect-transfer.md](agent98/R009-indirect-transfer.md) | `e79897d8c502b3629489f0be3124b3253ccc0d17` | 8987 |
| [agent98/R009-scan.py](agent98/R009-scan.py) | `80d098797dbb59c9f5790ef7c6f4edad5e93b660` | 4914 |
| [agent98/R010-evidence.json](agent98/R010-evidence.json) | `f8419bd0d80c0b14dc7599b3117c9307abf3e4a9` | 12959 |
| [agent98/R010-storage-demand.js](agent98/R010-storage-demand.js) | `d9363683ec1b70126583dda957d9c1044812e5f5` | 3269 |
| [agent98/R010-storage-lifecycle.md](agent98/R010-storage-lifecycle.md) | `cc26cb8ecfd6293bc900173544b3d06d3a6bb670` | 13205 |
| [agent98/R011-evidence.json](agent98/R011-evidence.json) | `9cd8f2c0de2502549ce937dd0c8c6868aecee248` | 23400 |
| [agent98/R011-official-compiler.md](agent98/R011-official-compiler.md) | `54dc1f85c7d41a153d56031d53d86a6645e2da10` | 6937 |
| [agent98/R012-evidence.json](agent98/R012-evidence.json) | `b48e8ad68e52959e7eabcc00afb64117809497fe` | 4897 |
| [agent98/R012-sdk-providers.md](agent98/R012-sdk-providers.md) | `576adf707c6f356ce0f706daab066ea421471e4c` | 11026 |
| [agent98/R013-evidence.json](agent98/R013-evidence.json) | `51bb6358145e22cf33d5ba33b5c130f1dcfb3504` | 9403 |
| [agent98/R013-provider-closure.md](agent98/R013-provider-closure.md) | `96ef414833ea1f8f426fb2cb5bd2594d4997c2be` | 9581 |
| [agent98/R014-attribution.py](agent98/R014-attribution.py) | `d22aaba32cdbf9c0dca4c85bc8c070fd75903860` | 4116 |
| [agent98/R014-evidence.json](agent98/R014-evidence.json) | `72bf955847867dbfd6f3e8169ad751b0206ea7b2` | 6063 |
| [agent98/R014-helper-attribution.md](agent98/R014-helper-attribution.md) | `6cafb08d3c66c4ea357c327ff8f3487e32a0b66b` | 8725 |
| [agent98/R014-mask-probe.cpp](agent98/R014-mask-probe.cpp) | `9de19c12d2aebe8f007db2109955e263e959bae4` | 845 |
| [agent98/R015-evidence.json](agent98/R015-evidence.json) | `7c3f073df525b9dd8c48f18f8f56ebd668d8a308` | 128060 |
| [agent98/R015-measured-helper-costs.md](agent98/R015-measured-helper-costs.md) | `c37d724482715970f97285174423207e9316af5c` | 6993 |
| [agent98/R016-evidence.json](agent98/R016-evidence.json) | `12ea45da40ec40be51e37446d5e054fd2bedcb62` | 5647 |
| [agent98/R016-harness.py](agent98/R016-harness.py) | `0de64059313e2b98d031392d2d337146e5963703` | 4392 |
| [agent98/R016-provider.S](agent98/R016-provider.S) | `8adf7192d20ff48d6dd33dc93481958c81b77047` | 289 |
| [agent98/R016-reloc.py](agent98/R016-reloc.py) | `f7f46762d46b3824c41fdd7e40d8424855dea6f7` | 3656 |
| [agent98/R016-retained-relocations.md](agent98/R016-retained-relocations.md) | `0760f1d2c75772cdf8d7c8e2c2c2fdb41ad8a98f` | 6620 |
| [agent98/R016-root.S](agent98/R016-root.S) | `64352c3d5839881c92822e4f47d8be4bc33b7f30` | 126 |
| [agent98/R017-evidence.json](agent98/R017-evidence.json) | `06bd7b89675062256b30229f172865fa91145e8b` | 105021 |
| [agent98/R017-measured-relocations.md](agent98/R017-measured-relocations.md) | `30a5295ba7c4f8d17818612c5e823b9a75f3c6c8` | 6587 |
| [agent98/R018-compatibility.js](agent98/R018-compatibility.js) | `d4a4f24213b3a9bf2e232b1876935d762a43ac86` | 3708 |
| [agent98/R018-evidence.json](agent98/R018-evidence.json) | `8344b3d4b8df463e25bbca16149ce63ed80efd16` | 71988 |
| [agent98/R018-versioned-persistence.md](agent98/R018-versioned-persistence.md) | `130c143f687ca6067007a12b978bdfaa40d54c77` | 9120 |
| [agent98/R019-clock-model.js](agent98/R019-clock-model.js) | `98507d19195b8e3fc072e91576e36ca451b531da` | 1550 |
| [agent98/R019-evidence.json](agent98/R019-evidence.json) | `a10f31a3fef1e9c7fb2c6bf50d21490ccd55b848` | 5393 |
| [agent98/R019-tick-probe.cpp](agent98/R019-tick-probe.cpp) | `22c98528acac157bf2762b6e0d43cf40d73c6f10` | 1424 |
| [agent98/R019-time-domain-boundaries.md](agent98/R019-time-domain-boundaries.md) | `b3d0e70c1955c170f167866ee166ff6302048a57` | 10171 |
| [agent98/R020-evidence.json](agent98/R020-evidence.json) | `f344d0a7e40eda525588086c418131e54a375311` | 10953 |
| [agent98/R020-numeric-probe.cpp](agent98/R020-numeric-probe.cpp) | `faddd94d31555eb0e0242bf33b5efa3cc381394e` | 2159 |
| [agent98/R020-numeric-validity.md](agent98/R020-numeric-validity.md) | `a2d13002130a070b1292fd6f9d999d40b85566cd` | 6632 |
| [agent98/R021-evidence.json](agent98/R021-evidence.json) | `0cff9efed4f6bba65ce9d68be02161e9ca1219fe` | 13048 |
| [agent98/R021-numeric-codegen.md](agent98/R021-numeric-codegen.md) | `5faf1e9799fee7d3210c7e2d8854ad228d0d77a6` | 9742 |
| [agent98/R021-sdk-numeric.py](agent98/R021-sdk-numeric.py) | `0784bfd1b838b187ce2148b9f8dc4699db318ef8` | 2962 |
| [agent98/R021-sdk-result.json](agent98/R021-sdk-result.json) | `039acc77ac523a8c5ef561fac4c4b0acecccfa21` | 242206 |
| [agent98/R021-sdk-result.md](agent98/R021-sdk-result.md) | `cc494d791f4e1d2d25caf5e08dd7b3a0eb18d29a` | 5245 |
| [agent98/R021-target-numeric.cpp](agent98/R021-target-numeric.cpp) | `0a3ae011121661eaa219aef2fe384036787229a6` | 969 |
| [agent98/R022-binary-layout.md](agent98/R022-binary-layout.md) | `15af1c9ed9f84d3d5d5faf459901a39339ca654b` | 7034 |
| [agent98/R022-evidence.json](agent98/R022-evidence.json) | `a94cab280b86f30e4c1190b37f92aacfd7ea9fae` | 16230 |
| [agent98/R022-layout.cpp](agent98/R022-layout.cpp) | `0b9cbd6d660d7d129507d764362e96e026981012` | 1407 |
| [agent98/R022-rerun-verification.json](agent98/R022-rerun-verification.json) | `7e32ea41a8edd1f668bdfd30dbeab30e14e8d164` | 3532 |
| [agent98/R022-run.py](agent98/R022-run.py) | `637ec4572b8519832a2b75d84a4ea178ea4be602` | 2686 |
| [agent98/R023-caller.cpp](agent98/R023-caller.cpp) | `9894f09e31394723bd27085cabd2fac821b07e95` | 630 |
| [agent98/R023-cross-language.h](agent98/R023-cross-language.h) | `3066d9f9cb6c00453f1f8887b6079d1a4427fbb8` | 1127 |
| [agent98/R023-evidence.json](agent98/R023-evidence.json) | `ae940d5bc1c955ff95752c9c39bd9954e2fdfd73` | 11687 |
| [agent98/R023-mixed-language-abi.md](agent98/R023-mixed-language-abi.md) | `c97e567aae81f6ddc9851cc872284eb4d74a4703` | 6419 |
| [agent98/R023-sdk-abi.py](agent98/R023-sdk-abi.py) | `342a757dd317f1d3f4ce375492705a31d79f614b` | 2860 |
| [agent98/R023-sdk-result.json](agent98/R023-sdk-result.json) | `caefaaaa9e2e35a70bd7b2f3bb05bb656fb4207a` | 41957 |
| [agent98/R023-sdk-result.md](agent98/R023-sdk-result.md) | `af93bb45bd3d793c73b9267123b2a342dbdb52a1` | 4941 |
| [agent98/R024-evidence.json](agent98/R024-evidence.json) | `a5ae9b8f2bdd7694b0626d841bb5c916c9d3a57f` | 14770 |
| [agent98/R024-snapshot-coherency.md](agent98/R024-snapshot-coherency.md) | `f199906e5f6f582bb7331e50cd9f6e493780e3a0` | 9279 |
| [agent98/R024-snapshot-model.js](agent98/R024-snapshot-model.js) | `d117c51aa02814b7c9eebae7e97c693798859c4e` | 3958 |
| [agent98/R025-evidence.json](agent98/R025-evidence.json) | `7f017b3d47db7a2621ec12f85aa333ecbbb6f379` | 5934 |
| [agent98/R025-progress-model.js](agent98/R025-progress-model.js) | `39aaf91741644a8685b463702dcc3a6cc53e661b` | 2624 |
| [agent98/R025-progress-priority.md](agent98/R025-progress-priority.md) | `1610df8a0b71f268233060ce3da295e2ba654eab` | 7553 |
| [agent98/R026-evidence.json](agent98/R026-evidence.json) | `499ce7ad30230885d47d3d6b32c64190e94fcfd4` | 17046 |
| [agent98/R026-notification-loss.md](agent98/R026-notification-loss.md) | `f65093d7d5646998b756c20b1afea42b842c3c94` | 7820 |
| [agent98/R026-notification-model.js](agent98/R026-notification-model.js) | `652f375ec841ea0189e06152c7ddf48e60873459` | 3613 |
| [agent98/R027-boot-identity-model.js](agent98/R027-boot-identity-model.js) | `cb35c55761907c7588c137d65608ec5168fe2a56` | 2821 |
| [agent98/R027-boot-identity.md](agent98/R027-boot-identity.md) | `7fc32b6a1da4fee16995980dbae876644585aa87` | 8904 |
| [agent98/R027-evidence.json](agent98/R027-evidence.json) | `d2ff6f649c6f7a32a03e66fcda8c080d8b711fa2` | 4850 |
| [agent98/R028-diagnostic-reentry.md](agent98/R028-diagnostic-reentry.md) | `06c11b677ec0780f96728cccecf4dfe45ed2f655` | 7122 |
| [agent98/R028-evidence.json](agent98/R028-evidence.json) | `7e61047522d7b471f34668f937f0fc96fe00cab8` | 4961 |
| [agent98/R028-hook-probe.cpp](agent98/R028-hook-probe.cpp) | `0a15c7fc7903eb8710a85533b20686c8e9997e9d` | 2278 |
| [agent98/R029-evidence.json](agent98/R029-evidence.json) | `9ddd78f4b11367228101eee705642610dd2d46b4` | 15371 |
| [agent98/R029-lifetime-termination.md](agent98/R029-lifetime-termination.md) | `1d99d9238bd0fb413f6be3e0d767d190b6cc7447` | 7128 |
| [agent98/R029-lifetime.cpp](agent98/R029-lifetime.cpp) | `453b0a259ade4b09cbb2510d0302f70027c5fb71` | 2926 |
| [agent98/R029-run.py](agent98/R029-run.py) | `314fae925a279b5c61ce89173cf5188284e933d3` | 1988 |
| [agent98/R030-consumer.cpp](agent98/R030-consumer.cpp) | `304355a94a45d2396f43fb7ef499b2a8c69e3d7b` | 54 |
| [agent98/R030-evidence.json](agent98/R030-evidence.json) | `1350f83cd49f079590175d46461d31d58d67afe2` | 18981 |
| [agent98/R030-main.cpp](agent98/R030-main.cpp) | `67d22eefeb79ee8fe00525bd15c51f4338634e77` | 189 |
| [agent98/R030-producer.cpp](agent98/R030-producer.cpp) | `4328c47a06d6c5ec7a646ac07ba91353102097bf` | 161 |
| [agent98/R030-run.py](agent98/R030-run.py) | `426503cacc01fd819a90a3b9003fdaaa71a2919d` | 2041 |
| [agent98/R030-shared.hpp](agent98/R030-shared.hpp) | `c0e7275756ebdcbe8fc298ef73d5d704797f0b77` | 192 |
| [agent98/R030-startup-order.md](agent98/R030-startup-order.md) | `16d9bdc6b3da9f447a7f931e50e2ec0dbdb7003e` | 6691 |
| [agent98/R031-constructor-retention.md](agent98/R031-constructor-retention.md) | `b191e03008affd861924246baf2d7c7fce7fbdaf` | 8428 |
| [agent98/R031-evidence.json](agent98/R031-evidence.json) | `ffe45f2d4f7ebf29d281d6ddf333dfa8114e1c97` | 13052 |
| [agent98/R031-member.cpp](agent98/R031-member.cpp) | `fee8d0bad666507184984d1acffc91edaa4d31d7` | 468 |
| [agent98/R031-order.ld](agent98/R031-order.ld) | `3b486de99860380daa3aa5fca3c4837472e4e4a3` | 103 |
| [agent98/R031-root.cpp](agent98/R031-root.cpp) | `f34a03b6185cc37576cd81829532c275cdff8f81` | 73 |
| [agent98/R031-run.py](agent98/R031-run.py) | `4de4f38e60c36fab08a77cdeca0e627e95d5191c` | 3733 |
| [agent98/R032-evidence.json](agent98/R032-evidence.json) | `68e4ee1b45b00faedce12247676ad15c46ec7aa1` | 7484 |
| [agent98/R032-host.cpp](agent98/R032-host.cpp) | `e7af200fcc6401c502fdaf453185b70c76ee3e04` | 1100 |
| [agent98/R032-integer-range.md](agent98/R032-integer-range.md) | `578361e1d894302452426609f21d923e31ff9829` | 7121 |
| [agent98/R032-range.cpp](agent98/R032-range.cpp) | `332501458b9c8d9d6de05678f716c51b2d563de5` | 705 |
| [agent98/R033-evidence.json](agent98/R033-evidence.json) | `78503d03c8a576f92a3eed4c2ffbeb406cf33343` | 12828 |
| [agent98/R033-host.cpp](agent98/R033-host.cpp) | `1ee29a0f408a38be4e2d29f09021effa2723fb65` | 1530 |
| [agent98/R033-quantization.js](agent98/R033-quantization.js) | `288b34a152393d38d68499ee2f40ff0c6dc99b06` | 1554 |
| [agent98/R033-rounding-quantization.md](agent98/R033-rounding-quantization.md) | `8b2e95cb684338aa723b797cb638b81939898eea` | 7437 |
| [agent98/R033-rounding.cpp](agent98/R033-rounding.cpp) | `a9e3d7710e4142e4f5123c69733d525cdb8e614f` | 636 |
| [agent98/R034-constant-host.cpp](agent98/R034-constant-host.cpp) | `6dd63f3a4eb0f83fad035dcb8520db3ccfd8ad01` | 971 |
| [agent98/R034-constant.cpp](agent98/R034-constant.cpp) | `f6d19df0daf666a4a00e96846baaa469a7bd32b2` | 424 |
| [agent98/R034-evidence.json](agent98/R034-evidence.json) | `487118d8393772405a0bae83f0955c086c9aecc5` | 78608 |
| [agent98/R034-sdk-rounding.md](agent98/R034-sdk-rounding.md) | `a4bb511bf5096ee6afa51c826dccca5e951b50e3` | 6466 |
| [agent98/R034-sdk-rounding.py](agent98/R034-sdk-rounding.py) | `abd066e086de56df2fa8170810a454d8ddc35f22` | 2163 |
| [agent98/R035-boundary-evidence.json](agent98/R035-boundary-evidence.json) | `d8d6e61b5f1a9bfb5768b279ea18bf6d38e3d921` | 3874 |
| [agent98/R035-boundary-host.cpp](agent98/R035-boundary-host.cpp) | `d6377340dc56ec2348115d6c24039b039936bd81` | 1433 |
| [agent98/R035-constant-divisor-sdk.md](agent98/R035-constant-divisor-sdk.md) | `2066651e9e5d7f198fe84e834df22b7fc7f9ab34` | 6882 |
| [agent98/R035-sdk-constant.py](agent98/R035-sdk-constant.py) | `49532d091b990a765470ad79f61b0bf6f0b8f6ba` | 2321 |
| [agent98/R035-sdk-evidence.json](agent98/R035-sdk-evidence.json) | `1213696bff6703d9fb75c988e85811e172dc4012` | 88385 |
| [agent98/R036-compare.cpp](agent98/R036-compare.cpp) | `dc7c78a5aece0bf30f13d7584a1bf186c5deed1b` | 840 |
| [agent98/R036-evidence.json](agent98/R036-evidence.json) | `9158c9d7aad37835ca296efec14248c677a6bb57` | 11073 |
| [agent98/R036-host.cpp](agent98/R036-host.cpp) | `b463d94da6ecfe94501cf6a44e15805bf7ad435e` | 1731 |
| [agent98/R036-mixed-signedness.md](agent98/R036-mixed-signedness.md) | `d3fad8b9ddfb03910a8aeb034e882a8b560b21a3` | 6947 |
| [agent98/R036-run.py](agent98/R036-run.py) | `120d00cb46b499157f054b1db29525a4d5084ce7` | 2264 |
| [agent98/R037-closeout-evidence.json](agent98/R037-closeout-evidence.json) | `c64f8d8c7bb80f884e0aa174a4c81fdc682e81d4` | 84602 |
| [agent98/R037-closeout-optimization-priorities.md](agent98/R037-closeout-optimization-priorities.md) | `0c5b89800293c580533ab8cbadeeb37f7cb55a71` | 13872 |
| [agent98/R037-sdk-closure.py](agent98/R037-sdk-closure.py) | `a977e648656eeb747b9609c88bbac69d32bf1570` | 5081 |
| [agent98/R038-config.py](agent98/R038-config.py) | `88c44eba2c8821e4c58c88ce50bfe2b7139635a0` | 3342 |
| [agent98/R038-envelope-evidence.json](agent98/R038-envelope-evidence.json) | `9ee57c22e389a019bb36b2eee32f8b65d31301e0` | 18027 |
| [agent98/R038-resource-envelope.js](agent98/R038-resource-envelope.js) | `1053cf62401683af9761672642bf6c37478c9304` | 1693 |
| [agent98/R038-sdk-config-evidence.json](agent98/R038-sdk-config-evidence.json) | `4264360d6a8a3b452a90ac3d270d306d71900273` | 14126 |
| [agent98/R038-wifi-resource-baseline.md](agent98/R038-wifi-resource-baseline.md) | `42b231726efd034e9053e02eb26c1a8b00c8195f` | 14020 |
| [agent98/R039-archive.py](agent98/R039-archive.py) | `3290d4cdc662f3ed0343f689fdbc94557cd23a83` | 2581 |
| [agent98/R039-evidence.json](agent98/R039-evidence.json) | `45bfce0ed95ad1ccf3abced13efade2c5ee70816` | 23824 |
| [agent98/R039-wifi-archive-placement.md](agent98/R039-wifi-archive-placement.md) | `24b04b4bd74d4b92db4357a1b0cab7f0ee2ff6b5` | 11747 |
| [agent98/R040-dependencies.py](agent98/R040-dependencies.py) | `1ffbe456233dac157f0a3e696e3a98bb0467c6c5` | 2992 |
| [agent98/R040-evidence.json](agent98/R040-evidence.json) | `f34ee1f6324a1b9134e0138b01fcbaf277a2dec6` | 12752 |
| [agent98/R040-host-evidence.json](agent98/R040-host-evidence.json) | `04ba137984517c9a1f692c7e336f445f4d775653` | 2500 |
| [agent98/R040-host-repro.sh](agent98/R040-host-repro.sh) | `4475eddd3b38330bf14956b9fcb7ed61faa72744` | 1249 |
| [agent98/R040-wifi-dependency-inventory.md](agent98/R040-wifi-dependency-inventory.md) | `d59412a721fca0f1cd6457610065e0fbc8e9db45` | 7334 |
| [agent98/R041-bounded-payload-storage.md](agent98/R041-bounded-payload-storage.md) | `1068a32d06cebd7ee73f6f357fc5220063230359` | 6327 |
| [agent98/R041-evidence.json](agent98/R041-evidence.json) | `de32b273e525f55308b03dc32d891eea80a4815e` | 9342 |
| [agent98/R041-fifo.hpp](agent98/R041-fifo.hpp) | `0315c6f310a5ef1b32e8f76d95c24f4b3a5c325e` | 1398 |
| [agent98/R041-host.cpp](agent98/R041-host.cpp) | `da2b99560bc54b13532495af4e93bcfafdf70642` | 1818 |
| [agent98/R041-target.cpp](agent98/R041-target.cpp) | `c799bbf762d2d733d8175f5e8d91f9284d0b6ad9` | 443 |
| [agent98/R042-fifo-stack-codegen.md](agent98/R042-fifo-stack-codegen.md) | `4b81a09f80605fe4ea29fe6b7d9870fd5fd4f966` | 6342 |
| [agent98/R042-generic-stack-evidence.json](agent98/R042-generic-stack-evidence.json) | `72c0e4e728de7591e299d6fac25920007c46731d` | 7339 |
| [agent98/R042-sdk-stack-evidence.json](agent98/R042-sdk-stack-evidence.json) | `ce01af86ede7b4c9d61a3fc1ee9ad0c4ed74c23c` | 90751 |
| [agent98/R042-sdk-stack.py](agent98/R042-sdk-stack.py) | `9c414283fb11dc1fc3d4542523da2f76718dc0a5` | 2658 |
| [agent98/R043-evidence.json](agent98/R043-evidence.json) | `e6b9cd7eb8f0a45bd194d4f4002ef033e0693b3d` | 14666 |
| [agent98/R043-memcpy-provider.md](agent98/R043-memcpy-provider.md) | `806f2d7cee886e3b33ad77bd83f2e451565f3973` | 7678 |
| [agent98/R043-provider.py](agent98/R043-provider.py) | `5b34bfec042ab92ea230bbbca8077a63294043ae` | 3619 |
| [agent98/R044-evidence.json](agent98/R044-evidence.json) | `af260c9249d325519d3a8807de9f7a24224338eb` | 61842 |
| [agent98/R044-group.py](agent98/R044-group.py) | `c64c720cda5f2f5932a9ad9b501cf3901b4a81f8` | 4094 |
| [agent98/R044-memory-group-inventory.md](agent98/R044-memory-group-inventory.md) | `2f83f70897d26f8d2f84145c70de618ef688aeb5` | 9401 |
| [agent98/R045-evidence.json](agent98/R045-evidence.json) | `b1658a1f0a3b763ecbd1a37479ece73b25308ea3` | 5185 |
| [agent98/R045-pm-lock-model.js](agent98/R045-pm-lock-model.js) | `0f8c755a408c722ecb311790faef2d2dd9d14af4` | 2504 |
| [agent98/R045-pm-lock-residency.md](agent98/R045-pm-lock-residency.md) | `c3735cd81fa734780a03efdc5967b0d9f7f19d42` | 8574 |
| [agent98/R046-evidence.json](agent98/R046-evidence.json) | `6284dfd0fd9faa29359541d8960591381dba6eb9` | 6191 |
| [agent98/R046-scan-model.js](agent98/R046-scan-model.js) | `ac51b6de594bf704269f202f6ce8b7de0207e70c` | 1806 |
| [agent98/R046-wifi-scan-ownership.md](agent98/R046-wifi-scan-ownership.md) | `3825036f434b80a9a1a9e858a78bc197b7483fee` | 5440 |
| [agent98/R047-evidence.json](agent98/R047-evidence.json) | `9aede85368acf73659e565f9b539647104f2ba2b` | 6661 |
| [agent98/R047-runtime-accounting.js](agent98/R047-runtime-accounting.js) | `466a2f079b696c4e1f5f10449883fc96e5583282` | 2790 |
| [agent98/R047-runtime-measurement.md](agent98/R047-runtime-measurement.md) | `33cfadb0fa0ad3f2395f42dba5f289ba11b01823` | 8735 |
| [agent98/R048-evidence.json](agent98/R048-evidence.json) | `7cffad9e0a6786979f1a96b20049b9cc98ebbe23` | 185348 |
| [agent98/R048-runtime-stats-cost.md](agent98/R048-runtime-stats-cost.md) | `9da34f1f62160f1c5fdfe5dcecb5d98812fc3a3d` | 8113 |
| [agent98/R048-runtime-stats.py](agent98/R048-runtime-stats.py) | `afb33ace6863e8e1e4ce97cdae0d871104f188e3` | 4959 |
| [agent98/R049-counter-format.cpp](agent98/R049-counter-format.cpp) | `10a02f2cc02d24d2862844eb91f6b55b59358a4a` | 2184 |
| [agent98/R049-counter-formatting.md](agent98/R049-counter-formatting.md) | `f8966f1b1bbe24293596937c5ace5e374653e61f` | 5471 |
| [agent98/R049-evidence.json](agent98/R049-evidence.json) | `b6c7ac323833639b0bd9b3ce89ab7adf360345e1` | 7084 |
| [agent98/R050-evidence.json](agent98/R050-evidence.json) | `d54f1e0a2dd4c1f6bccc577ab7fc0b7dccca8f93` | 17267 |
| [agent98/R050-loopback.py](agent98/R050-loopback.py) | `0a88b0ef0b308a387ae5b839debdb53845b7892f` | 3795 |
| [agent98/R050-tcp-backpressure.md](agent98/R050-tcp-backpressure.md) | `06e07c24d0f958c53b5b645ab5f0069c606a1d29` | 6020 |
| [agent98/R051-connect.py](agent98/R051-connect.py) | `c9842f61c72e806df919792e8ca8da460db3a487` | 1268 |
| [agent98/R051-evidence.json](agent98/R051-evidence.json) | `1d65a78399a42833657cb56773f980c6ccaca9a9` | 14768 |
| [agent98/R051-readiness.py](agent98/R051-readiness.py) | `84d28208924fdfce7c99b7b8ace6dc9bb1c53774` | 3735 |
| [agent98/R051-socket-readiness.md](agent98/R051-socket-readiness.md) | `4138e203e300a1f9b7db1f7838843c5e9405edba` | 5618 |
| [agent98/R052-evidence.json](agent98/R052-evidence.json) | `6eb1e595b04997769d7d92cbd4d6113a18a0765d` | 20756 |
| [agent98/R052-tcp-wait-cost.md](agent98/R052-tcp-wait-cost.md) | `b5f9681d64c4adaa12d9cd2556e96426b5f956eb` | 6317 |
| [agent98/R052-wait-cost.py](agent98/R052-wait-cost.py) | `e33208050c8372866276e304e3091ab1f3643bd6` | 3289 |
| [agent98/R053-descriptor-cost.c](agent98/R053-descriptor-cost.c) | `2a0d556b41c97aff95b7ece3d1390ad4a18506f6` | 1987 |
| [agent98/R053-descriptor-readiness-cost.md](agent98/R053-descriptor-readiness-cost.md) | `671729a42e634cb02229f3768fd4ab1184627033` | 8378 |
| [agent98/R053-evidence.json](agent98/R053-evidence.json) | `dcffb9442c4bcbbd4d0317084395ade39ac1b259` | 24694 |
| [agent98/R054-descriptor-abi.py](agent98/R054-descriptor-abi.py) | `11988c103767a318d9c975d34fc048a8a67dec1f` | 4243 |
| [agent98/R054-evidence.json](agent98/R054-evidence.json) | `0eb0dca72f82abbcd4af09197601598df3bf7013` | 143642 |
| [agent98/R054-vfs-source-audit.md](agent98/R054-vfs-source-audit.md) | `f6fc17fc1f415188e9b85dd1b99376d306d843fe` | 8175 |
| [agent98/R055-ownership-evidence.json](agent98/R055-ownership-evidence.json) | `8d959bba7b854fe72530293daaaf7175b776d1c4` | 1918 |
| [agent98/R055-ownership-model.js](agent98/R055-ownership-model.js) | `92d0fe5109237ce6dc950d6dce42195f0cf5b761` | 1944 |
| [agent98/R055-sdk-evidence.json](agent98/R055-sdk-evidence.json) | `f029885a277cc935bef1d8d44240e5e9732eb26e` | 98887 |
| [agent98/R055-vfs-dispatch-ownership.md](agent98/R055-vfs-dispatch-ownership.md) | `97e9dad7da951c0fe232151ce259fecb964c4467` | 5721 |
| [agent98/R055-vfs-dispatch.py](agent98/R055-vfs-dispatch.py) | `a8a25df1ac19fd26d4d17bb9966b01f636c6c501` | 4310 |
| [agent98/R056-closeout-evidence.json](agent98/R056-closeout-evidence.json) | `cb8c127ba7a96918b85ca7c36dcd078a43050552` | 28488 |
| [agent98/R056-optimization-closeout.md](agent98/R056-optimization-closeout.md) | `276347824d2e662e2de2c11821a39115784c438a` | 12123 |
| [agent98/R057-transition-evidence.json](agent98/R057-transition-evidence.json) | `64cf67cf140990fb0a6e6f940e85bb124ceb2890` | 4800 |
| [agent98/R057-transition-recheck.md](agent98/R057-transition-recheck.md) | `51c85c97483c6e0cba1cc5be5fc4a68161acdd86` | 5231 |
| [agent98/R058-cross-agent-admission.md](agent98/R058-cross-agent-admission.md) | `28ccc4423e958a709ce3cf1e88d1b2c3de71170e` | 6470 |
| [agent98/R059-evidence.json](agent98/R059-evidence.json) | `2a56c5ed1eeff37bf273e3bc5f4ea780dd01faae` | 3266 |
| [agent98/R059-final-receipt-preflight.md](agent98/R059-final-receipt-preflight.md) | `7b589e230e6f19d3e192a2da9702db404fe04b37` | 4943 |
| [agent98/R059-receipt-preflight.js](agent98/R059-receipt-preflight.js) | `4b969a3a9f688e98adb8708b3c8f6aec41b0b6e3` | 5586 |
| [agent98/R060-provider-reconciliation.md](agent98/R060-provider-reconciliation.md) | `24eafe7d95e4c7f20dc322cf87757be542c8105e` | 4521 |
| [agent98/R062-final-receipt-verification.md](agent98/R062-final-receipt-verification.md) | `44199cf927ceda2b5d0f09fc12cbc433592d68d2` | 4223 |
| [agent98/RESIDUAL-RESEARCH-PLAN.md](agent98/RESIDUAL-RESEARCH-PLAN.md) | `81007d33fa37d7238eaddb7e58ee19e9d480e77e` | 11205 |
| [agent98/RP01-flow-coverage-evidence.json](agent98/RP01-flow-coverage-evidence.json) | `5f1e7cd26abc3a0cac2c3c37c1c8e50535134798` | 14452 |
| [agent98/RP01-flow-coverage.md](agent98/RP01-flow-coverage.md) | `41bc601ffb2c79156b612db7c93093878957361a` | 7743 |
| [agent98/RP02-gpio-lifecycle.md](agent98/RP02-gpio-lifecycle.md) | `9c4887c0d4ef60f564893efb1ee8e91bc877f4b2` | 7734 |
| [agent98/RP03-sensor-uncertainty.md](agent98/RP03-sensor-uncertainty.md) | `0bcd0a7d9427040839630574c14607d8732abd9b` | 5222 |
| [agent98/RP03-uncertainty-evidence.json](agent98/RP03-uncertainty-evidence.json) | `257dbb2b99a7114fbd671efc802821f5882826dd` | 2042 |
| [agent98/RP03-uncertainty-model.js](agent98/RP03-uncertainty-model.js) | `318fe24dad4222d31c51726290ee295e845b0f89` | 2571 |
| [agent98/RP04-authority-continuity.md](agent98/RP04-authority-continuity.md) | `a71c2bfcc00880ac803ab1ae35e761d377e4a3d8` | 4528 |
| [agent98/RP04-authority-evidence.json](agent98/RP04-authority-evidence.json) | `f7bd51be9bcb767338fb15341fb15166beec4f7c` | 2103 |
| [agent98/RP04-authority-model.js](agent98/RP04-authority-model.js) | `056478e9eaced51a65553b63aaab39b5c53baa51` | 2236 |
| [agent98/RP05-blackout-backlog.md](agent98/RP05-blackout-backlog.md) | `30486eb522bb9ba00d2a07052007b0f8df0eb6c9` | 3652 |
| [agent98/RP05-blackout-evidence.json](agent98/RP05-blackout-evidence.json) | `2c586fac37dba6209aa16bc191a358bbe2917fb0` | 1389 |
| [agent98/RP05-blackout-model.js](agent98/RP05-blackout-model.js) | `3ae5606e9a4e032ea8ccf60c60945ca85530f3bf` | 1152 |
| [agent98/RP06-local-action-diagnostics.md](agent98/RP06-local-action-diagnostics.md) | `e7a5399aa44c003994a48980571f9a3b3707ae30` | 4472 |
| [agent98/RP07-network-ownership.md](agent98/RP07-network-ownership.md) | `f601ade03d7636fa47be0f32df1dbca9dea90e64` | 6322 |
| [agent98/RP08-persistence-recovery.md](agent98/RP08-persistence-recovery.md) | `a67ca6b063718e782a4c12408a5b028fa1569e98` | 3499 |
| [agent98/RP09-interoperability-boundary.md](agent98/RP09-interoperability-boundary.md) | `b756c98b76adcb1502dc1cca89c682d550ae0e4a` | 2389 |
| [agent98/RP10-sdk-integration.md](agent98/RP10-sdk-integration.md) | `d5f25ada41bc835545adc2cb5d4d405788b21037` | 3648 |
| [agent98/RP11-coupled-optimization.md](agent98/RP11-coupled-optimization.md) | `79964b57f40583cf6aa30e3c190df1f076cc055b` | 3261 |
| [agent98/RP11-lifetime-evidence.json](agent98/RP11-lifetime-evidence.json) | `8b9aac892fecde629d589824bce72b253de57fdd` | 514 |
| [agent98/RP11-lifetime-model.js](agent98/RP11-lifetime-model.js) | `512c5885cb7b89b0538e6ac561fc5ec0f9065d04` | 1329 |
| [agent98/RP12-final-research-closure.md](agent98/RP12-final-research-closure.md) | `2256ae6ef9adc3d1cade10064a9eb796a1f83dff` | 5139 |

### agent99 — 16 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [agent99/R001-intake.md](agent99/R001-intake.md) | `fd8f5a5096e8e9e3a14f4e7524798b90f1e86f79` | 11375 |
| [agent99/R002-pinned-evidence.md](agent99/R002-pinned-evidence.md) | `fcdf71f217e0d71ffbd15f65727f933b78e8f8f7` | 8477 |
| [agent99/R003-thermal-authority.md](agent99/R003-thermal-authority.md) | `5c771aaf10c270280d6e4ea814ec886226623e7a` | 10538 |
| [agent99/R004-measurement-resources.md](agent99/R004-measurement-resources.md) | `d475a645ba9fc9b833c00fd43b2c8c06e79b70b7` | 10662 |
| [agent99/R005-network-lifetime.md](agent99/R005-network-lifetime.md) | `aa0f0190c3309b96ee3da7d10cef85f69f1033e2` | 10664 |
| [agent99/R006-persistence-ota.md](agent99/R006-persistence-ota.md) | `630235a089aa4e217c0d80f36ec1c20c1dda5ad2` | 11388 |
| [agent99/R007-consolidation-diagnostics.md](agent99/R007-consolidation-diagnostics.md) | `1b5cd902200db5862d36aa234d289167fe410b9b` | 9777 |
| [agent99/R008-admission-performance.md](agent99/R008-admission-performance.md) | `9352bd208a4ffaa4933ff9226af8c31ef53fe6bd` | 13686 |
| [agent99/R009-provenance-measurement.md](agent99/R009-provenance-measurement.md) | `983c6dae7c32543398fbb22fa6ccaada43564539` | 9398 |
| [agent99/R010-link-evidence.md](agent99/R010-link-evidence.md) | `01d91b7f4d007ca1d39b8c701714d3a9e1020a8e` | 7752 |
| [agent99/R011-libc-provider-evidence.md](agent99/R011-libc-provider-evidence.md) | `3aa9c464b893e4202fcaf742c0f3c6dfbf49a0db` | 8136 |
| [agent99/R012-linker-script-isolation.md](agent99/R012-linker-script-isolation.md) | `14586592d2193f0b2d80abb094ef441234e06de7` | 6774 |
| [agent99/R013-riscv-symbol-evidence.md](agent99/R013-riscv-symbol-evidence.md) | `b3c92cb536809256d80ad84e22d1e8cb2cb26b98` | 9185 |
| [agent99/R014-research-closure.md](agent99/R014-research-closure.md) | `8ff588b9b5730bebd93b9d4e10afbf76f29a6033` | 9632 |
| [agent99/R015-closure-delta.md](agent99/R015-closure-delta.md) | `24004ccd753c5dc1e89caf822085fbf9634d83c6` | 3839 |
| [agent99/RESEARCH-MASTER.md](agent99/RESEARCH-MASTER.md) | `b7c405bf083014cc8ce53f8543e101db5baa3b32` | 77306 |

### fixtures — 1 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [fixtures/moonraker-response-lengths.json](fixtures/moonraker-response-lengths.json) | `c41ae221da228fbdd703ccaddbd61ca4dd191787` | 32753 |

### related-integrity — 6 files

| Pinned path (relative to research/) | Git blob SHA-1 | Bytes |
|---|---|---:|
| [related-integrity/README.md](related-integrity/README.md) | `a6d52ea8cba43b93248df5478cda3f963fcfe686` | 2316 |
| [related-integrity/batch-01.json](related-integrity/batch-01.json) | `f91a4e2fbab3af49f67a49f73b65ab37beae35cc` | 2907 |
| [related-integrity/batch-02.json](related-integrity/batch-02.json) | `11b77e611ce07d87a8189a8e03f3f13293cdfb00` | 2898 |
| [related-integrity/batch-03.json](related-integrity/batch-03.json) | `d90faf564222edf20ab4398f9629fb5d28138bc9` | 2972 |
| [related-integrity/batch-04.json](related-integrity/batch-04.json) | `b9e4972306348b3ef52e3c4a002e67a3729776fc` | 3977 |
| [related-integrity/manifest.json](related-integrity/manifest.json) | `49bdfa998ae33060db1c902b6a97fe65afef6202` | 18441 |

## O. Supporting tools and workflow inventory

All 175 files under tools/ and .github/ at the same input snapshot are indexed for traceability, including product utility files distinct from research. A listed file is not proof of a successful run. Preserve original receipts.

| Path | Git blob SHA-1 | Bytes |
|---|---|---:|
| [.github/workflows/agent00-primary-static.yml](../.github/workflows/agent00-primary-static.yml) | `12be5f5520379250f942b01d4a35bd068cb04402` | 9080 |
| [.github/workflows/agent00-stage102-provider.yml](../.github/workflows/agent00-stage102-provider.yml) | `501761f40eb797ff4be8bb943a7ccb89bd518339` | 2273 |
| [.github/workflows/agent00-stage106-tls.yml](../.github/workflows/agent00-stage106-tls.yml) | `bd377423573e88eb85b5f9b6903c8f6114543e74` | 1382 |
| [.github/workflows/agent00-stage110-observation.yml](../.github/workflows/agent00-stage110-observation.yml) | `5b855339d8e1becf8cb19e6ca5e2b03694411b02` | 697 |
| [.github/workflows/agent00-stage111-order.yml](../.github/workflows/agent00-stage111-order.yml) | `f483da3ea7558fca9c0a072a1e0ae7d6668aa8fd` | 665 |
| [.github/workflows/agent00-stage112-heap.yml](../.github/workflows/agent00-stage112-heap.yml) | `0ffb3aac9b4a9dd83a3a6e5cdee93f86c2131f4a` | 684 |
| [.github/workflows/agent00-stage113-monitor.yml](../.github/workflows/agent00-stage113-monitor.yml) | `8c0d64a935179aa7788e041c2fb9ef9aa363b75b` | 678 |
| [.github/workflows/agent00-stage114-aggregate.yml](../.github/workflows/agent00-stage114-aggregate.yml) | `1fe50aebc4088514ce2e5eca796f38f1cd519391` | 654 |
| [.github/workflows/agent00-stage117-nvs.yml](../.github/workflows/agent00-stage117-nvs.yml) | `7ac175aa00ea93a93dbc2e6245640359eead9624` | 1236 |
| [.github/workflows/agent00-stage118-helper-xrefs.yml](../.github/workflows/agent00-stage118-helper-xrefs.yml) | `663bd0eeff8748b9dfbf4cb3df590636b23fd3a7` | 1362 |
| [.github/workflows/agent00-stage119-nvs533.yml](../.github/workflows/agent00-stage119-nvs533.yml) | `c8e37abc286b3d5f8160e23bd6ba9c2145417d85` | 1278 |
| [.github/workflows/agent00-stage122-nvs-api.yml](../.github/workflows/agent00-stage122-nvs-api.yml) | `cadf5a3cc21624f5d60b07c874ddf9bb7f5b2690` | 1914 |
| [.github/workflows/agent00-stage123-journal.yml](../.github/workflows/agent00-stage123-journal.yml) | `1d361929ccf9594dd810447db9aa8bd2e16dcd1c` | 1833 |
| [.github/workflows/agent00-stage124-sequence.yml](../.github/workflows/agent00-stage124-sequence.yml) | `0a9ccfaa41bd786537d0eee1ae59b740fa68d7ee` | 1259 |
| [.github/workflows/agent00-stage125-sequence-event.yml](../.github/workflows/agent00-stage125-sequence-event.yml) | `3f7f88a4d1275ecbd8e3de5b2e9ad0f89231c09e` | 1821 |
| [.github/workflows/agent00-stage126-event-schema.yml](../.github/workflows/agent00-stage126-event-schema.yml) | `a3b80cb81e2f5366c4069876ec5c844ef0de39a6` | 1791 |
| [.github/workflows/agent00-stage127-protocol-delta.yml](../.github/workflows/agent00-stage127-protocol-delta.yml) | `f48c373a66ef9ab294c52c27652651fee344cae0` | 1268 |
| [.github/workflows/agent00-stage128-task-result.yml](../.github/workflows/agent00-stage128-task-result.yml) | `4e320427543ba70f6520366dd33f4078b045b77b` | 1826 |
| [.github/workflows/agent00-stage129-envelope.yml](../.github/workflows/agent00-stage129-envelope.yml) | `4aa4d405017e37c30d23e3fcfbf6db68201fea4c` | 1799 |
| [.github/workflows/agent00-stage130-mqtt-topics.yml](../.github/workflows/agent00-stage130-mqtt-topics.yml) | `62b961c5bc869c6beb8b1183522e5e4915a47664` | 2431 |
| [.github/workflows/agent00-stage131-ota-ack-queue.yml](../.github/workflows/agent00-stage131-ota-ack-queue.yml) | `3eb64129045fa4129df7b1e3ff548f80b4a066f5` | 1797 |
| [.github/workflows/agent00-stage132-mqtt-publish.yml](../.github/workflows/agent00-stage132-mqtt-publish.yml) | `5311bbc4164884168f4f1706931b3f1b17ba490c` | 1959 |
| [.github/workflows/agent00-stage133-mqtt-puback-callback.yml](../.github/workflows/agent00-stage133-mqtt-puback-callback.yml) | `476705035e7a1faa99eadca3a7e66c5acc46d2f1` | 2018 |
| [.github/workflows/agent00-stage133-puback-guard.yml](../.github/workflows/agent00-stage133-puback-guard.yml) | `c79a37519e0df08f1c1d25beba1f8e5967fe1608` | 1248 |
| [.github/workflows/agent00-stage134-mqtt-id-correlation.yml](../.github/workflows/agent00-stage134-mqtt-id-correlation.yml) | `27c239c2b9873e83c0248044cff96daf1aa2d017` | 1913 |
| [.github/workflows/agent00-stage135-puback-sequence-guard.yml](../.github/workflows/agent00-stage135-puback-sequence-guard.yml) | `b9e4d0b638dc60cfcb6b9cff8600ca441f41d054` | 1354 |
| [.github/workflows/agent00-stage136-puback-state.yml](../.github/workflows/agent00-stage136-puback-state.yml) | `8a8430d22b2bb2aaf890bfef4857976122cf2a73` | 1314 |
| [.github/workflows/agent00-stage137-ota-guard-timer.yml](../.github/workflows/agent00-stage137-ota-guard-timer.yml) | `2763629b34d193ebb5142f3e5fa819258198ccc8` | 1894 |
| [.github/workflows/agent00-stage138-journal-puback-clear.yml](../.github/workflows/agent00-stage138-journal-puback-clear.yml) | `08e0ea73897276050a638db746e2207fea417c3a` | 1929 |
| [.github/workflows/agent00-stage139-command-puback-gate.yml](../.github/workflows/agent00-stage139-command-puback-gate.yml) | `b7aeb6dbf0ebad7c19332436e01af6ab967eff5a` | 1362 |
| [.github/workflows/agent00-stage140-nvs-worker-puback.yml](../.github/workflows/agent00-stage140-nvs-worker-puback.yml) | `080cf0c77fe27a464888169dcc6221b743949438` | 1331 |
| [.github/workflows/agent00-stage141-nvs-pending-marker.yml](../.github/workflows/agent00-stage141-nvs-pending-marker.yml) | `eddad464c0653b03bcbd19d82025860373481fbe` | 1368 |
| [.github/workflows/agent00-stage142-v105-image-boundary.yml](../.github/workflows/agent00-stage142-v105-image-boundary.yml) | `2a58fb43136cb082f5b5d3b1e6a366ac3f50f8bb` | 1381 |
| [.github/workflows/agent00-stage99-tls.yml](../.github/workflows/agent00-stage99-tls.yml) | `4ea9512259a657a1b5440fb938d5663e3c81c784` | 2279 |
| [.github/workflows/agent01-parser-research.yml](../.github/workflows/agent01-parser-research.yml) | `d423eb600187a7032b2547cd3fa6710f2e23471e` | 1631 |
| [.github/workflows/agent02-r006-toolchain.yml](../.github/workflows/agent02-r006-toolchain.yml) | `015b834da5ccc4cde151e17f799d4ce85a3bc899` | 2535 |
| [.github/workflows/agent02-r011-sdk-component.yml](../.github/workflows/agent02-r011-sdk-component.yml) | `4df96c7409d6ca93d8d9e690b42decc0d123455a` | 4414 |
| [.github/workflows/agent02-r017-mqtt-component.yml](../.github/workflows/agent02-r017-mqtt-component.yml) | `732b3108c0e84ae1dd3e029e62f3a8129bd01117` | 4133 |
| [.github/workflows/agent02-r019-libc-relocatable.yml](../.github/workflows/agent02-r019-libc-relocatable.yml) | `836e8bb37607be87abef7d8759d46dab64090ed0` | 4864 |
| [.github/workflows/agent02-r024-official-components.yml](../.github/workflows/agent02-r024-official-components.yml) | `afd5e42a07f9fe9f234e459455f8d3f2b7d17944` | 4305 |
| [.github/workflows/agent98-r011-official-toolchain.yml](../.github/workflows/agent98-r011-official-toolchain.yml) | `ef5b422d2347266604f949267452e7fbf0a1bf08` | 3846 |
| [.github/workflows/agent98-r012-sdk-providers.yml](../.github/workflows/agent98-r012-sdk-providers.yml) | `0aefdb929c1cec166b2d88401a432738d282e6bb` | 4974 |
| [.github/workflows/agent98-r014-helper-attribution.yml](../.github/workflows/agent98-r014-helper-attribution.yml) | `93226df83ec93904baaebf9ea8198668aed61bf1` | 2762 |
| [.github/workflows/agent98-r016-retained-relocations.yml](../.github/workflows/agent98-r016-retained-relocations.yml) | `fcbdd3d1a5d559b7d71e598bbb0d80adfece1154` | 2942 |
| [.github/workflows/agent98-r021-numeric-codegen.yml](../.github/workflows/agent98-r021-numeric-codegen.yml) | `9f33e15510e74fc8b54656e8be2f474c11c658dc` | 2676 |
| [.github/workflows/agent98-r023-cross-language-abi.yml](../.github/workflows/agent98-r023-cross-language-abi.yml) | `be1deceb6bc15228df7473e4c22c8e9db12bf10b` | 2776 |
| [.github/workflows/agent98-r034-rounding-codegen.yml](../.github/workflows/agent98-r034-rounding-codegen.yml) | `53c89c8598e87e9a5fdb4b365ebf38c7bde14d7e` | 2680 |
| [.github/workflows/agent98-r035-constant-codegen.yml](../.github/workflows/agent98-r035-constant-codegen.yml) | `27b5b30c75291708a9ea46e2ce843cae5e7aee99` | 2916 |
| [.github/workflows/agent98-r037-closure.yml](../.github/workflows/agent98-r037-closure.yml) | `a47c3dba7e33db27f0e6f0d5d4a0e2fc5dc0eeae` | 2859 |
| [.github/workflows/agent98-r038-wifi-config.yml](../.github/workflows/agent98-r038-wifi-config.yml) | `7492ef11e8c6117004f8e778dc7e4dd1236a885a` | 1471 |
| [.github/workflows/agent98-r039-wifi-archive.yml](../.github/workflows/agent98-r039-wifi-archive.yml) | `8792485b3e115993e8dad594b69572932e7c2ccb` | 1512 |
| [.github/workflows/agent98-r040-wifi-dependencies.yml](../.github/workflows/agent98-r040-wifi-dependencies.yml) | `e2fce6db2009e894720390e88c95883a295ddfef` | 1530 |
| [.github/workflows/agent98-r042-fifo-stack.yml](../.github/workflows/agent98-r042-fifo-stack.yml) | `8c319187ec6ad96f846cce22bac9baa480b9c272` | 2852 |
| [.github/workflows/agent98-r043-memcpy-provider.yml](../.github/workflows/agent98-r043-memcpy-provider.yml) | `2a5dbcf2f3c1113e4a1f8605956394746fb179d6` | 1508 |
| [.github/workflows/agent98-r044-memory-group.yml](../.github/workflows/agent98-r044-memory-group.yml) | `4ea82f92ed81c148080b32e54a186d2fb30772df` | 1496 |
| [.github/workflows/agent98-r048-runtime-stats.yml](../.github/workflows/agent98-r048-runtime-stats.yml) | `13e63220fbce4fd12a591a1156c53c91d273db85` | 1518 |
| [.github/workflows/agent98-r054-descriptor-abi.yml](../.github/workflows/agent98-r054-descriptor-abi.yml) | `193142b3237a9d1650cf97f2925c4c4af6c75f7e` | 1505 |
| [.github/workflows/agent98-r055-vfs-dispatch.yml](../.github/workflows/agent98-r055-vfs-dispatch.yml) | `a2d45f46a2a17300e12ae8b9add6105dbf319a03` | 1509 |
| [.github/workflows/research-models.yml](../.github/workflows/research-models.yml) | `869011693735897b5ce4915a7b53eeee5e8d4dc4` | 7408 |
| [.github/workflows/thermion-usb-flasher-windows.yml](../.github/workflows/thermion-usb-flasher-windows.yml) | `7063d6da76ca3a57b56b74b1991914ae218a7ac9` | 3371 |
| [.github/workflows/usb-flasher-windows.yml](../.github/workflows/usb-flasher-windows.yml) | `d5bdf50211ce60594827d5cacf7156397d9911c6` | 2648 |
| [tools/agent00_tls_probe.cpp](../tools/agent00_tls_probe.cpp) | `72530cd398f5f1529a907255a83b3def3619ead6` | 1414 |
| [tools/analyze_control_flow.cjs](../tools/analyze_control_flow.cjs) | `f05356063502688e10f117ff53836c2b336c5f64` | 7736 |
| [tools/test_auxiliary_message_model.cjs](../tools/test_auxiliary_message_model.cjs) | `6d6f82697aa7cde10722b8043c968579e0b7646e` | 3502 |
| [tools/test_bambulab_lifecycle_model.cjs](../tools/test_bambulab_lifecycle_model.cjs) | `bb6f969e0480cd359109f78ab98fd49e8efb9453` | 6622 |
| [tools/test_bambulab_schema_model.cjs](../tools/test_bambulab_schema_model.cjs) | `ea45bc05f55140992305538f4eac3abe7c69b8b6` | 3974 |
| [tools/test_bambulab_telemetry_model.cjs](../tools/test_bambulab_telemetry_model.cjs) | `f4dc21e3fafbb005d13fedcde3029c871eb70d9f` | 7276 |
| [tools/test_klipper_clock_subscription_model.cjs](../tools/test_klipper_clock_subscription_model.cjs) | `ef57c76881487f198e442415144067e1d140d76a` | 4636 |
| [tools/test_klipper_observation_model.cjs](../tools/test_klipper_observation_model.cjs) | `2e48b97a2c1457969a4ebf44894085bb7145911e` | 3255 |
| [tools/test_klipper_research_model.cjs](../tools/test_klipper_research_model.cjs) | `55647103b5d06e2647c8b3dc32c64e5b5a4b7021` | 5215 |
| [tools/test_klipper_sample_batch_model.cjs](../tools/test_klipper_sample_batch_model.cjs) | `e73bdbf4d31fb9876ef251ff0afeaf65fb49b1a9` | 2730 |
| [tools/test_prusa_integration_metadata.cjs](../tools/test_prusa_integration_metadata.cjs) | `c6ad0149f8df64b7a3eec6a6f4c55197c2955fa7` | 1735 |
| [tools/test_prusa_job_metadata.cjs](../tools/test_prusa_job_metadata.cjs) | `b182456d604fd5c219faeb7c0f233e402dcef659` | 1424 |
| [tools/test_prusa_metadata_model.cjs](../tools/test_prusa_metadata_model.cjs) | `b33ce5c22b1736bc98d6b5aea659d44f65236e34` | 1552 |
| [tools/test_prusa_status_model.cjs](../tools/test_prusa_status_model.cjs) | `d478db35b012054f445be41169bd50f7f7224c4d` | 2684 |
| [tools/test_prusa_version_metadata.cjs](../tools/test_prusa_version_metadata.cjs) | `d5de1039f42c5488c600f10a37370f46258c5d12` | 1978 |
| [tools/test_snapmaker_capability_model.cjs](../tools/test_snapmaker_capability_model.cjs) | `025f9c7f8f8ba83c4f3ac53c48177385aab0f6bd` | 2866 |
| [tools/test_snapmaker_controller_model.cjs](../tools/test_snapmaker_controller_model.cjs) | `82ec7f5921fa300f6f5e330b53fcc0fc461f5c52` | 3665 |
| [tools/test_snapmaker_coverage_model.cjs](../tools/test_snapmaker_coverage_model.cjs) | `26d65b9130b460e820d2ea34f9664ad3b4359efb` | 2906 |
| [tools/test_snapmaker_legacy_status_model.cjs](../tools/test_snapmaker_legacy_status_model.cjs) | `d431528d0666ce1678f1943e890431789d1ddf41` | 3111 |
| [tools/test_snapmaker_module_model.cjs](../tools/test_snapmaker_module_model.cjs) | `2d10ceb7d25d60184ca4626cfb033a5237efc93a` | 3501 |
| [tools/test_snapmaker_original_model.cjs](../tools/test_snapmaker_original_model.cjs) | `1265763069856e9ee80cf81ceb07f60a9ebb8301` | 2535 |
| [tools/test_snapmaker_release_model.cjs](../tools/test_snapmaker_release_model.cjs) | `fa64a513c0514d9358fcd4d413ef8ada23dfee90` | 2191 |
| [tools/test_snapmaker_schema_model.cjs](../tools/test_snapmaker_schema_model.cjs) | `b42347bd3f030392c86f3a8d1eb5677f67c6b9a7` | 2853 |
| [tools/test_snapmaker_u1_model.cjs](../tools/test_snapmaker_u1_model.cjs) | `68d7addb7db2de09bfc84f3803c1513420bede49` | 4018 |
| [tools/thermion_usb_flasher/LICENSE](../tools/thermion_usb_flasher/LICENSE) | `d0f250957d5f66b48c1553c23989cb578011f0fb` | 468 |
| [tools/thermion_usb_flasher/README.md](../tools/thermion_usb_flasher/README.md) | `fdd6ee90eb98c7e5b12924cb28712da245781063` | 1729 |
| [tools/thermion_usb_flasher/README_TR.md](../tools/thermion_usb_flasher/README_TR.md) | `4d4d5ea3b14ecd1bfad8d793e541056ae2fe68ad` | 2218 |
| [tools/thermion_usb_flasher/requirements.txt](../tools/thermion_usb_flasher/requirements.txt) | `c7af27403e22247ff3d407a4cd04524e4fd7f928` | 78 |
| [tools/thermion_usb_flasher/test_flasher.py](../tools/thermion_usb_flasher/test_flasher.py) | `c3e3a25f65ed4f13e2f6fd3567bfbc42e8177487` | 2072 |
| [tools/thermion_usb_flasher/thermion_flasher.py](../tools/thermion_usb_flasher/thermion_flasher.py) | `4f0ca89cc6b6355db8e4996cf9caed8cc415aa84` | 24099 |
| [tools/usb_flasher/.gitignore](../tools/usb_flasher/.gitignore) | `1f519312aa1949c35c1a9b65127ccd42517ea73d` | 39 |
| [tools/usb_flasher/README_TR.md](../tools/usb_flasher/README_TR.md) | `0cea6f200be83d2a6f3f4b9eb45aabf0ca530b82` | 939 |
| [tools/usb_flasher/requirements.txt](../tools/usb_flasher/requirements.txt) | `05ec693ff00e56adc07e86b5d2259373bdb5036c` | 81 |
| [tools/usb_flasher/test_flasher.py](../tools/usb_flasher/test_flasher.py) | `d0dc886b785629cee2197c09882dbee88985a421` | 1120 |
| [tools/usb_flasher/thermion_usb_flasher.py](../tools/usb_flasher/thermion_usb_flasher.py) | `17876227835a546f7082fe587adb75b07af069fe` | 13849 |
| [tools/verify_agent00_adc_arithmetic.py](../tools/verify_agent00_adc_arithmetic.py) | `d09bed672766c6882fb6d54b5597b3f896fed07b` | 4432 |
| [tools/verify_agent00_adc_tables.py](../tools/verify_agent00_adc_tables.py) | `24f2ab77d80c00a004bfe677f44b7fb4e15f633b` | 3458 |
| [tools/verify_agent00_address_provenance.py](../tools/verify_agent00_address_provenance.py) | `09eb94efd94caa55a58cef73e07eee3383b7dda2` | 6334 |
| [tools/verify_agent00_ble_parser.py](../tools/verify_agent00_ble_parser.py) | `469995794d4bacfc7ab663ceaa53175af4a4f1f3` | 5340 |
| [tools/verify_agent00_button_events.py](../tools/verify_agent00_button_events.py) | `2a411d978751dbd57102c31f04e713140cb6a2e8` | 5108 |
| [tools/verify_agent00_cloud_session.py](../tools/verify_agent00_cloud_session.py) | `3d609546df92c951bb9f261e5c70270914bd6a6a` | 6231 |
| [tools/verify_agent00_command_puback_gate.py](../tools/verify_agent00_command_puback_gate.py) | `509d2875396f94afe928036bc50b8adfc63f3eb4` | 7453 |
| [tools/verify_agent00_control_startup.py](../tools/verify_agent00_control_startup.py) | `23614d4c72a16509972fb854962ccc4f057ab372` | 4615 |
| [tools/verify_agent00_dirty_producers.py](../tools/verify_agent00_dirty_producers.py) | `5421eb2090019f5915d79e23ffac9f00b6f3c9ae` | 3835 |
| [tools/verify_agent00_drying_cross_version.py](../tools/verify_agent00_drying_cross_version.py) | `1a521e62a5d04f751add57ac3b08ace69cc4db6b` | 5180 |
| [tools/verify_agent00_drying_material.py](../tools/verify_agent00_drying_material.py) | `c612332c30532ce7b552da73973339eaf9c10c21` | 6860 |
| [tools/verify_agent00_drying_session.py](../tools/verify_agent00_drying_session.py) | `38a8d858f1067b2e3cdd26da3cfee8f01ce52746` | 5855 |
| [tools/verify_agent00_event_schema.py](../tools/verify_agent00_event_schema.py) | `7268e33e21c5d1bff3996ef0c0fb81172179e4b3` | 6359 |
| [tools/verify_agent00_fault_work_gate.py](../tools/verify_agent00_fault_work_gate.py) | `cbe3cb5be56b802e0af6e5b32be767160fdd6f65` | 6109 |
| [tools/verify_agent00_gpio_mirror.py](../tools/verify_agent00_gpio_mirror.py) | `b0b872eff3c7f5a7db561fee2960d08c8324667d` | 5501 |
| [tools/verify_agent00_gpio_service.py](../tools/verify_agent00_gpio_service.py) | `b9e442b947619322263975bbbf4192ba340bb321` | 4674 |
| [tools/verify_agent00_heap_aggregate.py](../tools/verify_agent00_heap_aggregate.py) | `4838a83ddb47f7c5b0e0c459211337c964a155e0` | 1231 |
| [tools/verify_agent00_heap_diagnostic_accounting.py](../tools/verify_agent00_heap_diagnostic_accounting.py) | `f82a886aa7b3a3cce180c07204efef9c55eb12f7` | 981 |
| [tools/verify_agent00_heap_monitor_lifetime.py](../tools/verify_agent00_heap_monitor_lifetime.py) | `0d68b17bb4d8606969526e20c9de3dda1a3fbbd9` | 1121 |
| [tools/verify_agent00_heap_telemetry.py](../tools/verify_agent00_heap_telemetry.py) | `2fa4fe8ea11f6de4db75cef383401ead65da8efc` | 6307 |
| [tools/verify_agent00_journal_layout.py](../tools/verify_agent00_journal_layout.py) | `0f3bb6423dce4a777882b0f6aaeb377a27dafd25` | 7614 |
| [tools/verify_agent00_journal_puback_clear.py](../tools/verify_agent00_journal_puback_clear.py) | `d770617471221ea8ce779c9c254c879fad385fca` | 8938 |
| [tools/verify_agent00_legacy_profile.py](../tools/verify_agent00_legacy_profile.py) | `651a8586e98a2fbcc96ffe65b881d76478513503` | 4693 |
| [tools/verify_agent00_legacy_report.py](../tools/verify_agent00_legacy_report.py) | `e7ae7b30ce8d3eca2cc2ad9f67c23beac25f398e` | 5535 |
| [tools/verify_agent00_local_action.py](../tools/verify_agent00_local_action.py) | `1d9eb2ceea01b54b8700f9681282607906ca6936` | 5144 |
| [tools/verify_agent00_mode_recovery.py](../tools/verify_agent00_mode_recovery.py) | `98ce25a2c186e14715fb9e7b9d90ed1d037b8a36` | 6011 |
| [tools/verify_agent00_mode_restore.py](../tools/verify_agent00_mode_restore.py) | `a4b7b22f7212821b435635e0ce4114168b24d7bf` | 6186 |
| [tools/verify_agent00_mqtt_fragment_lifecycle.py](../tools/verify_agent00_mqtt_fragment_lifecycle.py) | `36eb6796b4da6b7aef3c2fe2726f64df27093974` | 5791 |
| [tools/verify_agent00_mqtt_id_correlation.py](../tools/verify_agent00_mqtt_id_correlation.py) | `be4c4b69daaa8d1fa8d2e2e133a307fdf860870c` | 6895 |
| [tools/verify_agent00_mqtt_puback_callback.py](../tools/verify_agent00_mqtt_puback_callback.py) | `d58d8bdcef5e2fdd8d96cec472839c7372e9d4d9` | 6470 |
| [tools/verify_agent00_mqtt_reconnect.py](../tools/verify_agent00_mqtt_reconnect.py) | `8ac0f2191a7330f6a2906d33ac2240d6af5b0578` | 7905 |
| [tools/verify_agent00_mqtt_tls.py](../tools/verify_agent00_mqtt_tls.py) | `93ee2a309024c0f6eaa2817c02b7137e74a6e12a` | 4977 |
| [tools/verify_agent00_mqtt_topic_namespace.py](../tools/verify_agent00_mqtt_topic_namespace.py) | `91dfe564016a9b75b2b3188d7a53bd7429462ae9` | 7111 |
| [tools/verify_agent00_notification.py](../tools/verify_agent00_notification.py) | `e09bf938f3fbf86cbd6a18d54f4f6be2b0738426` | 4437 |
| [tools/verify_agent00_nvs_533.py](../tools/verify_agent00_nvs_533.py) | `a9d00d23b730ee87c53592d85cb1867b739c7890` | 7070 |
| [tools/verify_agent00_nvs_blob_transaction.py](../tools/verify_agent00_nvs_blob_transaction.py) | `85db12ee98b84929ede814842ce9a02bcd349a86` | 4071 |
| [tools/verify_agent00_nvs_fault_model.py](../tools/verify_agent00_nvs_fault_model.py) | `bd55e5ab5f366f87cbfad98509fe1666b148180b` | 4918 |
| [tools/verify_agent00_nvs_migration.py](../tools/verify_agent00_nvs_migration.py) | `e969b8cf09a3f7c6ae62ae5cbefa798c52b278d9` | 3960 |
| [tools/verify_agent00_nvs_pending_marker_sweep.py](../tools/verify_agent00_nvs_pending_marker_sweep.py) | `e2fa2a7ab0d974e51e2d842814d34908b34f7f98` | 8582 |
| [tools/verify_agent00_nvs_schema.py](../tools/verify_agent00_nvs_schema.py) | `10b66b7032575eef674216b58ad162c33733b795` | 4672 |
| [tools/verify_agent00_nvs_worker_puback.py](../tools/verify_agent00_nvs_worker_puback.py) | `3e3118c4ee834131c449d4fc9b25b089052b4eec` | 8357 |
| [tools/verify_agent00_observation_acceptance.py](../tools/verify_agent00_observation_acceptance.py) | `948a105817fe1e6c75ae5aa22d1e39f608bf2dad` | 1679 |
| [tools/verify_agent00_observation_order.py](../tools/verify_agent00_observation_order.py) | `49b84988fd78595e6e584730dd2cf9d8951b04fd` | 2311 |
| [tools/verify_agent00_ota_ack_queue.py](../tools/verify_agent00_ota_ack_queue.py) | `fe0b3cf7b6c5b9ed35e75e93accc281913896946` | 8371 |
| [tools/verify_agent00_ota_envelope.py](../tools/verify_agent00_ota_envelope.py) | `6c3edb2de86154c53aa937dd0a7c9c8d7c0a8976` | 8606 |
| [tools/verify_agent00_ota_generation_delta.py](../tools/verify_agent00_ota_generation_delta.py) | `d0c0014cc12b08912667677c616d6297b5b3744f` | 2636 |
| [tools/verify_agent00_ota_guard_timer.py](../tools/verify_agent00_ota_guard_timer.py) | `87bd28ac69473322778c31eb996c9d37daf6997b` | 9817 |
| [tools/verify_agent00_ota_journal_helper_xrefs.py](../tools/verify_agent00_ota_journal_helper_xrefs.py) | `d407e133217990671476461c340b51af643a2415` | 3917 |
| [tools/verify_agent00_ota_journal_order.py](../tools/verify_agent00_ota_journal_order.py) | `c463f4541447b0c1933a61a6f248a0ee0fe43348` | 2964 |
| [tools/verify_agent00_ota_mqtt_publish.py](../tools/verify_agent00_ota_mqtt_publish.py) | `0d41eb84071fcaa6e19656ad26f1ce0b75eb970c` | 6151 |
| [tools/verify_agent00_ota_nvs_api_binding.py](../tools/verify_agent00_ota_nvs_api_binding.py) | `cf25a851496e6db2cd8a65b75bbb3dc2246f9624` | 9840 |
| [tools/verify_agent00_partition_boundary.py](../tools/verify_agent00_partition_boundary.py) | `bb98c30564e2c42e8ac818e7f9e899c582488518` | 2606 |
| [tools/verify_agent00_puback_guard.py](../tools/verify_agent00_puback_guard.py) | `baf06715819454936a3bee9c812387766705e881` | 4610 |
| [tools/verify_agent00_puback_sequence_guard.py](../tools/verify_agent00_puback_sequence_guard.py) | `744374bb00e6cd4314a5a1e55dfc800c6357319c` | 4486 |
| [tools/verify_agent00_puback_state.py](../tools/verify_agent00_puback_state.py) | `554c2ad697f84d0b07740d69fc3e7f0420ee162d` | 4521 |
| [tools/verify_agent00_record_ownership.py](../tools/verify_agent00_record_ownership.py) | `6d0c4373c54716976b96bd396170c48c6f8ada98` | 5512 |
| [tools/verify_agent00_restart_output.py](../tools/verify_agent00_restart_output.py) | `57caf3655f483b0db720ed3522aab95dba7644ce` | 5774 |
| [tools/verify_agent00_sensor_publication.py](../tools/verify_agent00_sensor_publication.py) | `2e32a20b8736064b943b03f5c6c515fc0bb4f299` | 5223 |
| [tools/verify_agent00_sequence_event_trace.py](../tools/verify_agent00_sequence_event_trace.py) | `4b600f0912fc9acb32ebdce7a296be93376063ab` | 5227 |
| [tools/verify_agent00_sequence_reservation.py](../tools/verify_agent00_sequence_reservation.py) | `10e0182eeff6729bcc7ab2788b7ab32205d2d01f` | 6303 |
| [tools/verify_agent00_source_freshness.py](../tools/verify_agent00_source_freshness.py) | `d35ae65e43a266898fe722774c3f035506f0800c` | 6915 |
| [tools/verify_agent00_sram_budget.py](../tools/verify_agent00_sram_budget.py) | `02835239202f2c0ff8adada76ac156159110f5ff` | 3031 |
| [tools/verify_agent00_startup_requests.py](../tools/verify_agent00_startup_requests.py) | `cda3d88c3e7baa747a1bf3e0fd889f8eadf6ba12` | 4059 |
| [tools/verify_agent00_target_stack.py](../tools/verify_agent00_target_stack.py) | `ea7642dd3d36759b301ee6a5ee83e757d0ae3650` | 2922 |
| [tools/verify_agent00_target_tls.py](../tools/verify_agent00_target_tls.py) | `4bcf93104431b880908e78ab9c6051692e7e2707` | 2732 |
| [tools/verify_agent00_task_creation.py](../tools/verify_agent00_task_creation.py) | `1cffddc31238ef487373f255c30dafdaeb85b0c2` | 7570 |
| [tools/verify_agent00_task_reclaim.py](../tools/verify_agent00_task_reclaim.py) | `e43c03b80a9d4d0f41465f82116caeaa5b609c3a` | 6203 |
| [tools/verify_agent00_task_result_schema.py](../tools/verify_agent00_task_result_schema.py) | `658063f554d1eb6a55dc2b5fcfcba268e55584cd` | 7504 |
| [tools/verify_agent00_thermal_fault.py](../tools/verify_agent00_thermal_fault.py) | `6a81b4065e9ade782a867c115cbe2ba0032afa4f` | 4298 |
| [tools/verify_agent00_tls_first_use_model.py](../tools/verify_agent00_tls_first_use_model.py) | `135672b0be7822dea4f61f37b11fec1e63d2a865` | 1334 |
| [tools/verify_agent00_tls_provider.py](../tools/verify_agent00_tls_provider.py) | `52a4179bd594314ec0b9f5d8c4965aa1e299346f` | 5533 |
| [tools/verify_agent00_tls_return_flow.py](../tools/verify_agent00_tls_return_flow.py) | `05428406a1db0ffb68e6f491a3e33e83f0df3417` | 4746 |
| [tools/verify_agent00_update_admission.py](../tools/verify_agent00_update_admission.py) | `137e7d874480567a14e8f5dd39a5fc9ba75831de` | 3480 |
| [tools/verify_agent00_v105_image_boundary.py](../tools/verify_agent00_v105_image_boundary.py) | `72993f86022937b73c565ee77d563b852c6111e1` | 2068 |
| [tools/verify_agent00_websocket_lifetime.py](../tools/verify_agent00_websocket_lifetime.py) | `6b3356515c97012a517d8b2a9fca3f2a93022c32` | 4962 |
| [tools/verify_agent00_websocket_shutdown.py](../tools/verify_agent00_websocket_shutdown.py) | `7749560b81e43fe985c58434e8183be0133ddd67` | 4754 |
| [tools/verify_images.py](../tools/verify_images.py) | `da9fb740e3812a4939fbcd5b51c7f42b4eda52d8` | 2471 |
| [tools/verify_primary_fingerprints.py](../tools/verify_primary_fingerprints.py) | `59ca5eefb7c75d7664a3883b2316a05edba02e25` | 4146 |
| [tools/verify_related_images.py](../tools/verify_related_images.py) | `92028741982e24d9269cd53dd90205246af12cdc` | 2606 |

## P. Revision 08 audit result and limitations

- Input master: 1636 lines; 359 Markdown files screened against direct path mentions; 211 lacked direct textual path matches (including reports already reachable through subordinate catalogues). This is a conservative navigation audit, not a count of missing scientific findings.
- Agent 00: 131 previously non-direct root reports/catalogues covered by thematic register, 129 with existing research-index summary lines; remaining 2 use bounded source-specific fallback. Primary catalogue and supplement are integrated as historical summaries.
- Agent 98: separate 51-stage source screen retained; R-stage technical synthesis and 61 historical summary entries added; RP closure and recovery incident included. Agent 01/02/99 detailed existing sections retained, with canonical sources and evidence identities. All 909 research paths indexed exactly once in Section N, with 175 tool/workflow paths in O.
- No independent test replay, exhaustive line-by-line reread of 909 raw files, new reverse engineering, firmware implementation, licensing approval or safety acceptance occurred in this editorial audit. No original evidence removed. Overlap between historical summary layers is traceability, not new distinct findings; do not total heterogeneous counts. Full raw artifacts are linked rather than copied into the master. Targeted research stays closed absent a concrete new gap.
