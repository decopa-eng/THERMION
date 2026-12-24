# THERMION — AGENT 01 | Systematic Research and Evidence Catalogue

**Date:** 24/12/2026 · **Scope:** BIGTREETECH auxiliary products, Bambu Lab, Klipper/Moonraker, Snapmaker, Prusa.  
**Document:** THM-A01-RESEARCH · **Revision:** 04 · **Status:** Targeted source discovery complete.  
**Source snapshot:** `84f76e57816c180acc6a550666f0fc413a89d5f7` · **Author:** AGENT 01.  
**Status audit snapshot:** `dd491d87842664669df505ace09aa6522bf5255f` · **Previous revision:** [Revision 03](https://github.com/decopa-eng/THERMION/blob/f0f64affc067ffb17e5fffa4c37207cc59fef34f/research/agent01/CONSOLIDATED-RESEARCH.md).  
This document is the canonical consolidated reading point for AGENT 01 research. The identities of 36 source reports and 84 related JSON evidence files were checked against the repository tree during consolidation. Consolidation and translation are not new experiments, new reverse engineering or transfer of manufacturer code. Pinned links to original reports and machine-readable evidence remain in the archive index; original files are not deleted. The separate AGENT 00/02 workstreams retain their ownership. Shared primary-device references in early auxiliary research are historical context only.

## Reading guide

| Section | Contents | Record family |
|---|---|---|
| [1](#a01-section-1) | Status, scope and evidence classes | A01-STATUS |
| [2](#a01-section-2) | Shared, deduplicated principles | A01-ORTAK |
| [3](#a01-section-3) | BIGTREETECH auxiliary research | A01-BTT |
| [4](#a01-section-4) | Bambu Lab | A01-BBL |
| [5](#a01-section-5) | Klipper / upstream Moonraker | A01-KLP |
| [6](#a01-section-6) | Snapmaker / U1 | A01-SMK |
| [7](#a01-section-7) | Prusa | A01-PRU |
| [8](#a01-section-8) | Test ledger and conflict resolution | A01-VER |
| [9](#a01-section-9) | Requirements traceability and open-item ledger | A01-GAP |
| [10](#a01-section-10) | Immutable source archive | A01-ARCH |

**Record template:** stable identifier · topic · evidence class · related shared principle · primary research record · finding and limitation. Each record groups related observations; record count is not a count of distinct defects. New records must not renumber existing identifiers. Section 8 defines canonical aggregate test counts. Section 9 classifies current open items; historical documents retain their original status. A01-ORTAK identifiers remain unchanged as stable keys.

<a id="a01-section-1"></a>

## 1. Status and evidence classes

| Workstream | Targeted source research | Actual interoperability |
|---|---|---|
| BIGTREETECH auxiliary products | Complete (selected sources) | Unverified |
| Bambu Lab | Complete | Unverified |
| Klipper/Moonraker | Complete | Unverified |
| Snapmaker | Complete | Unverified |
| Prusa | Complete (targeted source scope) | Unverified |

Evidence classes: **STATIC** = observation from pinned source, metadata or file identity; **SYNTHETIC** = independent model/host experiment result; **FIELD REPORT** = third-party issue report; **CANDIDATE** = potential defect observed in source but not reproduced in the complete application; **OPEN** = missing verification. Repository names, blob counts, hash matches, release tags, merged pull requests and passing synthetic tests are distinct forms of evidence. None alone certifies actual printer support or physical safety.

**Latest verified record:** 868/868 passing records in 22 synthetic model files; 288 distinct cases passed in both configurations of a separate Bambu host experiment. Overlapping subtotals must not be added. See Sections 8 and 9. **GitHub writes are operational; the historical Prusa stage 02 archive gap is tracked separately (A01-GAP-01).**

<a id="a01-section-2"></a>

## 2. Deduplicated shared technical findings

Recurring principles are stated once. Manufacturer-specific observations remain in Sections 3–7. The A01-ORTAK identifiers classify research, not newly approved product requirements.

| ID | Shared topic | Consolidated research principle |
|---|---|---|
| A01-ORTAK-01 | Identity and version | Keep manufacturer, model, raw firmware label, server or bridge version, actual device identity, active tool and module separate. Catalogue and discovery metadata do not establish an authorized device connection. |
| A01-ORTAK-02 | Observation validity | Missing fields, explicit nulls, invalid numbers, unsupported features, genuine zeros and stale data have distinct meanings. UI defaults are not measurements. |
| A01-ORTAK-03 | Time provenance | Network receipt time, remote event time and physical sample time differ. Partial updates do not refresh omitted fields; silence is not a valid measurement. |
| A01-ORTAK-04 | Session and integrity | Connection epoch, complete baseline, response correlation, change notification, disconnection and reconnection are separate events. Incomplete or unsuccessful responses are not valid published data. |
| A01-ORTAK-05 | Thermal source identity | Nozzle, bed zone, board, dryer, ambient and actual chamber air are not interchangeable; targets, estimates and measurements differ. Fan request, PWM, RPM and actual airflow are not equivalent. |
| A01-ORTAK-06 | State and job | Job, machine, UI, maintenance, upgrade and accessory states occupy separate namespaces. Unknown state is neither confirmed safe idle nor heating authority. |
| A01-ORTAK-07 | Resource cost | Buffers, queues, parsing depth, storage and timing bounds require independent measurement; host experiments do not establish ESP32 RAM/CPU results. |
| A01-ORTAK-08 | Authorization and security | CRC/checksum, reachability, open ports and connection flags do not authenticate identity. Authorized read-only observation only; manufacturer access controls remain intact. |
| A01-ORTAK-09 | Independent safety | Network telemetry is context, not a substitute for calibrated local sensing, independent protection or physical validation. No manufacturer control coefficients, GPIO mappings, safety thresholds or code are adopted. |
| A01-ORTAK-10 | Evidence level | Catalogue, source, issue report, merge, published release, installed device and measured physical behavior are distinct evidence levels. Corroboration is not a new defect or test. |

Source and requirements trace: [research/agent01/traceability-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md) · [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md). Official draft requirements and P0 statuses remain unchanged.

<a id="a01-section-3"></a>

## 3. BIGTREETECH auxiliary ecosystem

### 3.1 Archive, integrity and provenance

<a id="a01-btt-01"></a>

#### A01-BTT-01 — Organization scope

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-10 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

- The organization catalogue contains 195 distinct names, not file-level coverage. Additional screening includes 38 selected tree requests (37 completed trees and one empty repository) and a separate KNOMI firmware branch.
<a id="a01-btt-02"></a>

#### A01-BTT-02 — Image integrity and archive exception

**Evidence:** STATIC / OPEN · **Shared principle:** A01-ORTAK-10 · **Reference:** [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md).

- The initial 36 auxiliary application images totaled 53,160,624 bytes; the 30 missing SHA-256 calculations were subsequently completed. Fifteen additional images brought the shared historical archive to 57 distinct applications and 87,146,896 bytes: 51 auxiliary and six primary. XOR and embedded SHA-256 matched 57/57, strict image-end boundaries 56/57. The six primary images belong to AGENT 00 and are not counted again.
- The unexplained 5,840 trailing bytes in PandaSensePro 01.00.00.00 form a separate exception. Prefix digest matches; file signature, publisher identity and purpose of the trailing data remain unverified.
- Two combined recovery containers total 3,176,800 bytes; embedded applications match earlier archived applications or verified prefixes and are not new applications. A partition table does not verify physical flashing or rollback. Six release-only packages remain metadata-only.
<a id="a01-btt-03"></a>

#### A01-BTT-03 — Auxiliary code overlap

**Evidence:** STATIC / inference limitation · **Shared principle:** A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

- Directional 64-byte sampling includes SDK code: of 13,855 eligible blocks, 5,548 (40.04%) matched any of five auxiliary references, 8,307 (59.96%) matched none and 791 (5.71%) matched all five. Final multi-candidate algorithm: RGB 5,526, Jetpack 4,570, Lux 4,564, Lungs 1,285, Alarm 866 matches; supersedes RGB 5,525/Jetpack 4,569. These percentages are neither functional equivalence nor the manufacturer-specific application-code proportion.
- RGB Controller on the same C3/IDF5.1.4 combination is the strongest observed reference, followed by Jetpack V2 and Lux RGB. Cooler and Aura variants show lower overlap. No PCB mapping or thermal-control authority follows from this.

### 3.2 Relevant sources and distinctions

<a id="a01-btt-04"></a>

#### A01-BTT-04 — Functional boundaries of auxiliary products

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-09 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

Vent, Lungs, Status and Knomi network/OTA/UDP/MQTT traces were examined; Vent documentation describes UDP/SSDP discovery. PandaPWR documentation describes command identity, full/partial state and integrity metadata. Bifrost broker traces do not establish a mandatory broker. SensePro schematics and Moonraker sensor mappings do not establish Breath hardware. PandaTouch IDF/PlatformIO display templates are not complete commercial firmware. The KNOMI Arduino firmware branch is open source, but correspondence to current PandaKnomi images remains unverified; separate Moonraker, Wi-Fi, mDNS, OTA, EEPROM and SHT4x functions were examined. Marlin/Klipper thermal supervision, AsyncElegantOTA error states and Pop Station Mini configuration consistency are conceptual references; hardware-specific and automatic-restart behavior is not transferred.

<a id="a01-btt-05"></a>

#### A01-BTT-05 — Asset compression and resource cost

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07 · **Reference:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

Historical GZIP UI calculations: Status plain HTML 283,033 B versus compressed asset 62,952 B, difference 220,081 B; net image difference 205,440 B. Primary Breath 1.0.4→1.0.5 asset difference 170,635 B / image difference 171,216 B (99.66%), historical context only. Independent precompressed streaming assets were studied conceptually; no target heap/CPU measurement.

<a id="a01-btt-06"></a>

#### A01-BTT-06 — Upstream comparison

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07, A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md).

| Fork (at observation) | Ahead | Behind | Research result |
|---|---:|---:|---|
| RepRapFirmware | 1 | 5379 | Selected heater-modeling and independent-supervision concepts |
| Moonraker | 0 | 953 | Protocol behavior; no fork implementation transferred |
| ESP-Protocols | 1 | 673 | Older close-error patch; comparison with later upstream fixes, not runtime equivalence |
| FluidNC | 0 | 914 | Streaming assets and task architecture, not C3 resource measurement |

<a id="a01-btt-07"></a>

#### A01-BTT-07 — Field reports and independent test model

**Evidence:** FIELD REPORT / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04, A01-ORTAK-07 · **Reference:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

Issue #31 reports success at 1536 B and failure at 1792 B; exact boundary unverified. #32 reports successful AP reconnection; #39 mentions support-assisted rollback without a verified package/procedure. Twelve semantically equivalent 316–8192 B ASCII JSON inputs; 56/56 independent model cases. No actual WebSocket, device or hardware test.

<a id="a01-btt-08"></a>

#### A01-BTT-08 — Boundary of primary protocol research

**Evidence:** STATIC / OPEN · **Shared principle:** A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Reference:** [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

Historical primary-protocol reference: earlier 1.x MQTT, HA entity and Moonraker field inventory and 04.x BLE/BIQU Hub differences do not establish physical fault behavior. Proposed S01–S20 verification scenarios were not executed and must not be added to the test total.

Evidence: [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) · [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) · [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) · [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) · [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) · [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

<a id="a01-section-4"></a>

## 4. Bambu Lab

### 4.1 Scope and capability matrix

<a id="a01-bbl-01"></a>

#### A01-BBL-01 — Catalogue and model capabilities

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

### 4.2 Telemetry and version differences

<a id="a01-bbl-02"></a>

#### A01-BBL-02 — Telemetry sources and state schema

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Reference:** [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md).

- Legacy chamber and newer packed chamber/bed fields were examined together; desktop application prioritizes newer fields. The independent model rejects conflicting same-frame observations. Nozzle identity, chamber, bed, fan gear/airduct and dryer are distinct. Fan gear is not physical RPM. HMS four-part attr and code/severity use separate namespaces; unknown severity remains unknown.
<a id="a01-bbl-03"></a>

#### A01-BBL-03 — Full state, delta and session

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md).

- push_status full/delta baseline and recovery paths differ; missing fields may be inherited from an older snapshot. Recovery-failure counter and resynchronization are visible in source; actual transport ordering guarantees are not assumed. Numeric states 0–11 differ from legacy text labels; completion, error, stop and transitions are distinct.
<a id="a01-bbl-04"></a>

#### A01-BBL-04 — Readiness and receipt time

**Evidence:** CANDIDATE / isolated arithmetic · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- **CANDIDATE:** v01.10.02.64, v02.00.00.95 and pinned Studio source contain inconsistent elapsed-time subtraction direction and microsecond/millisecond comparison in is_info_ready. Isolated arithmetic was verified, not a reproduced full-application fault. parse_json may update receipt time before data validation. Consolidated under shared principles 02–04.
<a id="a01-bbl-05"></a>

#### A01-BBL-05 — Connection and authorization

**Evidence:** STATIC / FIELD REPORT · **Shared principle:** A01-ORTAK-04, A01-ORTAK-08 · **Reference:** [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json).

- Historical desktop connection intervals of 30/15/3/5 seconds are not physical safety time limits. Supported monitoring and manufacturer permissions remain intact. Five field reports in stage 02 distinguish discovery, authorized connection, data baseline and video capability.
<a id="a01-bbl-06"></a>

#### A01-BBL-06 — HMS resource inventory

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-07 · **Reference:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- HMS inventory: 378 files / 214,358,669 B (149 JSON, 228 PNG, one JPG). Three JSON files were read for shape/metadata; dictionary contents were not imported. Desktop localization assets, including the Turkish dictionary, are not transferred to the embedded target.

### 4.3 Host prototype

<a id="a01-bbl-07"></a>

#### A01-BBL-07 — C++23 host projection experiment

**Evidence:** SYNTHETIC / HOST · **Shared principle:** A01-ORTAK-02, A01-ORTAK-07 · **Reference:** [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

Independent C++23 limited-ASCII complete-buffer projection; cJSON and jsmn licensing, allocator and token sources reviewed conceptually without dependency selection. Research bounds: 32 KiB input, depth 12. Not general JSON, Unicode, unknown duplicate-key rejection, streaming parsing, new packed fields, MQTT/TLS or freshness implementation. 288 distinct cases passed in both ASan/UBSan and optimized GCC13.3 builds; 6×10,000 host experiments. Output 24 B, parser 48 B; compiler stack estimates 96/240/32/96 B for separate functions, excluding input buffer and full call stack. No target resource-saving claim.

Evidence: [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) · [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) · [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) · [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) · [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

<a id="a01-section-5"></a>

## 5. Klipper and Moonraker (upstream)

### 5.1 Sources and thermal architecture

<a id="a01-klp-01"></a>

#### A01-KLP-01 — Source provenance and thermal layers

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-05, A01-ORTAK-09, A01-ORTAK-10 · **Reference:** [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md).

Two repositories with 7,987 listed blobs; BIGTREETECH Klipper fork 797 behind, zero ahead in selected upstream comparison. Forty-one source references / 36 distinct paths matched pinned trees, not a full content/semantic audit. Host regulation, heat-rise/error supervision, MCU interval control and scheduled outputs are separate layers. PID derivative/integral limiting, Steinhart-Hart/beta and ADC interpolation reviewed conceptually without transferring calibration or coefficients. A watchdog task is not an independent hardware thermal cutout.

<a id="a01-klp-02"></a>

#### A01-KLP-02 — Observation and numerical-precondition candidates

**Evidence:** CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-07 · **Reference:** [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md).

**Deduplicated static candidates:** (a) stale get_temp may return zero while get_status exposes cached values, potentially affecting heater_fan; (b) truthiness may omit an exact-zero aggregate; (c) ADC reference difference/calibration slope has a nonzero-divisor precondition; (d) host-temperature exceptions may leave cached zero and stop the timer; (e) controller_fan callback count differs from elapsed time; (f) pulse/tachometer and scheduled-output queue bounds/age remain uncertain; (g) isolated amplitude/period arithmetic preconditions in PID calibration. Not reproduced full-application faults. References: klipper-01–04.

### 5.2 Protocol and time

<a id="a01-klp-03"></a>

#### A01-KLP-03 — Native API and Moonraker subscription

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md).

Native Klipper Unix-socket ETX JSON framing differs from Moonraker WebSocket/HTTP object queries. Request-ID responses may arrive out of order; changed fields, explicit null and full queries differ. Event time is remote monotonic, not physical sample time. Current Moonraker reference describes persistent WebSocket/Unix subscriptions, replacement of previous subscription and cancellation with an empty object; historical HTTP-associated connection notes do not establish current HTTP subscription support. Selected upstream path obtains a new query and filters for the caller; cache exclusions do not erase the caller result. U1 difference recorded once in Section 6.3.

<a id="a01-klp-04"></a>

#### A01-KLP-04 — MCU time, samples and job metadata

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Reference:** [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md).

MCU scheduling/shutdown and 32-bit clock/sequence wrap distinguish half-range ambiguity, reset and rollover. ADC batched sample time, count, overflow and bulk-queue session reset are separate; command acknowledgment does not guarantee reverse-direction sample delivery. Native regression harness requires dictionary/platform tooling and was not executed. Print_stats depends on virtual_sdcard configuration; idle_timeout activity is not a print job, and layer fields are optional. Sensor extrema are since host start, not a time-window statistic. Normalized fan speed and tachometer RPM differ; RPM is null without configured tachometer. 190/190 synthetic records; no actual network/target test.

Evidence: [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) · [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) · [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) · [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-6"></a>

## 6. Snapmaker

### 6.1 Model and interface families

<a id="a01-smk-01"></a>

#### A01-SMK-01 — Inventory and model families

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

### 6.2 SACP/SSTP and module observations

<a id="a01-smk-02"></a>

#### A01-SMK-02 — Protocol and temperature-source distinction

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-08 · **Reference:** [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md).

SACP documentation and TS/Java receivers compared with J1/Artisan controller records. The 13-byte SACP header differs from older 8-byte SSTP header; length/checksum/integrity contracts are separate. Scaled-integer temperatures, signed/unsigned target differences and zone/extruder identities pinned in source; no actual packet/ABI validation. Internal SM2 bus uses high-byte-first and tenths-scale measurement; not LAN protocol. J1 has one bed zone with signed target; Artisan conditional second zone, unsigned target and mode suffix. J1 hotend subscription reports each nozzle separately. Placeholder zero without enclosure measurement support is not a measurement. Drybox and motherboard temperatures are distinct sources.

<a id="a01-smk-03"></a>

#### A01-SMK-03 — Framing and result-processing candidates

**Evidence:** CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-04, A01-ORTAK-07, A01-ORTAK-08 · **Reference:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

**CANDIDATE groups:** TS/Java request sequence bounds and zero-ID selection differ; decoding before result gate, unmatched ACKs, bounded time/capacity evidence and pending cleanup remain uncertain. Potential missing minimum-length guard in Java screen receiver; Cura plugin candidates concern integrity checking, fragmented reads and duplicate dispatch conditions. Untested source-level possibilities, not reproduced protocol faults or vulnerability claims. CRC is not authorization. Detailed source identities/data formats are in stage 01/02/04/09 evidence.

<a id="a01-smk-04"></a>

#### A01-SMK-04 — Legacy module and screen states

**Evidence:** STATIC / CANDIDATE · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Reference:** [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md).

SM2 screen coarse status 0 folds multiple states together; 3/4 supply work/pause context; responses may be suppressed during upgrades. Conditional second-nozzle field writing is a candidate. Luban defaults to extruder/IDEX and first bed zone; missing right nozzle converted to zero, module key/index confusion and repeated module arrays are static candidates. Shared ID13/revision heuristics are not device-capability proof. MotherBoardTemperatureInfo reparse/shared mutable reference is a candidate. Fan and door are separate; feedback/sentinels and asymmetric door-validation ranges examined without adopting manufacturer physical settings.

### 6.3 U1 differences (combined with upstream evidence)

<a id="a01-smk-05"></a>

#### A01-SMK-05 — Scope of U1 variants

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md).

Among 161 selected Klipper Python paths, 24 matched, 103 had different blobs, 34 absent from comparison tree. Among 39 Moonraker paths, eight matched, 26 differed, five absent. GitHub fork metadata false; ancestry unproven. U1 machine_state has 15 distinct numeric states, separating job/maintenance/action; purifier preheat/cooling/hot-chamber and optional external sensor/RPM distinct. ADC current None and calibration metadata do not verify physical power. Stale-temperature/zero behavior is covered by shared principles 02–03, not counted again against Klipper.

<a id="a01-smk-06"></a>

#### A01-SMK-06 — U1 cache and missing fields

**Evidence:** STATIC / FIELD REPORT / CANDIDATE · **Shared principle:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Reference:** [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md).

**Single consolidated cache finding:** covered U1 subscription may return older cached fields with latest global eventtime; config/settings exclusions may cause missing fields. Selected upstream path obtains a new query. U1 issue #5 supports the conditional mechanism as a field report, not reproduced failure. Stage 03, stage 06 and Moonraker contract review corroborate the same finding. Job disconnect→error and string-identity comparison are candidates; system/motion exception namespaces distinct. Fluidd ordinary-update coalescing may leave final pending update waiting without new messages; chart/default, monotonic and wall-clock semantics differ. Missing RPM documentation does not establish runtime RPM absence.

### 6.4 Original, field reports and release metadata

<a id="a01-smk-07"></a>

#### A01-SMK-07 — Original connection path and field evidence

**Evidence:** STATIC / FIELD REPORT / CANDIDATE · **Shared principle:** A01-ORTAK-01, A01-ORTAK-04, A01-ORTAK-08, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md).

Luban 4.8.2→4.9.0 detector-path change established; timeout binary fallback, short markers and completion are static candidates. Causality of regression #2435 unproven. Port opening, protocol hint and application readiness differ. Numerical validation in Marlin text parser is a candidate; startup/close command sequences not transferred. DHCP/name and model advertisement are not definitive identity. Ten field reports (#1824, #2382, #2435, #2467, #2189, J1 #1, Artisan #1, U1 Moonraker #5, U1 Klipper #15/#18). Preview/live, missing/zero ETA, permission denial/transient connection errors remain distinct. Normal U1 control-binary/PIN authorization preserved.

<a id="a01-smk-08"></a>

#### A01-SMK-08 — Release metadata and documentation limits

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-10 · **Reference:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

EN/CN metadata agreement: Artisan V2.8.1_20260626, SM2 V1.21.0_20260213, J1 V2.8.0_20251217. Release metadata is neither binary nor minimum-support proof. Toolhead/firmware metadata and conditional temperature reporting examined. Luban-test: 26 selected paths, nine identical, 17 different, zero unique. 333/333 synthetic model records; no actual network, serial, ABI or device validation.

Evidence: [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) · [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) · [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) · [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) · [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) · [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) · [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) · [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) · [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-7"></a>

## 7. Prusa

### 7.1 Provider distinctions and scope

<a id="a01-pru-01"></a>

#### A01-PRU-01 — Catalogue and provider distinctions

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

### 7.2 API, identity and job state

<a id="a01-pru-02"></a>

#### A01-PRU-02 — Local API, temperature and version semantics

**Evidence:** STATIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05 · **Reference:** [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md).

v6.0.0, v6.2.0, v6.3.0, v6.4.0 and pinned Buddy master: 20 path/blob records, 18 distinct pairs; v6.2/v6.3 status renderer and basic_gets identical. Four distinct renderers retain basic fields; flow originates from selected virtual tool in master, active hotend in earlier versions. Optional job/time; invalid remaining time omitted. No job may return HTTP 204; error response is not evidence of no job. Legacy tool0 is physical nozzle zero, status reports active nozzle; multi-nozzle differences may be legitimate. Storage shape Buddy object vs bridge list. **Version server field:** lwIP/network stack in Buddy, package version in Python bridge; same key, different semantics. Connect internal parameters (including some chamber/filtration) do not establish local Link exposure; selected path may substitute zero for missing chamber value. Prusa-Link cache/adaptive cadence merge omitted values; receipt time is not physical sample age.

<a id="a01-pru-03"></a>

#### A01-PRU-03 — Job, tool and server observation identity

**Evidence:** STATIC / SYNTHETIC · **Shared principle:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-06 · **Reference:** [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md).

Bridge separates base/print/override states and reported state, plus initial/recovery/ending job identity; external labels do not expose every internal state. Firmware model spelling, normalized profile and aliases distinct; XLP/3.1.1→XL+ source metadata. Historical flat tool model partially superseded by head/feeder tree; selected head differs from loaded slot. Connect SDK timestamp envelope is not physical sample time. Home Assistant null patch may remove path; head-zero fallback is not physical selection proof. Telemetry notifications have no replay offset; durable state cursor does not establish measurement completeness. Printer status, job, accessory, optional storage and UI fallback separate.

### 7.3 Field and release evidence

<a id="a01-pru-04"></a>

#### A01-PRU-04 — Field reports, releases and profile metadata

**Evidence:** STATIC / FIELD REPORT · **Shared principle:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-10 · **Reference:** [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md).

Buddy #4459/#5313 request chamber/filtration telemetry; #5570 reports INDX per-tool identity limitation, #5555/#5193 application connectivity loss. Link #1044 closed by redirection; #1032 delays/BUSY, #1024 missing temperatures, #1036 accessory support. Nine issue bodies and 43 comments returned across six threads; selected comments reviewed. PR #5194 chamber-status proposal unmerged at observation. Link PR #1009/#1080 merge commits in pinned master ancestry but not 0.8.1 tag ancestry; 0.8.2/v0.8.2 refs did not resolve. Merge, release, installed version and actual device result remain distinct. Prusa stage 08: 59/59 earlier path/blob records matched, 51 distinct paths / 10 snapshots. Stage 09 verified seven sources; preset index 413 version lines, first listed profile 2.5.20, minimum slicer 2.9.6, not firmware API minimum. Slicer optional-storage HTTP error tolerance and server-list success do not establish observation success. 124/124 synthetic model records; no device test.

Evidence: [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) · [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) · [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) · [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) · [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) · [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) · [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) · [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) · [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-8"></a>

## 8. Verification and duplicate-record reconciliation

### A01-VER-01 — Test result ledger

| Area | Test files | Passing synthetic records |
|---|---:|---:|
| BIGTREETECH auxiliary | 1 | 56 |
| Bambu Lab | 3 | 165 |
| Klipper | 4 | 190 |
| Snapmaker | 9 | 333 |
| Prusa | 5 | 124 |
| **Total** | **22** | **868/868** |

Latest verified cumulative CI: [51480056533](https://github.com/decopa-eng/THERMION/actions/runs/51480056533), zero warning lines. Separate stage 04 Bambu host CI: [51467644201](https://github.com/decopa-eng/THERMION/actions/runs/51467644201), 288 distinct cases passed in both configurations. Not 288+288 distinct cases; no combined unique-test total without cross-suite equivalence/deduplication evidence against the 868 records. Earlier 411/744/775/... checkpoints are cumulative. Latest ledger verifies no duplicate test names within each of the 22 files, not semantic uniqueness across suites.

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

<a id="a01-section-9"></a>

## 9. Open items and requirements traceability

### 9.1 Requirements traceability

| Shared records | Draft requirement / backlog | Acceptance status |
|---|---|---|
| A01-ORTAK-01, 08, 10 | THM-SAF-007/011; THM-OPEN-008/010 | Open: identity, provider, installed build and authorized actual connection |
| A01-ORTAK-02, 03, 05 | THM-SAF-004/005/007/011; THM-OPEN-003/008 | Open: measurement source, calibration and sample age |
| A01-ORTAK-04, 06 | THM-SAF-007/011; THM-OPEN-008 | Open: actual sessions and state transitions |
| A01-ORTAK-07 | THM-SAF-007/011; THM-OPEN-006/008/009 | Open: target build, parser, resource and runtime measurements |
| A01-ORTAK-09 | THM-SAF-001–014; THM-OPEN-001–005 | Open: physical safety, independent protection and formal review |

These mappings do not satisfy the draft requirements. All 14 draft SAF identifiers and related backlog items are detailed in the earlier [traceability evidence](traceability-01-evidence.json).

### 9.2 Single authoritative open-item ledger

| ID | Topic | Status | Work type / dependency |
|---|---|---|---|
| A01-GAP-01 | Historical Prusa 02 archive gap | ARCHIVE-INCOMPLETE | Documentation/evidence integrity; not a blocker to new research or general GitHub write capability |
| A01-GAP-02 | Actual printer interoperability | UNVERIFIED | Authorized model/firmware/provider observation and independent review |
| A01-GAP-03 | ESP32 target evidence | PARTIAL | AGENT 02 isolated build evidence exists; full product link/runtime and resource measurement remain open |
| A01-GAP-04 | Physical safety | OPEN-P0 | Existing THM-OPEN-001–005 deployment gates; physical evidence and review |
| A01-GAP-05 | Prusa 0.8.2 release provenance | PUBLIC-CHANNEL-CHECK-COMPLETE / PROVENANCE-UNRESOLVED | Three public distribution surfaces corroborate 0.8.1; 0.8.2 artifact provenance remains unverified. |
| A01-GAP-06 | Strict clean-room and licensing acceptance | OPEN | THM-OPEN-010; existing project acceptance process |

<a id="a01-gap-01"></a>

#### A01-GAP-01 — GitHub write capability and Prusa 02 archive

**Distinction:** Later write failures were resolved and subsequent Prusa/consolidated research records committed successfully. No active general GitHub write blocker remains. The original stage 02 write did not complete; no corresponding `prusa-02` file was found in tree `c74bcae705151c35646f10e6622163e110883028`. Earlier [triage record](blocker-triage-01-evidence.json) documents the same gap. It is not a mandatory prerequisite for new integration work; retained as a historical archival gap. Stage 02 archival recovery requires authorized, verified evidence. Blocked material was not reconstructed, security controls not bypassed, no tests added. Targeted Prusa discovery remains complete.

#### A01-GAP-02 — Actual printer support

Authorized Bambu X1C LAN observation; configured Klipper objects; Snapmaker Original serial and other model/dialect validation; Prusa installed provider/firmware. Acceptance requires actual authorized observations and independent assessment. Source research alone is insufficient.

#### A01-GAP-03 — ESP32

Agent 02 R006 and R018 remain valid isolated target evidence. R019/R020 failures remain historical records, but the corrected R021 experiment completed successfully (run 51486524137, head `a2ec882a6baf489d139be006972425d6f730da93`, completion 2026-12-24T01:55:33Z; run metadata independently checked). [R022 report](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/libc-r022.md), blob `e285faf6c55f0a8da5d75513eb535efde8a26441`, documents explicit archive ET_REL results: Picolibc TEXT/DATA/BSS 378/0/4 B vs Newlib 813/0/0 B; unresolved Newlib `__getreent` and no executable mean these are not final application footprint or runtime measurements. [R026 report](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r026.md), blob `e1c1ffec8a88313e04963d7ea6a7957f552ad4ec`, records successful isolated cJSON 1.7.19~2, WebSocket 1.9.0 and mDNS 1.16.0 builds under IDF 6.1.1/Picolibc/GNU C++23. Agent 02 retains ownership of those experiments; this is a status cross-reference, not additional Agent 01 tests. Full SDK application link, runtime, measured resource use and physical validation remain open; status PARTIAL.

#### A01-GAP-04 — Physical safety

PCB/output behavior, heater/fan protection, NTC calibration, independent physical protection and safe update/recovery remain open. The [canonical open gates](../open-issues.md) and [draft requirements](../../spec/requirements.md) are authoritative. P0 gates block deployment, not offline research in general. No safety gate closed.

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

**A01-GAP-06:** Strict clean-room and license acceptance remains governed by THM-OPEN-010. No vendor implementation, UI, firmware, coefficients or calibration table transferred; no deployment.

### 9.3 Revision history

| Revision | Change | Verification |
|---|---|---|
| 01 | Consolidated 36 research reports and 84 machine-readable records | 120/120 archive identities; zero duplicate archive paths |
| 02 | Systematic record IDs, evidence classes, shared principles and source mappings; separate open-item statuses; removal of unsupported aliases | 31 technical record groups, 10 shared principles, six open-item IDs, 120 archive paths preserved; no new experiment |
| 03 | Targeted public distribution metadata cross-check; Agent 02 R022/R026 evidence status refresh | Existing A01-GAP-03/05 records updated, no new finding IDs or tests; 120 historical archive entries retained; no P0 closure. |
| 04 | Translated the complete canonical findings into technical English while retaining the revision 03 distribution and SDK evidence | 31 technical record groups, 10 shared principles, six open-item IDs and 120 original archive references retained; no new tests |

<a id="a01-section-10"></a>

## 10. Pinned archive and source evidence index (A01-ARCH)

Archive links preserve original research files. Each Git blob ID identifies the pinned source used for consolidation, not a repeated content or semantic audit. This is the single consolidated reading point; machine-readable results and historical evidence remain in the archive. Original blobs are not rewritten or translated.

### 10.1 Consolidated 36 reports

| Report | Git blob |
|---|---|
| [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) | `8720f17b5bf827d35ef4523c8e6ecf0f9c1da010` |
| [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) | `a6d52ea8cba43b93248df5478cda3f963fcfe686` |
| [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md) | `9bfd5a28adeaf5cbfd31362decfafb010cdc4689` |
| [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) | `8192cbfc172503e53c0378d7946dab7ea999068d` |
| [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) | `36052fc26423e0f1fbe79dbc7fd45c8dbc5f5526` |
| [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) | `cf630cedc316d06d84b5ae0c265b7ea1a015ffef` |
| [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) | `3f72ed85c58c10f6ea3a9e8c2abe338ada6705de` |
| [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) | `c44c422cfe70e8d59c0f02b2815449573b082238` |
| [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) | `50d6e9296098b40db53ed025e5ba66851aefa48a` |
| [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) | `5a0d14e66ad0eebc9c1152a9fcdde510544b82fc` |
| [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) | `7d15aac5fb1d5c8d1654e2ea997c7a0e6c4d4299` |
| [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) | `84a21cab4a0a61b75c413560b7647c88efbd3cf8` |
| [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) | `a8e9ff4ad63b105b6b8673327db45f9d9dfaea68` |
| [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) | `d8e27eecb69789f9ffd7dab1326f24d94072a45d` |
| [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) | `e27149e46bb64fce50ec95d24d14543b4058f5e4` |
| [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) | `a137cfd86e2b398b774ac401b97a3ecbd741fc36` |
| [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) | `1023f8f0a72736a627fc109b90faa5d6302c3ed3` |
| [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) | `a94c8f3607c12ca14de56f86dea3676f9c43aee0` |
| [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) | `1872e22f321bce2069b0b7c9b4290e3eff6d3ef6` |
| [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) | `3fb7efd5b9193ac0cf0ca776c31655bb71f19dc2` |
| [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) | `47e28eada88f86cf656c44036a612f8af2c2b4b8` |
| [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) | `47cc139a289e3bfb96a88e177e2961d37e877f90` |
| [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) | `9502c8879a768c50b68e0b2193484b3b792d3e07` |
| [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) | `ed0d30d002d09a6eb7e94d49d09f9d83794d3805` |
| [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) | `d8ecddc9d400c4f533d2b4ae36112dc746810630` |
| [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) | `23556b9ede5e5e69ebbd481c7c4eb32c4860cc29` |
| [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) | `b69e42a473d7f4ee791c43583b8b77067d4f2f2b` |
| [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) | `bd36589098f780e2bebf50c7a27c4dded72d3281` |
| [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) | `572ea2eed562bbfd07fbbf435e942a9636c4bcb8` |
| [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) | `8cb3d2fdb76f63b3e65fedef3841d1da2fa8d2e1` |
| [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) | `d5e046de0fc93ff4c3fe953e90bd655aa78d7af0` |
| [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) | `e68ff5ba0b5b42438510caa63d4ad2ead2e79d81` |
| [research/agent01/traceability-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01.md) | `961d444fd11ef09c36c08d3116b2c95d2374ba8f` |
| [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) | `72fe68e4a0adba37d252c574b0b3058cd86b8bf2` |
| [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md) | `4be9360f87996cc0c77c8644b59eb61a1e74d1ea` |
| [research/agent01/blocker-triage-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01.md) | `9339c62ac5e1e7feef12224c01e179d0cd2c3844` |

### 10.2 84 machine-readable evidence / result records

| Evidence | Git blob |
|---|---|
| [research/agent01/blocker-triage-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01-evidence.json) | `577ace00a13f02b0da43d859dbac1f1d28ae2c1c` |
| [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json) | `34849dac0d076e2289b6e5dd8f8b0cb97526395d` |
| [research/agent01/klipper-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-ci.json) | `14baf677ba223d98e9f221d362ef3c1d69f90bbb` |
| [research/agent01/klipper-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-evidence.json) | `069962f079c447dd1f44578eb7728195b39f4559` |
| [research/agent01/klipper-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-tests.json) | `0f1ad8e04150c8106d12c0f55c619db34692ab40` |
| [research/agent01/klipper-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-ci.json) | `6c955314d7c86d56991d5509a40924b697ae14c8` |
| [research/agent01/klipper-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-evidence.json) | `8d6f917762712fe917e5149b6bf2dc2ef30b4b31` |
| [research/agent01/klipper-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-tests.json) | `9497cb8b5fa4300653aee89d9496b1b9fe7cbc06` |
| [research/agent01/klipper-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-ci.json) | `792bf2397da997d60c1bcfec8672a45342f02277` |
| [research/agent01/klipper-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-evidence.json) | `c4d8839c33388cf9c9a6b3b148fe9133d7170a44` |
| [research/agent01/klipper-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-tests.json) | `195dbc3d14ba18bd05f1829dc2333ed92fbc4989` |
| [research/agent01/klipper-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-ci.json) | `0ce9caa664d7ad77f38a1a48910d23ca9e272abc` |
| [research/agent01/klipper-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-evidence.json) | `981effa1f6b29c87b1c5dc72acda0acb7d09577e` |
| [research/agent01/klipper-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-tests.json) | `1cf63f37e9422795cff61fb44e68f1377da11d4b` |
| [research/agent01/moonraker-contract-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01-evidence.json) | `8de298cde197f3bae60059698ec567583f367584` |
| [research/agent01/provider-metadata-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01-evidence.json) | `96a8d1ed59464df7ef0499660e5042314999dd14` |
| [research/agent01/prusa-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-ci.json) | `5fd76306a46a3293aee36c5adb9ec03b410fa173` |
| [research/agent01/prusa-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-evidence.json) | `f7272a831e29ebd65e30c64fbe15b3756de26801` |
| [research/agent01/prusa-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-tests.json) | `d3245596501350764a047d2875cb4deb734f1165` |
| [research/agent01/prusa-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-ci.json) | `6f22c6faf53c67099b0bb55fa185b851d5c9226e` |
| [research/agent01/prusa-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-evidence.json) | `0ccd507a904a4e3c757d7ddd5976680d6868fa95` |
| [research/agent01/prusa-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-tests.json) | `195aa17e0d7e121db029f162750d4a10ca314b0c` |
| [research/agent01/prusa-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-ci.json) | `1babcceda73b30a55d7f937b93360fca2687eb89` |
| [research/agent01/prusa-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-evidence.json) | `37e4e1868e282592704209403c29adccf73dcd8c` |
| [research/agent01/prusa-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-tests.json) | `643f144c7268c5ff75f1fd17dfb9383cc603d9d0` |
| [research/agent01/prusa-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-ci.json) | `a0fd193d3555cbb4ecd5b22b0a1849eb8e486b45` |
| [research/agent01/prusa-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-evidence.json) | `38c5eed930edbabf23a2575c6cf36ae76aec15ac` |
| [research/agent01/prusa-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-tests.json) | `e740ba7c992addab91a3b434b9617f9d1f848a3c` |
| [research/agent01/prusa-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-ci.json) | `41c954ca7e34f088309c44d884f8a85142266f09` |
| [research/agent01/prusa-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-evidence.json) | `aa415fe9f68b70be53d1bfb608bd83a8696fa5ce` |
| [research/agent01/prusa-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-tests.json) | `4de22007dab61b9faa922e59837ebf221d5bd636` |
| [research/agent01/prusa-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07-evidence.json) | `caf24d0b8f5353a9af6306e7df103ae75ddedd70` |
| [research/agent01/prusa-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08-evidence.json) | `9db6222ff969ebbfccc109329e3a962a36c8d7c1` |
| [research/agent01/prusa-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09-evidence.json) | `45ab924152cfa74cc76e0804c53568322ab7a0af` |
| [research/agent01/prusa-10-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10-evidence.json) | `c34137cbfe605978ca6a80745201a514a874ec15` |
| [research/agent01/snapmaker-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-ci.json) | `27ea875a1139ad3866f6779bd0da62567f7053aa` |
| [research/agent01/snapmaker-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-evidence.json) | `a3fbd7292dcec68ef15d7230947dabedbd149320` |
| [research/agent01/snapmaker-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-tests.json) | `2a014181015e488501e6a8cd9d62d368cf65d3e4` |
| [research/agent01/snapmaker-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-ci.json) | `67dde3a6334672e14dde9572c1fbe7f4c3a653c1` |
| [research/agent01/snapmaker-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-evidence.json) | `dd3f383afd852fd5947e5627ac1464f04fd0bac7` |
| [research/agent01/snapmaker-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-tests.json) | `81e33a0cd309a37b51fcb9df643d78ec486b88d9` |
| [research/agent01/snapmaker-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-ci.json) | `a9ed115d6874dbeff334b5c03fa3e83555edb0bf` |
| [research/agent01/snapmaker-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-evidence.json) | `ec5795bc198925ef6c878c45cc8aa68a3c9bb0ae` |
| [research/agent01/snapmaker-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-tests.json) | `e16d529f7756aca733e04b804d2a4e801890f248` |
| [research/agent01/snapmaker-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-ci.json) | `8c58706bcb8e72307e1ab5a2306798b30e7de830` |
| [research/agent01/snapmaker-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-evidence.json) | `a0acde10dc504227163809272569f6cfa784cc1e` |
| [research/agent01/snapmaker-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-tests.json) | `9ef2da8f17b08adc0ac2d2ab802168d3f9bcb3b8` |
| [research/agent01/snapmaker-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-ci.json) | `e9fd24ace099ff8476c3fbe3c2eea5a6e112fd96` |
| [research/agent01/snapmaker-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-evidence.json) | `0f7e8c2b709d0ee88336148540fc1d485f0ca85f` |
| [research/agent01/snapmaker-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-tests.json) | `a2ab41c8ccd479525169dd9bdd4852add0fb60cd` |
| [research/agent01/snapmaker-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-ci.json) | `f385d57be6ec62c7afe8069698a81fdfa8ab5079` |
| [research/agent01/snapmaker-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-evidence.json) | `12fdf0a3ff1c60f65762b87107e40bf9f6500a4e` |
| [research/agent01/snapmaker-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-tests.json) | `1cb66f879b11c72b87a0dfc94e49d38c5bb87df0` |
| [research/agent01/snapmaker-07-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-ci.json) | `c50e053e60215556780119461299d02f6120cc61` |
| [research/agent01/snapmaker-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-evidence.json) | `e153da0c4e8255554fb425844f4f1d88b6dff9d7` |
| [research/agent01/snapmaker-07-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-tests.json) | `3c647a2aee0402283f8a30e1d762398619796991` |
| [research/agent01/snapmaker-08-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-ci.json) | `1c9df70428e69c243d72de9c5fb5d9bd31e3bdbc` |
| [research/agent01/snapmaker-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-evidence.json) | `5054b724fe7997495a1116459f5ec37a6085968a` |
| [research/agent01/snapmaker-08-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-tests.json) | `c9030bab040cc945499ca42c336973921c0b0ab8` |
| [research/agent01/snapmaker-09-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-ci.json) | `e312967455ff0ef88155f63736d122098ee75c74` |
| [research/agent01/snapmaker-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-evidence.json) | `2cf9ce401fb3da94cd44453d19f166099c29b9cf` |
| [research/agent01/snapmaker-09-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-tests.json) | `2671d67b1c22a0dcaa8a20887cd59d4424706ab0` |
| [research/agent01/traceability-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01-evidence.json) | `34988fe54338c590281e2457b25c2dda05f9cfa4` |
| [research/auxiliary-final-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-evidence.json) | `85cf8ad5e3e5b6bb21f3a8a93523e4a9196a7e84` |
| [research/auxiliary-final-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-tests.json) | `0ac3fd8d5366c909ec2637ade92d1c75e733d368` |
| [research/bambulab-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-evidence.json) | `8d3d0338827a8d2697dc4635a125666528ea3753` |
| [research/bambulab-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-tests.json) | `4700818a4d4e94ae5b83e8ceabc9eecc34b41b48` |
| [research/bambulab-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-ci.json) | `0c82cc814e5e678a0463d332987202841cd81801` |
| [research/bambulab-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-evidence.json) | `6d4e7554473e4451ee0a3d5714b33aae48365d18` |
| [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json) | `6969d85b54f5b26c8ba44d9df1158f8dfdfd670b` |
| [research/bambulab-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-tests.json) | `5210bee1a749cebc2cdd607e0111a80367bc4c6f` |
| [research/bambulab-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-ci.json) | `80f5bfcf16b479feff199d43c3d57801d616f170` |
| [research/bambulab-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-evidence.json) | `f504c410a08f0aeaca057063edfa7da672ad2ca5` |
| [research/bambulab-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-tests.json) | `62e307906a71951bfc25e8a6f7da04281d762ef5` |
| [research/bigtreetech-catalog.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bigtreetech-catalog.json) | `ecc56df974c9370fa9593b4b786a85f43687d4fd` |
| [research/expansion-01-c3-comparison.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-c3-comparison.json) | `13ce1e3e13032a71a40972452ca2bb99ccb53c3b` |
| [research/expansion-01-images.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-images.json) | `a0bf26e481071f3b0c066ed13ed2b6b978ca12c0` |
| [research/expansion-01-screening.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-screening.json) | `f0227e5d0bb011c51cda094c9c5159ef2ec3a693` |
| [research/expansion-02-code-overlap.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-code-overlap.json) | `d1f7f3f82b3523082f7b03c0cefc6b927bf32cbf` |
| [research/expansion-02-issues.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-issues.json) | `3ebb58275d6e8454342e1b276ed7cad690793459` |
| [research/expansion-02-recovery.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-recovery.json) | `b310d3c7c007b2cfa34de10be616b4ed6717766a` |
| [research/fixtures/moonraker-response-lengths.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/fixtures/moonraker-response-lengths.json) | `c41ae221da228fbdd703ccaddbd61ca4dd191787` |
| [research/related-integrity/manifest.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/manifest.json) | `49bdfa998ae33060db1c902b6a97fe65afef6202` |
| [research/related-products.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.json) | `afe9a160240a96a4f931f357faa3a818e5c3e662` |

### 10.3 Research experiments and CI

[Independent host prototype](telemetry_projection.cpp), [host oracle](test_projection.py), [synthetic CI workflow](../../.github/workflows/research-models.yml), [host experiment workflow](../../.github/workflows/agent01-parser-research.yml), [historical handoff records](HANDOFF.md). Original models and test files remain unchanged. Source counts, test counts and performance measures are not conflated.

**Conclusion:** All admitted AGENT 01 targeted-source findings, deduplicated observations and technical evidence are consolidated by topic in this English document. Implementation and actual device validation remain separate and open.
