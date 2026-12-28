# THERMION — Master execution workflow

**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. WF-04 was the historical starting stage. THM-POL-002 governs active software-first execution; use [the live execution index](CURRENT-PROJECT.json) (`active_software_first.current_execution`) and `next` for current readiness. No product or physical acceptance.

Revision 04 | 2026-12-25 | Baseline `482358760eb9e6096113ae0da7a3963564fd7c8f` | Architecture Rev 02.4. **PLAN ONLY — no product task or safety gate closed.**

This is the authoritative execution sequence for [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md), not another backlog. All 342 existing entries have exactly one primary execution owner among 24 stages. Ownership means a stage, not an agent. Stages may overlap and run on different agents when their actual prerequisites and permitted roles are satisfied. No exclusively assigned agent. Use English canonical evidence; preserve independent clean-room and physical safety policy. No scope expansion, time estimate, or measured saving is implied.

## 1. Start and decision rules

Current baseline: research master Rev10, architecture Rev02.4, workflow Rev04. 342 original tasks, 33 logical modules, 62 runtime binding records, 24 stages and 43 dependency edges. See [current project manifest](CURRENT-PROJECT.json) and [latest workflow receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). Independent development admission and all five P0 gates remain open.

Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Historical exceptions](spec/research-index/EXCEPTIONS.json) preserve the original 36 uncertain topic routes and 15 weak artifact links. Current analyst classification: 36/36 historical topic routes and 15/15 historical supporting links; independent disposition pending. See [classified source review](spec/review/TARGETED-SOURCE-REVIEW.md) (analyst/reviewer only) and [review packet](spec/review/README.md). Historical exception inventory remains immutable; no global reread, automatic acceptance, or implementer export. WF-03 bounded SDK feasibility is complete; do not repeat it without a concrete new requirement. Historical critical path: WF-02 independent review and permitted handoff; superseded for active development by THM-POL-001. Historical starting stage: WF-04 host foundation. Current execution is indexed in [CURRENT-PROJECT.json](CURRENT-PROJECT.json), not this historical snapshot. Independent implementers receive reviewed neutral obligations only.

Every session reads live HEAD, [AGENTS.md](AGENTS.md), [PROJECT-STATE.md](PROJECT-STATE.md), backlog, this plan, and admitted role-specific inputs. Authorized analysts/reviewers may consult [unified research](research/CONSOLIDATED-RESEARCH.md), [Agent 02 DragonBreath/DragonCore synthesis](research/agent02/CONSOLIDATED-RESEARCH.md) and [architecture research crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md). Independent implementers receive separately reviewed neutral specifications and public permitted contracts only. Research documents are not direct implementation inputs.

Dependency arrows denote required **bounded milestone outputs**, not blanket closure of every product task in a stage. A host mock deliverable can be accepted while associated real-world task receipts remain partial. A feature not selected requires documented reviewed scope disposition, not fake PASS. Optional lanes must provide either admitted tested deliverable or documented omission with scope approval before the integration milestone. If an actual provider or hardware value is unknown, continue safe offline work with mock ports, record exact unresolved constraint, and block only the affected physical/product operation. Never silently promote an open task.

Status vocabulary: NOT_STARTED, IN_PROGRESS, PARTIAL, BLOCKED, DONE, DEFERRED, NOT_APPLICABLE. DONE requires evidence and applicable review; DEFERRED/NOT_APPLICABLE require scope authority, reason and impact review, never count as passed. Separate milestone status and task receipt status. Keep every original ID; no denominator inflation. Existing architecture checks remain design-only; research checkpoints stay 8/16. No automatic update of product acceptance from this plan.

## 2. Ordered workflow and parallel lanes

| Stage | Deliverable | Lane | Prerequisite milestone(s) | Primary backlog entries |
|---|---|---|---|---:|
| WF-00 | Resume, scope and checkpoint | governance | — | 0 |
| WF-01 | Neutral specification and risk plan | analyst | WF-00 | 7 |
| WF-02 | Independent development admission | review | WF-01 | 2 |
| WF-03 | Public SDK and host feasibility | research | WF-00 | 0 |
| WF-04 | Admitted scaffold and test harness | implementation | WF-02, WF-03 | 14 |
| WF-05 | Hardware identity and qualified bench preparation | physical_evidence | WF-00 | 9 |
| WF-06 | Sensor and time contracts | implementation | WF-04 | 12 |
| WF-07 | Independent safety and sole output authority | implementation | WF-06 | 17 |
| WF-08 | Thermal policies, modes and local STOP | implementation | WF-07 | 54 |
| WF-09 | Configuration and durable fault state | implementation | WF-04 | 13 |
| WF-10 | Network and trust foundation | implementation | WF-04 | 32 |
| WF-11 | Printer adapters and advisory integration | implementation | WF-08, WF-10 | 11 |
| WF-12 | Local/web presentation and API truth | implementation | WF-08, WF-10 | 17 |
| WF-13 | Diagnostics and resource instrumentation | implementation | WF-04 | 12 |
| WF-14 | Update, boot, recovery and packaging foundations | implementation | WF-04, WF-08, WF-09 | 25 |
| WF-15 | Selected composition and first complete mock link | integration | WF-06, WF-07, WF-08, WF-09, WF-10, WF-11, WF-12, WF-13, WF-14 | 6 |
| WF-16 | Isolated target qualification preflight | physical_review | WF-05, WF-15 | 0 |
| WF-17 | Non-actuating target and physical prerequisites | physical_evidence | WF-16 | 5 |
| WF-18 | Qualified thermal baseline and safety validation | physical_evidence | WF-17 | 5 |
| WF-19 | Measured four-lane optimization and requalification | optimization | WF-15, WF-17, WF-18 | 58 |
| WF-20 | Freeze candidate and prepare quarantined release package | release_preparation | WF-14, WF-19 | 7 |
| WF-21 | Final integrated product acceptance | acceptance | WF-17, WF-18, WF-19, WF-20 | 30 |
| WF-22 | Controlled release and handover | release | WF-21 | 1 |
| WF-23 | Conditional residual research / targeted evidence | conditional | WF-00 | 5 |
| | Total | | | 342 |

Original planning lanes (historical): WF-00 then WF-01, WF-03, WF-05 (desk preparation only) and WF-23 (only concrete gaps). Current WF-01 draft and WF-02 preparation are verified; bounded WF-03 and WF-05 desk preparation are complete. Follow CURRENT-PROJECT.json for live readiness. WF-02 is the real independent development admission gate, not solved by this plan. Once admitted, WF-04 leads to parallel core, persistence, networking and diagnostics; core follows sensor → safety → policies, then provider/UI integration. No unnecessary full-corpus reread. WF-16–18 are separately authorized physical qualification steps, not permission to actuate. WF-19 qualifies matched optimization; WF-20 freezes exact candidate before WF-21 final acceptance and WF-22 release. WF-23 conditional findings feed applicable work without becoming a global dependency.

## 3. Detailed execution checklists

### WF-00 — Resume, scope and checkpoint

**Prerequisites:** Live repository state  
**Milestone output:** Live HEAD, existing work, role, selected package, evidence and conflicts recorded.  
**Limits / conditions:** No exclusive agent. No stale claims, force push or repeated completed research.  
**Related acceptance:** Continuity only  
**Related components:** Cross-cutting  
**Research:** continuity; Dragon: DF-14. See [research register](research/RESEARCH-TO-WORKFLOW.md).

No separately counted backlog item; this is a sequencing/evidence checkpoint.

### WF-01 — Neutral specification and risk plan

**Prerequisites:** WF-00  
**Milestone output:** Reviewed-for-submission neutral requirement/contract drafts, feature scope matrix, risk and provenance register; unresolved decisions explicit.  
**Limits / conditions:** Authorized analyst lane only; do not expose raw research to independent implementer. No borrowed settings. Threat model begins here. Research review: Explicitly disposition optional HA/helper/material-zone/peer/family/RFC scope; do not assume variable-speed fan.  
**Related acceptance:** AC24, AC25  
**Related components:** thm_contracts, thm_app  
**Research:** continuity, printer, verification, dragon, conditional; Dragon: DF-01, DF-03, DF-05, DF-06, DF-11, DF-12, DF-14. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-CR-01` — Separate analyst and independent implementer roles
- `THM-WP-CR-02` — Prepare implementation-neutral behavioral specification
- `THM-WP-CR-03` — Convert five agents' findings into actionable requirements
- `THM-WP-CR-05` — Provenance and licensing audit
- `THM-WP-CR-06` — Requirements-code-test traceability matrix
- `THM-WP-CR-07` — Finalize independent architecture
- `THM-WP-SEC-01` — Threat model

### WF-02 — Independent development admission

**Prerequisites:** WF-01  
**Milestone output:** Actual independent review, permitted handoff and role/provenance attestation; admitted scope identified.  
**Limits / conditions:** Mandatory THM-OPEN-010 review; no self-attestation or source-exposed implementation role. Gate applies to product source, not separately permitted public SDK research.  
**Related acceptance:** AC22, AC23, AC25  
**Related components:** thm_contracts, thm_app  
**Research:** continuity, verification, dragon; Dragon: DF-01, DF-12, DF-14. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-CR-04` — Independent requirements review
- `THM-WP-CR-08` — Document development admission

### WF-03 — Public SDK and host feasibility

**Prerequisites:** WF-00  
**Milestone output:** Reusable existing receipts or specific non-actuating public-SDK feasibility evidence; no redundant compile.  
**Limits / conditions:** Can proceed parallel to WF-01/02 within research-only scope. No product app, hardware run or claimed closure of SDK tasks.  
**Related acceptance:** AC22, AC23  
**Related components:** thm_platform  
**Research:** build, resource; Dragon: DF-08. See [research register](research/RESEARCH-TO-WORKFLOW.md).

No separately counted backlog item; this is a sequencing/evidence checkpoint.

### WF-04 — Admitted scaffold and test harness

**Prerequisites:** WF-02, WF-03  
**Milestone output:** Original mock-only skeleton, exact toolchain and dependency provenance, explicit component roots, C++23 checks, CI and unit/contract harness.  
**Limits / conditions:** Start from no-actuator host/target mock; no inherited hardware values. Verify actual generated CMake/include graph and ELF/map; actual target execution separate. Research review: Generic development-board HIL, if selected, requires separate proof of all product-specific I/O exclusion; production test-command interfaces must be absent.  
**Related acceptance:** AC22, AC23  
**Related components:** thm_contracts, thm_platform, thm_app, thm_runtime  
**Research:** update, build, resource, verification, dragon; Dragon: DF-01, DF-07, DF-08, DF-09. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-SDK-02` — GNU C++23 compiler settings
- `THM-WP-SDK-05` — CMake and component architecture
- `THM-WP-SDK-06` — sdkconfig configuration
- `THM-WP-SDK-07` — Pin dependency versions
- `THM-WP-SDK-08` — C++23 exceptions RTTI and TLS policy
- `THM-WP-SDK-11` — Development test and production profiles
- `THM-WP-SDK-12` — Reproducible builds
- `THM-WP-TST-01` — C++23 unit test infrastructure
- `THM-WP-TST-02` — Host tests
- `THM-WP-TST-03` — Virtual hardware model
- `THM-WP-TST-13` — Static analysis
- `THM-WP-TST-17` — Free GitHub Actions workflows
- `THM-WP-TST-18` — Automated ESP32-C3 builds
- `THM-WP-TST-19` — Automatic ELF/MAP/BIN reports

### WF-05 — Hardware identity and qualified bench preparation

**Prerequisites:** WF-00  
**Milestone output:** Board-specific evidence plan and qualified identity/map/calibration evidence as available; unresolved fields remain unknown.  
**Limits / conditions:** Desk plan may run in parallel. Physical inspection only within separate authorization and isolated qualified context. Never assume OEM mapping, calibration or reset behavior. No heat. Research review: R004/R005/R027 candidate mapping is not board configuration; resolve pad/GPIO, USB/JTAG/UART/strap and actual revision.  
**Related acceptance:** AC01, AC02, AC04, AC05  
**Related components:** thm_board, thm_hal, thm_actuator_hal, thm_sensor  
**Research:** hardware, sensor, dragon; Dragon: DF-02, DF-03, DF-04. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-HAL-01` — Verify PCB revisions
- `THM-WP-HAL-02` — Definitive GPIO map
- `THM-WP-HAL-03` — GPIO conflict checks
- `THM-WP-HAL-04` — Safe startup and shutdown states
- `THM-WP-HAL-14` — Hardware variants
- `THM-WP-SNS-01` — Identify physical NTC sensors
- `THM-WP-SNS-02` — ADC accuracy
- `THM-WP-SNS-04` — NTC calibration
- `THM-WP-SNS-05` — Measurement tolerances

### WF-06 — Sensor and time contracts

**Prerequisites:** WF-04  
**Milestone output:** Host sensor and monotonic-time contracts pass invalid/stale/identity/epoch/coherence tests with fake inputs.  
**Limits / conditions:** Hardware adapter binding is conditional on WF-05 verified details; mock work does not wait. Raw independent safety sample separate from filter; no fabricated physical values.  
**Related acceptance:** AC03, AC04, AC05, AC06  
**Related components:** thm_platform, thm_hal, thm_sensor  
**Research:** hardware, sensor, control, dragon; Dragon: DF-02, DF-04. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-HAL-05` — ADC driver
- `THM-WP-HAL-09` — External events and interrupt management
- `THM-WP-HAL-12` — Hardware timers
- `THM-WP-SNS-03` — Independent temperature conversion
- `THM-WP-SNS-06` — Digital filtering
- `THM-WP-SNS-07` — Noise and outliers
- `THM-WP-SNS-08` — Sample validity
- `THM-WP-SNS-09` — Reject stale samples
- `THM-WP-SNS-10` — Sensor open detection
- `THM-WP-SNS-11` — Sensor short detection
- `THM-WP-SNS-12` — Cross-sensor consistency
- `THM-WP-TST-06` — Sensor fault injection

### WF-07 — Independent safety and sole output authority

**Prerequisites:** WF-06  
**Milestone output:** Mock supervisor/gate contracts and fault/revoke witnesses; exclusive private backend boundary; output backend not present in mock.  
**Limits / conditions:** No actuation or physical thresholds. SAF/P0 remain open until relevant evidence; verify independent protection separately. Physical adapter only after qualified board evidence; no bypass. Research review: No inferred PWM, tach, airflow or safety from fan demand; independent event-loss and protective evidence.  
**Related acceptance:** AC02, AC03, AC07, AC08, AC11  
**Related components:** thm_safety, thm_output_gate, thm_actuator_hal  
**Research:** hardware, sensor, control, storage, dragon; Dragon: DF-02, DF-03, DF-04, DF-06, DF-07. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-HAL-06` — PWM driver
- `THM-WP-HAL-07` — Heater output driver
- `THM-WP-HAL-08` — Fan output driver
- `THM-WP-SAF-01` — Safe default outputs under reset and partial power
- `THM-WP-SAF-02` — Sensor open circuit detection
- `THM-WP-SAF-03` — Sensor short circuit detection
- `THM-WP-SAF-04` — Independent PTC overtemperature supervision
- `THM-WP-SAF-05` — Independent chamber overtemperature supervision
- `THM-WP-SAF-06` — Inadequate heat rise and contradictory actuator/sensor behavior
- `THM-WP-SAF-07` — Reject stale invalid implausible data and separate raw safety checks from smoothing
- `THM-WP-SAF-08` — Watchdog and fault-safe behavior
- `THM-WP-SAF-09` — Safe restart after power interruption
- `THM-WP-SAF-10` — Verified heater-fan interlocks
- `THM-WP-SAF-11` — Safety supervisor independent of regulation and network
- `THM-WP-SAF-12` — Safe update recovery and configuration failure
- `THM-WP-SAF-13` — Independent physical thermal protection
- `THM-WP-SAF-14` — Stuck-on switch and single-point failure evaluation

### WF-08 — Thermal policies, modes and local STOP

**Prerequisites:** WF-07  
**Milestone output:** Original pure regulation/policy/state machine and local I/O contract tests; deterministic fake plant and authority transitions.  
**Limits / conditions:** PID never grants permission; local STOP independent of transport/persistence; fresh authorized re-arm, no restored heat intent. Optional modes need approved scope; physical gains/airflow remain open. Research review: Source vs mode/lease, retained command, local gestures and cooling behavior reviewed independently.  
**Related acceptance:** AC07, AC08, AC09, AC10, AC11, AC21  
**Related components:** thm_regulation, thm_heater, thm_fan, thm_modes, thm_local_ui, thm_runtime  
**Research:** control, ui, dragon; Dragon: DF-02, DF-03, DF-05, DF-06, DF-07, DF-13. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-PID-01` — Independent PID implementation
- `THM-WP-PID-02` — Control-loop timing
- `THM-WP-PID-03` — Numeric stability
- `THM-WP-PID-04` — Integral anti-windup
- `THM-WP-PID-05` — Derivative filtering
- `THM-WP-PID-06` — Output bounds
- `THM-WP-PID-07` — Bumpless mode transitions
- `THM-WP-PID-08` — Setpoint changes
- `THM-WP-PID-09` — Thermal plant model
- `THM-WP-HTR-01` — Independent heater state machine
- `THM-WP-HTR-02` — Start conditions
- `THM-WP-HTR-03` — Stop conditions
- `THM-WP-HTR-04` — Power control method
- `THM-WP-HTR-05` — Validate minimum switching intervals
- `THM-WP-HTR-06` — Supervisor-owned output authority
- `THM-WP-HTR-07` — Abnormal heat behavior detection
- `THM-WP-HTR-08` — Residual heat management
- `THM-WP-FAN-01` — Independent fan controller
- `THM-WP-FAN-02` — Verify control signal
- `THM-WP-FAN-03` — PWM and RPM feedback where supported
- `THM-WP-FAN-04` — Fan startup behavior
- `THM-WP-FAN-05` — Minimum reliable operating conditions
- `THM-WP-FAN-06` — Fan stop/failure detection
- `THM-WP-FAN-07` — Heater-fan coordination
- `THM-WP-FAN-08` — Protective post-heat cooling
- `THM-WP-FAN-09` — Manual fan control
- `THM-WP-MOD-01` — STOP mode
- `THM-WP-MOD-02` — Manual heat mode
- `THM-WP-MOD-03` — Automatic temperature control
- `THM-WP-MOD-04` — Printer-associated AUTO
- `THM-WP-MOD-05` — Filter/fan mode
- `THM-WP-MOD-06` — Drying mode
- `THM-WP-MOD-07` — Timer and session management
- `THM-WP-MOD-08` — Mode transitions
- `THM-WP-MOD-09` — Local and remote authority precedence
- `THM-WP-MOD-10` — Conflicting commands
- `THM-WP-MOD-11` — Safe connection loss behavior
- `THM-WP-MOD-12` — Restart and re-arm policy
- `THM-WP-MOD-13` — Inhibit modes under safety fault
- `THM-WP-LOC-01` — Physical button functions
- `THM-WP-LOC-02` — Short/long press
- `THM-WP-LOC-03` — Debounce
- `THM-WP-LOC-04` — LED indicators
- `THM-WP-LOC-05` — Fault indicators
- `THM-WP-LOC-06` — Local/web synchronization
- `THM-WP-LOC-07` — Network-independent local stop
- `THM-WP-LOC-08` — Hardware revision behavior
- `THM-WP-HAL-10` — Button driver
- `THM-WP-HAL-11` — LED and status indicators
- `THM-WP-HAL-13` — UART and USB interfaces
- `THM-WP-TST-04` — Thermal simulation
- `THM-WP-TST-05` — PID tests
- `THM-WP-TST-07` — State machine tests
- `THM-WP-TST-12` — Concurrency/race tests

### WF-09 — Configuration and durable fault state

**Prerequisites:** WF-04  
**Milestone output:** Mock transactional schema, validation/migration, durable-fault versus volatile-intent tests; failure/restore semantics.  
**Limits / conditions:** Do not assume multi-key atomicity, auto erase or persisted heat intent. Actual NVS interruption/rollback evidence in later qualified stages. Schema and safety contracts jointly reviewed.  
**Related acceptance:** AC13, AC14, AC15  
**Related components:** thm_config, thm_storage, thm_safety  
**Research:** storage, dragon; Dragon: DF-06, DF-09, DF-13. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-NVS-01` — Independent configuration model
- `THM-WP-NVS-02` — Versioned schema
- `THM-WP-NVS-03` — Defaults
- `THM-WP-NVS-04` — Validation
- `THM-WP-NVS-05` — Atomic updates
- `THM-WP-NVS-06` — Reduce Flash write frequency
- `THM-WP-NVS-07` — Wear management
- `THM-WP-NVS-08` — Power-loss resilience
- `THM-WP-NVS-09` — Schema migration
- `THM-WP-NVS-10` — Factory reset
- `THM-WP-NVS-11` — Backup and restore
- `THM-WP-NVS-12` — Separate persistent faults from transient intent
- `THM-WP-TST-08` — NVS tests

### WF-10 — Network and trust foundation

**Prerequisites:** WF-04  
**Milestone output:** Admitted selected network/protocol/auth/API/provisioning contracts and host failure tests; unselected features have reviewed disposition.  
**Limits / conditions:** Do not enable every protocol by default. Link/IP/session/field validity separate; authentication not reachability; bounded fragments, callbacks, cleanup and authorization. No physical control through network. Research review: HA/helper/peer optional; no remote safety authority.  
**Related acceptance:** AC12, AC16, AC17, AC18  
**Related components:** thm_wifi, thm_tls, thm_http, thm_mqtt, thm_websocket, thm_auth, thm_api, thm_provisioning  
**Research:** network, printer, dragon; Dragon: DF-05, DF-10, DF-11, DF-12, DF-13. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-WFO-01` — Connection manager
- `THM-WP-WFO-02` — AP and STA modes
- `THM-WP-WFO-03` — Reconnect algorithm
- `THM-WP-NET-01` — HTTP server
- `THM-WP-NET-02` — REST API
- `THM-WP-NET-03` — WebSocket server/client
- `THM-WP-NET-04` — MQTT client
- `THM-WP-NET-05` — TLS
- `THM-WP-NET-06` — mDNS discovery
- `THM-WP-NET-07` — BLE provisioning
- `THM-WP-NET-08` — Session lifecycle
- `THM-WP-NET-09` — Fragment reassembly
- `THM-WP-NET-10` — Message queues
- `THM-WP-NET-11` — Timeouts
- `THM-WP-NET-12` — Reject stale messages
- `THM-WP-NET-13` — Authentication
- `THM-WP-NET-14` — Authorization
- `THM-WP-NET-15` — Teardown and resource reclamation
- `THM-WP-NET-16` — Reject malformed and oversized inputs
- `THM-WP-SEC-02` — Network interface security review
- `THM-WP-SEC-03` — Credential storage
- `THM-WP-SEC-04` — Secure sessions
- `THM-WP-SEC-05` — API access control
- `THM-WP-SEC-06` — TLS certificate verification
- `THM-WP-SEC-07` — Input validation
- `THM-WP-SEC-08` — Buffer overflow checks
- `THM-WP-SEC-09` — Dependency security scan
- `THM-WP-SEC-11` — Prevent unauthorized remote heating
- `THM-WP-SEC-12` — Security regression tests
- `THM-WP-TST-10` — Protocol tests
- `THM-WP-TST-14` — Fuzzing
- `THM-WP-TST-15` — Security tests

### WF-11 — Printer adapters and advisory integration

**Prerequisites:** WF-08, WF-10  
**Milestone output:** Selected provider adapters meet normalized observation, freshness and capability contract using original fixtures; unselected providers dispositioned.  
**Limits / conditions:** Read-only authorized observation; no provider-private schemas, copied implementation or unsupported interoperability. Actual installed-device validation later. Research review: Separate advisory observation from external control; actual provider dialect, no imported helper.  
**Related acceptance:** AC12, AC16, AC17, AC24  
**Related components:** thm_printer_common, thm_printer_bambu, thm_printer_klipper, thm_printer_snapmaker, thm_printer_prusa, thm_modes  
**Research:** printer, dragon; Dragon: DF-05, DF-11, DF-12. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-INT-01` — Common adapter architecture
- `THM-WP-INT-02` — Bambu Lab adapter
- `THM-WP-INT-03` — Klipper/Moonraker adapter
- `THM-WP-INT-04` — Snapmaker adapter
- `THM-WP-INT-05` — Prusa adapter
- `THM-WP-INT-06` — Model/firmware identification
- `THM-WP-INT-07` — Print-state recognition
- `THM-WP-INT-08` — Temperature acquisition
- `THM-WP-INT-09` — Freshness and validity
- `THM-WP-INT-10` — Printer-associated policy
- `THM-WP-INT-11` — Model compatibility matrix

### WF-12 — Local/web presentation and API truth

**Prerequisites:** WF-08, WF-10  
**Milestone output:** Selected responsive UI and original assets, bounded view models, host API tests; unavailable capability and stale data explicit.  
**Limits / conditions:** UI is not controller. Intent, admission, applied state, measured feedback and firmware/boot identity distinct; optional web UI may be excluded with recorded scope. Research review: Capability absence, boot/schema/cache, authorized console and privacy.  
**Related acceptance:** AC20, AC21, AC24  
**Related components:** thm_web_ui, thm_local_ui, thm_api  
**Research:** printer, ui, dragon; Dragon: DF-06, DF-10, DF-11. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-UI-01` — Import approved original logo
- `THM-WP-UI-02` — Palette and design system
- `THM-WP-UI-03` — Responsive web interface
- `THM-WP-UI-04` — Main dashboard
- `THM-WP-UI-05` — Live temperature charts
- `THM-WP-UI-06` — Setpoint control
- `THM-WP-UI-07` — Fan panel
- `THM-WP-UI-08` — Mode selector
- `THM-WP-UI-09` — Printer connection screen
- `THM-WP-UI-10` — Wi-Fi settings
- `THM-WP-UI-11` — Drying and timer screen
- `THM-WP-UI-12` — System information
- `THM-WP-UI-13` — RAM CPU Wi-Fi diagnostics
- `THM-WP-UI-14` — Fault and safety notifications
- `THM-WP-UI-15` — Firmware update screen
- `THM-WP-UI-16` — Mobile compatibility
- `THM-WP-UI-17` — Accessibility and small screens

### WF-13 — Diagnostics and resource instrumentation

**Prerequisites:** WF-04  
**Milestone output:** Bounded passive diagnostics and resource/ownership measurement plan, instrumentation-off comparison fixtures and allocation failure tests.  
**Limits / conditions:** No blocking safety-path logs; secrets redacted, loss/age explicit. Actual overhead, counters, peak residency measured later.  
**Related acceptance:** AC03, AC18, AC19, AC20  
**Related components:** thm_diagnostics, thm_platform, thm_runtime  
**Research:** control, network, ui, resource, dragon; Dragon: DF-07, DF-10. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-DIA-01` — Central logs
- `THM-WP-DIA-02` — Error codes
- `THM-WP-DIA-03` — Fault history
- `THM-WP-DIA-04` — CPU telemetry
- `THM-WP-DIA-05` — RAM telemetry
- `THM-WP-DIA-06` — Stack telemetry
- `THM-WP-DIA-07` — Wi-Fi telemetry
- `THM-WP-DIA-08` — Reset reason record
- `THM-WP-DIA-09` — Watchdog diagnostics
- `THM-WP-DIA-10` — Core dump policy
- `THM-WP-DIA-11` — Diagnostic overhead measurement
- `THM-WP-TST-11` — Allocation failure tests

### WF-14 — Update, boot, recovery and packaging foundations

**Prerequisites:** WF-04, WF-08, WF-09  
**Milestone output:** Host image/compatibility and interruption/rollback tests, candidate partition and package specifications, USB utility tests; exact hardware-dependent items flagged.  
**Limits / conditions:** No guessed flash offsets, eFuse changes, mass erase or target writes. Verified geometry/security/boot identity needed before any physical write plan. Prior incident closure is not THERMION proof. Research review: App-only vs full image, actual boot/table/NVS/rollback identity; no upstream offsets.  
**Related acceptance:** AC13, AC14, AC15, AC22  
**Related components:** thm_update, thm_storage, thm_config, thm_platform, thm_app  
**Research:** storage, update, dragon; Dragon: DF-09, DF-13. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-SDK-09` — Bootloader configuration
- `THM-WP-SDK-10` — Flash partition design
- `THM-WP-OTA-01` — Independent OTA architecture
- `THM-WP-OTA-02` — Image identity and integrity
- `THM-WP-OTA-03` — Target compatibility
- `THM-WP-OTA-04` — Active/inactive slots
- `THM-WP-OTA-05` — Progress reporting
- `THM-WP-OTA-06` — Rollback
- `THM-WP-OTA-07` — Boot verification
- `THM-WP-OTA-08` — Power interruption scenarios
- `THM-WP-OTA-09` — Reject unauthorized/incompatible images
- `THM-WP-OTA-10` — Safe thermal state during update
- `THM-WP-OTA-11` — Update history
- `THM-WP-OTA-12` — Repeated/stale update command handling
- `THM-WP-USB-01` — Integrate existing Windows flasher with THERMION
- `THM-WP-USB-02` — Physical ESP32-C3 detection
- `THM-WP-USB-03` — COM error handling
- `THM-WP-USB-04` — Image/partition compatibility
- `THM-WP-USB-05` — Flash read and backup verification
- `THM-WP-USB-06` — Safe write plan
- `THM-WP-USB-07` — Readback verification
- `THM-WP-USB-08` — THERMION recovery package
- `THM-WP-USB-09` — Final Windows EXE packaging
- `THM-WP-SEC-10` — Secure Boot and Flash Encryption product policy
- `THM-WP-TST-09` — OTA tests

### WF-15 — Selected composition and first complete mock link

**Prerequisites:** WF-06, WF-07, WF-08, WF-09, WF-10, WF-11, WF-12, WF-13, WF-14  
**Milestone output:** Admitted feature selection, complete non-actuating target mock link, generated dependency/include/link and ELF/MAP/BIN evidence, original host/integration/fault regression. Record candidate build preparation and unresolved board inputs separately.  
**Limits / conditions:** Mock link is not the full product application receipt. SDK-01, REL-01 and FWO-01–03 stay partial until complete admitted product link/map exists. Optional provider/UI lanes use reviewed scope disposition. No target run. Research review: Actual retained provider closure, exact profile and release/HIL interface exclusion.  
**Related acceptance:** AC08, AC11, AC18, AC19, AC22, AC23, AC24  
**Related components:** thm_app, thm_runtime, thm_output_gate  
**Research:** network, ui, build, resource, verification, dragon; Dragon: DF-01, DF-07, DF-08, DF-10. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-SDK-01` — Complete ESP-IDF 6.1.1 application build
- `THM-WP-REL-01` — First complete THERMION build
- `THM-WP-FWO-01` — Initial complete ELF/BIN size
- `THM-WP-FWO-02` — Linker MAP analysis
- `THM-WP-FWO-03` — Component Flash attribution
- `THM-WP-TST-16` — Coverage report

### WF-16 — Isolated target qualification preflight

**Prerequisites:** WF-05, WF-15  
**Milestone output:** Qualified bench dossier: actual board and isolated-load context; independently reviewed exact non-actuating image and any separately admitted product-candidate full-link ELF/MAP/BIN, verified boot/partition/recovery context; specific permitted actions, reviewer and stop conditions.  
**Limits / conditions:** Full candidate build is permitted only after independent admission and verified hardware/profile inputs; do not wait for full product runtime acceptance to prepare it. A full link is not authorization to install. If exact board/fixture/operation authorization is absent, no physical execution. Offline build and testing remain available within admitted scope. Research review: Generic devboard, native USB and real board are distinct; exact artifact and qualified authorization.  
**Related acceptance:** AC01, AC02, AC15, AC23  
**Related components:** thm_board, thm_hal, thm_app, thm_update  
**Research:** hardware, update, build, dragon; Dragon: DF-02, DF-07, DF-08, DF-09. See [research register](research/RESEARCH-TO-WORKFLOW.md).

No separately counted backlog item; this is a sequencing/evidence checkpoint.

### WF-17 — Non-actuating target and physical prerequisites

**Prerequisites:** WF-16  
**Milestone output:** Authorized isolated target and board evidence, qualified independent feedback, sensor and protection checks, verified THERMION image/rollback evidence as applicable, provider compatibility and actual timing. Establish non-actuating Flash/RAM/CPU/Wi-Fi baseline evidence where possible.  
**Limits / conditions:** No heater energization. Qualified personnel and specific authorization. No physical flash or other operation without reviewed exact artifact/recovery plan. Actual fan/airflow and independent protection prerequisites must be verified before heat qualification; no mock, recovery anecdote or logical state as substitute. Research review: Actual physical feedback and protection independently qualified; upstream smoke is not proof.  
**Related acceptance:** AC01, AC02, AC03, AC04, AC05, AC06, AC12, AC15, AC16, AC17, AC18, AC23  
**Related components:** thm_board, thm_hal, thm_actuator_hal, thm_sensor, thm_safety, thm_update  
**Research:** hardware, sensor, control, storage, update, network, printer, resource, verification, dragon; Dragon: DF-02, DF-03, DF-04, DF-06, DF-07, DF-09, DF-11, DF-13. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-P0-01` — PCB GPIO polarity reset ROM brownout isolated bench
- `THM-WP-P0-03` — NTC topology calibration tolerances invalid readings
- `THM-WP-P0-04` — Independent thermal cutoff stuck-on switch power isolation protective earth as applicable
- `THM-WP-P0-05` — THERMION flash layout bootloader security state rollback recovery
- `THM-WP-INT-12` — Authorized real-printer validation

### WF-18 — Qualified thermal baseline and safety validation

**Prerequisites:** WF-17  
**Milestone output:** Reviewed controlled physical evidence for thermal/fan behavior, independent shutdown and matched plant baseline; exact artifact, configuration and instrumentation identity.  
**Limits / conditions:** Separate qualified authorization; require independently verified board, sensors, airflow/fan, physical protection, output authority and recovery prerequisites; no heater-on test when any prerequisite unknown. No instructions for hazardous bench procedure. Product deployment still prohibited.  
**Related acceptance:** AC02, AC03, AC05, AC07, AC08, AC09, AC10, AC11  
**Related components:** thm_safety, thm_output_gate, thm_sensor, thm_regulation, thm_heater, thm_fan  
**Research:** sensor, control, dragon; Dragon: DF-03, DF-04, DF-06. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-P0-02` — Heater-fan coordination shutdown latency fault latch
- `THM-WP-PID-10` — Physically validate gains
- `THM-WP-PID-11` — Overshoot and stability measurement
- `THM-WP-PID-12` — Matched thermal load performance
- `THM-WP-FAN-10` — Fan performance measurement

### WF-19 — Measured four-lane optimization and requalification

**Prerequisites:** WF-15, WF-17, WF-18  
**Milestone output:** Feature-equivalent matched baseline, measured Flash/RAM/CPU/Wi-Fi deltas and eight product receipt obligations; requalify all affected safety/functional behavior against the actual final candidate.  
**Limits / conditions:** Start static link/host optimization and measurement setup as early as WF-04/13/15 allow; use WF-17 for authorized non-actuating target comparisons, without waiting for heat tests. Final thermal-load/deadline/plant and product optimization closure needs WF-18 and matched actual evidence. If any change invalidates board/thermal/boot evidence, revisit affected qualification with exact candidate and approved scope. No feature or security loss, unmeasured savings, or silent conditional VFS/TLS dismissal. Research review: Matched resources, no upstream savings or defaults assumed.  
**Related acceptance:** AC03, AC10, AC17, AC18, AC19, AC20, AC22  
**Related components:** thm_platform, thm_runtime, thm_wifi, thm_diagnostics, thm_app  
**Research:** network, ui, build, resource, dragon; Dragon: DF-08, DF-10. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-SDK-03` — Picolibc final link and runtime verification
- `THM-WP-SDK-04` — Matched Newlib/Picolibc product resource comparison
- `THM-WP-FWO-04` — Remove unnecessary dependencies
- `THM-WP-FWO-05` — LTO comparison
- `THM-WP-FWO-06` — Compiler optimization level comparison
- `THM-WP-FWO-07` — C++23 code generation optimization
- `THM-WP-FWO-08` — Picolibc footprint
- `THM-WP-FWO-09` — Compress web assets
- `THM-WP-FWO-10` — Log and diagnostics footprint
- `THM-WP-FWO-11` — OTA partition fit
- `THM-WP-FWO-12` — Feature-equivalent final footprint comparison
- `THM-WP-RAM-01` — Static RAM measurements
- `THM-WP-RAM-02` — Dynamic heap
- `THM-WP-RAM-03` — Minimum free heap
- `THM-WP-RAM-04` — Largest free block
- `THM-WP-RAM-05` — Fragmentation
- `THM-WP-RAM-06` — FreeRTOS task stack optimization
- `THM-WP-RAM-07` — Stack high-water measurements
- `THM-WP-RAM-08` — Wi-Fi buffer optimization
- `THM-WP-RAM-09` — TCP/IP buffer optimization
- `THM-WP-RAM-10` — MQTT buffer/outbox optimization
- `THM-WP-RAM-11` — TLS memory
- `THM-WP-RAM-12` — Queues and ring buffers
- `THM-WP-RAM-13` — Reduce unnecessary dynamic allocations
- `THM-WP-RAM-14` — Leak and ownership tests
- `THM-WP-RAM-15` — Safe allocation failure
- `THM-WP-RAM-16` — Worst-case concurrent RAM residency
- `THM-WP-CPU-01` — Per-task utilization
- `THM-WP-CPU-02` — FreeRTOS priority optimization
- `THM-WP-CPU-03` — Remove unnecessary polling
- `THM-WP-CPU-04` — Event-driven scheduling
- `THM-WP-CPU-05` — ISR optimization
- `THM-WP-CPU-06` — ISR latency
- `THM-WP-CPU-07` — Control jitter
- `THM-WP-CPU-08` — Timer overhead
- `THM-WP-CPU-09` — JSON parse/generation optimization
- `THM-WP-CPU-10` — Memory-copy optimization
- `THM-WP-CPU-11` — Crypto cost
- `THM-WP-CPU-12` — CPU frequency management evaluation
- `THM-WP-CPU-13` — Power-management lock evaluation
- `THM-WP-CPU-14` — Control under network load
- `THM-WP-CPU-15` — Deadline-preserving acceptance
- `THM-WP-WFO-04` — Scan optimization
- `THM-WP-WFO-05` — Static/dynamic RX/TX buffers
- `THM-WP-WFO-06` — TCP window sizes
- `THM-WP-WFO-07` — Wi-Fi IRAM placement comparison
- `THM-WP-WFO-08` — Modem sleep and power save evaluation
- `THM-WP-WFO-09` — RSSI monitoring
- `THM-WP-WFO-10` — Weak-signal operation
- `THM-WP-WFO-11` — Loss and latency
- `THM-WP-WFO-12` — Useful throughput
- `THM-WP-WFO-13` — Outage and reconnect duration
- `THM-WP-WFO-14` — Wi-Fi RAM/CPU consumption
- `THM-WP-WFO-15` — Long-duration stability
- `THM-WP-WFO-16` — Isolate local safety from network failure
- `THM-WP-UI-18` — Web asset resource optimization
- `THM-WP-TST-20` — Performance regression checks
- `THM-WP-REL-04` — Matched Flash RAM CPU Wi-Fi report

### WF-20 — Freeze candidate and prepare quarantined release package

**Prerequisites:** WF-14, WF-19  
**Milestone output:** Exact artifact manifest, BIN/OTA/USB packages, SHA-256, SBOM/licenses, instructions and recovery docs; candidate explicitly not released.  
**Limits / conditions:** All artifacts bound to exact source/toolchain/feature/partition identity. Packaging can prepare offline earlier but frozen hashes are inputs to final acceptance. No installation or publication as approved product.  
**Related acceptance:** AC15, AC22, AC25  
**Related components:** thm_app, thm_update  
**Research:** update; Dragon: DF-09, DF-11. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-REL-07` — Firmware BIN packages
- `THM-WP-REL-08` — USB installation package
- `THM-WP-REL-09` — OTA package
- `THM-WP-REL-10` — SHA-256 manifests
- `THM-WP-REL-11` — SBOM and licenses
- `THM-WP-REL-12` — User guide
- `THM-WP-REL-13` — Service and recovery guide

### WF-21 — Final integrated product acceptance

**Prerequisites:** WF-17, WF-18, WF-19, WF-20  
**Milestone output:** Independent acceptance of exact frozen artifact; five physical P0, THM-OPEN-010, 14 SAF, 25 AC, eight product optimization obligations and every other open issue/task individually reviewed for required evidence or expressly approved applicability; final safety/security/stability/provenance and matched feature assessment.  
**Limits / conditions:** No required task silently deferred. Review THM-OPEN-006–009 and 011 explicitly; P0 and independent admission require actual evidence, not an applicability waiver. If bytes/config/board/features/toolchain or relevant environment change, invalidate affected receipts and return to responsible stage; re-freeze candidate before reacceptance. Acceptance is not release/publication or deployment authorization. Research review: Disposition optional features, release test interface exclusion and source/provenance.  
**Related acceptance:** AC01, AC02, AC03, AC04, AC05, AC06, AC07, AC08, AC09, AC10, AC11, AC12, AC13, AC14, AC15, AC16, AC17, AC18, AC19, AC20, AC21, AC22, AC23, AC24, AC25  
**Related components:** thm_app, thm_runtime, thm_safety, thm_output_gate  
**Research:** continuity, storage, update, network, printer, ui, build, resource, verification, dragon; Dragon: DF-05, DF-07, DF-08, DF-09, DF-10, DF-11, DF-12, DF-13, DF-14. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-AC-01` — Physical board identity pad/strap and pin ownership
- `THM-WP-AC-02` — Reset partial power and physical isolation
- `THM-WP-AC-03` — External event loss interrupt and deadline independence
- `THM-WP-AC-04` — Sensor identity and common-mode bias
- `THM-WP-AC-05` — Calibration and independent protection uncertainty
- `THM-WP-AC-06` — Per-channel sample validity age and epoch
- `THM-WP-AC-07` — Residual heat outliers and physical protection
- `THM-WP-AC-08` — Independent supervision and regulation boundary
- `THM-WP-AC-09` — Regulation numerics and state integrity
- `THM-WP-AC-10` — Matched plant response and comparative performance
- `THM-WP-AC-11` — Exclusive authority handoff stop and re-arm
- `THM-WP-AC-12` — Coherent source observations unknown/explicit off
- `THM-WP-AC-13` — Fault persistence versus runtime intent
- `THM-WP-AC-14` — Non-destructive configuration lifecycle
- `THM-WP-AC-15` — Authenticated maintenance and image/boot evidence
- `THM-WP-AC-16` — Transport trust advisory plane and provisioning
- `THM-WP-AC-17` — Reconnect readiness and measured radio profile
- `THM-WP-AC-18` — Network resource lifetime and teardown
- `THM-WP-AC-19` — RAM/stack/queue budgets and workload measurement
- `THM-WP-AC-20` — Bounded passive diagnostics and data loss
- `THM-WP-AC-21` — UI truthfulness capability and cache
- `THM-WP-AC-22` — Exact build dependency and artifact provenance
- `THM-WP-AC-23` — Test separation and no-actuator research profiles
- `THM-WP-AC-24` — Scope discipline and unverified feature requests
- `THM-WP-AC-25` — Independent provenance privacy and claim correction
- `THM-WP-REL-02` — Integrated system tests
- `THM-WP-REL-03` — Feature comparison with original firmware
- `THM-WP-REL-05` — Long-duration stability
- `THM-WP-REL-06` — Final safety review
- `THM-WP-REL-15` — THERMION v1.0.0 acceptance

### WF-22 — Controlled release and handover

**Prerequisites:** WF-21  
**Milestone output:** Publish exact accepted artifact only under authorized release scope; verify release hashes/links, update continuity state and rollback/service documentation.  
**Limits / conditions:** No new build after acceptance without requalification. Release publication does not authorize physical installation or operation beyond owner-approved scope. Preserve independent review and evidence.  
**Related acceptance:** AC15, AC22, AC25  
**Related components:** thm_app  
**Research:** continuity; Dragon: —. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-REL-14` — GitHub Release

### WF-23 — Conditional residual research / targeted evidence

**Prerequisites:** WF-00  
**Milestone output:** Disposition per concrete new evidence or selected product path; link original receipts and correction history.  
**Limits / conditions:** Not a global prerequisite; RES-03/04 must be resolved or reviewed for applicable RAM-04/CPU-04/WIFI-04 if path selected. Historical archive gaps do not block unrelated work. No repeated negative scans. Research review: Future wired safety spine, ESP-NOW, remote peers, family dashboard and lighting are conditional proposals, not retrofit or current scope.  
**Related acceptance:** AC18, AC19, AC24, AC25  
**Related components:** Cross-cutting  
**Research:** continuity, printer, verification, dragon, conditional; Dragon: DF-11, DF-12, DF-14. See [research register](research/RESEARCH-TO-WORKFLOW.md).

- `THM-WP-RES-01` — Recover historical Prusa Stage 02 archive only with authorized evidence
- `THM-WP-RES-02` — Verify Prusa 0.8.2 provenance only on new authorized evidence
- `THM-WP-RES-03` — Test conditional VFS ownership concern if reachable in selected product
- `THM-WP-RES-04` — Test conditional C++ TLS lifecycle concern if selected provider is used
- `THM-WP-RES-05` — Investigate unresolved indirect calls only for a concrete product requirement

## 4. Research-derived review matrix

| Research input | Workflow correction / operational consequence |
|---|---|
| Agent 00 primary domains A–L | Establish board/ROM/brownout/qualified physical state, separate sensor raw quality, control request/permission/feedback, timer/event loss and persistence/update ordering: WF-05–09,14,16–18. |
| Agent 01 ten shared printer principles | Typed identity, unknown/null/zero/stale, per-field time, session/baseline, actual chamber/airflow, trust: WF-10/11/12/17; no provider compatibility from model lists. |
| Agent 02 DragonBreath/DragonCore AC01–25 | Independent supervisor, numeric validity, matched plant, STOP/re-arm, transactional restore, OTA handle consumption/boot identity, session retirement, diagnostic truth, exact toolchain and source separation: WF-02,04,06–15,17–21. Upstream reports and isolated archive results are not product proof; do not adopt reference code, thresholds, gains or private schemas. |
| Agent 98 primary/extended and RP01–12 | Actual generated link before Flash claims; simultaneous capability heap/stack, deadline and clock validity, bounded callbacks and failure cleanup, controlled RF and equal useful work: WF-04/13/15/17–19. Conditional VFS/TLS only if selected path reachable (WF-23 and relevant receipt). |
| Agent 99 W01–W12 and R015 | Physical effect vs request, custody, interrupted recovery, privacy, dependency provenance and final retained-provider evidence: WF-01/02/04/07/09/10/13–21. Isolated Picolibc or managed component archive not final link. |
| Architecture Rev 02.4 | 33 logical modules, 62 proposed port records, optional selected profile, sole private output backend and independent safety; actual compile/SDK/runtime/resource graphs remain distinct: WF-02/04/06–15/19/21. |

## 5. Every change: design → implement → test → measure → review → record

1. Select highest-value ready task; identify exact input commit, role, scope, contract and affected modules plus shared SDK/resource/authority coupling. No concurrent edits of same ownership area without reconciliation.
2. Review permitted neutral requirement and provenance; specify acceptance tests and expected failure behavior before coding. If not admitted, stay within analyst/public-SDK research lane.
3. Implement minimum original compatible change. Use mock providers, no unverified hardware values. For incompatible contract or persistence/wire change, explicitly version, review migration and transitive impact.
4. Run applicable architecture checks, host unit/port/negative tests, static analysis/security/fuzz and integration; actual generated component/include/link graph and full link when applicable. Capture exact CI/run/job/build/flags/artifact hashes and actual outcomes. Failures stay visible.
5. For performance-affecting change, compare matched service/features with pre-change baseline. Use Flash retained sections/providers, capability heap/min/largest block/stack and simultaneous phase peaks, CPU timing/clock/instrumentation/jitter and useful Wi-Fi delivery/loss/reconnect. Conditional fault paths tested if reached. Do not weaken safety, security or workload to claim gain.
6. Verify applicable independent review and scope. For physical work require separate qualified authorization, board/fixture/firmware identity and relevant safety prerequisites. Stop on uncertainty, missing protection, fan/airflow or unsafe state. No unsafe operational steps in this plan. A change invalidates affected receipts even if source-compatible.
7. On failure, identify root cause, patch the smallest affected module, rerun relevant tests and full link where applicable, repeat until defined acceptance checks pass or exact blocker is documented. Avoid repeating unchanged desktop audits when the remaining evidence is physical or independent.
8. Update [PROJECT-STATE.md](PROJECT-STATE.md), backlog checkbox only if appropriate, actual receipts, and next executable action in same logical commit. Record status even if interrupted. No previous-agent approval needed for authorized takeover; independent gates remain.

## 6. Acceptance, evidence and rollback rules

| Gate | Minimum evidence |
|---|---|
| Development admission (WF-02) | Actual independent roles, approved neutral requirements, permitted input inventory/provenance/licensing. No self-review. |
| Mock integration (WF-15) | Selected profile, no physical backend in mock artifact, actual generated dependency graph/include/symbol evidence, host/integration results, exact ELF/MAP/BIN and source/toolchain identity. No target run. |
| Isolated target (WF-16/17) | Qualified bench approval, verified artifact and board identity, relevant reset/ROM, protection and recovery plan; exact separately authorized scope. |
| Thermal qualification (WF-18) | Qualified independently verified board, sensors, fan/airflow, output authority, independent protections and recovery; authorized controlled measurement only. |
| Optimization (WF-19) | FW-03/04, RAM-03/04, CPU-03/04, WIFI-03/04 measured receipts with matched conditions or expressly reviewed applicability; no silent waiver. Revalidate affected gates on candidate changes. |
| Final acceptance (WF-21) | All five THM-OPEN-001–005 closed with reviewed evidence for exact candidate; THM-OPEN-010 admitted, all 14 SAF, all 25 AC and eight optimization obligations individually dispositioned, no required item silently deferred. Optional non-applicable criteria need explicit reviewed scope; safety or required performance cannot be waived by this plan. Independent final safety review, reproducibility, stability, security, source provenance and exact frozen package hashes. |
| Release (WF-22) | Exact accepted hashes, authorized publication, documented release/recovery and GitHub verification. If bytes differ, stop and return through affected stages. No deployment from this plan. |

A milestone approval is not an authorization to energize, flash or release. The earlier owner-reported bootloader incident closure is distinct from THERMION's P0-005. Evidence labels: source/report, host/model, isolated cross/archive, full link, authorized runtime, qualified physical and final review. Never aggregate unlike counts or promote from a lower tier. A receipt records test identity and inputs, result and uncertainty, artifact hash, applicability, reviewer and changed/invalidated obligations. Keep secrets and raw restricted material out of public records.

## 7. Automation

[DEVELOPMENT-WORKFLOW.json](DEVELOPMENT-WORKFLOW.json) is the machine-readable stage graph. `node tools/check_development_workflow.cjs` validates exact backlog coverage, dependency DAG, release barriers, early offline parallelism, physical preflight, conditional lane and acceptance inventories. It is a **plan consistency** test, not a product gate evaluator or proof of real evidence. [Workflow review](DEVELOPMENT-WORKFLOW-REVIEW.md) and receipt preserve actual checks. Changes to the plan require review, updated dependency validation and matching evidence; do not add arbitrary tasks or claim completion from the checker.

## 8. Revision 02 — evidence handoff and early optimization refinement

Read [WORKFLOW-EVIDENCE.md](WORKFLOW-EVIDENCE.md) before accepting any milestone or task receipt. All eleven THM-OPEN issues have an explicit final review disposition: 001–005 and 010 hard gates; 006–009 and 011 must be reviewed against admitted scope, not silently ignored. Every original task must be individually dispositioned before final acceptance. Use the earliest useful offline link/host baseline and permitted isolated target measurements; physical thermal qualification is a prerequisite to final product optimization acceptance, not to all static optimization work. WF-15 mock link, WF-16 full candidate build/preflight, WF-17 isolated runtime and WF-18 controlled thermal qualification are separate evidence tiers. No hardware or release action follows from a workflow status. Run both `node tools/check_development_workflow.cjs` and `node tools/check_workflow_evidence_policy.cjs` after material plan changes.
## 9. Rev03 research placement

[Research register](research/RESEARCH-TO-WORKFLOW.md) and [R027](research/agent02/dragon-structure-r027.md) map source, stage and existing task use. All 360 research Markdown paths at the pinned input are indexed. Title routes require source verification; use only reviewed neutral contracts in implementation. No changed stage edges or task count. Run the research workflow checker in addition to prior workflow checks.

## 10. Rev04 — Task-level research application

[Per-task research application](spec/RESEARCH-APPLICATION.md) and [machine-readable matrix](spec/RESEARCH-APPLICATION.json) cover all 342 existing tasks individually. Each stage uses its exact primary task rows, which link acceptance domains, candidate modules, relevant research packages and evidence requirements. The source package mapping includes all five agents, Agent00 A–L, Agent99 W01–W12, Agent98 RP01–RP12, Agent02 AC01–25, ten provider principles, eight optimization obligations and Dragon DF01–14. Domain-derived matches are review candidates, not proof of source applicability. Before implementation independently review relevant findings and corrections and produce neutral contracts. Do not promote research into product evidence or automatically admit optional providers. No phase dependency or task status change.

Rev04 refinement: four provider-specific task/module/source routes are explicit. The content audit reads each tracked research Markdown report, records real content anchors, source IDs, hash and candidate task/stage use, and links supporting artifacts to report candidates. These automated routes require source review and do not independently establish semantics or product acceptance. See [content policy](spec/RESEARCH-CONTENT-POLICY.json).

Rev04 route refinement: direct use is the previously classified subject with corroborating content anchors, or an explicit source package link. Incidental body signals are context only; absent corroboration remains a candidate requiring review. The verified content receipt retains exact file hashes, line anchors, finding IDs, candidate task/stage use, and artifact-to-report links. No automatic semantic admission.

### Verified research-use index

[Content audit index](spec/RESEARCH-CONTENT-INDEX.md) stores actual report-level candidate task/stage routes and supporting artifact pointers. [Historical routing exceptions](spec/research-index/EXCEPTIONS.json) preserve the original uncertain links; [Rev03 analyst classification](spec/review/TARGETED-SOURCE-REVIEW.md) now covers that entire bounded inventory. Applicable conclusions remain independently reviewable, not global blockers. [CI receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). No source report has been silently promoted to an approved requirement.


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.


## WF-02 — Review preparation (2026-12-25)

[Review packet](spec/review/README.md), [manifest](spec/review/MANIFEST.json), [decision inventory](spec/review/DECISIONS.json), [preparation receipt](WF02-PREPARATION-RECEIPT.json). All six prior WF-01 pinned blobs checked; 249 decision rows cover the existing 89 requirements, 14 SAF, 18 features, 17 open decisions, 16 risks, 33 modules and 62 bindings. This is not a new task denominator. Role-gated reading order corrects earlier broad repository reading directions; an unexposed implementer must receive only separately approved exact neutral inputs and allowed public contracts, not this repo or reviewer material. Product-candidate profile is a design superset, not feature selection or physical permission. CR-04/CR-08 and WF-02 remain open, no actual independent reviewer or approved export. Existing WF-03 bounded receipts reusable, no duplicate compile or measured product claim. Run `node tools/check_review_preparation.cjs`; current manifest controls continuity.


## Safety scenario evidence routing (review supplement Rev03)

[Safety trace](spec/review/SAFETY-TRACE.md) / [machine-readable route](spec/review/SAFETY-TRACE.json) maps the 14 existing SAF tasks (owner WF-07), 31 scenarios and 103 evidence obligations to the existing stages. The first evidence-producing stage is a planning route, not a new prerequisite edge, task, or operational permission. WF-07/08/09/14 provide admitted mock witnesses; WF-15 complete mock integration and build inspection; WF-16 exact admitted build inspection; WF-17 qualified non-actuating prerequisites; WF-18 separately authorized thermal evidence only after verified WF-17 prerequisites. WF-19 invalidates and requalifies affected receipts; WF-21 dispositions every applicable scenario/tier for the exact frozen candidate. Required protection and physical gates cannot be waived or substituted by mock or prior SDK evidence. Actual evidence remains absent; independent review required. No change to 24 stages, 43 edges or 342 tasks.
