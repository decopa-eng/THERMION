# Dragon family structural and hardware gap audit — R027

2026-12-25 | Source-exposed analyst, no implementation admission. Pinned upstream plastikman/DragonBreath 274acfdf8c6f62ed824bed2ef599a38176dcf3dc; justinh-rahb/dragon-core cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee. Same heads as previous reports. Complete tree inventory, selected documents and limited board/build declarations reviewed. No source, LUT, binary, private schema, assets, G-code or implementation tests imported. No physical tests or upstream CI replay. MIT metadata only.

## Component crosswalk

| Family | Reference component | Independent destinations | Stage use | Topic |
|---|---|---|---|---|
| Breath | db_klipper_mqtt | thm_api, thm_modes, thm_mqtt, thm_auth | WF-08, WF-10, WF-11 | Remote helper lease and retained messages |
| Breath | db_portal | thm_provisioning, thm_config, thm_api, thm_auth, thm_update | WF-09, WF-10, WF-12, WF-14 | Product callbacks and recovery |
| Breath | pb_board | thm_board, thm_hal, thm_actuator_hal | WF-05, WF-06, WF-07, WF-16, WF-17 | Board revision and pin ownership |
| Breath | pb_buttons | thm_hal, thm_local_ui, thm_modes | WF-05, WF-08, WF-17 | Local event and gesture |
| Breath | pb_fan | thm_fan, thm_output_gate, thm_actuator_hal, thm_safety | WF-07, WF-08, WF-17, WF-18 | Binary fan demand and event-loss evidence |
| Breath | pb_ha | thm_mqtt, thm_api, thm_auth, thm_modes | WF-01, WF-10, WF-11, WF-21 | Optional Home Assistant control vs telemetry |
| Breath | pb_heater | thm_regulation, thm_heater, thm_safety, thm_output_gate | WF-07, WF-08, WF-18 | Regulation versus independent protection |
| Breath | pb_hil | thm_app, thm_runtime, thm_diagnostics, thm_output_gate | WF-04, WF-15, WF-16, WF-17, WF-21 | Test protocol and build exclusion |
| Breath | pb_httpd | thm_api, thm_http, thm_auth, thm_diagnostics | WF-10, WF-12, WF-13, WF-15 | Product API and streaming lifecycle |
| Breath | pb_leds | thm_hal, thm_local_ui | WF-05, WF-08, WF-12, WF-17 | Indicator versus console ownership |
| Breath | pb_ntc | thm_hal, thm_sensor, thm_safety | WF-05, WF-06, WF-07, WF-17 | Sensor validity and independent calibration |
| Breath | pb_peer | thm_printer_common, thm_modes, thm_safety | WF-01, WF-10, WF-11, WF-23 | Peer observations only, conditional |
| Breath | pb_policy | thm_modes, thm_runtime, thm_safety | WF-07, WF-08, WF-10, WF-21 | Exclusive intent and STOP/re-arm |
| Core | dc_bambu | thm_printer_bambu, thm_printer_common, thm_mqtt | WF-10, WF-11, WF-17 | Discovery, source identity and freshness |
| Core | dc_breath_link | thm_printer_common, thm_modes | WF-01, WF-11, WF-23 | Cross-device advisory link, conditional |
| Core | dc_evlog | thm_diagnostics, thm_api | WF-10, WF-13, WF-19 | Bounded passive event and console history |
| Core | dc_lighting | thm_local_ui, thm_web_ui | WF-01, WF-12, WF-23 | Conditional visual capabilities |
| Core | dc_moonraker | thm_printer_klipper, thm_websocket, thm_printer_common | WF-10, WF-11, WF-17 | Session and material observation |
| Core | dc_mqtt | thm_mqtt, thm_tls, thm_wifi | WF-10, WF-13, WF-19 | Transport ownership, fragments and cleanup |
| Core | dc_peer | thm_printer_common, thm_auth, thm_modes | WF-01, WF-10, WF-11, WF-23 | Peer trust, freshness and capability |
| Core | dc_pid | thm_regulation | WF-06, WF-08, WF-18, WF-19 | Pure regulation semantics |
| Core | dc_portal | thm_provisioning, thm_http, thm_api, thm_auth, thm_update | WF-09, WF-10, WF-12, WF-14 | Transport versus product policy |
| Core | dc_prusa | thm_printer_prusa, thm_printer_common, thm_http | WF-10, WF-11, WF-17 | Model/material/freshness |
| Core | dc_registry | thm_printer_common, thm_provisioning | WF-01, WF-10, WF-11, WF-23 | Optional family discovery |
| Core | dc_source | thm_modes, thm_config, thm_storage | WF-08, WF-09, WF-10, WF-21 | Source selection versus live intent |
| Core | dc_ui | thm_web_ui, thm_api | WF-10, WF-12, WF-15, WF-21 | Capability and cache truth |
| Core | dc_wifi | thm_wifi, thm_provisioning, thm_tls | WF-10, WF-13, WF-17, WF-19 | AP/STA, link generation and resource ownership |

## Pin reconciliation

| GPIO | Candidate MINI pad | Reference role | Caveat |
|---:|---:|---|---|
| 0 | 12 | ADC1_CH0 chamber candidate | inferred, routing varies |
| 1 | 13 | ADC1_CH1 PTC candidate | inferred, routing varies |
| 2 | 5 | Dry button | strap |
| 3 | 6 | Fan drive candidate | actual load and polarity open |
| 4 | 18 | Dry LED | JTAG |
| 5 | 19 | On LED | JTAG |
| 6 | 20 | Auto LED | JTAG/startup |
| 7 | 21 | External event / zero-cross candidate | waveform/loss open |
| 8 | 22 | Auto button | strap/runtime distinct |
| 9 | 23 | Power button | download strap, not emergency stop |
| 10 | 16 | On button | runtime/startup distinct |
| 18 | 26 | Heater candidate | inferred, USB D- and reset |
| 19 | 27 | Divider identity candidate | USB D+ and identity ambiguity |
| 20 | 30 | UART RX candidate | bridge unverified |
| 21 | 31 | Power LED / UART TX | shared ownership |

GPIO11 unresolved; GPIO12–17 reserved/flash-related; not exposed on candidate MINI module. All rows historical analyst evidence, not board-support configuration. R004/R005 retain full details.

Reference docs report ESP32-C3-MINI-1-H4X, CH340K, mains PTC/SSR, separate fan switch, event detector and independent thermal protector. Actual board identity, routing, electrical isolation and feedback remain unverified. Header agrees with candidate labels; prior upstream correction of button map already captured by R004/R005. No borrowed thresholds, calibration, pin initialization or switching sequence.

## Findings and task use

### DF-01 — Structure

Actual 13 Breath and 14 Core directories; Core README initial eight is incomplete. Breath declares 11 shared dependencies. Many-to-many destinations below are not a code-port plan or actual linker retention.

Stages: WF-01, WF-02, WF-04, WF-15. Tasks: THM-WP-CR-02, THM-WP-CR-03, THM-WP-CR-07, THM-WP-SDK-05, THM-WP-SDK-07. REVIEW_REQUIRED.

### DF-02 — Pins and board

Prior R004/R005 already covered all 22 SoC GPIOs and 15 candidate MINI pads. Board header and documentation match reported roles; heater and NTC explicitly inferred. Board identity, polarity, USB/JTAG/UART/strap conflict and reset require qualified evidence.

Stages: WF-05, WF-06, WF-07, WF-08, WF-16, WF-17. Tasks: THM-WP-HAL-01, THM-WP-HAL-02, THM-WP-HAL-03, THM-WP-HAL-04, THM-WP-HAL-13, THM-WP-P0-01, THM-WP-P0-03. REVIEW_REQUIRED.

### DF-03 — Fan capability

Reference documents binary fan policy despite triac hardware; PWM, RPM, demand and actual airflow distinct. Capability-qualify HAL-06/FAN-03, no variable-speed or tach assumption, independent event-loss shutdown. No switching implementation imported.

Stages: WF-01, WF-05, WF-07, WF-08, WF-17, WF-18. Tasks: THM-WP-HAL-06, THM-WP-FAN-02, THM-WP-FAN-03, THM-WP-FAN-05, THM-WP-FAN-06, THM-WP-FAN-07, THM-WP-P0-02. REVIEW_REQUIRED.

### DF-04 — Sensor metrology

Reference divider variants and strap; earlier common-bias and swapped-routing evidence. Independently verify board/channel identity, ADC calibration vs thermistor conversion, age/epoch and uncertainty. No reference constants, curve or fallback imported.

Stages: WF-05, WF-06, WF-07, WF-17, WF-18. Tasks: THM-WP-SNS-01, THM-WP-SNS-03, THM-WP-SNS-04, THM-WP-SNS-05, THM-WP-SNS-08, THM-WP-SNS-12, THM-WP-P0-03. REVIEW_REQUIRED.

### DF-05 — Authority and remote lease

Source selection distinct from mode. Manual helper versus material-aware AUTO separate; test expired/retained commands, unbind, missing material, stale observations. HA, helper and material zones are optional scope decisions.

Stages: WF-01, WF-08, WF-10, WF-11, WF-21. Tasks: THM-WP-MOD-04, THM-WP-MOD-09, THM-WP-MOD-10, THM-WP-MOD-11, THM-WP-MOD-12, THM-WP-NET-08, THM-WP-NET-12, THM-WP-INT-10. REVIEW_REQUIRED.

### DF-06 — Local controls and cooling

Reported multi/long press, fault acknowledgement and session-gated purge; reference documents hot reboot cooling limitation and panic-off not emergency stop. Independently determine safe behavior; no copied gesture/duration/reboot policy.

Stages: WF-01, WF-07, WF-08, WF-09, WF-12, WF-17, WF-18. Tasks: THM-WP-LOC-01, THM-WP-LOC-02, THM-WP-LOC-07, THM-WP-SAF-09, THM-WP-SAF-10, THM-WP-SAF-13, THM-WP-FAN-08, THM-WP-NVS-12. REVIEW_REQUIRED.

### DF-07 — HIL isolation

Upstream reports generic devboard UART qualification, native USB app endpoint nonresponse and real-Panda non-heating smoke only dated 2026-07-23. Generic devboard excludes product GPIO/ADC backends. Host flags not protocol authentication. THERMION target_mock is not generic devboard; if selected prove full product-specific I/O exclusion, release test-command absence and separate authorized context.

Stages: WF-04, WF-07, WF-08, WF-13, WF-15, WF-16, WF-17, WF-21. Tasks: THM-WP-SDK-11, THM-WP-TST-03, THM-WP-TST-07, THM-WP-TST-13, THM-WP-TST-18, THM-WP-SAF-12, THM-WP-AC-23. REVIEW_REQUIRED.

### DF-08 — Build provenance

Breath CI 5.3.5, minimum 5.3.2; Core CI 5.3. Manifest nine tag v0.36.0 and two full commit pins (Bambu/UI). Core recommends committed lock; Breath regenerates uncommitted lock. Independently verify SDK 6.1.1, effective GNU C++23, resolved lock, warning coverage and final link.

Stages: WF-03, WF-04, WF-15, WF-16, WF-19, WF-21. Tasks: THM-WP-SDK-01, THM-WP-SDK-02, THM-WP-SDK-07, THM-WP-SDK-12, THM-WP-TST-13, THM-WP-TST-18, THM-WP-TST-19, THM-WP-AC-22. REVIEW_REQUIRED.

### DF-09 — Image and recovery

Reference historical stock-layout app-only model reported implemented v1.0.0; README warns about newer stock and image types. Verify actual app/full image, boot/table/NVS, rollback and interpreter/port identity separately. No imported offsets or write instructions. P0-05 remains open.

Stages: WF-04, WF-09, WF-14, WF-16, WF-17, WF-20, WF-21. Tasks: THM-WP-SDK-09, THM-WP-SDK-10, THM-WP-OTA-02, THM-WP-OTA-03, THM-WP-OTA-06, THM-WP-USB-04, THM-WP-USB-05, THM-WP-USB-06, THM-WP-P0-05. REVIEW_REQUIRED.

### DF-10 — UI and diagnostics

Capability-aware compressed asset, event stream/fallback, bounded console, browser-side history, opt-in update checks. Require unknown capability not expose unverified controls, boot/schema/cache identity, auth/privacy and measured overhead. No copied schema, routes/assets or claimed savings.

Stages: WF-10, WF-12, WF-13, WF-15, WF-19, WF-21. Tasks: THM-WP-UI-03, THM-WP-UI-13, THM-WP-UI-14, THM-WP-UI-15, THM-WP-UI-18, THM-WP-NET-13, THM-WP-DIA-01, THM-WP-DIA-11, THM-WP-AC-21. REVIEW_REQUIRED.

### DF-11 — Printer helpers

Documented external distribution integration, startup/wait/cancel, browser-only G-code helper. Conditional scope, explicit ownership, safe cancellation, actual printer validation and original interface; no helper or G-code imported.

Stages: WF-01, WF-10, WF-11, WF-12, WF-17, WF-20, WF-21, WF-23. Tasks: THM-WP-CR-03, THM-WP-INT-01, THM-WP-INT-10, THM-WP-INT-11, THM-WP-INT-12, THM-WP-REL-12, THM-WP-AC-24. REVIEW_REQUIRED.

### DF-12 — Future integration RFCs

RFC 0001–0004 are Proposed. Wired separate safety MCU future hardware, not retrofit; ESP-NOW peripheral fabric not heater interlock; peer observations advisory with local protection. Family dashboard, Vent link, lighting/registry conditional, no extra hardware scope.

Stages: WF-01, WF-02, WF-10, WF-11, WF-21, WF-23. Tasks: THM-WP-CR-03, THM-WP-CR-07, THM-WP-NET-07, THM-WP-INT-01, THM-WP-AC-24, THM-WP-RES-05. REVIEW_REQUIRED.

### DF-13 — Persistence

Product settings, credentials, authorization, provisioning, reboot and factory reset separate. Whole-change validation, durable faults distinct from live intent, explicit reset scope, no silent erase or credential loss.

Stages: WF-08, WF-09, WF-10, WF-14, WF-17, WF-21. Tasks: THM-WP-NVS-04, THM-WP-NVS-05, THM-WP-NVS-08, THM-WP-NVS-09, THM-WP-NVS-10, THM-WP-NVS-12, THM-WP-SEC-03, THM-WP-OTA-08. REVIEW_REQUIRED.

### DF-14 — Evidence limits

Pinned upstream heads unchanged from R001/R007. MIT metadata not admission. Features document v1.1.16 differs from HEAD; plans, CI declarations and reported bench results not THERMION proof. Analyst saw limited board source and build declarations; not unexposed implementer.

Stages: WF-00, WF-01, WF-02, WF-21, WF-23. Tasks: THM-WP-CR-01, THM-WP-CR-04, THM-WP-CR-05, THM-WP-CR-06, THM-WP-CR-08, THM-WP-AC-25. REVIEW_REQUIRED.

## Pinned anchors

| Family | Path | Blob SHA |
|---|---|---|
| Breath | [docs/HARDWARE.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/HARDWARE.md) | 2f885f0a8b3c8900145bb036a610bc883c2730f3 |
| Breath | [components/pb_board/include/pb_board.h](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/components/pb_board/include/pb_board.h) | 5d2fb8686b8ad71c9ed9dd0aafd5240f02c09632 |
| Breath | [components/pb_board/pb_board.c](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/components/pb_board/pb_board.c) | 2bc4b31cb83cdd93ac01c63cc40deea052628bee |
| Breath | [docs/NTC_CONVERSION.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/NTC_CONVERSION.md) | 2145bb35f24ab4d4392934d74c447882bfd3c56d |
| Breath | [README.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/README.md) | 8c09e87e10e3b3dded08127774827d600fd235d6 |
| Breath | [docs/FEATURES.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/FEATURES.md) | 467de2d959cc85b33838dd94c526109295186b40 |
| Breath | [docs/OEM_PARITY.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/OEM_PARITY.md) | 80d9f2c2f3a724210b7d5709efbd468e9fbe1940 |
| Breath | [docs/SAFETY.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/SAFETY.md) | 5e8a6537a8a3bb834a0129795da6453fbbd619a1 |
| Breath | [docs/control-source.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/control-source.md) | 998d4308bb8b0ab539e78988a0633e212111f900 |
| Breath | [docs/api-v2.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/api-v2.md) | 28a7b5be182bb960f8670a5c8e994e81e703c1c7 |
| Breath | [docs/HIL.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/HIL.md) | e931698c0f462fdb634e1e3150d1f78b69ba1a17 |
| Breath | [docs/WINDOWS_RECOVERY.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/WINDOWS_RECOVERY.md) | a1276943cbf272d3053092469f24863e998121be |
| Breath | [docs/USING_THE_HEATER.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/USING_THE_HEATER.md) | 0e719af3173fc518a543ec080d303ea6934228d5 |
| Breath | [docs/KLIPPER_DISTRIBUTION_INTEGRATION.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/KLIPPER_DISTRIBUTION_INTEGRATION.md) | a7e49bceaeba5fbe976134cc77e4ed5f084f3225 |
| Breath | [tools/start-gcode-helper/README.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/tools/start-gcode-helper/README.md) | 91d56dcb791f6a3c5aaa007492c96608e87f78ce |
| Breath | [VENDORING.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/VENDORING.md) | df26fae0506a02f56de84389d0e3b2ad0b8b4ac1 |
| Breath | [CMakeLists.txt](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/CMakeLists.txt) | 0708169abe5d0b4e8836f2bc21f5653d1f1daef5 |
| Breath | [main/CMakeLists.txt](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/main/CMakeLists.txt) | 293c5cc69e8bbbb714d9dbbe8788b601f38bd07e |
| Breath | [main/idf_component.yml](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/main/idf_component.yml) | 28eeedc00d4cf80e35dfd84d078ab56cbc9c44ce |
| Breath | [.github/workflows/firmware-build.yml](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/.github/workflows/firmware-build.yml) | 9f6c0f0400275519080ec4a736e9196b8de6c961 |
| Breath | [plans/README.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/README.md) | 8645911a51fc1ec07d0bd860f1f6b0aba4bcebbd |
| Breath | [plans/rfcs/README.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/README.md) | a62948df1a0934a07e628076682dd37ebc953029 |
| Breath | [plans/rfcs/0001-dragon-integration-planes.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0001-dragon-integration-planes.md) | 6cb36427b9c9d1efb2f93870d89ae2692e5c4540 |
| Breath | [plans/rfcs/0002-wired-safety-spine.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0002-wired-safety-spine.md) | bf0ae74f429b2866267d9a7158878a6aa87915f9 |
| Breath | [plans/rfcs/0003-esp-now-peripheral-fabric.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0003-esp-now-peripheral-fabric.md) | 087721f7cd70383071eea6255a8833dc94cdfca9 |
| Breath | [plans/rfcs/0004-peer-capability-plane.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0004-peer-capability-plane.md) | 2ab2c74c85d819b23e0d19d698abc364172ea09c |
| Breath | [plans/dragon-family-unification.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/dragon-family-unification.md) | 18eda713ce743f71e75e168ce6cb32c5448e4856 |
| Breath | [plans/decouple-httpd-device-interface.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/decouple-httpd-device-interface.md) | 39c6f45ef7c51610d402b8ea9817bbaf603078c9 |
| Breath | [plans/stock-layout-canonical.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/stock-layout-canonical.md) | f7d4e0c71df144bb801183ca50e92301918e9e06 |
| Breath | [plans/diag-console-pages.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/diag-console-pages.md) | 29ac770b69b623d26a507230979df985a8d345a7 |
| Core | [README.md](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/README.md) | b42fba6c17c30b5dd7e8513455269ce43e37c0aa |
| Core | [components/dc_portal/README.md](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/components/dc_portal/README.md) | 1494bb02c3e85f55eb66641a7ef0eb5c4ebbb64b |
| Core | [components/dc_ui/README.md](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/components/dc_ui/README.md) | 6da309fe81fd43e284537092e8db64b6c121b806 |
| Core | [docs/rfc-family-dashboard.md](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/docs/rfc-family-dashboard.md) | 6ffc7fdf55b67a8fadbf2f59f655a994280e2a5c |
| Core | [docs/rfc-vent-breath-link.md](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/docs/rfc-vent-breath-link.md) | f23e7fc5741db8cb3a971dca6b094f652adc9508 |
| Core | [.github/workflows/host-tests.yml](https://github.com/justinh-rahb/dragon-core/blob/cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee/.github/workflows/host-tests.yml) | 5755e35d9bea9e5ac378085200fd327dd88068bf |

No new physical evidence or independent approval. Existing research and product gates remain open.
