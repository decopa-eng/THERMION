# THERMION — Agent 98 | Research mandate and blind-spot register

**Date:** 2026-12-24  
**Owner assignment:** Agent 98, proactive research of relevant questions the owner may not yet know to ask.  
**Baseline:** [`557955c5e2fb79b329b73e628c0cace1084eb713`](https://github.com/decopa-eng/THERMION/tree/557955c5e2fb79b329b73e628c0cace1084eb713)  
**Status:** R001 COMPLETE (STATIC FEASIBILITY + ABSTRACT MODEL) / EMULATOR EXECUTION AND PROCESS ACCEPTANCE OPEN

## 1. Mandate

Find consequential omissions, cross-domain risks, efficiency opportunities and missing evidence. Investigate them with independently verifiable sources and original research rather than repeat other agents' work. Write all substantive records in technical English; concise owner-facing summaries may be Turkish. The controlling [project policy](../../README.md) mandates Independent Clean-Room Firmware. This is an analyst workstream, not an unexposed implementation role, and neither the mandate nor a research record authorizes product changes, energization, flashing, certification claims or safety waivers.

Existing ownership: Agent 00 primary OEM evidence (Stage 46 at baseline), Agent 01 printer/auxiliary ecosystems, Agent 02 Dragon-family/SDK evidence, Agent 99 comparative analyst research. Agent 98 complements those lanes, not replaces them. Former Agent 01 records remain intact.

## 2. Initial gap screen

Baseline tree: 344 entries; no Agent 98 directory. Filename screening for emulation, SBOM, hazard, clean-room, core dump, standards and reproducibility terms found the Agent 99 provenance-measurement report. Selected content screening of the primary handoff, unified research catalogue, Agent 99 R009 and Agent 02 handoff found existing build-provenance and SBOM discussion (AC22 / M051), but no explicit QEMU, IEC 60335/60730 or core-dump treatment in those screened documents. This is a bounded gap screen, not proof of absence across every historical file.

| Candidate | Scope and incremental research objective | Existing link | Status |
|---|---|---|---|
| A98-001 | International thermal and electrical safety standards / certification survey. | Historical cross-reference only | EXCLUDED BY OWNER (2026-12-24); no further research |
| A98-002 | Virtual-target qualification: investigate exact SDK6.1.1 ESP32-C3 QEMU support, virtual-only boot/update/fault scenarios and emulator coverage limitations; avoid duplicate host tests. | AC15/22/23; THM-OPEN-009 | R001: exact SDK-pinned QEMU + ESP-EMU v1.6.0 documented; no emulator execution |
| A98-003 | Operational clean-room admission: traceable neutral requirement, source exposure, reviewer identity, authorized handoff version and implementer provenance; reject unreviewed material. | AC25; THM-OPEN-010 | R001: abstract receipt model 1024/1024; actual role separation and review remain open |
| A98-004 | Artifact reproducibility: distinguish pinned inputs, successful compile, final link, bit-identical independent rebuild and runtime assurance. Complement existing AC22/M051 provenance, not duplicate libc or component experiments. | AC22; THM-OPEN-009/010 | Public definition checked; no rebuild |
| A98-005 | Diagnostic data leakage and crash-path resource budget: assess stack/register dumps, sensitive data handling, bounded crash capture, matching ELF identity and flash-write impacts. | AC19/20/25 | Public SDK documentation reviewed; exact configuration open |
| A98-006 | System-level thermal/environmental interactions: blocked filters/airflow, installation variability, heat transfer into surrounding materials, simultaneous printer heating and cooling; review independent hazard assumptions with qualified evidence. | AC07/10; THM-OPEN-002–004 | Candidate, not new confirmed hazard |
| A98-007 | Long-duration and cross-domain failure combinations: independently defined failure sequences involving timebase discontinuity, storage, resource pressure and loss of telemetry; measure safety deadline separately from progress. | AC03/06/13/18/19 | Candidate; deduplicate with existing tests before proceeding |

## 3. Initial public evidence, 2026-12-24

- **A98-001 (historical triage only; excluded by owner, 2026-12-24):** [IEC 60730-1:2022](https://webstore.iec.ch/en/publication/66089) and [2022+AMD1:2026 consolidated listing](https://webstore.iec.ch/en/publication/118846) describe automatic electrical controls and functional safety, including performance effects such as EMC. [IEC 60335-1:2020](https://webstore.iec.ch/en/publication/61880) is a household/similar-appliance safety framework whose part-2 selection matters. [IEC 60335-2-30 consolidated edition](https://webstore.iec.ch/en/publication/68674) specifically concerns room heaters; it is a scope-screen candidate, not proof that a printer chamber heater is a room heater. Only public descriptions reviewed, not normative clauses. No further standards applicability or certification survey is in Agent 98 scope; no thresholds, compliance or certification inferred.
- **A98-002:** [ESP-IDF v6.1 ESP32-C3 QEMU guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/tools/qemu.html) documents CPU, memory and selected peripheral emulation. The exact 6.1.1 tool/package identity and supported peripherals still require verification. A virtual target could bridge the gap between host models and physical hardware, but cannot establish actual heater isolation, sensor calibration, real radio timing or protection behavior. Existing research-only no-actuator boundary applies; no actual emulator execution or image creation in this pass.
- **A98-004:** [Reproducible Builds definition](https://reproducible-builds.org/docs/definition/) distinguishes independent identical artifact recreation from just successful builds. Define the intended output set and record build inputs; compare two independently recreated artifacts before claiming reproducibility. [NIST SSDF 1.1](https://csrc.nist.gov/Pubs/sp/800/218/Final) provides general secure development practices; not a THERMION-specific certification or complete clean-room standard. Existing Agent 02 exact build and Agent 99 linked-provider evidence remain partial, and SBOM already appears in M051. Do not count these sources as new tests.
- **A98-005:** [ESP32-C3 core-dump guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-guides/core_dump.html) describes task snapshots and flash/UART capture. This raises a candidate confidentiality and crash-path resource issue. Exact target-version config, data exposure, storage capacity, ELF identity and diagnostic policy remain unverified; latest documentation is not pinned SDK6.1.1 evidence.

## 4. Continuation and evidence rules

Owner scope decision (2026-12-24): international thermal and electrical safety standards and certification surveys are excluded from Agent 98 research. Preserve prior evidence for traceability only. This exclusion does not waive technical thermal/electrical hazard analysis, physical P0 gates, independent validation or applicable legal obligations.

Choose research by incremental value, physical risk and actionable uncertainty. Start with A98-002/003; refine each into source-backed, testable questions, identify overlap with other agents, record negative results and limits. Priorities are Agent 98 research proposals, not new owner-approved safety gates. Keep all 14 draft SAF requirements and existing P0 deployment gates unchanged. For any later independent experiment, distinguish static evidence, model, host, emulator, target, qualified physical test and acceptance. Preserve fixed source identities and original files; never include private implementation, reference source or vendor assets in implementation-facing specifications. No code, firmware, device operations, tests or product admission performed in this initial pass.

When a conversation is replaced, read this record and subsequent Agent 98 research entries from the current repository; check concurrent changes before writing. No background execution is implied.

## 5. R001 — Virtual target feasibility and clean-room handoff

- [Research report](R001-virtual-target-clean-room.md), [machine-readable evidence](R001-evidence.json). Verified exact SDK6.1.1 recommended QEMU package identity, plus separate ESP-EMU v1.6.0 release and tagged capability documentation. ESP-EMU documents additional C3 ADC/GPIO/Wi-Fi/BLE coverage; actual tool execution and exact SDK compatibility remain open. No virtual or physical image executed; separate no-actuator virtual profile requires scope review.
- Original abstract handoff classification: 1024 combinations, 1 eligible for further review, 1023 ineligible; 10/10 omitted-predicate mutants distinguished. Not actual approval, security validation, or independent staffing attestation.
- Next incremental topics: A98-004 reproducibility, A98-005 crash/diagnostic confidentiality and A98-007 cross-domain failure combinations, subject to deduplication. A98-001 permanently excluded per current owner scope. No P0 closure.
