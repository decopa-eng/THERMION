# THERMION — Master development backlog

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. Current stage WF-04 starts with a host-only non-actuating foundation; no product or physical acceptance.

Revision 01 | 2026-12-25 | Owner-directed project continuity. Initial reviewed baseline: `9d5e5a336c7b81ae13fee81f74fd60864b741969`.

This is the complete English transcription of the previously presented 27-package development/acceptance plan, normalized into stable THM-WP identifiers. Correct count: **342** checklist entries (the chat's 350 total was an arithmetic error). These entries overlap by design: implementation work, evidence, gates and release acceptance are not additive independent coding tasks or a project completion percentage. New identifiers do not replace existing THM-SAF, THM-OPEN, AC or Agent 98 optimization IDs. Unchecked means outstanding product-level work or evidence, not absence of prior research. Conditional feature choices (including BLE, modes, RTTI, LTO, libc and provider choices) must be reviewed; inclusion is not blanket approval of implementation settings or unverified scope. Preserve existing policy. Do not copy reference implementation. No deployment implied.

## Execution order and completion rules

The authoritative execution order is [workflow Rev04](DEVELOPMENT-WORKFLOW.md), not package numbering or a linear rough sequence. Use the primary stage in [workflow graph](DEVELOPMENT-WORKFLOW.json), bounded milestone prerequisites and [per-task research application](spec/RESEARCH-APPLICATION.md) (analyst/reviewer only). Independent admission, ongoing testing, early measured optimization, separate physical qualification and frozen release identity remain mandatory.

Check an entry only with linked commit/test/review evidence in [PROJECT-STATE.md](PROJECT-STATE.md) or linked durable receipts. Review prerequisites and scope before implementing. Record NOT_APPLICABLE/DEFERRED with explicit rationale and authority; do not count as PASS. For a blocked entry keep unchecked and record exact unblock condition. Agents may be replaced at any time; see [AGENTS.md](AGENTS.md). All physical P0 gates remain open; no hazardous operations based on unverified mappings or thresholds.

| Package | Topic | Entries | Priority | Canonical cross-reference |
|---|---|---:|---|---|
| CR | Clean-room transition | 8 | critical | THM-OPEN-010; AC25 |
| SDK | SDK and build foundation | 12 | critical | THM-OPEN-009; AC22/23 |
| HAL | Hardware abstraction | 14 | critical | THM-OPEN-001/006/007; AC01–03 |
| SNS | Sensor and temperature management | 12 | critical | THM-OPEN-003; AC04–07 |
| SAF | Safety requirements | 14 | critical | spec/requirements.md; AC02–08/11/13/15 |
| PID | Regulation | 12 | critical | AC08–10 |
| HTR | Heater management | 8 | critical | THM-OPEN-002; AC07–11 |
| FAN | Fan management | 10 | critical | THM-OPEN-002; AC07/08/11 |
| MOD | Operating modes and authority | 13 | critical | AC11–14 |
| FWO | Firmware footprint optimization | 12 | high | FW-03/04; AC19/22 |
| RAM | RAM optimization | 16 | high | RAM-03/04; AC19 |
| CPU | CPU optimization | 15 | high | CPU-03/04; AC03/19 |
| WFO | Wi-Fi optimization | 16 | high | WIFI-03/04; AC17–19 |
| NET | Network services | 16 | high | THM-OPEN-008; AC12/16–18 |
| INT | Printer integration | 12 | high | A01-GAP-02; AC12/16/21/24 |
| UI | Web user interface | 18 | high | THM-OPEN-011; AC21/24 |
| LOC | Local interface | 8 | high | THM-OPEN-007; AC11/21 |
| NVS | Persistent configuration | 12 | critical | THM-OPEN-008; AC13/14 |
| OTA | Firmware update | 12 | critical | THM-OPEN-005; AC15 |
| USB | Product USB flasher | 9 | high | THM-OPEN-005; AC15 |
| SEC | Cybersecurity | 12 | critical | AC15/16/25 |
| DIA | Diagnostics | 11 | high | AC19/20 |
| TST | Automated testing and CI | 20 | critical | AC22/23 |
| P0 | Physical deployment gates | 5 | critical | THM-OPEN-001–005 |
| AC | Product acceptance domains | 25 | critical | research/agent02/CONSOLIDATED-RESEARCH.md |
| REL | Release and delivery | 15 | critical | AC01–25; FW/RAM/CPU/WIFI acceptance |
| RES | Conditional archival and residual research | 5 | conditional | A01-GAP-01/05; THM-OPEN-006; R054-FIND-001; THM-A00-FIND-104/105 |
| | Total | 342 | | |

## 1. Clean-room transition

Priority: critical. Traceability: THM-OPEN-010; AC25.

- [ ] THM-WP-CR-01 — Separate analyst and independent implementer roles
- [ ] THM-WP-CR-02 — Prepare implementation-neutral behavioral specification
- [ ] THM-WP-CR-03 — Convert five agents' findings into actionable requirements
- [ ] THM-WP-CR-04 — Independent requirements review
- [ ] THM-WP-CR-05 — Provenance and licensing audit
- [ ] THM-WP-CR-06 — Requirements-code-test traceability matrix
- [ ] THM-WP-CR-07 — Finalize independent architecture
- [ ] THM-WP-CR-08 — Document development admission

## 2. SDK and build foundation

Priority: critical. Traceability: THM-OPEN-009; AC22/23.

- [ ] THM-WP-SDK-01 — Complete ESP-IDF 6.1.1 application build
- [ ] THM-WP-SDK-02 — GNU C++23 compiler settings
- [ ] THM-WP-SDK-03 — Picolibc final link and runtime verification
- [ ] THM-WP-SDK-04 — Matched Newlib/Picolibc product resource comparison
- [ ] THM-WP-SDK-05 — CMake and component architecture
- [ ] THM-WP-SDK-06 — sdkconfig configuration
- [ ] THM-WP-SDK-07 — Pin dependency versions
- [ ] THM-WP-SDK-08 — C++23 exceptions RTTI and TLS policy
- [ ] THM-WP-SDK-09 — Bootloader configuration
- [ ] THM-WP-SDK-10 — Flash partition design
- [ ] THM-WP-SDK-11 — Development test and production profiles
- [ ] THM-WP-SDK-12 — Reproducible builds

## 3. Hardware abstraction

Priority: critical. Traceability: THM-OPEN-001/006/007; AC01–03.

- [ ] THM-WP-HAL-01 — Verify PCB revisions
- [ ] THM-WP-HAL-02 — Definitive GPIO map
- [ ] THM-WP-HAL-03 — GPIO conflict checks
- [ ] THM-WP-HAL-04 — Safe startup and shutdown states
- [ ] THM-WP-HAL-05 — ADC driver
- [ ] THM-WP-HAL-06 — PWM driver
- [ ] THM-WP-HAL-07 — Heater output driver
- [ ] THM-WP-HAL-08 — Fan output driver
- [ ] THM-WP-HAL-09 — External events and interrupt management
- [ ] THM-WP-HAL-10 — Button driver
- [ ] THM-WP-HAL-11 — LED and status indicators
- [ ] THM-WP-HAL-12 — Hardware timers
- [ ] THM-WP-HAL-13 — UART and USB interfaces
- [ ] THM-WP-HAL-14 — Hardware variants

## 4. Sensor and temperature management

Priority: critical. Traceability: THM-OPEN-003; AC04–07.

- [ ] THM-WP-SNS-01 — Identify physical NTC sensors
- [ ] THM-WP-SNS-02 — ADC accuracy
- [ ] THM-WP-SNS-03 — Independent temperature conversion
- [ ] THM-WP-SNS-04 — NTC calibration
- [ ] THM-WP-SNS-05 — Measurement tolerances
- [ ] THM-WP-SNS-06 — Digital filtering
- [ ] THM-WP-SNS-07 — Noise and outliers
- [ ] THM-WP-SNS-08 — Sample validity
- [ ] THM-WP-SNS-09 — Reject stale samples
- [ ] THM-WP-SNS-10 — Sensor open detection
- [ ] THM-WP-SNS-11 — Sensor short detection
- [ ] THM-WP-SNS-12 — Cross-sensor consistency

## 5. Safety requirements

Priority: critical. Traceability: spec/requirements.md; AC02–08/11/13/15.

- [ ] THM-WP-SAF-01 — Safe default outputs under reset and partial power
- [ ] THM-WP-SAF-02 — Sensor open circuit detection
- [ ] THM-WP-SAF-03 — Sensor short circuit detection
- [ ] THM-WP-SAF-04 — Independent PTC overtemperature supervision
- [ ] THM-WP-SAF-05 — Independent chamber overtemperature supervision
- [ ] THM-WP-SAF-06 — Inadequate heat rise and contradictory actuator/sensor behavior
- [ ] THM-WP-SAF-07 — Reject stale invalid implausible data and separate raw safety checks from smoothing
- [ ] THM-WP-SAF-08 — Watchdog and fault-safe behavior
- [ ] THM-WP-SAF-09 — Safe restart after power interruption
- [ ] THM-WP-SAF-10 — Verified heater-fan interlocks
- [ ] THM-WP-SAF-11 — Safety supervisor independent of regulation and network
- [ ] THM-WP-SAF-12 — Safe update recovery and configuration failure
- [ ] THM-WP-SAF-13 — Independent physical thermal protection
- [ ] THM-WP-SAF-14 — Stuck-on switch and single-point failure evaluation

## 6. Regulation

Priority: critical. Traceability: AC08–10.

- [ ] THM-WP-PID-01 — Independent PID implementation
- [ ] THM-WP-PID-02 — Control-loop timing
- [ ] THM-WP-PID-03 — Numeric stability
- [ ] THM-WP-PID-04 — Integral anti-windup
- [ ] THM-WP-PID-05 — Derivative filtering
- [ ] THM-WP-PID-06 — Output bounds
- [ ] THM-WP-PID-07 — Bumpless mode transitions
- [ ] THM-WP-PID-08 — Setpoint changes
- [ ] THM-WP-PID-09 — Thermal plant model
- [ ] THM-WP-PID-10 — Physically validate gains
- [ ] THM-WP-PID-11 — Overshoot and stability measurement
- [ ] THM-WP-PID-12 — Matched thermal load performance

## 7. Heater management

Priority: critical. Traceability: THM-OPEN-002; AC07–11.

- [ ] THM-WP-HTR-01 — Independent heater state machine
- [ ] THM-WP-HTR-02 — Start conditions
- [ ] THM-WP-HTR-03 — Stop conditions
- [ ] THM-WP-HTR-04 — Power control method
- [ ] THM-WP-HTR-05 — Validate minimum switching intervals
- [ ] THM-WP-HTR-06 — Supervisor-owned output authority
- [ ] THM-WP-HTR-07 — Abnormal heat behavior detection
- [ ] THM-WP-HTR-08 — Residual heat management

## 8. Fan management

Priority: critical. Traceability: THM-OPEN-002; AC07/08/11.

- [ ] THM-WP-FAN-01 — Independent fan controller
- [ ] THM-WP-FAN-02 — Verify control signal
- [ ] THM-WP-FAN-03 — PWM and RPM feedback where supported
- [ ] THM-WP-FAN-04 — Fan startup behavior
- [ ] THM-WP-FAN-05 — Minimum reliable operating conditions
- [ ] THM-WP-FAN-06 — Fan stop/failure detection
- [ ] THM-WP-FAN-07 — Heater-fan coordination
- [ ] THM-WP-FAN-08 — Protective post-heat cooling
- [ ] THM-WP-FAN-09 — Manual fan control
- [ ] THM-WP-FAN-10 — Fan performance measurement

## 9. Operating modes and authority

Priority: critical. Traceability: AC11–14.

- [ ] THM-WP-MOD-01 — STOP mode
- [ ] THM-WP-MOD-02 — Manual heat mode
- [ ] THM-WP-MOD-03 — Automatic temperature control
- [ ] THM-WP-MOD-04 — Printer-associated AUTO
- [ ] THM-WP-MOD-05 — Filter/fan mode
- [ ] THM-WP-MOD-06 — Drying mode
- [ ] THM-WP-MOD-07 — Timer and session management
- [ ] THM-WP-MOD-08 — Mode transitions
- [ ] THM-WP-MOD-09 — Local and remote authority precedence
- [ ] THM-WP-MOD-10 — Conflicting commands
- [ ] THM-WP-MOD-11 — Safe connection loss behavior
- [ ] THM-WP-MOD-12 — Restart and re-arm policy
- [ ] THM-WP-MOD-13 — Inhibit modes under safety fault

## 10. Firmware footprint optimization

Priority: high. Traceability: FW-03/04; AC19/22.

- [ ] THM-WP-FWO-01 — Initial complete ELF/BIN size
- [ ] THM-WP-FWO-02 — Linker MAP analysis
- [ ] THM-WP-FWO-03 — Component Flash attribution
- [ ] THM-WP-FWO-04 — Remove unnecessary dependencies
- [ ] THM-WP-FWO-05 — LTO comparison
- [ ] THM-WP-FWO-06 — Compiler optimization level comparison
- [ ] THM-WP-FWO-07 — C++23 code generation optimization
- [ ] THM-WP-FWO-08 — Picolibc footprint
- [ ] THM-WP-FWO-09 — Compress web assets
- [ ] THM-WP-FWO-10 — Log and diagnostics footprint
- [ ] THM-WP-FWO-11 — OTA partition fit
- [ ] THM-WP-FWO-12 — Feature-equivalent final footprint comparison

## 11. RAM optimization

Priority: high. Traceability: RAM-03/04; AC19.

- [ ] THM-WP-RAM-01 — Static RAM measurements
- [ ] THM-WP-RAM-02 — Dynamic heap
- [ ] THM-WP-RAM-03 — Minimum free heap
- [ ] THM-WP-RAM-04 — Largest free block
- [ ] THM-WP-RAM-05 — Fragmentation
- [ ] THM-WP-RAM-06 — FreeRTOS task stack optimization
- [ ] THM-WP-RAM-07 — Stack high-water measurements
- [ ] THM-WP-RAM-08 — Wi-Fi buffer optimization
- [ ] THM-WP-RAM-09 — TCP/IP buffer optimization
- [ ] THM-WP-RAM-10 — MQTT buffer/outbox optimization
- [ ] THM-WP-RAM-11 — TLS memory
- [ ] THM-WP-RAM-12 — Queues and ring buffers
- [ ] THM-WP-RAM-13 — Reduce unnecessary dynamic allocations
- [ ] THM-WP-RAM-14 — Leak and ownership tests
- [ ] THM-WP-RAM-15 — Safe allocation failure
- [ ] THM-WP-RAM-16 — Worst-case concurrent RAM residency

## 12. CPU optimization

Priority: high. Traceability: CPU-03/04; AC03/19.

- [ ] THM-WP-CPU-01 — Per-task utilization
- [ ] THM-WP-CPU-02 — FreeRTOS priority optimization
- [ ] THM-WP-CPU-03 — Remove unnecessary polling
- [ ] THM-WP-CPU-04 — Event-driven scheduling
- [ ] THM-WP-CPU-05 — ISR optimization
- [ ] THM-WP-CPU-06 — ISR latency
- [ ] THM-WP-CPU-07 — Control jitter
- [ ] THM-WP-CPU-08 — Timer overhead
- [ ] THM-WP-CPU-09 — JSON parse/generation optimization
- [ ] THM-WP-CPU-10 — Memory-copy optimization
- [ ] THM-WP-CPU-11 — Crypto cost
- [ ] THM-WP-CPU-12 — CPU frequency management evaluation
- [ ] THM-WP-CPU-13 — Power-management lock evaluation
- [ ] THM-WP-CPU-14 — Control under network load
- [ ] THM-WP-CPU-15 — Deadline-preserving acceptance

## 13. Wi-Fi optimization

Priority: high. Traceability: WIFI-03/04; AC17–19.

- [ ] THM-WP-WFO-01 — Connection manager
- [ ] THM-WP-WFO-02 — AP and STA modes
- [ ] THM-WP-WFO-03 — Reconnect algorithm
- [ ] THM-WP-WFO-04 — Scan optimization
- [ ] THM-WP-WFO-05 — Static/dynamic RX/TX buffers
- [ ] THM-WP-WFO-06 — TCP window sizes
- [ ] THM-WP-WFO-07 — Wi-Fi IRAM placement comparison
- [ ] THM-WP-WFO-08 — Modem sleep and power save evaluation
- [ ] THM-WP-WFO-09 — RSSI monitoring
- [ ] THM-WP-WFO-10 — Weak-signal operation
- [ ] THM-WP-WFO-11 — Loss and latency
- [ ] THM-WP-WFO-12 — Useful throughput
- [ ] THM-WP-WFO-13 — Outage and reconnect duration
- [ ] THM-WP-WFO-14 — Wi-Fi RAM/CPU consumption
- [ ] THM-WP-WFO-15 — Long-duration stability
- [ ] THM-WP-WFO-16 — Isolate local safety from network failure

## 14. Network services

Priority: high. Traceability: THM-OPEN-008; AC12/16–18.

- [ ] THM-WP-NET-01 — HTTP server
- [ ] THM-WP-NET-02 — REST API
- [ ] THM-WP-NET-03 — WebSocket server/client
- [ ] THM-WP-NET-04 — MQTT client
- [ ] THM-WP-NET-05 — TLS
- [ ] THM-WP-NET-06 — mDNS discovery
- [ ] THM-WP-NET-07 — BLE provisioning
- [ ] THM-WP-NET-08 — Session lifecycle
- [ ] THM-WP-NET-09 — Fragment reassembly
- [ ] THM-WP-NET-10 — Message queues
- [ ] THM-WP-NET-11 — Timeouts
- [ ] THM-WP-NET-12 — Reject stale messages
- [ ] THM-WP-NET-13 — Authentication
- [ ] THM-WP-NET-14 — Authorization
- [ ] THM-WP-NET-15 — Teardown and resource reclamation
- [ ] THM-WP-NET-16 — Reject malformed and oversized inputs

## 15. Printer integration

Priority: high. Traceability: A01-GAP-02; AC12/16/21/24.

- [ ] THM-WP-INT-01 — Common adapter architecture
- [ ] THM-WP-INT-02 — Bambu Lab adapter
- [ ] THM-WP-INT-03 — Klipper/Moonraker adapter
- [ ] THM-WP-INT-04 — Snapmaker adapter
- [ ] THM-WP-INT-05 — Prusa adapter
- [ ] THM-WP-INT-06 — Model/firmware identification
- [ ] THM-WP-INT-07 — Print-state recognition
- [ ] THM-WP-INT-08 — Temperature acquisition
- [ ] THM-WP-INT-09 — Freshness and validity
- [ ] THM-WP-INT-10 — Printer-associated policy
- [ ] THM-WP-INT-11 — Model compatibility matrix
- [ ] THM-WP-INT-12 — Authorized real-printer validation

## 16. Web user interface

Priority: high. Traceability: THM-OPEN-011; AC21/24.

- [ ] THM-WP-UI-01 — Import approved original logo
- [ ] THM-WP-UI-02 — Palette and design system
- [ ] THM-WP-UI-03 — Responsive web interface
- [ ] THM-WP-UI-04 — Main dashboard
- [ ] THM-WP-UI-05 — Live temperature charts
- [ ] THM-WP-UI-06 — Setpoint control
- [ ] THM-WP-UI-07 — Fan panel
- [ ] THM-WP-UI-08 — Mode selector
- [ ] THM-WP-UI-09 — Printer connection screen
- [ ] THM-WP-UI-10 — Wi-Fi settings
- [ ] THM-WP-UI-11 — Drying and timer screen
- [ ] THM-WP-UI-12 — System information
- [ ] THM-WP-UI-13 — RAM CPU Wi-Fi diagnostics
- [ ] THM-WP-UI-14 — Fault and safety notifications
- [ ] THM-WP-UI-15 — Firmware update screen
- [ ] THM-WP-UI-16 — Mobile compatibility
- [ ] THM-WP-UI-17 — Accessibility and small screens
- [ ] THM-WP-UI-18 — Web asset resource optimization

## 17. Local interface

Priority: high. Traceability: THM-OPEN-007; AC11/21.

- [ ] THM-WP-LOC-01 — Physical button functions
- [ ] THM-WP-LOC-02 — Short/long press
- [ ] THM-WP-LOC-03 — Debounce
- [ ] THM-WP-LOC-04 — LED indicators
- [ ] THM-WP-LOC-05 — Fault indicators
- [ ] THM-WP-LOC-06 — Local/web synchronization
- [ ] THM-WP-LOC-07 — Network-independent local stop
- [ ] THM-WP-LOC-08 — Hardware revision behavior

## 18. Persistent configuration

Priority: critical. Traceability: THM-OPEN-008; AC13/14.

- [ ] THM-WP-NVS-01 — Independent configuration model
- [ ] THM-WP-NVS-02 — Versioned schema
- [ ] THM-WP-NVS-03 — Defaults
- [ ] THM-WP-NVS-04 — Validation
- [ ] THM-WP-NVS-05 — Atomic updates
- [ ] THM-WP-NVS-06 — Reduce Flash write frequency
- [ ] THM-WP-NVS-07 — Wear management
- [ ] THM-WP-NVS-08 — Power-loss resilience
- [ ] THM-WP-NVS-09 — Schema migration
- [ ] THM-WP-NVS-10 — Factory reset
- [ ] THM-WP-NVS-11 — Backup and restore
- [ ] THM-WP-NVS-12 — Separate persistent faults from transient intent

## 19. Firmware update

Priority: critical. Traceability: THM-OPEN-005; AC15.

- [ ] THM-WP-OTA-01 — Independent OTA architecture
- [ ] THM-WP-OTA-02 — Image identity and integrity
- [ ] THM-WP-OTA-03 — Target compatibility
- [ ] THM-WP-OTA-04 — Active/inactive slots
- [ ] THM-WP-OTA-05 — Progress reporting
- [ ] THM-WP-OTA-06 — Rollback
- [ ] THM-WP-OTA-07 — Boot verification
- [ ] THM-WP-OTA-08 — Power interruption scenarios
- [ ] THM-WP-OTA-09 — Reject unauthorized/incompatible images
- [ ] THM-WP-OTA-10 — Safe thermal state during update
- [ ] THM-WP-OTA-11 — Update history
- [ ] THM-WP-OTA-12 — Repeated/stale update command handling

## 20. Product USB flasher

Priority: high. Traceability: THM-OPEN-005; AC15.

- [ ] THM-WP-USB-01 — Integrate existing Windows flasher with THERMION
- [ ] THM-WP-USB-02 — Physical ESP32-C3 detection
- [ ] THM-WP-USB-03 — COM error handling
- [ ] THM-WP-USB-04 — Image/partition compatibility
- [ ] THM-WP-USB-05 — Flash read and backup verification
- [ ] THM-WP-USB-06 — Safe write plan
- [ ] THM-WP-USB-07 — Readback verification
- [ ] THM-WP-USB-08 — THERMION recovery package
- [ ] THM-WP-USB-09 — Final Windows EXE packaging

## 21. Cybersecurity

Priority: critical. Traceability: AC15/16/25.

- [ ] THM-WP-SEC-01 — Threat model
- [ ] THM-WP-SEC-02 — Network interface security review
- [ ] THM-WP-SEC-03 — Credential storage
- [ ] THM-WP-SEC-04 — Secure sessions
- [ ] THM-WP-SEC-05 — API access control
- [ ] THM-WP-SEC-06 — TLS certificate verification
- [ ] THM-WP-SEC-07 — Input validation
- [ ] THM-WP-SEC-08 — Buffer overflow checks
- [ ] THM-WP-SEC-09 — Dependency security scan
- [ ] THM-WP-SEC-10 — Secure Boot and Flash Encryption product policy
- [ ] THM-WP-SEC-11 — Prevent unauthorized remote heating
- [ ] THM-WP-SEC-12 — Security regression tests

## 22. Diagnostics

Priority: high. Traceability: AC19/20.

- [ ] THM-WP-DIA-01 — Central logs
- [ ] THM-WP-DIA-02 — Error codes
- [ ] THM-WP-DIA-03 — Fault history
- [ ] THM-WP-DIA-04 — CPU telemetry
- [ ] THM-WP-DIA-05 — RAM telemetry
- [ ] THM-WP-DIA-06 — Stack telemetry
- [ ] THM-WP-DIA-07 — Wi-Fi telemetry
- [ ] THM-WP-DIA-08 — Reset reason record
- [ ] THM-WP-DIA-09 — Watchdog diagnostics
- [ ] THM-WP-DIA-10 — Core dump policy
- [ ] THM-WP-DIA-11 — Diagnostic overhead measurement

## 23. Automated testing and CI

Priority: critical. Traceability: AC22/23.

- [ ] THM-WP-TST-01 — C++23 unit test infrastructure
- [ ] THM-WP-TST-02 — Host tests
- [ ] THM-WP-TST-03 — Virtual hardware model
- [ ] THM-WP-TST-04 — Thermal simulation
- [ ] THM-WP-TST-05 — PID tests
- [ ] THM-WP-TST-06 — Sensor fault injection
- [ ] THM-WP-TST-07 — State machine tests
- [ ] THM-WP-TST-08 — NVS tests
- [ ] THM-WP-TST-09 — OTA tests
- [ ] THM-WP-TST-10 — Protocol tests
- [ ] THM-WP-TST-11 — Allocation failure tests
- [ ] THM-WP-TST-12 — Concurrency/race tests
- [ ] THM-WP-TST-13 — Static analysis
- [ ] THM-WP-TST-14 — Fuzzing
- [ ] THM-WP-TST-15 — Security tests
- [ ] THM-WP-TST-16 — Coverage report
- [ ] THM-WP-TST-17 — Free GitHub Actions workflows
- [ ] THM-WP-TST-18 — Automated ESP32-C3 builds
- [ ] THM-WP-TST-19 — Automatic ELF/MAP/BIN reports
- [ ] THM-WP-TST-20 — Performance regression checks

## 24. Physical deployment gates

Priority: critical. Traceability: THM-OPEN-001–005.

- [ ] THM-WP-P0-01 — PCB GPIO polarity reset ROM brownout isolated bench
- [ ] THM-WP-P0-02 — Heater-fan coordination shutdown latency fault latch
- [ ] THM-WP-P0-03 — NTC topology calibration tolerances invalid readings
- [ ] THM-WP-P0-04 — Independent thermal cutoff stuck-on switch power isolation protective earth as applicable
- [ ] THM-WP-P0-05 — THERMION flash layout bootloader security state rollback recovery

## 25. Product acceptance domains

Priority: critical. Traceability: research/agent02/CONSOLIDATED-RESEARCH.md.

- [ ] THM-WP-AC-01 — Physical board identity pad/strap and pin ownership
- [ ] THM-WP-AC-02 — Reset partial power and physical isolation
- [ ] THM-WP-AC-03 — External event loss interrupt and deadline independence
- [ ] THM-WP-AC-04 — Sensor identity and common-mode bias
- [ ] THM-WP-AC-05 — Calibration and independent protection uncertainty
- [ ] THM-WP-AC-06 — Per-channel sample validity age and epoch
- [ ] THM-WP-AC-07 — Residual heat outliers and physical protection
- [ ] THM-WP-AC-08 — Independent supervision and regulation boundary
- [ ] THM-WP-AC-09 — Regulation numerics and state integrity
- [ ] THM-WP-AC-10 — Matched plant response and comparative performance
- [ ] THM-WP-AC-11 — Exclusive authority handoff stop and re-arm
- [ ] THM-WP-AC-12 — Coherent source observations unknown/explicit off
- [ ] THM-WP-AC-13 — Fault persistence versus runtime intent
- [ ] THM-WP-AC-14 — Non-destructive configuration lifecycle
- [ ] THM-WP-AC-15 — Authenticated maintenance and image/boot evidence
- [ ] THM-WP-AC-16 — Transport trust advisory plane and provisioning
- [ ] THM-WP-AC-17 — Reconnect readiness and measured radio profile
- [ ] THM-WP-AC-18 — Network resource lifetime and teardown
- [ ] THM-WP-AC-19 — RAM/stack/queue budgets and workload measurement
- [ ] THM-WP-AC-20 — Bounded passive diagnostics and data loss
- [ ] THM-WP-AC-21 — UI truthfulness capability and cache
- [ ] THM-WP-AC-22 — Exact build dependency and artifact provenance
- [ ] THM-WP-AC-23 — Test separation and no-actuator research profiles
- [ ] THM-WP-AC-24 — Scope discipline and unverified feature requests
- [ ] THM-WP-AC-25 — Independent provenance privacy and claim correction

## 26. Release and delivery

Priority: critical. Traceability: AC01–25; FW/RAM/CPU/WIFI acceptance.

- [ ] THM-WP-REL-01 — First complete THERMION build
- [ ] THM-WP-REL-02 — Integrated system tests
- [ ] THM-WP-REL-03 — Feature comparison with original firmware
- [ ] THM-WP-REL-04 — Matched Flash RAM CPU Wi-Fi report
- [ ] THM-WP-REL-05 — Long-duration stability
- [ ] THM-WP-REL-06 — Final safety review
- [ ] THM-WP-REL-07 — Firmware BIN packages
- [ ] THM-WP-REL-08 — USB installation package
- [ ] THM-WP-REL-09 — OTA package
- [ ] THM-WP-REL-10 — SHA-256 manifests
- [ ] THM-WP-REL-11 — SBOM and licenses
- [ ] THM-WP-REL-12 — User guide
- [ ] THM-WP-REL-13 — Service and recovery guide
- [ ] THM-WP-REL-14 — GitHub Release
- [ ] THM-WP-REL-15 — THERMION v1.0.0 acceptance

## 27. Conditional archival and residual research

Priority: conditional. Traceability: A01-GAP-01/05; THM-OPEN-006; R054-FIND-001; THM-A00-FIND-104/105.

- [ ] THM-WP-RES-01 — Recover historical Prusa Stage 02 archive only with authorized evidence
- [ ] THM-WP-RES-02 — Verify Prusa 0.8.2 provenance only on new authorized evidence
- [ ] THM-WP-RES-03 — Test conditional VFS ownership concern if reachable in selected product
- [ ] THM-WP-RES-04 — Test conditional C++ TLS lifecycle concern if selected provider is used
- [ ] THM-WP-RES-05 — Investigate unresolved indirect calls only for a concrete product requirement

## Fixed optimization acceptance checkpoints (cross-reference, not additional checklist entries)

[Canonical 16-checkpoint ledger](research/agent98/OPTIMIZATION-PROGRESS.md): 8/16 evidenced; bounded desk/static 8/8. Open: FW-03 complete matched link/map/partition baseline and delta; FW-04 feature-equivalent reproducibility; RAM-03 capability heap/largest block/task high-water; RAM-04 simultaneous peaks and allocation-failure cleanup; CPU-03 matched target cycles/utilization/latency; CPU-04 deadline/jitter/regression; WIFI-03 controlled RF/throughput/loss/RTT/reconnect; WIFI-04 adverse-network and local-control isolation. Do not confuse THM-WP-RAM/CPU IDs with these canonical evidence IDs.

## Controlling source records

- [Unified research catalogue Rev 08](research/CONSOLIDATED-RESEARCH.md), [Agent 02 AC01–25](research/agent02/CONSOLIDATED-RESEARCH.md), [Agent 01 gaps](research/agent01/CONSOLIDATED-RESEARCH.md), [Agent 98 R062](research/agent98/R062-final-receipt-verification.md), [Agent 99 R015](research/agent99/R015-closure-delta.md).
- [Draft safety requirements](spec/requirements.md), [canonical open gates](research/open-issues.md), [historical Agent 00 record](AGENT-00-HANDOVER.md).

## Owner modularity requirement — 2026-12-25 (existing task acceptance criteria)

[Modular architecture contract](spec/MODULAR-ARCHITECTURE.md) applies to CR-02/03/04/06/07/08, SDK-05/11/12, HAL, MOD, TST and relevant SAF/AC. Require component dependency graph, versioned public contracts, private state, exclusive output authority, independent contract tests, change-impact classification and full-image regression receipts. No direct cross-module private access or cyclic dependencies. Do not add checklist IDs or mark tasks complete merely because this design was documented. Existing 342-entry denominator and eight outstanding optimization evidence checkpoints unchanged.


Modular acceptance refinement: [Rev 02](spec/MODULAR-ARCHITECTURE.md) and [declared graph](spec/MODULE-GRAPH.json). CR/SDK/HAL/TST existing tasks must enforce actual generated graph, raw actuator ownership, separate transport/API, profile exclusion, lifecycle and timing/resource contracts. No new checklist IDs or completion claims from the design validator.

Rev 02.1: require explicit [runtime binding contracts](spec/MODULE-PORTS.md), fixture exclusion, current supervisor/authority generation, dedicated local STOP, authenticated command path and serialized maintenance/storage. Existing CR/HAL/MOD/TST/SAF work only; no denominator change.

Rev 02.2: preserve reviewed module dependency/profile and essential runtime-port policy, run all three design checks, then verify actual generated graph and link/capability/resource effects in existing implementation tasks. No new checklist IDs.

Rev 02.3 integrates [research-derived functional contracts](spec/MODULAR-RESEARCH-CROSSWALK.md) within existing CR/HAL/MOD/SDK/TST and SAF/AC tasks; no additional task denominator, no closed product receipts.

Rev 02.4: apply [selective composition](spec/MODULAR-SELECTION.md) to existing SDK/CR/optimization work; validate actual enabled features and omitted providers at build/link stage. No denominator change.

## Execution sequence (2026-12-25)

[Master execution workflow](DEVELOPMENT-WORKFLOW.md) maps every existing THM-WP ID to one primary stage, with bounded milestone prerequisites, parallel work and conditional evidence. No additional checklist IDs or status changes; the workflow supersedes earlier rough sequencing only, not requirements or safety policy.

Rev03: [research-to-workflow register](research/RESEARCH-TO-WORKFLOW.md) maps research and direct Dragon findings to existing task owners; no new task IDs or completed product items.

Rev04: Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Exceptions](spec/research-index/EXCEPTIONS.json) identify 36 uncertain topic routes and 15 weak artifact links; verify relevant ones, not global prerequisites. Independent implementers receive reviewed neutral obligations only. The [current project manifest](CURRENT-PROJECT.json) records current counts; no checklist changes.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.

## Active WF-04 checkpoint (THM-POL-001)

Partial work: SDK-02/05 and TST-01/02/03/13/17 host-only foundation and CI; target SDK evidence and remaining tasks open. CR-04 independent review not performed; active staffing requirement superseded by owner policy, not counted as PASS. All original 342 checkboxes retained until evidence warrants closure.

Rev115 final: exact 921934173b7e733337a4c2248738dfd62cc900f3 all three workflows SUCCESS; combined 51840762448 job 160270744561, 837/2103 original and 35/45 accepted limits, 180 negative cases, zero regressions/warnings, 155212 B full mock ELF. Host 63260 checks/profile, HTTP 19463, 113 CTest/profile. [Receipt](WF10-HTTP-REUSE-REV115-RECEIPT.json).

Rev116 / WF14 Rev01: new standalone offline image compatibility witness in firmware/update_mock, outside existing declared host/target/product profiles. Trace THM-NR-15-01 and THM-WP-OTA-02/03/09, TST-09. Reject unknown image/target, kind or exact board/layout/boot/security mismatch, size overflow of capacity, and absent/rejected/mismatched independently supplied synthetic integrity and authorization observations; bind both to full request. No actual crypto, image parsing, authority, I/O, flash addresses, stateful replay or deployment. 5153 declared checks/profile in dedicated free host CI, including 4096 Boolean combinations, closed enum inventories and exact binding mutations. Existing budgets preserved; no product task closure. Same-agent review. Next verify exact CI then lifecycle scope; do not claim authentication or safe maintenance from fixture compatibility.

Rev117 / WF14 Rev02: Rev116 exact ee3772a4c887b93ba91dd3b539a7dad75b114ea6 all five workflows SUCCESS; update host 51841849056 both profiles 5153 checks, 1 CTest each, zero warning markers. [Receipt](WF14-IMAGE-COMPATIBILITY-REV01-RECEIPT.json). Add separate one-shot serialized in-memory lifecycle witness for application image only. Begin rechecks assessment and exact prior-running synthetic observation; require ordered independently supplied transfer/selection/running/validation/confirmation evidence bound to exact request and sequence, with exact candidate running identity. Wrong current evidence/gap/duplicate transitions to recovery_required, older nonzero attempt ignored, interruption cannot infer rollback or confirmation. Only exact verified prior-running observation can end recovery; no restart or reusable authority, durable state or generation ledger. Test all 3125 five-event sequences, each interruption boundary, stale/contradictory observations and invalid prior. Scope THM-NR-15-02 and THM-WP-OTA-06/07/08/12, TST-09 partial only; no actual write, boot, rollback command, safe maintenance, authentication, product profile, storage or physical acceptance. Existing sources/budgets unchanged. Same-agent review. Next verify CI, then design separate durable interruption evidence and maintenance/context qualification without operation authority.

Rev118 / WF14 Rev03: Rev117 exact 8dc9efe46cf51806bd509b947f1b0f2fa832cfbd all five workflows SUCCESS; run 51842649920 both profiles 5153 image + 22050 lifecycle checks = 27203, 2 CTest each, zero warnings. [Receipt](WF14-LIFECYCLE-REV02-RECEIPT.json). Add 166-byte explicit little-endian versioned historical checkpoint codec, closed phase/sequence inventory, full request/prior identities, CRC-32/ISO-HDLC accidental corruption check. No implicit struct serialization; reject wrong length/version/reserved/magic, corruption and impossible phase/sequence even with valid CRC. Valid record ALWAYS requires fresh reconciliation, even recorded confirmation or prior-running observation; invalid/absent record is unknown. No restore-to-active method, storage writes, atomicity, actual power-loss durability, authenticity or freshness claim. Test every torn prefix and single-bit mutation, 65536 phase/sequence pairs through encoder and independently resealed decoder, valid states, full-width values and actual lifecycle views. Scope THM-NR-15-02, OTA-08/12 and TST-09 partial only. No selected profile, existing budgets unchanged, no product task closure or physical operation. Same-agent review. Next verify exact CI then separately model stale/conflicting records and fresh independently sourced boot/context evidence; actual storage and maintenance admission remain open.

Rev119 / WF14 Rev04: Rev118 exact 9fe050e81084c7c4033410f5bc408e70ccedbdf1 all five workflows SUCCESS; run 51843334167 both profiles 5153 image + 22050 lifecycle + 132619 checkpoint checks = 159822, 3 CTest each, zero warnings. [Receipt](WF14-CHECKPOINT-REV03-RECEIPT.json). Add separate conservative two-copy restart reconciliation function. Neither missing/corrupt copy nor differing CRC-valid checkpoints is accepted; do not choose newest generation/sequence. Require exact independently supplied synthetic expected request, prior image and current target, verified context and nonzero epoch; boot observation must bind that epoch and full request, then exact candidate or prior running identity. Only reports observed identity, regardless of historical phase; no confirmation, actual freshness/authentication, rollback, resume or permission. Two identical copies are not proof of durability or authenticity; restrictive corroboration is not an atomic journal selection algorithm. Exercise every torn prefix in both positions, conflicting valid records, 256 gate combinations, full enum inventory, exact running identity and all valid historical phase/sequence pairs. Scope THM-NR-15-02, OTA-06/07/08/12, TST-09 partial only; no physical operation, actual provider or product acceptance. Existing profiles/budgets unchanged. Same-agent review. Next verify exact CI then prioritize independent maintenance context evidence or actual offline artifact compatibility, rather than expanding equivalent synthetic cases.

Rev120 / WF14 Rev05: Rev119 exact 2e8613c64f5013771ddd962707b1238bda47c0bc all five workflows SUCCESS; run 51843689798 both profiles 161004 checks (1182 reconciliation), four CTest each, zero warning markers. [Receipt](WF14-RECONCILIATION-REV04-RECEIPT.json). Move beyond synthetic integrity tokens: add actual read-only offline artifact verifier using Python standard-library SHA-256, strict positive uint64 expected size, canonical lowercase expected digest, regular-file checks, bounded 65536-byte chunks and one-byte EOF check, descriptor/path metadata consistency, explicit failure results and JSON CLI. Expected values must be independently obtained; regular local file in trusted offline workspace only. Metadata is not adversarial immutability, SHA-256 is not authentication, no ESP image parsing, target compatibility, storage or write authority. No custom crypto or new dependencies. Twenty unittest methods (known vectors, sizes, corruption, short read/growth, changed metadata/path, nonregular files, I/O and CLI). Run once in normal host CI, not a sanitizer claim for Python. No existing C++ source/profile/budget changes, no product task closure or physical operation. THM-NR-15-01/04, OTA-02, USB-04/05, TST-09 partial evidence. Same-agent review. Next verify actual CI, then independently sourced signed package/format and context policy; no flash operations.

Rev121 / WF14 Rev06: Rev120 exact 5c376e19be1c10c574680dc468096e2b02080523 all five workflows SUCCESS; run 51844397451 C++ 161004 checks/profile, four CTest/profile, zero warnings; 20 Python artifact unit tests passed, no skips. [Receipt](WF14-ARTIFACT-REV05-RECEIPT.json). Add independent pure immutable-byte ESP32-C3 single-image structure inspection, based on public Espressif documentation, no copied implementation. Check 24-byte header, magic, declared segment count (conservative 1..16), chip ID 5, hash flag, bounded segment lengths, zero padding and XOR checksum, optional appended SHA-256, exact EOF. Reject unsupported trailing bytes including signed extensions and concatenated/merged images; no inference that an unsigned structure is an application, safe executable or device-compatible image. Host-only 16 MiB inspection limit is a local policy, not flash capacity. No device I/O, flash addresses, secure boot signature verification, actual product or physical operation. 16 Python unit methods plus parameterized tests, no original C++/resource gate changes. Trace THM-NR-15-01/04, OTA-02/03/09, USB-04, TST-09 partial only. Sources: https://docs.espressif.com/projects/esptool/en/latest/esp32c3/advanced-topics/firmware-image-format.html ; https://docs.espressif.com/projects/esp-idf/en/v4.3.1/esp32c3/api-reference/system/app_image_format.html . Documentation excerpts consulted, no vendor source code reused. Next verify CI, then cross-check a generated non-actuating SDK fixture against actual pinned tools; signature/authorization and qualified context remain separate.

Rev122 / WF14 Rev07: Rev121 exact 10ca56235a26772b4039f51a531c63700d9ac215 all five workflows SUCCESS; run 51844889036 C++ 161004 checks/profile, four CTest each, 36 Python tests (20 artifact + 16 structure), zero warnings/skips. [Receipt](WF14-IMAGE-STRUCTURE-REV06-RECEIPT.json). Add separate CI for actual SDK-generated image crosscheck from unchanged WF04 non-actuating target fixture. Pin existing SDK container digest and exact SDK commit, build only inside network-none container; run existing link inventory verifier then inspect fixed generated app binary and compare with documented esptool v4/v5 offline image-info checksum, appended validation hash and segment count. Record version, exact generated size/digest and four corruption/truncation/trailing mutation results. Same-artifact digest correlation is not independent authenticity. No flash/run/serial/device access, image upload or release, no changes to existing target sources or resource ceilings. No product task closure; THM-NR-15-01/04, OTA-02/03, USB-04, TST-09 partial only. Review same-agent. Next verify exact new CI and correct version-specific output assumptions if needed. Sources: https://docs.espressif.com/projects/esptool/en/latest/esp32c3/esptool/basic-commands.html ; https://docs.espressif.com/projects/esptool/en/release-v4/esp32c3/esptool/basic-commands.html ; https://docs.espressif.com/projects/esptool/en/latest/esp32c3/migration-guide.html .

Rev123 / WF14 Rev08: Rev122 exact 9a0cf183763e67936df3b3b2752fbbf6b7db4fec all six workflows SUCCESS; host 51845414070 both profiles 161004 checks, four CTest each, 36 Python tests, no warnings/skips. SDK 51845414182 job 160285621884 actual generated non-actuating BIN 116944 B, SHA-256 53bb8cad80b2ce8ed74a0a24af433cec47b2528c89ea1b4a4801ab3d9c4c1b95, six segments, esptool 5.6.0, checksum and appended digest valid, four mutations rejected, exact source inventory verified. [Receipt](WF14-SDK-IMAGE-REV07-RECEIPT.json). Add real detached Ed25519 signature verification for a fixed domain-separated canonical ASCII fixture manifest using OpenSSL pkeyutl (Linux trusted host, no custom crypto). Require separate trusted SHA-256 of exact Ed25519 SPKI DER public key, exact caller-supplied generation, strict schema/size/algorithm bounds; signature then immutable image size/hash and supported appended-hash structure. Positive output is signed fixture match only, no ESP Secure Boot signature, actual release trust store, durable anti-rollback, device context or write admission. Ephemeral test private keys generated only in CI, no private keys committed. 15 Python test methods (real signatures, tampering, wrong signer/key, generation, malformed signed manifest, unsupported signed image, unavailable verifier). Existing normal host workflow discovers tests; no product source/profile/resource changes. Partial THM-NR-15-01/04 and OTA-02/09, USB-04, TST-09 evidence, no product closure or physical operation. Same-agent review. OpenSSL command source: https://docs.openssl.org/3.0/man1/openssl-pkeyutl/ . Next verify exact CI and independently sourced maintenance/authorization context; no physical access.

Rev124 / WF14 Rev09: Rev123 exact bbee4bef8336e384a06342e66a6359f56b6a3b59 all five workflows SUCCESS; run 51845879714 both profiles 161004 C++ checks, four CTest each, 51 Python tests including 15 actual Ed25519 fixture tests, zero warnings/skips. [Receipt](WF14-SIGNED-FIXTURE-REV08-RECEIPT.json). Add separate stateless C++23 maintenance evidence witness (THM-NR-15-03; THM-WP-OTA-10/12, TST-09 partial). Require exact application request and boot/maintenance epoch, independently supplied verified optional generation floor (unknown distinct from explicit zero), strictly newer generation, five distinct current synthetic STOP, revoked heat, thermal-safe, exclusive storage and configuration-compatible observations, each bound to whole scope and half-open observation interval. No clock provenance, provider authenticity, physical heat assessment, real flash lease, durable floor, anti-rollback or permission; positive result means fixture conditions observed only. No change to previous lifecycle or signed fixture interface, no integration or selected profile; actual trust binding and continuous authority revocation remain open. Tests 64 combinations, full finding enums for each evidence/floor, per-field identity mutations, invalid intervals, generation and uint64 time boundaries (1696 declared assertions per profile). Existing resource ceilings and product task denominators unchanged. Same-agent review. Next verify CI; then actual cross-language fixture evidence correlation and explicit unresolved trust/storage/physical dependencies rather than indefinite synthetic expansion.

Rev125 / WF14 Rev10: Rev124 exact 28b2fefc0290ad08e379537794f8935bc4b75692 all five workflows SUCCESS; run 51846308253 both profiles 162700 C++ checks (1696 maintenance), five CTest each, 51 Python tests, zero warnings/skips. [Receipt](WF14-MAINTENANCE-REV09-RECEIPT.json). Add test-only cross-language orchestration: actual Ed25519 signed immutable synthetic image verification in Python, then generation/size/SHA-256 passed to a separate compiled C++ fixture probe with independently fixed expected identity for 80-byte abc-labelled original test image. Probe uses actual assessment/lifecycle/maintenance/checkpoint/reconciliation modules without changing them. Positive observations are never operational authority; argv is NOT authenticated, all maintenance/boot inputs are synthetic, generation floor is not durable. Test different valid signed image/generation, signature rejection before probe, stale/expired context, heat evidence revocation and interruption before running event, checkpoint conflict and strict probe input. Eight new Python methods, normal host CI uses compiled probe; sanitizer builds probe but cross-language Python runs normal only. No product ABI, firmware profile, resource budget, storage or physical operation change. Partial AC15/OTA/TST evidence only; no product closure. Same-agent review. Next verify CI and consolidate WF14 bounded evidence, then identify remaining materially unblocked workflow tasks without multiplying synthetic variants. Real trust store, durable anti-rollback, atomic storage, independently sourced safety/boot evidence and USB/OTA provider remain open.

Rev126 / WF14 bounded checkpoint and WF11 Rev01: Rev125 exact 869e85cc7b74f6352cf9c625e1c4ac106981d388 all five workflows SUCCESS; run 51846793536 both profiles 162700 C++ checks, five CTest each, 59 Python tests including eight real signed cross-language tests, zero warnings/skips. [Receipt](WF14-CROSS-LANGUAGE-REV10-RECEIPT.json). WF14 offline evidence chain verified, not full milestone or product acceptance; real storage/atomicity, durable anti-rollback, release trust, safety/boot providers and USB/OTA integration remain open. Stop equivalent synthetic variants. Begin WF11 isolated original provider-neutral advisory observation owner after bounded WF08/10 foundations. THM-NR-12-01/02/03, INT-01/06/07/08/09 partial: verified synthetic provider/peer/model/firmware/capability identity, monotonic session, separate job and signed millidegrees-C fields with independent sequence/time, missing/null/invalid/stale/unsupported/value, explicit off/zero, no refresh of omitted fields, retirement and regression handling. No vendor schema, transport, real compatibility, mode or output authority. Dedicated host-only GNU C++23 normal/ASan/UBSan CI. No changes to existing profiles/ceilings or 342 task denominator. Same-agent review. Next verify WF11 CI then assess actual public provider contract mappings separately.

Rev127 / WF11 Rev02: Rev126 exact d2f9eb6dd18bb35fb92f843ce64ee76c93d4bf2b all six workflows SUCCESS; WF11 51847385005 both profiles 2099 checks, one CTest each; WF14 51847385212 both profiles 162700 checks, five CTest each, 59 Python tests, zero warnings/skips. [Receipt](WF11-OBSERVATION-REV01-RECEIPT.json). Reject samples preceding current session start without advancing field history. Contract revision 2 appends distinct cancelled job enum (prior ordinals unchanged; no persisted/wire ABI). Original predecoded Moonraker mapping of documented print_stats.state, explicitly selected temperature sensor, finite Celsius to signed millidegrees (nearest ties away from zero), invalid/out-of-range values rejected, unrelated sensor omitted. No JSON, transport, remote clock correlation, actual compatibility or control. Public sources https://moonraker.readthedocs.io/en/stable/printer_objects/ ; https://moonraker.readthedocs.io/en/stable/external_api/printer/ ; https://www.klipper3d.org/Status_Reference.html . Partial INT-01/03/07/08/09, NR-12-01/02/03; no product closure, no changes to other modules/profiles/ceilings. Same-agent review. Verify CI then assess read-only provider envelope.

Rev128 / WF11 Rev03: Rev127 exact c6828a87c17fe8fa6fdc2b1f52857c86311f1b55 all five workflows SUCCESS; run 51848106394 both profiles 2102 observation + 553 mapping checks = 2655, two CTest each, zero warnings. [Receipt](WF11-MOONRAKER-MAPPING-REV02-RECEIPT.json). Add separate host-only bounded immutable UTF-8 JSON-RPC response parser for solicited printer.objects.query, strict positive uint64 request ID, external session-label equality, duplicate-key and nonfinite rejection, 8192-byte cap, exact response envelope, explicit machine ready condition separate from job state, remote error rejection, missing/null/invalid/value separation and explicitly selected temperature object only. Remote eventtime is metadata in Klipper clock domain; no local freshness conversion or proof of identity, request consumption, transport authentication, actual provider, C++ bridge or control. Twelve Python unit methods (normal host only); existing C++ checks and profiles unchanged. Sources: https://moonraker.readthedocs.io/en/stable/external_api/introduction/ ; https://moonraker.readthedocs.io/en/stable/external_api/printer/ ; https://moonraker.readthedocs.io/en/stable/printer_objects/ . Partial NR-12-01/02/03, INT-01/03/07/08/09; no product closure or physical operation. Same-agent review. Next verify CI then bind a bounded one-outstanding-request/clock correlation fixture and cross-language mapping; actual provider trust remains open.

Rev129 / WF11 Rev04 correction: Rev128 exact 2bcac4a53ba83d4b7c321890be9d88d4ac6b8d06 four documentation/consistency workflows SUCCESS, WF11 51848527740 FAILURE: host ON and OFF 2655 C++ checks and two CTest each pass; normal Python 11/12, test_duplicate_keys_and_json_limits expected invalid_json, observed invalid_envelope. [Rejection receipt](WF11-JSON-ENVELOPE-REV03-REJECTION-RECEIPT.json). Root cause: no explicit structural nesting bound; runtime-dependent decoder recursion behavior. Add deterministic 32-container maximum before json.loads, bounded by existing 8192-byte input limit, quote/escape-aware scan; full syntax and duplicate/nonfinite checks retained. Keep all original negative cases; add four methods for exact depth boundaries (arrays/objects/mixed), quoted delimiters, pre-decode rejection and malformed nesting, 16 declared Python methods. No C++/profile or product resource changes, no live transport or authority. Same-agent review. Next verify exact CI before adding one-outstanding request ownership or clock correlation.

Rev130 / WF11 Rev05: Rev129 exact 611030cca182d60ac772fdee005e1d408b0612db all five workflows SUCCESS; run 51848899256 both profiles 2655 C++ checks, two CTest each, 16 Python tests, zero warnings/skips. Original failing JSON-depth test retained and passed. [Receipt](WF11-JSON-ENVELOPE-REV04-RECEIPT.json). Add serialized offline Python query owner: one pending request, monotonic nonzero session generation and per-session request ID, fixed selected sensor, uint64 local request/receipt interval and exclusive deadline, consume response once, retire on timeout, local clock regression or malformed/ambiguous current-session response, reject remote eventtime equality/regression conservatively; unrelated session ignored without consuming pending request. Remote eventtime never converted to local sensor acquisition time; request/receipt timestamps are correlation only, no freshness or clock provenance. Eleven additional Python test methods, normal host only; existing C++ sources/ceilings unchanged. No actual network, authenticated transport, vendor compatibility or control, no task closure. Same-agent review. Next verify exact CI and correlate parser/owner with C++ mapping using explicit synthetic time evidence; actual transport and field acquisition clock remain separate.

Rev131 / WF11 Rev06: Rev130 exact 3af52285592fcfee1b510afacbd5a116e2d7147a all five workflows SUCCESS; run 51849656849 both profiles 2655 C++ checks, two CTest each, 27 Python tests (11 request owner), zero warnings/skips. [Receipt](WF11-REQUEST-OWNER-REV05-RECEIPT.json). Add explicit session identity to successful Delivery (append optional field; no existing failure output changes). Add test-only typed argv bridge and compiled C++ mapping/observer probe; per-field independently supplied synthetic TimeEvidence must bind exact session/request and lie within request/receipt interval. No timestamp inferred from eventtime, request or receipt; interval restriction is fixture-only, not proof of acquisition. Test independent freshness, missing/wrong evidence, null/invalid, timeout/clock retirement and reconnect, old session, wrong request, omitted fields and duplicate delivery. Eight new Python integration methods, normal host only; sanitizer compiles probe but does not execute Python orchestration. Probe argv and synthetic context are not authenticated or product interfaces; no actual transport, clock correlation, mode/actuator permission or compatibility. Other C++ source/profile/ceilings unchanged. Same-agent review. Next verify CI then assess documented remaining provider mappings and actual dependency gaps, without equivalent test expansion.

Rev132 / WF11 Rev07: Rev131 exact 953be4a51c58970935ea21603f708dce277946b2 all five workflows SUCCESS; run 51850226807 both profiles 2655 C++ checks, two CTest each, 35 Python tests including eight cross-language tests, zero warnings/skips. [Receipt](WF11-MOONRAKER-CHAIN-REV06-RECEIPT.json). Add isolated original predecoded PrusaLink GET /api/v1/job mapping based on pinned public OpenAPI draft https://github.com/prusa3d/Prusa-Link-Web/blob/a67f306bc878009be0e27864a01a1837e5c4cf06/spec/openapi.yaml (schema contract only, no reference implementation). 200 requires body, decoded current job ID and exact documented job state; other required job fields progress/time and complete schema parsing remain outside this predecoded subset. 204 without content yields explicit no-current-job observation, not idle/off; other HTTP statuses unavailable; malformed 200/204 must retire/invalidate by external owner, no successful empty patch. Contract revision 3 appends stopped (prior enum ordinals preserved) to distinguish STOPPED from FINISHED and cancelled. Printer machine states are not job states; no nozzle/bed-to-chamber substitution, chamber unsupported for this slice. Job ID opaque signed 64-bit fixture token, not sequence; no API range claim. Exhaust all uint16 HTTP statuses, enum and malformed boundaries, observation lifecycle. Existing Moonraker sources unchanged except common enum extension; no product, network, credentials, HTTP parser, real transport, actual acquisition proof, or control. Partial NR-12-01/02/03 and INT-01/05/07/08/09 subject to canonical inventory; no product closure. Same-agent review. Verify CI; next assess Bambu/Snapmaker documented read-only contract and actual provider blockers.

Rev133 / WF11 Rev08: Rev132 exact 1158e96114028f8aa2467fe187319c58ceec1feb all five workflows SUCCESS; run 51850686778 both profiles 68762 C++ checks (66107 PrusaLink), three CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-PRUSALINK-MAPPING-REV07-RECEIPT.json). Add independently authored isolated Bambu legacy advisory owner based solely on retained neutral research/bambulab-01.md, research/bambulab-02.md and research/bambulab-03.md static facts, not vendor implementation. Map only RUNNING/PAUSE/FINISH/FAILED, keep unknown/transition states invalid. Externally predecoded normalized signed millidegrees, no raw packed-temperature decoding, no model support inference. Require explicit full supported-field coverage before delta; never reconstruct or refresh omitted fields. Synthetic contiguous local ordinal and independently supplied continuity evidence required; not real MQTT sequence or loss proof. Session mismatch ignored, current ambiguity/gap/invalid timing retires and clears, reconnect requires new generation and full baseline. Clock and identity remain fixture inputs. No actual LAN/MQTT/TLS, commands, authorization bypass, dialect qualification, physical compatibility or heater authority. Snapmaker remains model/dialect-specific; existing research does not establish universal runtime contract. No product profile or existing budget changes; same-agent review. Next verify exact CI and assess Snapmaker U1 scoped Moonraker compatibility separately from Original/SM2/Artisan/J1; no unsupported inference.

Rev134 / WF11 Rev09: Rev133 exact 87ad0fb9eba3f57f7b8e94169287586dd239eaa5 all five workflows SUCCESS; run 51851277393 both profiles 68850 C++ checks (88 Bambu), four CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-BAMBU-LEGACY-REV08-RECEIPT.json). Extend only Bambu fixture contract to revision 2. Retained neutral research BBL-02 describes low/high 16-bit current/target representations; actual units/model/firmware remain unqualified. Explicit per-session synthetic whole-Celsius unit selection is required before interpreting packed data, default unknown; no actual unit or model inference. Legacy input already normalized. Current low word only, high target never published; same-frame representations must match time, sequence and value/kind; contradictory data replaces previous field with invalid, ambiguous timing retires session. Unknown units never fall back to legacy on a dual report. Preserve missing/null/invalid and supported-field coverage. Exercise all 65536 current words with varied high words (bit patterns not physical temperatures), full unit enum, dual conflicts and reconnect. No real raw JSON/MQTT, acquisition evidence, sensor calibration, vendor compatibility or control. No changes to other modules, profiles or resource ceilings. Snapmaker U1 research supports distinct Moonraker-based candidate, not generic Snapmaker compatibility; original/SM2/Artisan/J1 protocols remain open. Same-agent review. Verify exact CI then prioritize model-specific provider boundary, not additional equivalent bit-pattern cases.

Rev135 / WF11 Rev10: Rev134 exact 57855ebd976c7cbdd32604c911c130c35b46aecf all five workflows SUCCESS; run 51851774782 both profiles 265765 C++ checks (197003 Bambu), four CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-BAMBU-PACKED-REV09-RECEIPT.json). Review found Bambu wrapper observed the clock before checking incoming session; unrelated-session ticks could advance/retire the current owner. Check exact session first; current clock regression reports retired. Three regression assertions. Add separate original U1 qualification/full-query witness using existing Moonraker mapping and common Observer without copying vendor source. Require exact session-bound synthetic U1 family, Moonraker query dialect, verified object inventory, selected sensor for supported chamber only, monotonically increasing request ID and explicit correlated/ready/complete query evidence. Missing supported requested field, mismatched sensor/sequence, duplicate current query or invalid local time retires all data. Other families/dialects excluded, unsupported fields not published, explicit null/invalid retained, silence expires each field. No subscription, SACP, real identity/transport/clock proof, actual model compatibility or command/control. Research basis research/agent01/snapmaker-05.md, snapmaker-06.md and snapmaker-09.md (cache omission and distinct model protocols). No selected profile, resource or product task closure; same-agent review. Verify CI; other Snapmaker model protocols remain open pending separately qualified read-only observations.

Rev136 / WF11 Rev11: Rev135 exact 0bcc3328893ca066ed782eb111062b59b2e8c1a4 all five workflows SUCCESS; run 51852403855 both profiles 266868 C++ checks (1100 U1, 197006 Bambu), five CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-U1-REV10-RECEIPT.json). Add independent SM2 coarse controller-screen status witness based on neutral research/agent01/snapmaker-05.md and snapmaker-04.md; no vendor implementation reused. Source-specific code 0 unclassified, 3 work-or-transition, 4 pause-or-transition; all other codes invalid. Separate namespace exposes no Job, chamber or other temperature, fan or control field. Explicit exact model/representation qualification, verified synthetic integrity and availability, local observation time, monotonic sequence, session generation and silence expiry; current ambiguous evidence retires, unrelated sessions cannot affect clock, unknown raw code clears previous value. Share family enum via neutral header without changing U1 behavior or ordinal values. Exhaust uint8 code/model/qualification inventories and lifecycle boundaries. No actual SACP framing, authorization, remote acquisition proof, actual compatibility, LAN provider or safety authority. Original/Artisan/J1 remain separate open cases; no product profile/ceilings/checkbox changes. Same-agent review. Next verify CI; avoid inventing job or temperature mapping from ambiguous screen groups.

Rev137 / WF11 Rev12: Rev136 exact b2ea1da5cee5e7b3816fbf4ab7f41d7bc4dbdf46 all five workflows SUCCESS; run 51852915617 both profiles 268715 checks (1847 SM2), six CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-SM2-REV11-RECEIPT.json). Add original bounded J1/Artisan bed body decoder based on neutral research/agent01/snapmaker-01.md and snapmaker-02.md (no vendor implementation reuse). Explicit externally qualified session/model/layout and module/zone inventory; separately supplied integrity, correlation and result zero. Exact single 9-byte or dual 17-byte payload shape, little-endian signed int32 current in millidegrees, J1 signed16 vs Artisan unsigned16 target in separate field, opaque dual suffix, reject unknown/duplicate/missing zone or trailing bytes without partial output. Neither bed zone nor target is air chamber temperature. No actual SACP frame, request owner, transport, measurement freshness, physical range/compatibility, job or control authority. Original-specific interface remains open: retained research does not establish authorized observation dialect. No product tasks closed, profile or resource budget change. Same-agent review. Verify CI then address remaining actual provider dependencies, not repeated equivalent fixtures.

Rev138 / WF11 Rev13: Rev137 exact 3c41870a3f902ce31ae106b373d20c3466ba3c96 all five workflows SUCCESS; run 51853471086 both profiles 270814 checks (2099 J1/Artisan bed), seven CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-J1-ARTISAN-BED-REV12-RECEIPT.json). Add independently authored exact SACP frame inspection based on pinned public packet schema and numeric checksum facts, not copied manufacturer implementation. Header CRC-8 poly 0x07/init 0, little-endian length = payload+8 and trailer, total length+7, checksum big-endian word pairs with unpaired byte in LOW position (not ordinary TCP/IP odd-byte padding), end-around carry. Local cap length 1024 (not protocol maximum), version 1, documented peers 0..2 and attributes 0/1 only. Reject short, excessive, extra, corrupt or unsupported frames without exposing partial header; no borrowed payload view. Fixed independently calculated synthetic vectors, all single-bit mutations, truncations, full version/peer/attribute inventories, length and sequence boundaries. No streaming, actual device captures, authentication, request correlation, command generation or actual provider admission. Sources: https://github.com/Snapmaker/Snapmaker-SACP/blob/1e66470d81555416dca4f854d9d9277b0e905386/docs/Packet.md ; same pinned src/helper.ts and src/communication/Packet.ts, numerical conventions only; research/agent01/snapmaker-01.md and snapmaker-02.md. Original-specific authorized interface remains unresolved. No product task, profile or resource budget change. Same-agent review. Verify exact CI; next bounded stream assembly and response correlation only if materially necessary for real provider path.

Rev139 / WF11 Rev14: Rev138 exact a5c1b5211767b7054963199a32599f20e3f7029c all five workflows SUCCESS; run 51854073863 both profiles 272467 checks (1653 SACP frame), eight CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-SACP-FRAME-REV13-RECEIPT.json). Add bounded serialized SACP stream receiver with one fixed 1031-byte private frame buffer; shared exact 7-byte prefix inspection prevents using unverified length. Complete integrity checked before ready; one frame at a time, consumed count leaves coalesced suffix to caller, no unbounded queue or automatic resync. Exact session identity before clock, generation floor, fixed exclusive first-byte-to-consumption deadline (no extension on later bytes), overflow/regression and malformed data retire. Caller-owned output copy only after validation, once, short output untouched, used bytes cleared on retirement/consumption. Tests all split points including maximum frame, bytewise, concatenation, corruption, deadline, backpressure and generation/time boundaries. Local synthetic clock and labels, no network, authentication, actual correlation, peer provenance or physical authority. No product profile or budget change. Same-agent review. Next verify CI then bind response identity and bounded request lifetime to bed decoder without claiming actual transport.

Rev140 / WF11 Rev15: Rev139 exact 44abe7a4f8cf36513bbb2d8152d32845acd25ef1 all five workflows SUCCESS; run 51854645914 both profiles 278950 C++ checks (6483 stream), nine CTest each, 35 Python tests, zero warnings/skips. [Receipt](WF11-SACP-STREAM-REV14-RECEIPT.json). Add separate read-only BedRequestOwner fixture, no sender. Bind exact model/module/zone scope and externally qualified route, one outstanding sequence, strictly increasing nonzero uint16 sequence (local conservative policy, no wrap/reuse), session-before-clock, exclusive deadline and overflow protection. Revalidate exact frame bytes, ACK attribute, endpoints, business IDs and sequence, require result byte and actual bed decoder success; malformed/current mismatched responses or remote failure retire with no observation; unrelated sessions ignored. Test stream split-to-decode chain for J1/Artisan, valid-checksum wrong identity, truncation, replay, timeout, wrap, generation, clock and result absence. Synthetic business IDs only; no actual network request, authentication, acquisition/freshness proof, command authority or physical compatibility. Existing profile/ceilings unchanged. Same-agent review. Verify exact CI; next assess actual authorized provider requirements, avoid equivalent fixture expansion.

Rev141 / WF11 Rev15 verification and provider gate (2026-12-25 UTC): exact 5cd84c512d36cb19b1caf4f9ae224ecf81611056, all five workflows SUCCESS; [run 51855231954](https://github.com/decopa-eng/THERMION/actions/runs/51855231954), both profiles 279531/279531 C++ checks (581/581 bed request), 10/10 CTest each, normal Python 35/35, no compiler warning markers. Python orchestration intentionally not run under sanitizer. Same-agent review of correlation, bounded lifetime, frame and bed scope; no new concrete code defect identified in this bounded review. Reviewed pinned local Snapmaker research 01/02 and neutral NR-12/16 requirements. [Receipt](WF11-SACP-BED-REQUEST-REV15-RECEIPT.json) records actual provider gaps: D09 model/firmware/module/zone/read-only route, D11 authorized peer/session transport and trust, independently qualified acquisition/freshness, and actual device captures/compatibility. CRC/ACK are not authentication; bed is not chamber air; no output authority. No new product tasks closed, physical gates unchanged. Next: select highest-value unblocked original host task in another stage; resume actual provider only on qualified new evidence or concrete defect, no equivalent fixture expansion.

Rev142 / WF04 combined static resource regression (2026-12-25 UTC): Rev141 exact 8cc30378252d8e89c38d2bd5ce617c61b2475426 four consistency workflows SUCCESS (51856416286, 51856416341, 51856416338, 51856416271). Rev115 actual combined job 160270744561, run 51840762448, exact 921934173b7e733337a4c2248738dfd62cc900f3 rechecked: nine profiles, 837 resource metrics, 2103 function comparisons, 155212 B full mock file-backed sections, zero warnings. Concrete budget gap: growth in one flash section can be hidden by an equal decrease elsewhere. Original resource_budget.py now validates section identities, strict flags/sizes and recomputes three allocated totals for every profile; additionally freezes 45 independently evidenced section ceilings (.flash.text/rodata/appdesc/init_array/tdata x nine profiles), preserving existing 837/2103 comparisons and 35/45 accepted ceilings. 45 offsetting-growth cases and 11 malformed evidence cases, plus positive identity/reduction; 236 total declared negative cases. Exact candidate f3ac0260701bfaacaf1bbf488a0655263640e3b2 [combined run 51856815919](https://github.com/decopa-eng/THERMION/actions/runs/51856815919), job 160322290195: command audit fixtures SUCCESS, matched links in progress at observation. No firmware source mutation or new measured saving; static evidence only, no runtime or product/physical acceptance. Same-agent review. Next verify exact combined marker and all gates before accepting; retain prior ceilings if candidate rejected. No redundant synthetic work absent concrete gap.

Rev143 / WF14 artifact verifier close-failure correction (2026-12-25 UTC): Rev142 documentation manifest exact 4bf898622bd95dea9513716d8f1dae26816f03bd four consistency workflows SUCCESS (51856915662, 51856915698, 51856915627, 51856915648). Rev142 combined 51856815919 still in progress at observation; no resource acceptance claimed. Concrete WF14 defect: an OSError from descriptor close in the old finally escaped the Result contract, even after a digest match or earlier I/O failure. Move the cleanup within the existing exception boundary; report io_unavailable with exact bytes hashed, never retry close because the descriptor may already be released. Preserve no-write/size/digest/identity behavior. Source commit 817945030fddf9bb8b290fcc6cca115019cf0423 and exact source+test commit a27e3188d2bf24986d02d44298d9e84dc8fe3168; two new unit methods (three close-error cases including match, digest mismatch and read failure after one byte), close called once, actual mock closes underlying descriptor. 22 artifact / 61 total Python methods declared; CI [51857152918](https://github.com/decopa-eng/THERMION/actions/runs/51857152918) queued at observation. No target code, authority, hardware, product task or optimization evidence change. Same-agent review. Next verify both exact pending CI runs, preserve previous acceptance evidence and reject any regression. No actual provider or operation admission.

Rev144 / verified Rev142 and Rev143 closeout (2026-12-25 UTC): Rev142 exact f3ac0260701bfaacaf1bbf488a0655263640e3b2 combined 51856815919 job 160322290195 SUCCESS; actual checkout and markers verified: 56 additional negative cases, 45/45 flash ceilings, 837 original resource metrics and 2103 function rows, 35/45 previous accepted resource/function ceilings, zero regressions; full mock file-backed allocated sections 155212 B unchanged. Rev143 exact a27e3188d2bf24986d02d44298d9e84dc8fe3168 WF14 51857152918 jobs 160323382530/160323382855 SUCCESS; 162700 checks each normal and sanitizer, 5/5 CTest each; 61/61 Python methods normal only, both new close-failure methods PASS. No target source change, physical operation, new resource saving, product task closure, or independent acceptance. Rev142 and Rev143 accepted in their bounded software scopes; next address substantive unblocked work, without repeating verified baselines.

Rev145 / WF14 partition table inspection (2026-12-25 UTC): Rev144 exact 2dcfb7dda8a323f36677ca016a821f8f8b21f753 four consistency workflows SUCCESS (51857359821/843/818/844). Original host-only inspect_partition_table.py implements bounded immutable 0xC00 MD5-bearing standard app/data table subset, explicit externally supplied flash size/table offset, known flags, strict labels, alignment, reserved region and nonoverlap; no partial successful inventory. Public SDK facts from 051e4c4eb20346e043cdd47bc388fde75ff8af63, gen_esp32part.py blob 53790846d5c8f41917c9472ec18143af90f55462 and esp_flash_partitions.h blob d50fd48f246d5cfbae88c4e041e565fb711b4738, no copied reference implementation. Source 08c4925618319d03b06aa724498c5d327ef69263; exact source+tests ee920eb0afe7571bca9c1ea98d8e1c0d4557caa4 [run 51857717354](https://github.com/decopa-eng/THERMION/actions/runs/51857717354) jobs 160325223896/160325224400 SUCCESS, actual checkout and logs verified: 162700/162700 C++ checks per profile, 5/5 CTest each, 71/71 Python methods normal only including 10 table methods, no warning markers. THM-WP-USB-04/OTA-04 partial, no actual device layout or active slot proof. Rev146: add crosscheck_sdk_partitions.py plus dedicated free offline SDK-only CI; exact workflow commit 5da41862d02cae9864316fb33f89a692090d2e50 [run 51857871251](https://github.com/decopa-eng/THERMION/actions/runs/51857871251) queued at observation, two explicit non-device layouts and six negative outcomes declared, no redundant firmware build. Unsupported custom/pseudo entries, signed extensions and noncanonical labels remain outside subset; MD5 is not authentication. No product, runtime, physical or write admission; 342 backlog and 8/16 optimization receipts unchanged. Same-agent technical review. Next verify generated SDK table result and exact CI; then investigate concrete gaps in bounded offline compatibility rather than repeat fixtures.

Rev147 / WF14 verified SDK partition crosscheck and offline slot fit (2026-12-25 UTC): exact Rev146 5da41862d02cae9864316fb33f89a692090d2e50 run 51857871251 job 160325699852 SUCCESS; actual checkout and log inspected, two 3072-byte SDK generated tables: 4MB SHA256 4d02417ef1902b866e90e7d2e4a5824aa415d01561e70d71c5bb62541716cee0, 8MB SHA256 445d7a0b5d228d240404942f7301a5bce22e14bf07fd309f3b9bf30c702ab430, five exact entries total, six expected negative outcomes, zero warning markers. Rev146 manifest 412ed0166be45177c28a0de59d9315dede8c5b91 four consistency workflows SUCCESS (51857958933/920/924/917). Add original assess_slot_fit.py: bind immutable table and image to caller-supplied exact SHA256, reparse table against explicit geometry, require exact label plus unique OTA subtype (0x10..0x1f), unflagged app partition, raw image size within capacity and valid ESP32-C3 structure with appended digest. Reject substitution, ambiguous subtype, unsupported flags, bad structure and bounds; no offset returned, active/inactive inference, trust, type/boot/security proof, fallback selection or write permission. Source 90e14645cda7fdc096a15da4ef0f60fc920a1c54, source+tests 9283606692e0787091176f07dbccb3e934d9f1c3. Nine new unit methods declared, 80 total Python methods declared. THM-WP-USB-04/OTA-04/OTA-03 partial only. No target implementation change, physical/device acceptance or optimization count change; same-agent review. Next verify exact WF14 CI, and retain only proven scope.

Rev148 closeout: exact Rev147 9283606692e0787091176f07dbccb3e934d9f1c3 run 51858210703 jobs 160326771017 (sanitized), 160326771625 (normal) SUCCESS; actual checkout/logs checked, 162700 C++ checks and 5/5 CTest per profile, 80/80 Python methods normal including 9 slot-fit tests, no warning markers. Rev146 generated SDK partition result previously verified. Accept bounded offline byte-fit witness only; no active-slot, device geometry, application type, boot, trust or write qualification. No product tasks closed, no new target resource evidence. Same-agent review. Next pursue actual missing integration evidence without repeatedly expanding equivalent offline fixtures.

Rev149 / WF04 matched SDK packed mock application measurement (2026-12-25 UTC): Rev148 exact 517d67fe248be3da0376bf0e1a047fa12df48f7a four consistency workflows SUCCESS (51858366941/942/928/937). Previously measured 155212 B full combined allocated file-backed ELF sections, not BIN size. Extend existing matched nine-profile run without extra firmware profiles or separate redundant full build: after each accepted ELF inspection, invoke pinned SDK gen_project_binary (offline elf2image target verified from SDK components/esptool_py/project_include.cmake at 051e4c4eb20346e043cdd47bc388fde75ff8af63), require fresh output/timestamp, unchanged exact ELF digest, bounded size, ESP32-C3 structure and appended hash using existing WF14 parser, app descriptor magic and embedded ELF SHA256 at documented SDK offset 0xb0. Delete generated BIN and timestamp after each profile; no published artifact or flash/device access. Preserve original ELF-only report, all 837/2103 metrics and 35/45/45 limits; separate packed-image marker with nine distinct identities. Workflow staging eecfac3e94ca99ca4d644f488a1f0368e86aa3de; exact candidate b2265d271a96b5227cb513ea6ef432a4ccb501fa [CI 51858600046](https://github.com/decopa-eng/THERMION/actions/runs/51858600046) queued at observation. No packed measurement claimed until actual log verification. Mock binary only, no product image/full flash/peak RAM/CPU/Wi-Fi evidence or optimization receipt closure. Same-agent technical review. Next verify actual exact candidate marker, correct any SDK target or digest mismatch without weakening provenance, preserve no physical authorization.

Rev150 / Rev151 WF04 packed image evidence and regression ceiling (2026-12-25 UTC): exact Rev149 b2265d271a96b5227cb513ea6ef432a4ccb501fa run 51858600046 job 160328023954 SUCCESS; actual log checkout and both markers verified. Nine SDK-generated mock app BIN sizes for profiles 0/5/6/7/8/9/10/11/12: 130512/135328/138768/143344/147744/150560/152432/154832/156288 B; total feature delta 25776 B. All six-segment images have appended digest and exact embedded ELF digest verified, distinct identities, disposable artifacts. Full combined ELF file-backed 155212 B; 837 resource metrics, 2103 function rows, 35+45+45 accepted ceilings, zero regressions/warnings. [Receipt](WF04-PACKED-IMAGE-REV150-RECEIPT.json) commit b162dbdbda5edd753d5e899a25caf1df8fe9a8ec. Rev149 manifest c7499f1bc6a7ae4222c6fd7bc8e9afaff2241d7c four consistency workflows SUCCESS (51858675932/936/955/937). Rev151 candidate e01316930236fd32764e1f55a19eae56ff5c58bd adds nine independent packed BIN ceilings from actual measurement and exact same-run ELF association, strict proof/size/inventory validation, 24 additional declared negative cases including growth hidden by another profile's decrease. [CI 51859062492](https://github.com/decopa-eng/THERMION/actions/runs/51859062492) in progress at observation. No previous ceilings loosened, no product image/full flash/peak RAM/CPU/Wi-Fi evidence, no new measured saving, no optimization receipt closure or physical operation. Same-agent review. Next verify exact Rev151 marker and regressions; pursue real unblocked integration or measured optimization rather than repeated equivalent fixtures.

Rev152 / Rev153 WF04 WF11 WF14 isolated extension link (2026-12-25 UTC): Rev151 exact e01316930236fd32764e1f55a19eae56ff5c58bd run 51859062492 job 160329516244 SUCCESS; actual checkout and markers verified: nine packed ceilings, 24 negative cases, unchanged BIN sizes 130512/135328/138768/143344/147744/150560/152432/154832/156288 B; 837 resource metrics, 2103 function rows, zero regressions/warnings. Manifest 13c968d76235c2bbb6fa194503fc0173d0999e4d four consistency workflows SUCCESS (51859157700/703/676/655). Rev153 adds separate disposable SDK link of original 18 foundation units + ten WF11 printer owners + five WF14 update owners + one retention witness = 34 units, 42 public API addresses retained without invocation. Exact source inventory, GNU++23/-Os/Picolibc, 15 owner stack reports, static ELF accounting, no BIN packaging or transport, NVS, OTA or physical backend. Existing nine profiles unchanged; not a combined all-network+extension or product link. Source commits 20eeb62570816e204248356521ffab5482fb0bad and 69a0c87603053070104ab77d52b1c7f53bb2537a; exact workflow candidate 8c6f738c1ba4b2fb35ead6ccf13e4d6eb69bc864 [CI 51859608523](https://github.com/decopa-eng/THERMION/actions/runs/51859608523) queued at observation. No target evidence claimed before log verification; no new saving, product closure, physical admission or independent review. Next verify actual compile/link and fix any SDK incompatibility, then address complete integration without resetting existing budgets.

Rev154 / WF04 extension link audit correction (2026-12-25 UTC): manifest 0e800fbff7608071e52f714b52f608484c0f513e all four consistency workflows SUCCESS (51859698597/678/733/614). Rev153 exact 8c6f738c1ba4b2fb35ead6ccf13e4d6eb69bc864 run 51859608523 job 160331255239 FAILURE after actual [567/567] ELF link and all preceding compile/stack/API/foundation checks; strict absolute forbidden-prefix check reported live backend entry retained without naming symbol. No completed extension evidence claimed. Rev154 candidate ea39d0a4ef504dbbf4bfc760e68da5804d511005 replaces absolute assumption with a fresh unchanged foundation ELF baseline in same isolated SDK build, then reconfigure and link extension, require exact config digest, compare complete monitored backend symbol name/kind/size/multiplicity inventory (address excluded), log baseline and extension inventories before equality check, six negative selftests including added OTA symbol, changed size/kind, removal, duplicate, malformed row. First-party source/flags/15 stack reports/42 API inventory and no actuator backend/BIN checks retained. No assertion about origin or identity of original offending symbol until actual comparative log; no backend admission, no operational authority. [CI 51859919086](https://github.com/decopa-eng/THERMION/actions/runs/51859919086) queued at observation. No product closure, optimization savings or physical acceptance; same-agent review. Next inspect exact new CI; if symbol delta exists reject and trace dependencies, preserve baseline and existing nine-profile limits.

Rev155 / Rev156 WF04 full bounded mock integration (2026-12-25 UTC): Rev154 exact ea39d0a4ef504dbbf4bfc760e68da5804d511005 run 51859919086 job 160332255692 SUCCESS; actual checkout and marker verified: 34 first-party GNU++23 units, 15 extension owner stack reports (66 rows), 42 retained public APIs, six backend negative cases, zero warning markers. Baseline and extension each contain exactly esp_ota_get_running_partition T 180 bytes within monitored backend prefixes; no new monitored backend symbol. Static file-backed ELF sections 126668 -> 141072 B (+14404); NOBITS 101732 -> 167062 B (+65330), attributable to .flash_rodata_dummy +65536 and .iram0.text_end -206; not peak RAM or packed BIN. [Receipt](WF04-EXTENSION-LINK-REV155-RECEIPT.json) commit 355c40c6ab6accb8ce99283c247ec2a1ca06e053. Rev154 manifest 49083920de7dd2be8455a98b212255fba527ec9c four consistency workflows SUCCESS (51859991957/951/92012/92049). Rev156 separate full bounded static link: reuse existing combined.prepare/inspect profile12 and extension.prepare with registration anchor generalized (8b3eb7135c183ca7d40f21b81a8605d549050372; isolated regression run 51860275748 pending). Full link script 17fd2c0e298856c102cb9eb104040f7dea456079 and workflow 56ae205c81cab6d47532a503d4a335c98e229dbc [CI 51860354986](https://github.com/decopa-eng/THERMION/actions/runs/51860354986) pending at observation. Matched baseline 41 units with exact accepted 155212 B static size; extended candidate 57 units, 42 retained APIs, exact shared configuration/object/frame evidence (entry frame exempt as composition changes), monitored backend inventory and pinned linker attribution, source drift guard; no prior nine-profile ceiling change, BIN generation, execution, actual provider or product acceptance. No new saving or optimization receipt closure. Same-agent review. Next inspect exact Rev156 CI and fix any mismatch without loosening evidence; actual physical and product gates remain open.

Rev157 / Rev158 WF04 full bounded link and checkpoint reconciliation optimization (2026-12-25 UTC): Rev156 exact 56ae205c81cab6d47532a503d4a335c98e229dbc run 51860354986 job 160333648634 SUCCESS; actual checkout and full marker verified: baseline 41 units 155212 B -> full 57 GNU++23 units 169346 B static allocated file-backed (+14134), NOBITS delta 0, 42 extra retained public APIs, monitored backend inventory unchanged (esp_ota_get_running_partition T 180), shared object/frame/config and layout gates passed, zero warning markers. [Receipt](WF04-FULL-MOCK-LINK-REV157-RECEIPT.json) commit 9be5f9567ef24d682a7d8fcd02c2251122b75e04. Refactor exact 8b3eb7135c183ca7d40f21b81a8605d549050372 run 51860275748 job 160333396471 SUCCESS, 34 units, 42 APIs, 15 stack owners/66 rows, +14404 B, zero warnings. Rev156 manifest f6307cf253a636bbf2eeeb08441d18cd14c2d2fd four consistency workflows SUCCESS (51860465672/678/686/753). Rev158 optimize reconcile_restart, previous full target single function frame 416 B: canonical fixed-width revision 1 encoding with fixed reserved byte and deterministic CRC allows compare of exact bytes; equal records decoded once, unequal records both validated before conflict, invalid precedence unchanged, bounded length checked before comparison. No public contract or record format change. Source ad4c7d77e7394420406accc78f7c9df280573d96; exact source+tests e3943a1a09df4d2c4c1fc5a66b324e118eb3a83c adds 3986 checks (all 1328 single-bit corruptions in three arrangements +2), declared reconciliation 5168, total WF14 166686 per C++ profile. Runs full 51860707780, isolated 51860707829, host 51860707822 in progress at observation. No saving claimed until actual target measurements; single-frame reduction is not total call-chain or runtime stack peak; unequal path calls inspect_restart, so evaluate separately. No product tasks closed, optimization denominator unchanged, no physical authority, same-agent review. Next verify actual exact candidate C++ and target logs, reject/revert if source regression or unjustified resource tradeoff.

Rev159 / Rev160 WF14 measured reconciliation saving and checkpoint decode candidate (2026-12-25 UTC): exact Rev158 e3943a1a09df4d2c4c1fc5a66b324e118eb3a83c full run 51860707780 job 160334785934 and isolated run 51860707829 job 160334786078 SUCCESS, checkout and actual markers verified. Reconcile single-function static stack 416 -> 224 B (-192, -46.15%); full file-backed ELF 169346 -> 169292 B (-54), isolated 141072 -> 141018 B (-54); no NOBITS delta, no warnings, checkpoint unchanged 240 B decoder/208 B inspect_restart. Host run 51860707822 previously verified 166686 checks per normal/sanitized profile and 80 Python methods. Manifest 03f91bbc4c03164721018cab73de252d9bccacc2 four consistency runs SUCCESS (51860904679/649/716/703). Do not equate single-frame saving with total stack: unequal-record branch adds inspect_restart's 208 B frame before decoder, so further call-chain evidence remains open. Rev160 candidate dfd2108e670dcc945708021c3a4692fb6f252831 changes only private checkpoint decoding: fill image fields by reference, construct engaged optional result directly, keep exact CRC, canonical wire and semantic validation, no API change. Host run 51861074616 jobs 160335983045/160335983159 SUCCESS, exact checkout verified, 166686 checks and 5 CTest per profile, 80 Python methods normal, zero warning markers. Full 51861074495 and isolated 51861074543 target measurements in progress at observation. No additional saving claimed until target evidence; retain or revert against measured stack/code tradeoffs. No change to fixed 8/16 optimization receipt count, product task closure, physical authority or independent acceptance.

Rev161 / Rev162 WF04/WF14 decoder code-size saving and full mock resource guard (2026-12-25 UTC): Rev160 exact dfd2108e670dcc945708021c3a4692fb6f252831 full run 51861074495 job 160335982803 and isolated run 51861074543 job 160335982952 SUCCESS; actual checkout and markers verified. Full file-backed ELF 169292 -> 169264 B (-28), isolated 141018 -> 140990 B (-28), no NOBITS delta or warning markers; decode_checkpoint frame remains 240 B, inspect_restart 208 B, reconcile_restart 224 B. Retain private in-place decode change for measured code-size saving, not stack saving. Cumulative full ELF reduction from Rev157 169346 B =82 B; reconciliation single frame -192 B. Prior host 166686/166686 per profile and 80 Python methods verified; previous manifest 28d4de061f057c4a16a61453c0f7ce7028a04d1e four consistency workflows SUCCESS (51861237555/603/533/570). Rev162: actual Rev160 log-derived static-baseline-rev160.json commit 2e027268e7db7f15e1b0cc09bfd00cc24008e040 pins 14 allocated sections, 109 normalized function frame rows in 16 extension units, config digest; independent 12 section ceilings, full file-backed ceiling 169264 B, shared alias bound, exact function inventory/type/frame limits. Virtual dummy and IRAM tail remain classified, not independent payload budgets. Full link now also uses already-verified SDK packing and exact ELF association routine to measure disposable full mock BIN; prior profile12 reference 156288 B, no product or device image claim. Exact candidate 68a0ed0eb3da6acc8e2dbf560c891aa45534b524 run 51861525910 in progress at observation. No new full BIN value claimed before logs. Existing nine profiles untouched. No runtime RAM/CPU/Wi-Fi measurement, product closure, independent acceptance, or physical operation; fixed 8/16 optimization receipts unchanged. Next verify exact candidate and pin measured packed full size only after success; do not mistake independent frame limits for call-chain peak.

Rev163 / Rev164 WF04 full packed mock verification and encoder optimization candidate (2026-12-25 UTC): exact Rev162 68a0ed0eb3da6acc8e2dbf560c891aa45534b524 run 51861525910 job 160337396944 SUCCESS, actual checkout and packed/static/full markers verified. Full 57-unit mock ELF 169264 B, generated application BIN 170192 B (six segments; appended digest and exact embedded ELF digest verified; disposable, no artifact retained), +13904 B vs previously verified profile12 156288 B. 12 independent section and 109 extension function ceilings passed, zero regressions/warnings, NOBITS delta 0 relative to profile12. [Receipt](WF04-FULL-PACKED-REV163-RECEIPT.json) commit b7f59c5a8c9f06868a190f33302fddb15369fb2e. Rev162 manifest a06038fba96017bc042cb5920fc5b6fdff807bc5 four consistency workflows SUCCESS (51861636537/447/501/730). Rev164 adds independent packed ceiling 170192 B, candidate b0c102df70568c6bbf9e8b58a0cf3ab3047dc54a run 51861883247 pending. Further private checkpoint encoder candidate 83b6737940b738ee783d8a52a7fc5bfbe20870a2 replaces temporary five-word initializer list with identical ordered put64 calls; existing record format, CRC and semantics unchanged. Baseline put_image frame 112 B, no predicted saving credited; host 51861899091, full 51861899148, isolated 51861899107 in progress at observation. Existing static, packed and function inventory gates retained; reject/revert if measured regressions or unreviewed inventory drift. No new actual resource saving, product task closure, physical operation, runtime measurement or independent acceptance; fixed 8/16 optimization receipts unchanged. Next verify exact candidate logs and update only measured evidence.

Rev165 / Rev166 WF14 encoder inventory correction (2026-12-25 UTC): Rev164 packed ceiling exact b0c102df70568c6bbf9e8b58a0cf3ab3047dc54a run 51861883247 job 160338536396 SUCCESS, actual checkout/markers verified, 170192 B packed and 169264 B ELF, 109 existing frame limits and 12 section ceilings passed. Manifest 4d20824c252a60e168388ace83036e50aa7539e4 four consistency workflows SUCCESS (51862002513/544/480/556). Encoder exact 83b6737940b738ee783d8a52a7fc5bfbe20870a2 host run 51861899091 jobs 160338585032/160338585407 SUCCESS (166686 checks per profile, 80 Python methods normal); isolated run 51861899107 job 160338584991 SUCCESS, 140990 -> 140944 B (-46), checkpoint owner frame rows 10 -> 11, maximum remains 240 B, zero warning markers. Full run 51861899148 job 160338585130 FAILURE on exact checkpoint function inventory after successful link and section gates; no full saving, BIN or new helper frame claim. Rev166 gate candidate 18f278d8ac2d51090d905149de44c42a00610b3e run 51862269287 in progress at observation: preserves all 109 original function identity/type/size ceilings and 12 sections; allows at most one additional static private put64 compiler row in checkpoint owner only, proposed <=32 B, existing put_image must reduce from 112 to <=80 B, logs exact additional row before validation. Missing/duplicate/other new row rejected. This is a candidate-specific review bound, not measured result or blanket rebaseline; if actual new symbol or frame exceeds limit, reject/revert or investigate rather than relax arbitrarily. Full packed ceiling 170192 B retained. No measured total call-chain/runtime saving, product tasks closed, physical admission or independent review; fixed 8/16 optimization receipts unchanged. Next verify exact full CI and helper frame; pin exact identity only on actual evidence.


Rev167 WF14 rejected encoder candidate / scoped restoration (2026-12-26, Ajan 00 developer and same-agent review): input main a05ff2b01976f346dd4a3c584d264b641fb104b7. Correction run 51862269287 job 160339766763 and repeat full run 51862337802 job 160339982916 both FAILED: the exact new static private put64 helper row is 48 B, exceeding the proposed 32 B ceiling. No full-image saving or stack-chain benefit established. Reject the encoder experiment rather than relax either frame or inventory limits. Restore only firmware/update_mock/update_checkpoint.cpp and firmware/full_mock/full_link.py byte-for-byte to last verified packed-ceiling commit b0c102df70568c6bbf9e8b58a0cf3ab3047dc54a (run 51861883247). Keep 109 strict function identities, 12 section ceilings and 170192 B packed cap; preserve earlier accepted decoder and reconciliation savings and concurrent branding changes. No new resource savings or task closures credited; full/isolated/host regression of restored HEAD required. Next: inspect exact restoration CI outcomes before selecting further measured resource candidates. No physical access, product acceptance or independent review.


Rev168 WF14 restoration host evidence (2026-12-26, Ajan 00 developer / same-agent review): exact restoration commit 4661a5bb07f9ef940aee11c27fb9e84fb528aaf8, run 51866438435 jobs 160353177938 (normal), 160353178196 (sanitizer) SUCCESS; checkout verified from actual job logs. Each profile: 5153 update, 22050 lifecycle, 132619 checkpoint, 5168 reconciliation, 1696 maintenance = 166686/166686 checks, 5/5 CTest, normal profile 80 Python methods, zero warning/sanitizer error markers. Four consistency runs 51866438538/51866438546/51866438605/51866438494 SUCCESS (workflow conclusions). Full run 51866438489 and isolated extension run 51866438602 still in progress at observation; no final restoration target acceptance or fresh resource measurement. Restored source and checker blobs match last verified baseline exactly; no source edits in this evidence checkpoint. Preserve rejected experiment, strict baseline and unrelated branding commits. Next verify full and isolated exact log markers before any further optimization experiment; no independent review, product task closure or physical authority. Fixed optimization evidence remains 8/16.


Rev169 WF04/WF14 strict restoration verified (2026-12-26, Ajan 00 same-agent review): exact source restoration 4661a5bb07f9ef940aee11c27fb9e84fb528aaf8 full run 51866438489 job 160353177807 and extension run 51866438602 job 160353177865 both SUCCESS; checkout and actual link markers verified. Full 109 function limits, 12 section ceilings, 169264 B file-backed ceiling, 170192 B packed cap passed with zero regressions/warnings. Actual packed image 170192 B, six segments, appended digest and embedded ELF identity verified; SHA-256 08e01f61d1e81ace800fe737d8ca4970557c4ce91961fddecf43d4fac4cdd9ca; exact ELF SHA-256 7cd1cf439d97a7924e8a4bc096eb8a476639063b38b38b93c15609c254260b88. Disposable image, no artifact retained; hash differs from earlier build, no byte-reproducibility claim. Prior Rev168 host normal/sanitizer 166686 checks each, 80 Python methods and four consistency runs verified. Encoder experiment rejected and restored; no new optimization saving credited, no limits relaxed. Next select a distinct bounded resource experiment based on measured target inventory; do not repeat rejected helper variant. Runtime, actual providers, physical and product acceptance remain open; 8/16 optimization receipts unchanged.


Rev170 WF14 checkpoint result-storage experiment (2026-12-26, Ajan 00 developer / same-agent review): input 3a5805907d4e000593c83305492b02e9c76288e5. Distinct from rejected put64 call-site experiment: retain exact original put_image/put64 helpers, CRC, validation, field ordering, zero-initialized reserved byte and public optional return type. Construct engaged optional<CheckpointBytes> in place, fill its array by reference and return it, avoiding a separate named 166-byte array followed by optional construction at source level; actual compiler frame/ELF/BIN change is not assumed. Baseline encode_checkpoint static frame 224 B; 109 strict function identities, 12 section ceilings and packed cap 170192 B unchanged. Add 16 exact full-wire comparisons for all valid phase/sequence combinations against independently resealed bytes; retain exhaustive corruption, semantic rejection, wide values and cross-language tests. Require actual normal/sanitizer host, isolated/full target results and measured justified saving without regression before retaining candidate; otherwise restore only this source change, preserve useful tests. No product task closure, resource receipt increase, physical operation or independent acceptance. Next inspect exact CI logs and decide retention.


Rev171 WF14 checkpoint result-storage host verification (2026-12-26, Ajan 00 same-agent review): exact Rev170 36ac2301fbea204ea4eb50111db476e4ba647f4b host run 51867026784 jobs 160355037498/160355037683 SUCCESS, checkout and actual logs verified. Each normal/sanitizer profile 166702/166702 checks (132635 checkpoint, including 16 additional exact wire comparisons), 5/5 CTest; normal Python 80 methods, zero warning or sanitizer error markers. Four consistency runs 51867026835/51867026794/51867026789/51867026763 SUCCESS. Full target 51867026822 and extension 51867026761 pending at observation; no measured resource improvement, final retention decision or new product/physical closure. Source and all existing ceilings unchanged in evidence checkpoint. Next inspect exact target markers; retain only on justified measured benefit, else restore source only and keep wire tests. Optimization evidence 8/16 unchanged.


Rev172 WF14 checkpoint result-storage retained / tighter full mock ceilings (2026-12-26, Ajan 00 developer and same-agent review): exact Rev170 36ac2301fbea204ea4eb50111db476e4ba647f4b full run 51867026822 job 160355037545 and isolated extension run 51867026761 job 160355037421 SUCCESS; actual checkout/log markers verified. Full file-backed ELF 169264 -> 169260 B (-4), isolated 140990 -> 140986 B (-4), SDK packed full app 170192 -> 170176 B (-16); no NOBITS delta, zero warnings/regressions, 109 function and 12 section limits verified. Encoder static frame remains 224 B, put_image 112 B, decoder 240 B; no stack saving or runtime RAM/CPU saving claimed. Packed SHA-256 9e9244e739ed6c062fdeee6c72cb62e19506cc7161a9107018134b17eecd1e30 and ELF SHA-256 3e41a4a2c684183e61ee4798871f2946ad2c266ba783c473ebea00dcf8e88539, six segments, embedded/appended digests verified; disposable artifact not retained. Prior host 166702 checks/profile and 80 Python methods verified; all seven exact candidate workflows SUCCESS. Retain original in-place optional return-storage change for measured code/packed size only. Tighten aggregate ELF cap to 169260 B and packed cap to 170176 B in full_link.py; retain original immutable Rev160 section and function reference and its strict 109/12 comparisons, no individual limit relaxation. Tightened guard itself requires new full target CI. No new physical/independent/product acceptance or optimization receipt closure; 8/16 unchanged. Next verify tightened guard once, then move to distinct higher-value provider-neutral/resource work; do not repeat equivalent checkpoint micro-optimization without material evidence.


Rev173 WF11 Bambu preflight storage experiment (2026-12-26, Ajan 00 developer/same-agent review): input 5e7b50833fad6890e275f0b27e2a39c3a96479a4. Rev172 documentation/host consistency checks SUCCESS; tightened full 51867485816 and extension 51867485795 still pending at observation, so retain independent prior exact candidate evidence and verify these runs separately. New distinct candidate targets measured BambuObserver::apply static frame 256 B: replace full View projection used only for session validity with existing Observer::apply on the same-session empty Patch; reuse the same Patch for actual normalized fields. Empty patch returns omitted/omitted only for active matching session and nonregressing clock; no field slots mutated, and wrapper/inner context installed and retired together on all reachable paths. Unrelated-session check remains first; invalid report still advances monotonic clock before retirement; no new APIs, fields, transport, provider or authority. Add 25 checks (four capability masks with empty delta, timestamp preservation, clock regression; malformed ordinal and re-admission clock floor). All original 109/12 limits and tightened aggregate 169260/170176 B caps unchanged. Candidate may trade calls for reduced projection; no CPU or stack benefit claimed before actual host, isolated and full target measurements. Reject if no justified saving or regression. No product task closure, physical authority or optimization receipt change (8/16). Next inspect Rev172 and new exact CI evidence.


Rev174 WF14 tightened guard verification (2026-12-26, Ajan 00 same-agent review): exact Rev172 5e7b50833fad6890e275f0b27e2a39c3a96479a4 full run 51867485816 job 160356499482 and isolated extension run 51867485795 job 160356499340 SUCCESS, checkout and actual markers verified. Tightened 169260 B file-backed cap and 170176 B packed cap passed, 109 function and 12 section limits, zero regressions/warnings; observed packed 170176 B. Remaining five Rev172 workflows SUCCESS. Close this bounded guard verification only. Rev173 Bambu candidate 068c930cbc4579893afe2b722be92e185974ff5d runs host 51867774294, full 51867774347, extension 51867774324 pending; keep resource and physical evidence distinctions. No new task closure or product runtime/physical measurement; 8/16 unchanged.


Rev175 WF11 Bambu preflight host evidence (2026-12-26, Ajan 00 same-agent technical review): exact Rev173 068c930cbc4579893afe2b722be92e185974ff5d host run 51867774294 jobs 160357414179/160357414535 SUCCESS, exact checkout and actual logs verified. Normal and sanitizer profiles each 279556/279556 C++ checks including 197031/197031 Bambu checks (+25), 10/10 CTest each, normal Python 35/35, zero compiler warning/sanitizer error markers. Four candidate consistency runs 51867774357/51867774270/51867774245/51867774225 SUCCESS; Rev174 documentation-only commit 14b3c3d53f18dac6febe7c2504ca3559f81cf5e6 also four consistency workflows SUCCESS (51867880383/51867880285/51867880281/51867880251). Full target run 51867774347 and isolated extension 51867774324 pending at observation. No new source changes or measured resource saving, no final retention decision; existing strict limits and physical/product gates unchanged. Next inspect exact target evidence and retain only if justified measured gain without regression; optimization receipts 8/16 unchanged.


Rev176 WF11 Bambu preflight retained / static guard tightened (2026-12-26, Ajan 00 developer and same-agent review): exact Rev173 068c930cbc4579893afe2b722be92e185974ff5d full run 51867774347 job 160357414106 and extension run 51867774324 job 160357414518 SUCCESS, actual checkout and markers verified. BambuObserver::apply static frame 256 -> 192 B (-64 B, -25%); full file-backed ELF 169260 -> 169256 B (-4), isolated 140986 -> 140982 B (-4), packed unchanged 170176 B, zero NOBITS delta, 109 function and 12 section limits passed, no warnings or measured static regressions. Six-segment disposable packed SHA-256 89a718b5328ce3d16612a772b1d3145d69ec502644ba374a8fbe2399b55c2adc and ELF SHA-256 d4f36847ce9edc451d23dfb7bd156c3d18ca9983b4a4dcbdfbfcebd095dc9601, embedded/appended digests verified, artifacts not retained. Prior normal/sanitizer host 279556 checks each and 35 Python methods verified; all seven exact candidate workflows SUCCESS. Retain source; tighten independent Bambu apply static frame limit to 192 B and aggregate full ELF cap to 169256 B; preserve existing packed 170176 B cap and original immutable section/function reference. New guard requires exact full CI. This is per-function compiler frame evidence, not measured task stack high-water, runtime RAM, CPU cycles or physical behavior. No product task closure, independent acceptance or new optimization receipts; 8/16 remains. Next verify tightened guard and move to distinct higher-value resource/provider-neutral work.


Rev177 WF11 U1 repeated-begin preflight experiment (2026-12-26, Ajan 00 developer/same-agent review): input 4a3f62c832b1f35cbdca34b51ed01cbf3200017d. Exact Rev173 target log establishes U1Observer::begin static frame 160 B, apply 144 B, observe 128 B. Replace only active-context repeated-begin full View projection with existing Observer::apply on the current session and an empty Patch. Both contexts installed/retired together; empty patch checks monotonic time and session without modifying slots; repeated begin always returns false, advancing clock or retiring on regression exactly as before, no new session admitted on that call. No new API, shared owner change, hardware or provider authority. Add 12 checks for repeated begin preserving timestamps, clock floor, rejected replacement, retired generation and fresh re-admission. Retain all 109/12 static checks, Bambu 192 B frame, full ELF 169256 B and packed 170176 B caps. Rev176 host and four consistency workflows SUCCESS; full 51868206384 and isolated 51868206469 pending at observation. New candidate requires exact host and target evidence and justified measured gain; otherwise restore only source while keeping useful tests. No task closure, physical acceptance or new optimization receipt; 8/16 unchanged. Next inspect both exact CI sets.


Rev178 WF11 Bambu guard verification (2026-12-26, Ajan 00 same-agent review): exact Rev176 4a3f62c832b1f35cbdca34b51ed01cbf3200017d full run 51868206384 job 160358786859 and isolated run 51868206469 job 160358786845 SUCCESS; actual checkout and full static/packed markers verified, no warning markers. Tightened 192 B Bambu frame cap, 169256 B full ELF cap, 170176 B packed cap, 109 function and 12 section limits passed; observed packed 170176 B, zero static regressions. Other five Rev176 workflows SUCCESS. Rev177 U1 candidate d0c796692485b08c18319c3b841824144282813d host 51868488359, full 51868488423, isolated 51868488386 are pending at observation. No new measured saving or task closure, physical operation or independent acceptance. 8/16 optimization receipts unchanged. Next inspect exact candidate logs.


Rev179 WF11 U1 candidate rejected / scoped restoration (2026-12-26, Ajan 00 developer and same-agent review): exact candidate d0c796692485b08c18319c3b841824144282813d host run 51868488359 jobs 160359695507/160359695876 SUCCESS, checkout/logs verified, 279568 checks per profile (1112 U1, +12), 10 CTest each, normal Python 35, zero warning/sanitizer errors; four candidate consistency workflows SUCCESS. Isolated target run 51868488386 job 160359695588 SUCCESS, 141028 B file-backed ELF versus accepted 140982 B (+46), U1 owner maximum single frame 144 B (previous full owner maximum 160 B; not proof of exact begin frame or call-chain saving). Full run 51868488423 job 160359695610 FAILED on independent .flash.text section growth, exact checkout verified, no warning markers. No complete full resource/packed result. Reject candidate despite host success; restore only firmware/printer_mock/snapmaker_u1.cpp to exact accepted baseline 4a3f62c832b1f35cbdca34b51ed01cbf3200017d blob 9b2dc6c66d497d84510588ae13a850832a3d3439, retain all 12 new tests and Bambu/checkpoint gains; no ceiling relaxation. Require fresh host/full/isolated regression on restoration. No physical operation, product task closure, independent acceptance or optimization receipt change (8/16). Next verify restoration, then prioritize distinct higher-value resource evidence rather than repeating equivalent preflight variants.


Rev180 WF11 U1 restoration verified / WF04 evidence guard hardening (2026-12-26, Ajan 00 developer and same-agent review): exact restoration 2f46619d2a28bba46b8b49b64d55ddfa1547f2b6 host run 51868832918 jobs 160360823252/160360823576 SUCCESS, checkout and actual logs verified, 279568 C++ checks per profile (1112 U1 including retained 12 tests), 10 CTest each, 35 Python, zero warning/sanitizer markers. Full run 51868832896 job 160360823280 SUCCESS, exact checkout, 109 function/12 section limits, 169256 B aggregate cap, 192 B Bambu frame cap and observed 170176 B packed cap verified; isolated run 51868832904 job 160360823065 SUCCESS, 140982 B file-backed ELF; zero warnings. Remaining four consistency workflows SUCCESS. Close rejected U1 restoration only. New concrete evidence-validation defect: dictionary construction could hide duplicate allocated section names, and aggregate file-backed bytes were not independently reconciled against validated rows. Require exact raw and unique section counts, boolean allocation flags, integer exact file-backed sum and nonnegative integer shared alias; preserve every existing ceiling and original reference. Add 11 synthetic unittest methods (one valid, ten negative) executed before full link in existing isolated CI. No firmware source, resource saving, runtime evidence, physical authority or product acceptance change; 8/16 unchanged. New checker and tests pending actual CI; next verify mutation tests and exact full link before continuing resource work.


Rev181 WF04 guard verification / WF10 single-core cumulative accounting guard (2026-12-26, Ajan 00 developer and same-agent review): exact Rev180 683d83aefb8d22d0650661cd58627736710f2691 full run 51869223444 job 160362109479 SUCCESS; actual checkout and all 11 unittest results (10 negative, one positive) verified, 109 function/12 section limits, aggregate ELF cap 169256 B, Bambu frame 192 B and actual packed 170176 B passed; zero warnings/regressions. Four consistency workflows SUCCESS. New diagnostic validation defect: separately bounded task runtime counters could collectively exceed the single-core cumulative total, including overflow cases. Add one shared private roster validator using subtraction from remaining total; retain count/unique nonzero identity checks and invoke at SDK sampling, interval comparison and capture admission. This is conservative rejection of impossible single-core accounting, not actual CPU cycles, scheduler accuracy, task-ID provenance or runtime measurement. Preserve delta over-accounting rejection, no clamping. New tests: enabled sampler +8 checks, comparator +8 in both profiles, correlation +2, coordinator +5; exact cumulative boundary, overflowing sum, before/after invalidity, partial output rejection, and valid cumulative but invalid interval test preserved. SDK diagnostic source only; no selected product build, physical authority, product tasks or optimization receipt closure (8/16). Host and pinned SDK object CI required; reject/fix any regression. Next verify exact diagnostic test and target object evidence.


Rev182 WF10 cumulative accounting fixture correction (2026-12-26, Ajan 00 developer/same-agent review): exact Rev181 36933e1d1b1646d3bf7c7bb343fd9f246ea43a1b host run 51869723217 failed; sanitizer job 160363746189 actual checkout and logs verified, 79/81 SDK CTest passed, two failing task executables each reported two delta-disposition mismatches; normal job 160363746575 cancelled, no normal pass claimed. Source review isolates old total-clock regression fixtures (modes 4/5) which now also violate the new cumulative roster rule (120 > 100 or 99). Correct only test inputs to cumulative 90, preserving counter_regressed expectations, new impossible-roster tests, and all production/diagnostic logic. Target run 51869723192 pending at observation; four consistency workflows SUCCESS. Require exact fresh host normal/sanitizer and target results; no runtime, physical/product or optimization receipt closure, 8/16 unchanged. Next inspect both target runs and corrected host evidence; no resource benefit assumed.


Rev183 WF10 cumulative accounting guard verified (2026-12-26, Ajan 00 same-agent review): exact correction 969a60daf4356e96c33eeb9feb3278f4da275095 host run 51869995549 jobs 160364641214/160364641488 SUCCESS, checkout/logs verified; each normal and sanitizer profile 15 foundation, 8 network, 81 SDK adapter, 9 web CTest = 113/113 (226/226 combined). SDK task disabled 60, enabled 131, correlation 103, capture 168, session disabled 1, enabled 82 checks each profile; zero warning/sanitizer error markers. Four exact consistency workflows SUCCESS. Isolated target run 51869995496 job 160364641072 SUCCESS, checkout and THERMION_SDK_TASK_OBJECT verified; prior source run 51869723192 job 160363746014 also SUCCESS. Task object text 1276 B vs historical matched diagnostic receipt 51806174928 1252 B (+24); correlation 946 vs 910 B (+36); total +60 B isolated text, no data/BSS increase in these objects, maximum static frames unchanged 144/48 B. ABI snapshot 296, capture 456, session 720, workspace 640 B. This is accepted conservative diagnostic-validation cost, not a Flash saving, linked product change or measured CPU/RAM behavior. No new physical/independent/product acceptance or optimization receipt closure; 8/16 unchanged. Close bounded correction only; next prioritize unblocked original integration and full-image resource evidence, not equivalent diagnostic micro-fixes without new findings. Upstream complete producer ledger and actual provider/physical measurements remain open.


Rev184 WF04/WF08 integrated local-stream loss/STOP regression (2026-12-26, Ajan 00 developer and same-agent review): input dae04a6b9839df8c02f041f8ef45063ef3c76375 Rev183 four documentation/consistency workflows 51870388620/51870388595/51870388654/51870388598 SUCCESS. Extend existing all-14-module serialized host root (THM-WP-LOC-07, THM-WP-HAL-04 evidence only). Two new scenarios exercise implicit sequence gap and explicit loss with invalid metadata, while storage commits fail and diagnostic availability differs. Check dedicated STOP, authority rotation, denial of old output, no storage writes, no late/fresh event recovery, optional diagnostic history, STOP after loss, runtime step and shutdown, and new synthetic root requiring explicit intent. No new production source, provider, durable session identity, real network or physical claim. Existing host CMake/link inventory and full target resource ceilings unchanged. Actual normal/sanitizer host CI required; no task closure or optimization receipt increment (8/16). Next inspect exact full-host and other host test markers; fix failures before further work.


Rev185 WF04/WF08 integrated local loss evidence / fixture readiness correction (2026-12-26, Ajan 00 developer and same-agent review): exact Rev184 90730aaa8e521123fac932189cf58ae00bfe1cbe host run 51870758842 jobs 160367150937/160367151141 SUCCESS, checkout/logs verified; each profile full-host 87/87 and total CTest 113/113 (15 foundation, 8 network, 81 SDK, 9 web), zero warning/sanitizer error markers. Four consistency runs 51870758804/51870758958/51870758794/51870758818 SUCCESS. Concrete test-root composition mismatch: after UI permanently loses its local stream, dedicated STOP revokes intent but ModeEvidence.local_source_available still follows unrelated context/storage availability, allowing a misleading ready=true view. Correct test-only root with independent sticky local-stream evidence, set on loss result after dedicated STOP delivery, and reconcile through existing modes/safety/gate. Add six checks per profile covering context and storage recovery and subsequent input; strengthen readiness assertions on loss, step and fresh root. No product source, module API, target provider, actual durable session, physical operation or acceptance change. Existing source/target resource limits remain unchanged; optimization receipts 8/16. Require exact new normal/sanitizer host CI, no task closure. Next verify candidate and prioritize material unblocked integration work; no equivalent repeated loss fixtures absent new defect.


Rev186 WF04 full-host readiness correction verified / historical shared stack guard (2026-12-26, Ajan 00 developer and same-agent review): exact Rev185 91e30285afe9b15ef2235a61bf9c2a0302418e41 host run 51871158491 jobs 160368439538/160368439977 SUCCESS, checkout and logs verified, full-host 93/93 per profile, CTest 113/113 per profile (226 combined), zero warning/sanitizer errors, four exact consistency workflows SUCCESS. Close bounded fixture correction. Concrete static coverage gap: the 41 shared translation units were compared only against the same-invocation baseline, not a historical function-frame limit. Pin the 234 unique normalized static rows from actual Rev180 full-link receipt 683d83aefb8d22d0650661cd58627736710f2691 run 51869223444 job 160362109479, checkout verified, in firmware/full_mock/shared-frames-rev180.json. Add historical shared owner/identity/kind/frame limits alongside unchanged 109 extension function and 12 section limits, 169256 ELF/170176 packed caps and 192 B Bambu limit. Total 343 function limits across 57 units. Add six synthetic tests (five negative and one source-line normalization); existing 11 retained. Witness max frame 3456 B is a test-only static frame, not product task stack or high-water measurement. No source firmware edit, measured saving, product budget, independent/physical acceptance or task/optimization receipt closure; 8/16 unchanged. Exact full-link CI must validate new guard and 17 tests before acceptance. Next verify actual new results; pursue high-value distinct work only.


Rev187 WF04 historical shared static guard verified / WF11 Moonraker result-slot candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev186 7289f90c3f0be8d4c67c02fe5718b74335db47de full run 51871614095 job 160369919339 SUCCESS, actual checkout and 17/17 unittest methods, 234 shared + 109 extension = 343 function limits, 12 section limits, 169256 B ELF cap, 192 B Bambu frame cap, observed packed 170176 B, zero regressions/warnings; all four consistency runs SUCCESS. New private Moonraker mapping candidate targets historical 128 B map_moonraker static frame: write mapped samples directly into freshly value-initialized optional result slots instead of assigning a separate returned Sample temporary. Preserve field presence, exact provenance, closed input kinds, null handling, temperature conversion and selected sensor filtering. Add 16 independent presence/provenance checks; retain all prior tests and strict resource ceilings. Largest measured 3456 B frame belongs to unavailable-composition witness, not product task; do not optimize witness as product saving. Candidate requires exact normal/sanitizer host and isolated/full target CI, retain only if justified measured benefit with no regression; otherwise restore only source and keep tests. No actual provider, physical operation, independent acceptance, product task closure or optimization receipt increase (8/16). Next inspect exact candidate results.


Rev188 WF11 Moonraker result-slot retained / resource guard tightened (2026-12-26, Ajan 00 developer and same-agent review): exact Rev187 2f6c7ffc0f484556b0e63a17604201e7677f394d host run 51872047336 jobs 160371327968/160371328216 SUCCESS, checkout/logs verified, 279584 checks per profile (569 Moonraker, +16), 10 CTest each, normal Python 35; zero warning/sanitizer errors. Full run 51872047321 job 160371327813 and extension run 51872047371 job 160371328041 SUCCESS, exact checkout and markers verified. map_moonraker static frame 128 -> 80 B (-48, -37.5%); full file-backed ELF 169256 -> 169178 B (-78); isolated 140982 -> 140904 B (-78); packed full 170176 -> 170096 B (-80); zero NOBITS delta, 343 function and 12 section limits passed, zero warnings/regressions. Packed SHA-256 9a3fd517cf921eb2706c3a274a7630840220768cc2267fe6341f8180f4b6abf2 and ELF SHA-256 f30b110d10c242260268b947bfb5153bdfaaab8c85978f6b714410e346bb1b01, six segments, embedded/appended hashes verified; disposable artifact not retained. Four exact consistency workflows SUCCESS. Retain source and tests; tighten aggregate ELF and packed caps to measured values and independent Moonraker frame cap to 80 B, preserving Bambu 192 B and both historical function/section references. Update synthetic fixture and add one negative frame test (18 total). New checker requires exact full-link CI. Static frame/code evidence only, no task high-water, CPU or Wi-Fi runtime measurement, physical/independent/product acceptance or new optimization receipt; 8/16 remains. Next verify tightened guard and prioritize material unblocked work.


Rev189 WF11 Moonraker guard verified / SACP independent lifetime integration regression (2026-12-26, Ajan 00 developer and same-agent review): exact Rev188 1c38691ad3729ba3d4c570b3370ca79de6af291a full run 51872446473 job 160372603693 SUCCESS, checkout and 18/18 unittest methods, 343 function and 12 section limits, 80 B Moonraker and 192 B Bambu frame caps, 169178 B full ELF ceiling and actual 170096 B packed cap verified, zero warnings/regressions. Isolated run 51872446469 job 160372603649 SUCCESS, exact checkout and 140904 B file-backed ELF; host 51872446498 jobs 160372604026/160372604400 SUCCESS, each 279584 checks, 10 CTest, normal 35 Python methods; four consistency workflows SUCCESS. Close bounded resource guard. New offline chain tests add 28 checks/profile across three distinct scenarios: stream expires before request, request expires while complete stream frame still valid, corrupted fragmented suffix. Verify explicit composition loss handoff, no stale publication, no same-generation reopening, old-labelled callbacks cannot affect fresh session, and exact new synthetic observation. No claim of transport origin proof: fresh labelled fixture bytes are supplied by caller, not authenticated real transport. No automatic coupling added between independent owners; test-only, no source firmware/API/resource cap changes. Actual host CI required, 8/16 unchanged; no physical operation, independent/product acceptance or task closure. Next verify exact new host logs and prioritize unblocked material development rather than repeated equivalent tests.

Rev189 count correction: source inventory recount before CI gives 11 checks per independent-deadline case and six corruption checks (28 total); candidate source unchanged, actual test results pending.


Rev190 WF11 SACP regression verified / WF04 shared baseline improvement admission (2026-12-26, Ajan 00 developer and same-agent review): exact Rev189 9f4a088050cb061a73423e2bb1c53a16d697bbe4 host 51872975748 jobs 160374295817/160374296087 SUCCESS, 279612 checks/profile (609 bed request, +28), 10 CTest/profile, normal Python 35; full 51872975717 job 160374295978 and isolated 51872975739 job 160374296196 SUCCESS, exact checkout/logs verified, 343 function/12 section limits, 18 guard tests, packed 170096 B, isolated 140904 B, no warning/regression markers. Four consistency workflows SUCCESS. Count-correction commit 95367161a701a2a2892fd19f9a747cce07a1964d also seven workflows SUCCESS (host 51873113257 jobs 160374749360/160374749744, full 51873113332 job 160374749646, isolated 51873113311 job 160374749397; exact checkouts/logs verified). No repeated equivalent fixture expansion. New concrete WF04 obstacle: exact equality of the 41-unit baseline file-backed size to 155212 B rejects legitimate shared-unit reductions before full-link checks. Replace with positive historical upper bound plus stricter 12 individual section ceilings, raw/unique section inventory, exact file-backed sum and pinned configuration/unit identity, deriving reference rows directly from successful correction full-link log. Preserve 155212 B upper bound, existing 169178 B full ELF/170096 B packed ceilings, 343 function limits, 12 full section limits, provider/symbol/inventory checks, same-invocation shared frame parity and matched layout checks. Keep historical packed reference distinct from actual matched ELF delta. Add eight baseline guard tests (two positive, six negative), 26 total. Decision is a one-direction admission policy for shared static savings, not a relaxation of growth ceilings or an actual savings claim; no firmware source edit, product/runtime/physical acceptance or receipt closure; 8/16 unchanged. Exact new full-link CI required. Next verify guard and use it to evaluate a material shared-owner improvement; no further printer fixture work absent concrete need.


Rev191 WF04 baseline guard verified / WF10 ingress result-slot candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev190 26b91cafff01241e920ba58e3ff4139b287a9f38 full run 51873746124 job 160376768792 SUCCESS, actual checkout and 26 unittest methods, baseline 155212 B and 12 section limits, full 343 function and 12 section limits, aggregate 169178 B and packed 170096 B caps verified, zero warnings/regressions; four consistency workflows SUCCESS. New private non-actuating ingress storage candidate targets historical validate_mock_ingress static frame 240 B. Construct AuthRequest directly in local result optional after all existing observation/body/scope checks; pass const reference to synchronous trusted port; retain exact returned request correlation and status check, reset optional on every rejection. No port/contract or authority change; retain existing callback order, full-width fields, body mutation and malformed observation tests. Add 12 checks for both allowed/denied exact request at maximum principal/sequence and read/edit boundary values. All historical ceilings and inventory checks unchanged. Actual host normal/sanitizer, applicable target/full-link CI required; retain only justified measured gain without regression, else restore source and preserve useful tests. No actual provider, product acceptance, runtime performance, independent review, physical operation or optimization receipt closure; 8/16 unchanged. Next inspect exact CI and decide retention.


Rev192 WF10 ingress result-slot candidate rejected / scoped restoration (2026-12-26, Ajan 00 developer and same-agent review): exact Rev191 dabf9c16e819595c0fa7f2b4366e8818adb5cae4 host run 51874169398 jobs 160378129968/160378130449 SUCCESS, actual checkout and log markers verified, 113 CTest/profile (226 combined), 453 auth/API and 93 full-host checks/profile, zero compiler/sanitizer error markers. Four consistency workflows SUCCESS. Full run 51874169397 job 160378130094 FAILED on historical baseline .flash.text section growth, checkout verified; no full packed or full frame result. Isolated network target run 51874169372 job 160378130070 SUCCESS, exact checkout and object markers verified: ingress text 586 B, static frame 256 B, data/BSS zero; do not treat isolated 256 B vs historical full-link 240 B as a matched stack delta. Combined run 51874169451 pending at observation; no need to await it to reject failed mandatory full gate. Restore only firmware/network_mock/components/thm_api/mock_ingress.cpp byte-for-byte to accepted baseline 26b91cafff01241e920ba58e3ff4139b287a9f38 blob 956cf5395cee9da31f50d78208acded93146c57e; preserve all 12 new boundary tests (blob 0dd4ef63bea012746786338d3ac2c2380aff8004), all 343 historical frame checks, 24 section limits and existing aggregate/packed caps. Require fresh host, combined, isolated and full target regression of restored source. No measured resource saving, task/receipt closure, physical operation, independent or product acceptance; 8/16 unchanged. Next verify restoration then choose distinct material shared-owner work, not another equivalent result-slot experiment without new measured evidence.


Rev193 WF10 ingress restoration verified / shared optimization disposition (2026-12-26, Ajan 00 developer and same-agent review): exact restoration d6d23e0d4a42c19882d10e9904278d8a0d922a52 all eight workflows SUCCESS. Source/test blobs read back and verified. Host 51874626398 jobs 160379570680/160379571010 exact checkout/logs, 113 CTest/profile (226 total), 453 auth/API and 93 full-host checks/profile, retained 12 new checks, zero warning/sanitizer error markers. Full 51874626434 job 160379570917 SUCCESS, exact checkout, 26 guard tests, baseline 155212 B / full 169178 B file-backed ELF, actual packed 170096 B, ingress 240 B static frame, 343 historical functions and 24 section ceilings, zero warnings/regressions; ELF/packed digests and digest verification in manifest. Isolated 51874626460 job 160379570783 SUCCESS: 570 B text, 240 B static frame, zero data/BSS; exact command, compiler and SDK config match rejected run 51874169372, which measured 586 B text / 256 B frame, establishing +16 B each for rejected candidate in matched isolated context (not a product RAM or call-chain result). Rejected candidate's combined run 51874169451 job 160378130352 also FAILED on packed mock image regression. Restored combined 51874626361 job 160379570553 SUCCESS, exact checkout and actual logs, 9 packed profiles, 837 resource metrics, 2103 function checks, 45 Flash-section and 9 packed limits, zero regressions/warnings; nine disposable image identities in manifest, no artifacts retained. Four consistency workflows SUCCESS. Close bounded restoration only; no new savings against accepted baseline, product task or optimization checkpoint closure (8/16), no physical/independent acceptance. Decision: stop equivalent speculative optional-result/preflight variants absent fresh evidence; next WF04 material work is a bounded matched reproducibility assessment: inspect pinned SDK app-description/build timestamp configuration, then design a two-clean-build comparison under identical source/config/toolchain, separate from product reproducibility and without device operations. Preserve strict limits and existing role/provenance restrictions. Remaining complete product links and actual target RAM/CPU/RF evidence open.


Rev194 WF04 bounded clean-build comparison candidate (2026-12-26, Ajan 00 developer/same-agent review): input c090fa512a9584b6a6d52077d237df75c054a60e four Rev193 consistency workflows 51875288291/51875288333/51875288323/51875288302 SUCCESS. Pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63 source inspected (Kconfig and esp_app_format Kconfig/source/header exact blobs recorded): APP_COMPILE_TIME_DATE defaults y unless APP_REPRODUCIBLE_BUILD; app description contains date/time; reproducible option defaults n. Existing WF03 isolated experiment is distinct from full mock. Do not change accepted config, compiler flags or resource limits. Add dedicated two-clean-build WF04 comparison on separate fresh source copies and containers at the same /work path, pinned image, no network, TZ UTC/locale fixed and SOURCE_DATE_EPOCH unset for baseline observation. Reuse mandatory full-link checks for both, collect source/config/command/compiler and ELF/map/BIN/descriptor digests, read timestamp fields from original ELF mapped descriptor, verify image binding and deletion. Nine synthetic comparator tests, automatic trigger narrowly scoped to new probe/workflow, manual rerun supported. Hash differences are explicit experimental outcomes, not CI proof of reproducibility; if context mismatches or evidence invalid, fail. No artifact publication, physical operation, product or independent acceptance, config admission or optimization receipt closure; 8/16 unchanged. Actual two clean results pending; next verify logs, identify differences before proposing a controlled alternate SDK config under separate evidence scope.


Rev194 preflight review correction: the dedicated workflow's host unittest discovery was invoked from repository root, which does not put firmware/full_mock on the import path. Run from that directory with -B, and bind the supplied source commit to the actual checkout before either attempt. This is a CI harness correction, not a measured failure or reproducibility result. Initial candidate 0d3a2e0caff3b3ae6f6f9b8f28bddb4839daa8cb comparison run 51875938337 and full run 51875938347 started; corrected workflow requires its own exact CI result. Probe, firmware, all ceilings and SDK configuration unchanged.


Rev195 WF04 two-clean-build baseline verified / fixed-epoch candidate (2026-12-26, Ajan 00 developer and same-agent review): initial Rev194 0d3a2e0caff3b3ae6f6f9b8f28bddb4839daa8cb comparison run 51875938337 job 160383773024 failed on repro_probe import; its normal full run 51875938347 job 160383772930 SUCCESS, 35 tests, 343 function/24 section limits, packed 170096 B, no warnings/regressions. Corrected exact 8bdf1a91e74d20798a69709ee208d681a5400aed run 51876076323 job 160384224963 SUCCESS, checkout and 9 tests verified; two clean builds matched all declared context, ELF size 5314052 B, file-backed 169178 B, BIN 170096 B, map SHA equal, ELF/BIN/appdesc SHA different, UTC descriptor times 01:16:39 and 01:17:44 (65 s apart), digests and image binding verified; status DIFFERENCES_OBSERVED, not reproducible. Four correction consistency runs SUCCESS. Next controlled experiment fixes only SOURCE_DATE_EPOCH=1798156800, previously used in WF03; same SDK config, path, original mandatory full link and resource limits, no timestamp removal or artifact rewriting. Require exact fixed UTC descriptor stamp Dec 25 2026 00:00:00 and compare two clean builds. Add seven synthetic tests including invalid epoch and contradictory same-hash metadata; total 16 comparator methods. The workflow now runs the fixed-epoch variant; prior baseline evidence preserved in manifest. No product version/date decision, deployment, physical operation, measured performance, product/independent acceptance or receipt closure (8/16). Require actual new CI and exact matched hashes before any same-path reproducibility claim; cross-path and independent product reproducibility remain open.


Rev196 WF04 fixed-epoch same-path match verified / strict acceptance gate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev195 e2c9bdf221b5f53620dd8190e92c77ac22949e14 clean-build comparison run 51876657119 job 160386073264 SUCCESS, checkout and 16 comparator tests verified. Two fresh disposable containers at /work, same source/config/commands/compiler, fixed SOURCE_DATE_EPOCH 1798156800 honored (Dec 25 2026 00:00:00 UTC). All four SHA-256 digests identical: ELF 384806610ee522fa0a92de143a1d3e580ab4910c35de552f42386cc8642b28a8, BIN 543339a65090d3d5fa91c4ff9ca8157b2c4905610e6f73e985bd068e60fcfe0c, MAP c670a15acbcf951d9fefee6cd9bad9cccd17a63a8ab607cf373ae5559efa303d, appdesc 4d689f4d4b38ae16ae462ca1f80f5bbcb938a2613f5b822b70dd031fd3f43cb9. Both ELF files 5314052 B, file-backed 169178 B, BIN 170096 B, six segments, embedded/appended digest checks true; no published artifacts or warning markers. Full run 51876657088 job 160386072674 SUCCESS, 42 tests, 343 function/24 section limits, 155212/169178 ELF and 170096 packed ceilings; four consistency workflows SUCCESS. Six workflows total. Concrete gate gap: comparison previously returned success for valid DIFFERENCES_OBSERVED or an unset epoch by design (observation mode), which is insufficient for acceptance. Preserve observation mode; add explicit --require-fixed-match COMMIT for fixed-epoch workflow, requiring exact checkout, fixed epoch, matched sizes/time/context and all four digests, failing after printing comparison if mismatch; five new synthetic tests (21 comparator, 47 full). No SDK config or firmware source change. Cross-path reproducibility is not verified: /work fixed internal path is required by current composition harness, and distinct host directories alone do not prove different compiler-visible paths. Do not claim product reproducibility, independent acceptance, runtime improvement, physical operation or new optimization receipt (8/16). Next verify strict gate, then assess path-independent build as separately scoped experiment without weakening existing reference identity or resource limits.


Rev197 WF04 strict fixed-epoch gate verified / cross-path observation (2026-12-26, Ajan 00 developer and same-agent review): exact Rev196 e15a5b5825b9c159d21addd77e72d5e93da7a88d comparison run 51877130570 job 160387598976 SUCCESS, actual checkout, 21 tests and fixed gate marker verified. Both clean builds have all four matching digests, including ELF 384806610ee522fa0a92de143a1d3e580ab4910c35de552f42386cc8642b28a8 and BIN 543339a65090d3d5fa91c4ff9ca8157b2c4905610e6f73e985bd068e60fcfe0c, identical to prior fixed-epoch receipt; packed 170096 B. Normal full run 51877130519 job 160387598922 SUCCESS, 47 tests, 343 function/24 section limits and existing ceilings; zero warnings. Four consistency workflows SUCCESS. Close same-path gate only. New separate observation at compiler-visible roots /work and /work-alt, same fixed epoch and SDK config; explicitly admit only the second fixed disposable root through private prepare/main keyword parameters, leaving default invocation strict and independent extension main unchanged. Compare source inventories and original contexts, retain raw compile-command digests, require different raw digests and equal command digest after replacing exact work-root path prefixes only. Original ELF/BIN/MAP/appdesc bytes are not normalized or rewritten. Same-path acceptance cannot be satisfied by cross-path receipt; cross-path differences are observation, not pass. Six synthetic tests (27 comparator, 53 full). Dedicated automatic experiment workflow uses pinned free hosted runner and offline containers, no published artifacts. No product/source firmware change, resource ceilings unchanged, no physical operation or independent/product acceptance, 8/16 optimization receipts unchanged. Next verify same-path regression and actual distinct-path comparison; do not change SDK config or compiler flags until measured differences are characterized.


Rev198 WF04 cross-path observation verified / ELF payload attribution candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev197 9c9aaa5b551442a48575aefd020fb3fb86ee66af all nine workflows SUCCESS. Cross-path run 51877720959 job 160389568716 checkout, 27 tests and comparison verified; fixed epoch, source/config/normalized command and appdesc match, raw command digests differ, original ELF/BIN/MAP hashes differ. ELF 5314052 vs 5315008 B (+956), exclusively section-size increases .debug_line +724 and .debug_str +232; both file-backed allocated 169178 B, packed 170096 B, load geometry identical. Section sizes/geometry do not prove allocated contents equal; embedded ELF digest could contribute to BIN mismatch, not established as sole cause. Same-path strict run 51877720969 job 160389568763 and normal full run 51877720889 job 160389568767 SUCCESS, checkout and 27/53 test markers verified, zero warnings; extension and combined also successful. Add cross-only original ELF section SHA-256 and PT_LOAD payload digests with existing validated ELF32 parser, classify allocated/debug/other changes, compare load geometry and content separately, validate aggregate and reject contradictory same-ELF receipts. Five synthetic tests (32 comparator, 58 normal full); cross workflow binds result to checkout and triggers on probe/test changes. No SDK config/firmware edits, no ELF/BIN byte rewriting, resource ceiling relaxation, actual performance or physical/product acceptance. 8/16 receipts unchanged. Next inspect actual payload comparison, then evaluate compiler path mapping separately based on measured differences.


Rev199 WF04 cross-path payload attribution verified / compiler debug-path mapping candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev198 6cfc233108eff75777685c10f34f16b86bfb3436 all seven workflows SUCCESS. Cross-path run 51878408260 job 160391763324 checkout and 32 tests verified, original ELF allocated section differences none, PT_LOAD hashes and geometry equal, other section differences none, only .debug_info/.debug_line/.debug_str differ. Original ELF/BIN/MAP digests differ; appdesc matches, each BIN embeds its actual ELF digest. No claim of exclusive BIN difference without raw BIN byte comparison. Full run 51878408235 job 160391762983 SUCCESS, 58 tests, 343 function/24 section ceilings, packed 170096 B, same-path run 51878408292 job 160391763368 strict gate PASS with 32 tests; four consistency runs SUCCESS, zero warnings. New separate pinned offline workflow uses ESP-IDF EXTRA_CPPFLAGS to supply exactly -fdebug-prefix-map=<actual root>=/thm-source in both clean cross-path builds; no SDK configuration or canonical firmware CMake change, no artifact rewriting. Verify actual flag on every compile command, count inventory, compare normalized command context while preserving original raw hashes and all mandatory resource/authority checks. Seven synthetic tests (39 comparator, 65 full). MAP raw path differences are distinct from ELF/BIN identity; no acceptance until measured. Preserve previous same-path and unmapped cross-path workflows. No new performance saving, product task/optimization receipt closure (8/16), physical operation or independent acceptance. Next verify actual mapped CI, including whether pinned SDK applies flag to every compile command and whether ELF/BIN digests match; correct or reject if required.


Rev200 WF04 mapped-path candidate stopped by stack identity gate / bounded correction (2026-12-26, Ajan 00 developer and same-agent review): exact Rev199 8e89aaa38c8dd1757489846367bd7f356122b86a eight of nine workflows SUCCESS; mapped experiment 51878974946 job 160393594223 FAILED, checkout verified, 39 synthetic tests passed, baseline 155212 B section guard passed, then full function inventory drift extended_mock/retention.cpp; zero warning markers. No completed mapped ELF/BIN pair or new resource receipt. Normal full run 51878974884 job 160393593884 SUCCESS, 65 tests, 343 function/24 section limits and packed 170096 B, zero warnings/regressions. Same-path, unmapped cross-path, combined and four consistency workflows SUCCESS. Source inspection suggests debug-prefix mapping changes the leading source location in GCC stack labels; exact raw failing labels were not logged, so hypothesis remains pending. Admit only exact configured -fdebug-prefix-map for the disposable root and verify the flag on the actual per-owner compile command before normalizing a leading /thm-source/ or actual root/ prefix in parsed stack labels. Keep raw .su SHA, full function signatures, count/uniqueness, frame kinds/limits, original references and normal unmodified-mode checks. Add bounded missing/unexpected identity diagnostics and four synthetic tests (43 comparator, 69 full); update mapped workflow triggers for relevant harness changes. No source firmware/SDK config/limit relaxation, no byte rewriting or new performance/product/physical/independent acceptance; 8/16 unchanged. Exact mapped rerun required; if still fails, use reported identities rather than weakening inventory.


Rev201 WF04 mapped first link frame gate verified / command-audit diagnostics (2026-12-26, Ajan 00 developer and same-agent review): exact Rev200 668e7389e154c1b5c4f9a6592975475f6db17760 eight of nine workflows SUCCESS. Mapped run 51879565531 job 160395512666 FAILED at debug mapping command mismatch after 43 tests and successful first mapped full link; checkout verified. The prior frame identity issue no longer blocks: all 343 function and 24 section checks pass, 57 first-party units, 515 compile commands, file-backed 169178 B, packed 170096 B, original ELF/BIN hashes and embedded/appended verification in manifest. No second mapped link or matched pair. Normal full run 51879565620 job 160395512450 SUCCESS, 69 tests, original ceilings and zero warning markers; same-path, unmapped cross-path, combined and four consistency workflows SUCCESS. Exact reason for command mismatch is not in previous logs. Add aggregate diagnostics across all commands, classified matched/missing/duplicate/conflicting and by source suffix (including assembly), bounded 16 example rows showing actual debug and other prefix-map flags, no full command dump. Preserve exact flag equality requirement and rejection for any mismatch, do not assume SDK or assembly exemption. Three synthetic tests (46 comparator, 72 normal full). No canonical SDK configuration, firmware or resource ceiling changes; no byte rewriting or physical/product/independent acceptance; optimization evidence 8/16 unchanged. Next inspect reported command inventory and correct only evidenced cause, rather than repeatedly relaxing checks. If no safe fix, retain existing same-path acceptance and report mapped experiment as blocked.


Rev202 WF04 exact command diagnostic verified / dummy executable correction (2026-12-26, Ajan 00 developer and same-agent review): exact Rev201 845b0420f8447aad940fde74bb70e7d4a10315e2 mapped run 51880336181 job 160397955919 FAILED after checkout, 46 tests and all first-link resource checks; diagnostic reports 515 commands, 514 matched, one missing, zero duplicate/conflicting: /work/target_mock/build/project_elf_src_esp32c3.c. All five ASM, 60 C++ and 449/450 C commands matched. Pinned SDK tools/cmake/project.cmake blob 3be09b24d6edafa5d17808430a34f08037dfe591 inspected; SDK generates empty executable source via touch and registers executable after component options. Apply same existing EXTRA_CPPFLAGS directly to thm_target_mock.elf via one exact CMake anchor in the disposable mapped experiment copy only. Bind to SDK blob, inventory before/after requires only target_mock/CMakeLists.txt change, verify generated source is empty/non-symlink and has exactly one compile command, retain strict audit of all commands, no exemption. Four tests (50 comparator, 76 full); normal SDK configuration and canonical firmware CMake unchanged. No second mapped link or full hash match yet; no resource savings, physical/independent/product acceptance or optimization receipt increment (8/16). Other Rev201 workflows as observed in manifest. Next verify actual mapped pair and strict same-path regression; report raw MAP separately. No repeated speculative exemptions.


Rev203 WF04 mapped cross-path reproducibility verified / strict mapped gate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev202 371ec01b6e821479a424c4bd3cdcc84628215f04 all eight workflows SUCCESS. Mapped run 51880864812 job 160399653204 checkout, 50 comparator methods and original comparison verified: /work and /work-alt, both 515/515 commands and empty generated dummy, matched source/config/normalized commands, fixed epoch, all four SHA-256 digests equal. ELF bf516490db191ff6bd03f38404210170aa3f7264fccd4359706c08f05f4df39c (5317324 B), BIN 4b00fc6db4233043e8a9d3553dc34b6c019181df0b44f734bbf17f8f79334377 (170096 B), MAP a61d1a86e63ca8834acf0ef2c728cca548b322efff3e06f5d049e9fbae6992a9, appdesc 4d689f4d4b38ae16ae462ca1f80f5bbcb938a2613f5b822b70dd031fd3f43cb9; no allocated/debug/other section differences, PT_LOAD geometry and hashes equal. Both file-backed 169178 B, all original resource gates passed, zero warning markers. Full run 51880864829 job 160399652909 SUCCESS, 76 tests, 343 functions/24 sections; same-path strict run 51880864869 job 160399653107 SUCCESS; unmapped cross-path run 51880864878 job 160399653173 confirmed prior differences without changes in allocated or load payload; four consistency workflows SUCCESS. The mapped ELF container is 3272 B larger than the same-path unmapped ELF, not a Flash/RAM increase; no new saving. Add separate strict --require-mapped-match COMMIT, requiring exact checkout, two distinct fixed roots, fixed epoch, mapped profile, 515 commands each, dummy evidence, all four original digests, equal sizes/time/context, and no section/load differences. Keep existing observation and same-path gates separate. Six synthetic tests (56 comparator, 82 full). This is bounded two-build evidence on one pinned CI environment, not product reproducibility across SDK/toolchain/hosts or independent review. No canonical firmware/SDK config change, no artifact publication, physical operation or product/optimization receipt closure (8/16). Next verify strict mapped gate and close this bounded build work; prioritize unblocked product integration/resource evidence rather than expanding equivalent build experiments.


Rev204 WF04 bounded reproducibility gates closed / same-invocation packed pair candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev203 1a3e8d5a2b964a466c3478fb141d53c56e57af3f all eight workflows SUCCESS. Mapped strict run 51881472605 job 160401569787 actual checkout, 56 tests and MAPPED_GATE_PASS verified, 515/515 commands each, all four digests equal and identical to Rev202 mapped receipt, all ELF section/load comparisons equal; ELF bf516490db191ff6bd03f38404210170aa3f7264fccd4359706c08f05f4df39c, BIN 4b00fc6db4233043e8a9d3553dc34b6c019181df0b44f734bbf17f8f79334377; packed 170096 B, no warnings. Normal full run 51881472603 job 160401570027 SUCCESS, 82 tests, 343 functions/24 section limits, baseline 155212 B and full 169178 B; same-path strict run 51881472571 job 160401569817 SUCCESS; unmapped cross observation 51881472640 job 160401570006 SUCCESS with expected debug differences, four consistency workflows SUCCESS. Close this bounded experiment, not product reproducibility. New concrete resource evidence gap: full packed app is compared to historical 156288 B profile-12 image from a separate run, not same-invocation packed baseline. Pack baseline before extending, using existing SDK pack-and-delete helper; bind both original ELF identities, require independent historical caps 156288/170096 B, report actual signed delta, validate profile/config/unit identity, proof, distinct digests and segment metadata. No firmware source, SDK config or original guard relaxation; eight synthetic test methods (90 full). Actual baseline/full pair pending CI; historical 13808 B delta is not a newly measured result. This is app-only mock evidence, not actual partition capacity, complete product link or device geometry; preserve 8/16 optimization receipts and all five physical gates. Next verify actual pair and plan matched partition evidence separately without inferring device geometry; no artifact retention or physical operation.


Rev205 WF04 matched packed pair verified / generated mock partition budget candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev204 576d45f76b47c1d221434e5881ec490e786b7b87 all six workflows SUCCESS. Normal run 51882341474 job 160404401406, actual checkout/logs and 90 tests verified; actual same-invocation baseline 156288 B/full 170096 B, delta +13808 B, independent ELF associations and embedded/appended digests, six segments each; both mapped attempts run 51882341506 job 160404401722 give same sizes/delta and strict mapped gate PASS, no warning markers. Four consistency workflows SUCCESS. Close matched packed app evidence only. New partition budget captures actual SDK-generated partition-table.bin in each disposable baseline/full build via build-only partition_table_bin target, pins SDK generator/CMake and configured stock single-app CSV, binds generated sdkconfig and unchanged ELF, reuses existing read-only MD5 table parser, verifies stock app/data inventory and exact same table/config in both, checks each app against factory capacity and computes headroom. No inferred Panda Breath geometry, no actual bootloader/full flash image, authenticity, OTA, device write or operation. Delete generated table after each measurement; preserve original app and resource checks. Eight synthetic tests (98 normal full). No firmware source/SDK config change, product or optimization receipt closure (8/16), no independent acceptance. Actual CI required. Next inspect generated partition evidence, then prioritize distinct unblocked product integration/resource work; physical gates remain open.


Rev206 WF04 generated partition budget verified / bounded numeric arithmetic optimization candidate (2026-12-26, Ajan 00 developer and same-agent review): exact Rev205 d2d9951793ae0af9dd23e3ecb7c6815fd1e830a9 all eight workflows SUCCESS. Full run 51883019179 job 160406601694, checkout and 98 tests verified; SDK-generated mock single-app table 3072 B SHA-256 7f00b6c042a89b15b0cac534f82ed988caf29278ff5700b0c511eb1b5bb7c820, configured flash 2097152 B, factory capacity 1048576 B, actual baseline/full 156288/170096 B, remaining 892288/878480 B, same table in both; no warnings. Mapped run 51883019204 job 160406601742 strict mapped gate PASS, both partition receipts identical to normal. Isolated extension 51883019240 and offline image compatibility 51883019322 SUCCESS, four consistency workflows SUCCESS. Close mock capacity only, not actual device geometry, bootloader, OTA or complete product image. New source candidate targets dimensionless MockRegulation::evaluate (historical static frame 48 B). All admitted coordinates in [-10000,10000], gains [0,10000], ceiling [1,10000], interval [1,1000], integral invariant [0,ceiling]. Error*gain fits signed 32-bit (abs <=200000000); clamp per-tick integral increment to +/-ceiling before interval multiplication, preserving final clamp since any increment beyond a bound saturates for every positive admitted dt and prior integral. Subsequent candidate arithmetic abs <=10010000, proportional plus integral abs <=200010000. Retain exact anti-windup rule and 64-bit stored/returned integral contract; no change to gate, real coefficients, provider or physical control. Add 3456 checks/profile (432 sequences, 8 each) against independent original 64-bit arithmetic across boundary gains, ceilings, reference, intervals and mixed observations. Existing tests, 343 function/24 section limits, all packed/partition caps and strict reproducibility gates preserved. Candidate needs actual normal/sanitizer host and full target measurements; retain only if justified measurable improvement without regression, otherwise restore source only and keep reference tests. No new product task, physical/independent acceptance or optimization checkpoint (8/16). Next inspect exact CI and matched resource evidence; do not infer CPU timing from arithmetic width.
