# THERMION — Agent 98 R001 | Virtual target feasibility and clean-room handoff controls

**Date:** 2026-12-24  
**Baseline:** [ee6fa728e952d192c1f2d1a45d57be96816b9f37](https://github.com/decopa-eng/THERMION/tree/ee6fa728e952d192c1f2d1a45d57be96816b9f37)  
**Scope:** A98-002 and A98-003; complementary research, not product implementation.  
**Status:** STATIC FEASIBILITY EVIDENCE / ORIGINAL ABSTRACT MODEL PASS / EMULATOR EXECUTION OPEN

## 1. Incremental scope

Existing Agent 02 records already establish isolated C++23 cross-object/component/archive evidence; Agent 00 Stage 47 covers selected OEM interrupt/scheduler behavior. Neither is actual independent virtual-target execution. Agent 99 M051 and AC22 address build provenance; AC25 and THM-OPEN-010 retain independent implementation admission. The incremental questions here are emulator fidelity and concrete evidence binding at the analyst-to-implementer boundary. The owner-excluded A98-001 standards/certification survey is not revisited. No reference implementation or vendor asset was imported.

## 2. Verified tool identity, not installation

| Tool | Evidence | Limitation |
|---|---|---|
| Espressif QEMU | Exact SDK6.1.1 [tools manifest](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/tools/tools.json), blob cb3c9af548a60af831b01b6032d7e3e87b5e97bc: recommended qemu-riscv32 esp_develop_9.2.2_20260417, target esp32c3. [Release source](https://github.com/espressif/qemu/tree/40edccac415693c5130f91c01d84176ae6008566). | Manifest identity only; archive not downloaded or executed. |
| Espressif ESP-EMU | [Release v1.6.0](https://github.com/espressif/esp-emulator/releases/tag/v1.6.0), published 2026-12-16 14:23:37 UTC; Linux x86_64 artifact and publisher SHA256 metadata observed. | Distinct emulator, not the SDK-pinned QEMU package; exact SDK6.1.1 runtime compatibility untested. Release binaries not inspected. |

QEMU Linux x86_64 manifest length 16842920 B, SHA256 547f03e04701a92cbb699f7f7d015adc1f5b5ef93cbb94c0dd9b7107e2d84e77; Windows x64 length 38496020 B, SHA256 697aa4800a1f52be0b1693b30e22a684f7ea93c46c489e619384cae7b0e9b87b. ESP-EMU Linux x86_64 release asset length 8894280 B, GitHub reported digest sha256:702c6b3e10eeca2634c4a760cb7f03997a47cbf30c58fc155c95f7b610402dec. No independent archive hash or executable validation claimed. The ESP-EMU repository's tagged LICENSE is Apache-2.0; this does not alone prove the license or provenance of every distributed binary constituent or embedded ROM. Treat as research tool, not a product component; review redistribution rights separately.

## 3. Comparative capability screen

QEMU capability documentation [pinned source](https://github.com/espressif/esp-toolchain-docs/blob/cdee381dce7b88b5207ec48c72984ca31d495dd3/qemu/README.md), blob 3f3c25c0033054a0bb745bf99059e9ffe013382b, predates the recommended package; exact per-feature confirmation requires execution. ESP-EMU [tagged features](https://github.com/espressif/esp-emulator/blob/v1.6.0/docs/guides/FEATURES.md), blob b29f9aae1802c47b4e54dd330ca9956102931ae4. All entries are upstream documented support, not independent test results.

| Area | QEMU documentation | ESP-EMU v1.6.0 documentation | THERMION relevance / limit |
|---|---|---|---|
| CPU, timers, interrupts, flash | Supported core facilities | Supported core facilities | Boot, task and storage software behavior; not physical timing |
| ADC / NTC | ADC not established by the selected QEMU matrix | C3 ADC one-shot/continuous and virtual analog input documented | Synthetic sensor fault stimuli; no calibration or physical uncertainty proof |
| GPIO, PWM | Strap model; full GPIO matrix/IOMUX and C3 LEDC listed unsupported | GPIO/IOMUX and LEDC documented | Logical transitions only; no actual relay, isolation, airflow or reset polarity evidence |
| Wi-Fi / BLE | Listed unsupported; virtual Ethernet substitute | Simulated Wi-Fi and BLE controller paths | Application protocol tests; no RF, actual coexistence or power evidence |
| USB | Listed unsupported | C3 USB Serial/JTAG documented | Virtual debugging path only, not pad ownership or electrical proof |
| Crypto, flash encryption | Selected emulated accelerators and flash encryption documented | Selected emulated accelerators and flash encryption documented | Functional research with synthetic keys only; no real-device key protection or side-channel proof |
| Sleep / power | Not established by selected matrix | C3 sleep marked supported | State-transition candidate, not current consumption |
| Timing fidelity | Emulator execution, not physical cycle timing | Some ROM routines intercepted, no real RF | Do not report host duration or virtual timestamps as measured CPU, power, interrupt or safety latency |

ESP-EMU [virtual parts](https://github.com/espressif/esp-emulator/blob/v1.6.0/docs/guides/PARTS.md) documents configurable analog stimuli and an NTC example. Do not adopt example board values, pin assignments or thermistor curves as Panda Breath parameters. [Networking](https://github.com/espressif/esp-emulator/blob/v1.6.0/docs/guides/NETWORKING.md) supports host connectivity, including LAN-facing backends; this creates a containment requirement. [BLE](https://github.com/espressif/esp-emulator/blob/v1.6.0/docs/guides/BLE.md) describes virtual/physical HCI backends and ELF-dependent interception. An exact ELF and image pairing is necessary for reproducible tests. No live printer, physical BLE adapter, bridge, credentials or external cloud access should be attached to virtual research. Use isolated synthetic peers; default NAT is not a network isolation guarantee. No vendor firmware execution, uploading or acquisition in this pass.

## 4. Proposed virtual-only acceptance matrix

No tests executed in either emulator. These are candidate research experiments for a separately authorized, original, nondeployable test image with no physical actuator paths and synthetic configuration. Preserve the existing no-app/no-actuator research profile; do not modify it silently. A new virtual executable profile requires explicit scope review, independent clean-room provenance and proof of isolation. The image must not be published as deployable.

| ID | Test target | Method candidate | Non-transferable conclusion |
|---|---|---|---|
| V01 | SDK and target startup | QEMU pinned package, isolated minimal original image, exact image/ELF hash and boot marker | Not board startup safety |
| V02 | Configuration recovery | Copy synthetic flash per case; interrupted virtual process and reboot, compare committed observations | Not real flash brownout/endurance |
| V03 | Time and event loss | Inject controlled synthetic event gaps and resets; measure logical outcomes | Not actual cutoff latency |
| V04 | Sensor semantic faults | ESP-EMU virtual analog and synthetic fault inputs, separate model and observer | Not actual NTC tolerance or wiring |
| V05 | Advisory network | ESP-EMU isolated virtual Wi-Fi peers; delayed/duplicate/disconnected status | Not real printer compatibility or RF performance |
| V06 | BLE provisioning | Virtual HCI only, synthetic credentials, paired ELF/image | Not real BLE coexistence or radio power |
| V07 | Diagnostic boundedness | Controlled assertion/error path with artificial secrets, inspect capture and log redaction | Not physical crash-write safety |

Use fixed emulator package digest and actual verified binary hash, exact SDK/toolchain/config/image/ELF identity, explicit time semantics, deterministic synthetic inputs, fresh per-test flash/virtual state, host isolation and bounded runtime/log budget. Capture negative cases, raw exit status and evidence tier. A virtual reset is not equivalent to partial power loss. Neither tool replaces THM-OPEN-001–005.

## 5. A98-003 — Operational handoff evidence model

Current owner policy already demands reviewed implementation-neutral handoffs; the blind spot is distinguishing presence of a review record from review of the exact payload and independent role eligibility. Proposed minimum receipt: stable neutral requirement ID, analyst-only source pointer and immutable source identity, independently verified observable behavior and negative evidence, exact reviewed payload digest, reviewer identity/decision and exposure/conflict declaration, implementer role/exposure record, license/confidentiality review, allowed public contracts, test oracle provenance, supersession history. Keep private analyst evidence separate from the independently implementable payload. A change to the payload invalidates its earlier approval until re-reviewed. Self-asserted independence or a copied boolean is insufficient. No claim of independently staffed process.

An original abstract model enumerated ten Boolean evidence predicates: neutral content, source identity, independent evidence, review bound to exact payload, reviewer independence, implementer unexposed, license/rights, no reference code, no private assets, exact payload identity. These represent recorded evidence presence/eligibility, not proof that a human claim is true. A reference disposition is eligible for further human review only when all ten predicates hold. The model checks every Boolean combination and deliberately drops each predicate in turn.

| Check | Actual result |
|---|---:|
| Abstract combinations | 1024 |
| Eligible for further review | 1 |
| Ineligible | 1023 |
| Single-predicate omission mutants distinguished | 10/10 |

Executed in connector JavaScript during this research session. All combinations matched the explicit all-ten oracle; each omission admits exactly one otherwise-ineligible combination. The independent oracle is the integer all-bits-set condition, not a second implementation of a security system. This is an exhaustive truth-table of a tiny abstract policy model, not actual workflow authorization, role separation, malicious input validation, cryptographic signature checking or product test. Reproduction: iterate mask 0 through 1023; derive ten bit values; evaluate conjunction; compare with mask==1023; omit each predicate and count changed outcomes. Missing/unknown real evidence remains ineligible; unknown is represented only as false in this abstraction. No product admission or automated gate installed.

## 6. Disposition

- A98-002: DOCUMENTED DUAL-EMULATOR FEASIBILITY / EXACT QEMU PACKAGE IDENTIFIED / NO EXECUTION. Recommend a bounded virtual-only proof of capability after explicit profile authorization; prefer SDK-pinned QEMU for initial boot/storage, evaluate ESP-EMU separately for analog and virtual radio.
- A98-003: ORIGINAL ABSTRACT RECEIPT MODEL PASS / ACTUAL PROCESS OPEN. No handoff or independent staffing attestation issued.
- A98-001 remains excluded. Existing AC15/22/23/25 and all 14 SAF draft requirements remain unchanged. No standards research, code implementation, firmware build, deployment, physical interaction, or new product acceptance performed.

Machine-readable source and model receipt: [R001 evidence](R001-evidence.json).
