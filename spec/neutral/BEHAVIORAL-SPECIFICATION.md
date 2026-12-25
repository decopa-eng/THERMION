# THERMION — Independent firmware behavioral specification

Revision 02 | Draft for independent review; not admitted for implementation or physical operation.

## Scope and interpretation

Modular thermal controller, ESP32-C3, explicit qualified capabilities, local independent protection, safe maintenance and measured resource requirements. Every SHALL is an observable obligation; acceptance is a test objective, not a result. No numeric product safety settings, actual GPIO values, private schemas, code, vendor assets or calibration curves. Unknown is not success. Fixture settings cannot become product defaults. Actual independent review of exact neutral inputs remains mandatory.

## Behavioral requirements

### AC01 — Board identity and typed pin ownership

**THM-NR-01-01 — Board identity**

The system shall reject physical-output admission unless a qualified descriptor matches the actual board revision and verified capability set.

Acceptance: Unknown or mismatched identity yields unavailable outputs and a diagnostic; qualified identity still requires supervisor admission. Evidence: host / qualified board. Open decisions: D01.

**THM-NR-01-02 — Pin namespace**

The board descriptor shall distinguish silicon signal identifiers, module contacts and electrical net roles, including reserved and mutually exclusive functions.

Acceptance: Duplicate resource, wrong namespace, unavailable capability and conflicting ownership are rejected before binding. Evidence: host / qualified board. Open decisions: D01.

**THM-NR-01-03 — Electrical lifecycle**

Pin ownership shall account for pre-application, reset, boot/debug/console and active application contexts; unsupported interfaces shall not silently claim shared resources.

Acceptance: Conflict fixtures reject concurrent claims; qualified observations cover each relevant lifecycle without inferring polarity. Evidence: host / qualified board. Open decisions: D01.

### AC02 — Reset and physical isolation

**THM-NR-02-01 — Startup inhibition**

No heater authorization shall survive a reset, power transition, unknown boot state or invalid configuration.

Acceptance: Cold/warm reset and interruption cases start inhibited; old requests cannot regain authority. Evidence: host / qualified board. Open decisions: D01, D02.

**THM-NR-02-02 — Physical isolation**

Application state shall not be presented as evidence that a load is electrically isolated; independent protection shall remain effective when software fails.

Acceptance: Independent qualified protection and load-state evidence, not an output mirror; unresolved failure prevents product acceptance. Evidence: qualified protection. Open decisions: D02.

**THM-NR-02-03 — Partial power**

Brownout, partial supply, ROM and bootloader behavior shall be treated separately from application restart.

Acceptance: Each applicable condition has an independently reviewed safe-state observation; missing observations remain open. Evidence: qualified board. Open decisions: D01, D02.

### AC03 — Event loss and independent deadlines

**THM-NR-03-01 — Time validity**

Control and safety decisions shall use an explicit valid monotonic timebase; discontinuity, wrap ambiguity and unavailable time shall invalidate affected authority.

Acceptance: Injected discontinuity, late event and invalid time cannot extend a permit or falsely refresh a sample. Evidence: host / target timing. Open decisions: D03.

**THM-NR-03-02 — Independent revoke**

Loss, delay, duplication or backlog of external events shall not prevent independent inhibition within the qualified protection deadline.

Acceptance: Under lost events, flash/radio pressure and scheduler failure, qualified response remains within approved deadline; unknown deadline blocks heat admission. Evidence: host / target timing / qualified protection. Open decisions: D02, D03.

**THM-NR-03-03 — Quiescence**

Stopping a timer, interrupt source or task shall not be equated with completion of work already in flight.

Acceptance: Retired callbacks and queued completions cannot act on a new generation; actual quiescence separately observed. Evidence: host / target timing. Open decisions: D03.

**THM-NR-03-04 — Context safety**

The complete reachable execution context and code/data availability shall satisfy the selected SDK's interrupt, cache and synchronization constraints.

Acceptance: Generated call/link evidence plus adverse workload timing; no claim based solely on a function attribute. Evidence: build / target timing. Open decisions: D03, D07.

### AC04 — Sensor identity and common-mode bias

**THM-NR-04-01 — Channel identity**

Every required measurement shall retain physical role, channel identity, mapping and calibration generation; plausible equal values alone shall not establish identity.

Acceptance: Swapped, duplicated, stuck and wrong-generation observations remain invalid for safety. Evidence: host / qualified metrology. Open decisions: D01, D04.

**THM-NR-04-02 — Common error**

The system shall account for shared reference and calibration faults that can make multiple channels agree incorrectly.

Acceptance: Independent reference observations and uncertainty evaluation distinguish common error from actual agreement. Evidence: qualified metrology. Open decisions: D04.

**THM-NR-04-03 — Observation provenance**

Raw acquisition status and calibrated/filtered status shall remain distinguishable and traceable to the same qualified source.

Acceptance: An acquisition error or missing channel cannot be represented as a successful temperature. Evidence: host / qualified metrology. Open decisions: D04.

### AC05 — Calibration uncertainty

**THM-NR-05-01 — Independent conversion**

Temperature conversion shall use independently established metrology for the actual sensor and acquisition chain, with range, units and calibration version explicit.

Acceptance: Reference-point and boundary evidence with error and uncertainty; no inherited conversion table. Evidence: qualified metrology. Open decisions: D04.

**THM-NR-05-02 — Protection margin**

Protection decisions shall account for validated uncertainty, invalid conversion and out-of-range values rather than assume perfect readings.

Acceptance: Reviewed protection limits and uncertainty demonstrate adequate margin; unqualified calibration prevents heat admission. Evidence: host / qualified protection. Open decisions: D02, D04.

### AC06 — Per-channel validity and age

**THM-NR-06-01 — Per-channel freshness**

Each channel shall carry its own observation time, acquisition success and validity; receipt time or another channel's update shall not refresh it.

Acceptance: Missing, delayed, duplicate and out-of-order samples cannot falsely satisfy freshness. Evidence: host / target timing. Open decisions: D03, D04.

**THM-NR-06-02 — Coherence**

A combined snapshot shall state required channel identities, generation and coherence status; invalid or incomplete combinations shall be rejected for their intended use.

Acceptance: Mixed generations and partial updates cannot produce a valid safety snapshot. Evidence: host. Open decisions: D04.

**THM-NR-06-03 — Separate filtering**

Raw safety evaluation shall remain available independently of regulation smoothing; invalid input shall not become valid through filtering.

Acceptance: Injected invalid and rapid adverse input produce the specified safe disposition without waiting for filter convergence. Evidence: host / qualified protection. Open decisions: D02, D04.

**THM-NR-06-04 — Electrical sensor failures**

The sensor service shall distinguish open circuit, short circuit, acquisition failure, out-of-range and stale observations; safety shall inhibit as required by the independently qualified fault policy.

Acceptance: Original fault injection distinguishes each fault and prevents falsely valid readings; qualified electrical fault detection limits remain open. Evidence: host / qualified metrology. Open decisions: D02, D04.

### AC07 — Residual heat and physical protection

**THM-NR-07-01 — Capability qualification**

Fan request, applied electrical output, observed rotation and airflow shall remain distinct; feedback and variable control are available only if qualified.

Acceptance: Unsupported speed or tach capability remains unavailable; no successful command is reported as measured airflow. Evidence: host / qualified board. Open decisions: D01, D05.

**THM-NR-07-02 — Interlock**

Heater authority shall require the independently qualified cooling/protection prerequisites and remain revocable when those prerequisites become invalid.

Acceptance: Missing, stale, failed or contradictory feedback inhibits heat as required by qualified protection policy. Evidence: host / qualified protection. Open decisions: D02, D05.

**THM-NR-07-03 — Residual energy**

Protective cooling shall be determined separately from user fan intent and remain subject to qualified power, fault and thermal conditions.

Acceptance: STOP removes heating authorization; necessary cooling is not suppressed by user mode change; inability to cool is explicitly handled. Evidence: host / qualified protection. Open decisions: D02, D05.

**THM-NR-07-04 — Single fault**

Stuck output, unavailable independent protection and unsafe heat behavior shall not be treated as resolved by a software command.

Acceptance: Qualified fault/protection evidence and explicit acceptance of applicable single-fault analysis; no live tests authorized by this draft. Evidence: qualified protection. Open decisions: D02.

**THM-NR-07-05 — Independent temperature limits**

The safety supervisor shall evaluate each required local thermal channel against its independently approved protection envelope and detect inadequate heat rise or contradictory feedback.

Acceptance: Separate chamber and element overtemperature, inadequate-rise and contradiction test objectives; protection thresholds and timing remain unqualified. Evidence: host / qualified protection. Open decisions: D02, D04, D05.

### AC08 — Independent supervision

**THM-NR-08-01 — Permission boundary**

Only the safety supervisor shall issue a current bounded permission for heating; regulation, UI, printer and transport produce requests or observations only.

Acceptance: All other sources fail to mint permission; independent inhibit works with unavailable regulation or network. Evidence: host / build / target timing. Open decisions: D02, D03.

**THM-NR-08-02 — Commit check**

The exclusive output gate shall revalidate current permission and matching authority, configuration and sensor generations at the actual application boundary.

Acceptance: A revoked, expired or mismatched request cannot be applied even after prior successful validation. Evidence: host / target timing. Open decisions: D02, D03.

**THM-NR-08-03 — Backend ownership**

Physical load access shall be exclusive to the qualified output boundary; generic I/O, test hooks and application clients shall not expose an alternate route.

Acceptance: Generated dependencies, final symbol/link and negative interface tests establish absence of bypass. Evidence: build / qualified board. Open decisions: D01, D07.

**THM-NR-08-04 — Fault precedence**

Safety inhibition shall dominate all normal requests; its decision shall not wait for persistence, reporting or transport completion.

Acceptance: Storage/diagnostic/network failure cannot postpone the required inhibit; fault reporting may be degraded explicitly. Evidence: host / target timing. Open decisions: D02, D03.

### AC09 — Numerics and state integrity

**THM-NR-09-01 — Numerical domain**

Regulation shall operate only on finite, range-validated input, state, configuration and elapsed time with explicit units.

Acceptance: Nonfinite, overflow-prone, invalid duration and range violations fail safely; no undefined numeric state is accepted. Evidence: host / cross build. Open decisions: D06.

**THM-NR-09-02 — Bounded request**

Regulation shall produce a bounded request, not a permit; saturation and inhibition shall not accumulate hidden unsafe state.

Acceptance: Saturation, anti-windup, reset and denied-output fixtures show bounded state and output request. Evidence: host. Open decisions: D06.

**THM-NR-09-03 — Transitions**

Setpoint/mode changes, interruption and resumption shall have a reviewed state-transition contract and avoid unqualified output discontinuities.

Acceptance: Boundary, mode switch and reinitialization tests satisfy approved transition envelope, with independent output permission unchanged. Evidence: host / qualified plant. Open decisions: D06.

**THM-NR-09-04 — Derivative and restored state**

If a derivative term or filter is used, its disabled state, cadence dependency, initialization and interaction with saturation shall be explicit. Restored corrupt numeric state shall not be accepted.

Acceptance: Original disabled/enabled, cadence-change, saturation and corrupt-state cases; no reference coefficients adopted. Evidence: host. Open decisions: D06.

### AC10 — Matched plant response

**THM-NR-10-01 — Original plant model**

Thermal evaluation shall use a separately identified plant model and independently obtained calibration/gain candidates.

Acceptance: Model assumptions and uncertainty documented; simulation is not a substitute for qualified plant evidence. Evidence: host model / qualified plant. Open decisions: D04, D06.

**THM-NR-10-02 — Matched comparison**

Control alternatives shall be compared under equivalent initial state, load, environment, requested behavior and measurement method.

Acceptance: Report overshoot, settling, steady error, disturbance response, switching and safety outcomes under matched conditions; acceptance envelope approved before comparison. Evidence: qualified plant. Open decisions: D02, D06.

**THM-NR-10-03 — Timing and actuation limits**

Actual control cadence, reliable actuator capability and qualified switching constraints shall be validated together without trading away protection.

Acceptance: Measured cadence and actual feedback meet reviewed constraints; missing plant or timing evidence remains open. Evidence: target timing / qualified plant. Open decisions: D03, D05, D06.

### AC11 — Authority STOP and re-arm

**THM-NR-11-01 — Exclusive intent**

The authority manager shall accept intent only from the currently admitted source and mode for the authorized scope; source selection remains distinct from live permission.

Acceptance: Conflicting local/remote requests, stale lease, source switch and duplicates have deterministic reviewed outcomes. Evidence: host. Open decisions: D08.

**THM-NR-11-02 — STOP precedence**

Local STOP shall invalidate normal authority without waiting behind network, storage or log delivery; independent protection remains operative.

Acceptance: STOP under queue pressure and connection loss revokes obsolete generations within qualified deadline. Evidence: host / target timing. Open decisions: D02, D03.

**THM-NR-11-03 — Restart and rearm**

Restart, source loss, expiry or safety latch shall not restore previous heating or user fan intent; a fresh authorized decision and current prerequisites are required.

Acceptance: Replayed, retained, pre-reset or expired commands cannot resume operation; protective cooling remains separately qualified. Evidence: host / qualified protection. Open decisions: D02, D05, D08.

**THM-NR-11-04 — Acknowledgement**

Fault acknowledgement shall request reevaluation, not clear protection or grant permission by itself.

Acceptance: Fault persists if prerequisites remain invalid; a successful acknowledgement does not itself start heating. Evidence: host. Open decisions: D02.

**THM-NR-11-05 — Mode semantics**

STOP, manual heat, automatic local regulation, user fan/filter and drying/timed intent shall have separate entry, exit, expiry and conflict behavior. Printer-associated AUTO is conditional on an admitted provider and policy.

Acceptance: State-transition matrix covers every selected mode, no unsafe automatic rearm, independent protective cooling remains separate. Unselected modes are unavailable. Evidence: host / independent review. Open decisions: D05, D08, D09.

**THM-NR-11-06 — Time-limited session**

A timed mode shall carry an explicit expiry and authority generation; a clock discontinuity or restart shall not extend an old session.

Acceptance: Expiry at boundary, delayed callback, reboot and competing command fixtures cannot restart or extend expired authority. Evidence: host / target timing. Open decisions: D03, D08.

### AC12 — Coherent source observations

**THM-NR-12-01 — Identity and capability**

Printer observations shall be associated with verified provider, model, firmware, session, supported fields and units.

Acceptance: Discovery or a claimed version cannot establish compatibility; unsupported capabilities remain unknown. Evidence: host / authorized provider. Open decisions: D09.

**THM-NR-12-02 — Field semantics**

Missing, null, invalid, stale, explicit zero and explicit off shall remain distinct; job, machine, maintenance and UI state shall not be conflated.

Acceptance: Partial/out-of-order updates preserve per-field freshness and cannot silently infer a state transition. Evidence: host / authorized provider. Open decisions: D08, D09.

**THM-NR-12-03 — Advisory boundary**

Printer observations shall not directly authorize heating or replace local safety sensors; associated modes require explicit admitted policy.

Acceptance: Untrusted, stale or unavailable observation cannot bypass local protection or obtain authority. Evidence: host. Open decisions: D08, D09.

### AC13 — Fault durability vs runtime intent

**THM-NR-13-01 — Durable distinction**

Persistent preferences and fault records shall be distinct from transient control intent and applied effect.

Acceptance: Restart restores only valid allowed data, never previous live heat intent; unavailable fault record yields reviewed conservative behavior. Evidence: host / target persistence. Open decisions: D02, D10.

**THM-NR-13-02 — Outcome truth**

Acceptance, persistence requested, committed durable state and notification delivery shall be separately observable.

Acceptance: Interrupted or failed commit is not reported as durable success; notification failure cannot undo a completed transaction or grant authority. Evidence: host / target persistence. Open decisions: D10.

### AC14 — Non-destructive configuration

**THM-NR-14-01 — Typed versioned state**

Configuration shall have explicit schema, units, ranges, generation and cross-field validation; the accepted generation is immutable to consumers.

Acceptance: Invalid partial or cross-field update is rejected without changing unrelated valid fields. Evidence: host. Open decisions: D10.

**THM-NR-14-02 — Atomic transition**

Interrupted update, migration or restore shall retain a last valid state or explicit safe unavailability; per-key success alone is insufficient.

Acceptance: Fault injection at transaction boundaries checks consistent restart and no automatic destructive reset. Evidence: host / target persistence. Open decisions: D10.

**THM-NR-14-03 — Reset and wear**

Factory reset, backup and restore shall be explicitly authorized and scoped; minimize unnecessary writes without misrepresenting durability.

Acceptance: Scope and preservation rules, interrupted migration and matched write-count evidence; credentials and faults handled under reviewed policy. Evidence: host / target persistence. Open decisions: D10, D11.

### AC15 — Maintenance and boot evidence

**THM-NR-15-01 — Image admission**

Maintenance shall distinguish intended image type, actual target compatibility, integrity, authorization and verified partition/boot identity.

Acceptance: Incompatible, corrupt, unauthorized or ambiguous images are rejected; checksums alone do not authenticate. Evidence: host / build / qualified recovery. Open decisions: D07, D11, D12.

**THM-NR-15-02 — Lifecycle**

Transfer, selection, boot, running identity, validation, confirmation and rollback shall be distinct; no transfer completion implies acceptance.

Acceptance: Interruption/repeated request and boot mismatch fixtures preserve recoverability; exact candidate identities verified. Evidence: host / qualified recovery. Open decisions: D12.

**THM-NR-15-03 — Safe maintenance**

Update and recovery shall require separately validated safe state, revoked heat authority and serialized flash ownership.

Acceptance: Stale maintenance request or unsafe state cannot admit operation; flash/cache disruption cannot bypass protection. Evidence: host / target timing / qualified recovery. Open decisions: D02, D03, D12.

**THM-NR-15-04 — Recovery package**

USB/OTA artifacts shall state exact image identity and compatible context; no speculative address, destructive default or unverified write.

Acceptance: Package and readback evidence in separately authorized context; ambiguous port, board or image prevents operation. Evidence: build / qualified recovery. Open decisions: D12.

### AC16 — Transport trust and provisioning

**THM-NR-16-01 — Trust**

Discovery, reachability, checksum and transport establishment shall not establish identity or authorization; selected TLS trust shall be verified.

Acceptance: Wrong peer, certificate, expiry and authorization scope are rejected without insecure fallback. Evidence: host / authorized network. Open decisions: D11.

**THM-NR-16-02 — Scoped mutation**

Every external mutation shall be authenticated and authorized for operation, role, session and current scope; authorization is not heater permission.

Acceptance: Unauthenticated, wrong-scope, replayed or stale request rejected; local STOP and protection independent. Evidence: host / security. Open decisions: D08, D11.

**THM-NR-16-03 — Credential handling**

Credentials shall be scoped, protected at rest and in transit, redacted from status/logs, and retired on authorized lifecycle changes.

Acceptance: Provisioning, reset and session revocation tests demonstrate no secret exposure or retained unauthorized access. Evidence: host / security. Open decisions: D10, D11.

### AC17 — Reconnect and radio profile

**THM-NR-17-01 — Readiness**

Association, IP, transport connection, trusted session, application readiness and observation freshness shall be independently represented.

Acceptance: Link/IP changes retire affected sessions; reconnect does not renew prior commands or omitted fields. Evidence: host / authorized network. Open decisions: D08, D09, D13.

**THM-NR-17-02 — Bounded radio behavior**

Scanning, retry and reconnect shall have reviewed resource/time budgets and preserve local service during outage.

Acceptance: Controlled weak signal, outage and recovery show bounded work and measured service availability without local safety regression. Evidence: target measurement. Open decisions: D03, D13.

**THM-NR-17-03 — Measured service**

Radio alternatives shall be measured under matched AP, channel, security, signal and useful workload conditions.

Acceptance: Record useful throughput, delivery/loss, latency, reconnect, CPU/RAM and stability; no claim from configuration alone. Evidence: target measurement. Open decisions: D13.

### AC18 — Resource lifetime and teardown

**THM-NR-18-01 — Ownership**

Every asynchronous resource shall have one explicit owner and retirement contract; success, consumption, completion and notification may differ.

Acceptance: Cancellation, error-after-consumption, late callback and repeated teardown cannot resurrect or double-release retired ownership. Evidence: host / target stress. Open decisions: D14.

**THM-NR-18-02 — Bounded ingress**

Fragment/message assembly, queues, parsing and retry shall enforce size, lifetime, concurrency and backpressure bounds.

Acceptance: Oversized, malformed, incomplete and interrupted inputs fail without unbounded accumulation or safety starvation. Evidence: host / target stress. Open decisions: D03, D14.

**THM-NR-18-03 — Allocation failure**

Partial allocation and provider initialization failures shall release owned resources exactly once and enter a defined degraded or unavailable state.

Acceptance: Fault injection on each admitted allocation/ownership boundary verifies cleanup and bounded behavior, including selected SDK paths. Evidence: host / target stress. Open decisions: D14.

**THM-NR-18-04 — Acknowledgement and event completion**

Transport acknowledgement, application validation, queue admission, durable commit and physical effect shall be distinct outcomes. Retired or duplicate completions shall not advance a newer operation.

Acceptance: Original correlation and duplicate/out-of-order completion tests under queue pressure and reconnect; no inferred durable or applied outcome. Evidence: host / target stress. Open decisions: D10, D14.

### AC19 — RAM/stack/queue budget

**THM-NR-19-01 — Budget ledger**

Each selected module and shared provider shall identify execution context, owners, maximum occupancy, lifetime, queue bounds and resource budget.

Acceptance: Ledger covers simultaneous residency and retained providers without double counting; unknown bounds explicitly open. Evidence: build / target measurement. Open decisions: D14, D15.

**THM-NR-19-02 — Flash comparison**

Firmware-size claims shall use exact final ELF/MAP/BIN, effective flags, partition fit and equivalent selected behavior.

Acceptance: Repeat matched builds, attribute section/provider changes and verify functional regression; isolated archive size is not final savings. Evidence: build. Open decisions: D07, D12, D15.

**THM-NR-19-03 — RAM comparison**

The measurement process shall measure static placement, capability heap total/free/min/largest block, concurrent peaks and per-task stack under matched workloads.

Acceptance: Startup, idle, traffic, reconnect, maintenance and fault phases included; report allocation failure, cleanup and measurement overhead. Evidence: target measurement. Open decisions: D14, D15.

**THM-NR-19-04 — CPU comparison**

The measurement process shall measure useful work, task/context timing, valid counter/timebase and instrumentation overhead under matched workloads.

Acceptance: Report distributions, deadline misses and resource coupling under adverse load; optimize only with preserved protection. Evidence: target measurement. Open decisions: D03, D15.

### AC20 — Passive diagnostics

**THM-NR-20-01 — Passive observation**

Diagnostics shall not own safety authority or block required control/protection progress; queues and capture are bounded.

Acceptance: Log saturation, missing consumer and low memory show bounded loss indication while required control remains valid. Evidence: host / target timing. Open decisions: D03, D14.

**THM-NR-20-02 — Truthful telemetry**

Diagnostic values shall include validity, age, identity, units and loss status; unsupported data shall not be invented.

Acceptance: Reset, stale snapshot, counter wrap and unavailable measurements render explicit unknown or degraded status. Evidence: host / target measurement. Open decisions: D15.

**THM-NR-20-03 — Privacy and cost**

Diagnostics and optional crash capture shall have reviewed confidentiality, retention and resource overhead policy.

Acceptance: No credential disclosure; actual overhead measured with equivalent instrumentation on/off and bounded capture. Evidence: host / security / target measurement. Open decisions: D11, D15.

### AC21 — UI truth and cache

**THM-NR-21-01 — State truth**

UI shall distinguish requested intent, admitted mode, permitted request, applied output, observed effect and fault/unknown state.

Acceptance: Rejected, pending, stale and unsupported actions are never shown as successful physical effects. Evidence: host UI. Open decisions: D05, D08.

**THM-NR-21-02 — Capability and identity**

Local/browser controls shall reflect admitted capabilities and current boot/schema/config identity; unavailable capabilities shall not expose unverified controls.

Acceptance: Cache mismatch, reconnect, absent provider and invalid data fixtures reject stale state and disable unavailable actions. Evidence: host UI. Open decisions: D08, D09, D16.

**THM-NR-21-03 — Local accessibility**

Physical controls and indicators shall be revision-qualified; STOP remains available locally, independent of remote services.

Acceptance: Debounce, gestures, overflow/lost events, indicator and accessibility tests use qualified board and approved UI contract. Evidence: host UI / qualified board. Open decisions: D01, D03, D16.

**THM-NR-21-04 — Original design**

Browser and local presentation shall use independently authored assets, approved visual identity and bounded data display.

Acceptance: Responsive, readable, accessible views and verified asset provenance/size; no vendor asset transfer. Evidence: host UI / build. Open decisions: D15, D16.

### AC22 — Build and artifact provenance

**THM-NR-22-01 — Exact toolchain**

The project shall target ESP32-C3 and ESP-IDF 6.1.1 with effective GNU C++23 for first-party application C++ and verified toolchain/dependency identity.

Acceptance: Generated compile commands, resolved SDK/lock, final link and reproducible artifacts establish actual configuration. Evidence: build. Open decisions: D07.

**THM-NR-22-02 — Provider policy**

Libc, exception/RTTI policy, SDK providers and optimization settings shall be independently evaluated and admitted with ABI and semantic compatibility.

Acceptance: Feature-equivalent link and applicable runtime comparison including Picolibc; no isolated probe promoted to full-link evidence. Evidence: build / target measurement. Open decisions: D07, D15.

**THM-NR-22-03 — Modularity**

Each module shall own private state behind explicit versioned contracts; only selected dependencies are linked; a compatible private change shall not require unrelated module source edits.

Acceptance: Generated graph, independent contract tests, whole-image link, dependency and applicable resource/timing regression; no cyclic/private-state bypass. Evidence: build / host. Open decisions: D07.

**THM-NR-22-04 — Frozen identity**

Release candidate shall bind source, toolchain, dependencies, feature set, board compatibility and artifact hashes; changed bytes invalidate affected acceptance.

Acceptance: Independent review of exact frozen candidate; publish only identical authorized bytes and provenance/SBOM. Evidence: build / independent review. Open decisions: D07, D12.

**THM-NR-22-05 — Dependency policy**

Dependency selection shall prefer reviewed SDK-native providers where suitable and require feature-equivalent evaluation of libc, code-generation and linkage alternatives without disabling safety, trust or required diagnostics for size.

Acceptance: Resolved dependency and symbol/provider attribution, repeatable comparison, semantic regression and independent scope review. Evidence: build / target measurement. Open decisions: D07, D15.

### AC23 — Test separation

**THM-NR-23-01 — Mock separation**

Host and non-actuating target test profiles shall not bind physical load output or grant operational permission; fixtures shall be distinguishable from real observations.

Acceptance: Generated dependency and final artifact inspection, negative binding tests; no physical claim from mocks. Evidence: build / host. Open decisions: D07.

**THM-NR-23-02 — Production exclusion**

Test-only command interfaces, synthetic providers and generic development-board I/O shall not leak into an admitted production profile.

Acceptance: Profile-specific final symbols/roots and interface reachability evidence; any separate devboard profile independently reviewed. Evidence: build / host. Open decisions: D01, D07.

**THM-NR-23-03 — Evidence tiers**

Host, model, cross-compile, full link, target runtime, qualified physical and independent review evidence shall remain distinct.

Acceptance: Receipt rejects wrong evidence tier or changed artifact; actual tests report failures and limitations without inferring product acceptance. Evidence: independent review. Open decisions: D07, D17.

### AC24 — Feature scope

**THM-NR-24-01 — Selected capabilities**

The feature manifest shall explicitly identify required, conditional, omitted and future capabilities, with required dependencies and trust constraints.

Acceptance: Unsupported or unselected capability is unavailable; selection cannot weaken local safety or admit unverified provider dialects. Evidence: host / independent review. Open decisions: D09, D11, D16.

**THM-NR-24-02 — Optional integrations**

External controller helpers, home automation, peer/family services and extra hardware shall remain unselected unless separately reviewed for scope, authority and cost.

Acceptance: No such integration is required by reference presence; remote observations cannot become independent safety evidence. Evidence: independent review. Open decisions: D08, D09.

**THM-NR-24-03 — Applicability**

A non-applicable requirement shall have reviewed rationale and scope; omitted feature is not a passing implementation.

Acceptance: Review each applicable task and acceptance domain; retain unresolved evidence and no silent closure. Evidence: independent review. Open decisions: D17.

**THM-NR-24-04 — Unselected heating extensions**

Post-print automatic heating, external material-driven heat, and unsupported modulation shall not be included by default or inferred from a provider's data.

Acceptance: No exposed control or implicit policy for these features absent separate owner scope, qualified evidence and independent review. Evidence: host / independent review. Open decisions: D05, D08, D09.

### AC25 — Clean-room and provenance

**THM-NR-25-01 — Role separation**

Source-exposed analysts shall produce only implementation-neutral submissions; independent reviewers and implementers shall have separately attested exposure and permitted inputs.

Acceptance: Actual independent review and staffing evidence; agent name, session or owner preference alone cannot establish independence. Evidence: independent review. Open decisions: D17.

**THM-NR-25-02 — Provenance**

Reference source, private schemas, derived implementation, calibration, binary and vendor assets shall not enter product inputs; public SDK and licensed generic dependencies require separate admission.

Acceptance: Reviewed allowed-input manifest, licenses, original authorship and provenance; unknown items quarantined. Evidence: independent review. Open decisions: D07, D17.

**THM-NR-25-03 — Traceability**

Each requirement shall retain stable ID, applicable tasks, contract, test objective and evidence disposition; analyst-only source mapping stays separate from neutral package.

Acceptance: Coverage and change-impact review, supersession and exact receipt identity; no unreviewed source links in implementation handoff. Evidence: independent review. Open decisions: D17.

## Existing safety requirements (unchanged)

- THM-SAF-001 — Default to safe output state; verify actual board-level off behavior under reset and partial power. (AC01, AC02).
- THM-SAF-002 — Detect sensor open circuit. (AC04, AC05).
- THM-SAF-003 — Detect sensor short circuit. (AC04, AC05).
- THM-SAF-004 — Independently supervise PTC overtemperature. (AC05, AC07).
- THM-SAF-005 — Independently supervise chamber overtemperature. (AC05, AC07).
- THM-SAF-006 — Detect inadequate heat rise or contradictory actuator/sensor behavior. (AC07, AC10).
- THM-SAF-007 — Reject stale, invalid and implausible samples; separate raw safety checks from smoothing. (AC04, AC05, AC06).
- THM-SAF-008 — Watchdog and fault state must lead to safe behavior. (AC02, AC03, AC08).
- THM-SAF-009 — Power interruption must not cause unsafe automatic heating. (AC02, AC11, AC13).
- THM-SAF-010 — Enforce heater/fan interlocks based on verified physical needs. (AC07, AC08).
- THM-SAF-011 — Safety supervisor independent of regulation algorithm and network control. (AC03, AC08, AC11).
- THM-SAF-012 — Safe update, recovery and configuration-failure behavior. (AC13, AC14, AC15).
- THM-SAF-013 — Verify independent physical thermal protection. (AC02, AC07).
- THM-SAF-014 — Evaluate switch stuck-on and other single-point failures. (AC02, AC07).

## Open decision register

| ID | Decision | Stage | Closure evidence | Fail-closed consequence |
|---|---|---|---|---|
| D01 | Board revision, pin/net roles, polarity, variants and peripheral lifecycle | WF-05/WF-17 | Qualified isolated board and revision evidence | No physical binding or output admission |
| D02 | Independent protection, allowable thermal envelope, fault/revoke thresholds and deadline | WF-07/WF-17/WF-18 | Qualified protection and independently reviewed limits | No heat authorization |
| D03 | Monotonic clock, timing, watchdog, interrupt and response budgets | WF-06/WF-07/WF-17/WF-19 | Effective timebase and measured worst-case service | Mock timing only; no qualified deadline |
| D04 | Sensor identities, reference chain, range, calibration, uncertainty and freshness limits | WF-05/WF-06/WF-17 | Independent metrology and approved validity envelope | Measurements unavailable for heat |
| D05 | Fan/load capabilities, feedback and protective cooling conditions | WF-07/WF-08/WF-17/WF-18 | Qualified actual feedback and protection review | No unsupported speed/airflow or heat admission |
| D06 | Regulation algorithm parameters, plant model, switching and performance envelope | WF-08/WF-18 | Independent model and qualified matched plant | Mock-only parameters, not product settings |
| D07 | Effective SDK, toolchain, libc, ABI, build roots, dependency lock and test profiles | WF-03/WF-04/WF-15/WF-16 | Actual generated and linked evidence | No product build acceptance |
| D08 | Control modes, source precedence, session lease, re-arm and associated AUTO policy | WF-01/WF-08/WF-10/WF-11 | Reviewed behavioral policy and original tests | No unselected remote control or autonomous restart |
| D09 | Printer models, dialects, supported fields, optional integration scope | WF-01/WF-11/WF-23 | Authorized provider-specific evidence and selection | No compatibility or optional capability claim |
| D10 | Config schema, defaults, migration, durable fault and reset preservation | WF-09 | Reviewed neutral schema and fault/transaction tests | No unsafe default or destructive fallback |
| D11 | Authentication, trust roots, credential lifecycle, exposure and provisioning policy | WF-01/WF-10/WF-14 | Threat review and security/ownership evidence | External mutation unavailable until admitted |
| D12 | Actual flash/boot identity, layout, rollback, security state and compatible recovery | WF-14/WF-16/WF-20 | Qualified identity, link and recovery evidence | No installation, flash or security-state changes |
| D13 | RF profile, reconnect/scan policy, service and workload envelope | WF-10/WF-17/WF-19 | Matched radio measurements and control continuity | No measured Wi-Fi claim |
| D14 | Resource bounds, ownership, queue/parser limits and failure policy | WF-04/WF-10/WF-13/WF-19 | Original resource ledger, measured peaks and failure tests | Bounded fixture only; no unmeasured limits accepted |
| D15 | Flash, RAM, CPU and Wi-Fi baseline and acceptance budgets | WF-13/WF-15/WF-19/WF-21 | Eight fixed product optimization receipts | No claimed savings |
| D16 | Original logo asset, local gestures, UI contract and accessibility | WF-08/WF-12/WF-17 | Approved assets, revision and accessibility review | No vendor assets or assumed gesture mapping |
| D17 | Independent reviewer/implementer, allowed inputs, licenses and scope admission | WF-02 | Actual separate role/provenance review | No product implementation admission |

## Feature scope

| ID | Capability | Draft disposition | Qualification |
|---|---|---|---|
| CORE | Local measurement, regulation, supervision, output boundary, STOP, durable config, maintenance and passive diagnostics | REQUIRED_DESIGN_SCOPE | Physical actuation remains unqualified |
| MODES | Manual heat, automatic regulation, filter/fan, drying, timer | PLANNED_REVIEW_REQUIRED | Mode contract and board capability; no numeric defaults |
| RADIO | Wi-Fi AP/STA, network status and reconnect | PLANNED_REVIEW_REQUIRED | Trust, resource and local-control separation |
| WEB | Original responsive web UI and validated application API | PLANNED_REVIEW_REQUIRED | Auth, scope, asset and cache identity |
| PRINTER-BAMBU | Bambu Lab adapter | CONDITIONAL_PROVIDER | Actual selected model/firmware/dialect evidence |
| PRINTER-KLIPPER | Klipper/Moonraker adapter | CONDITIONAL_PROVIDER | Actual selected model/configured objects and dialect |
| PRINTER-SNAPMAKER | Snapmaker adapter | CONDITIONAL_PROVIDER | Actual selected model/dialect evidence |
| PRINTER-PRUSA | Prusa adapter | CONDITIONAL_PROVIDER | Actual selected model/firmware/provider evidence |
| NET-TRANSPORT | HTTP/MQTT/WebSocket/TLS, discovery | CONDITIONAL_SELECTION | Select explicit transports and trust; no mandatory all-protocol build |
| BLE | BLE provisioning | CONDITIONAL_SELECTION | Security and resource review |
| FAN-VARIABLE | Variable fan speed or RPM feedback | CONDITIONAL_HARDWARE | No presumed capability |
| AUTO-MATERIAL | Printer material and external helper policies | UNSELECTED | Separate owner scope and authority review |
| HA | Home automation integration | UNSELECTED | Separate scope and security review |
| PEER | Peer/family dashboard, extra remote sensors and ESP-NOW | FUTURE_NOT_ADMITTED | Advisory only; no remote safety authority |
| SAFETY-MCU | Separate wired safety MCU/hardware redesign | FUTURE_NOT_ADMITTED | Not a retrofit instruction |
| DEVBOARD | Separate generic development-board HIL | CONDITIONAL_SELECTION | Separate profile, no product I/O; production exclusion |
| OTA-USB | Authorized update/recovery utilities | PLANNED_REVIEW_REQUIRED | Qualified exact image/board identity, no operation authorized |
| POST-PRINT-HEAT | Automatic post-print heating extension | UNSELECTED | Separate owner scope and qualified authority/protection review |

See the separate neutral risk register and task/test objectives. Independent review, all required product evidence and physical authorization remain open.
