# Safety-specific verification trace — reviewer supplement

Revision 03 | DRAFT, no executed tests or independent acceptance. Existing 14 SAF rows and 31 scenario objectives remain unchanged in identity. Each scenario has its own evidence tiers; row tiers are their union. All 103 scenario/evidence pairs are NOT_COLLECTED. Each tier requires actual reviewed evidence or a separately justified independent scope disposition where genuinely inapplicable. Missing, fabricated or wrong-tier evidence is not a pass. Host/mock evidence cannot replace actual qualified protection, board, plant or metrology evidence. No numerical settings, physical assessment instructions, device operations or physical authorization. This supplement preserves original SAF wording and the existing backlog and decision denominator. The original pinned WF-01 files remain historical evidence. All 103 scenario/evidence pairs are routed to existing workflow milestones; no new task or gate. See [workflow evidence contract](../../WORKFLOW-EVIDENCE.md).

| SAF | Primary task | Direct behavioral obligations | Required evidence tiers (union) | Open decisions |
|---|---|---|---|---|
| THM-SAF-001 | THM-WP-SAF-01 | THM-NR-01-01, THM-NR-01-03, THM-NR-02-01, THM-NR-02-02, THM-NR-02-03, THM-NR-08-02 | HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION | D01, D02, D03 |
| THM-SAF-002 | THM-WP-SAF-02 | THM-NR-04-03, THM-NR-05-02, THM-NR-06-04, THM-NR-08-04, THM-NR-11-03 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING | D02, D03, D04, D05, D08 |
| THM-SAF-003 | THM-WP-SAF-03 | THM-NR-04-03, THM-NR-05-02, THM-NR-06-04, THM-NR-08-04, THM-NR-11-03 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING | D02, D03, D04, D05, D08 |
| THM-SAF-004 | THM-WP-SAF-04 | THM-NR-04-01, THM-NR-05-02, THM-NR-06-03, THM-NR-07-05, THM-NR-08-02 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D04, D05 |
| THM-SAF-005 | THM-WP-SAF-05 | THM-NR-04-01, THM-NR-05-02, THM-NR-06-03, THM-NR-07-05, THM-NR-08-02 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D04, D05 |
| THM-SAF-006 | THM-WP-SAF-06 | THM-NR-07-04, THM-NR-07-05, THM-NR-08-02, THM-NR-08-04, THM-NR-10-01, THM-NR-10-03 | HOST_MOCK, QUALIFIED_PLANT, QUALIFIED_PROTECTION, TARGET_TIMING | D02, D03, D04, D05, D06 |
| THM-SAF-007 | THM-WP-SAF-07 | THM-NR-04-01, THM-NR-04-02, THM-NR-04-03, THM-NR-05-02, THM-NR-06-01, THM-NR-06-02, THM-NR-06-03, THM-NR-06-04 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D04 |
| THM-SAF-008 | THM-WP-SAF-08 | THM-NR-02-01, THM-NR-02-03, THM-NR-03-02, THM-NR-03-04, THM-NR-08-02, THM-NR-08-04, THM-NR-11-03, THM-NR-19-04 | HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D05, D07, D08, D15 |
| THM-SAF-009 | THM-WP-SAF-09 | THM-NR-02-01, THM-NR-02-03, THM-NR-07-03, THM-NR-11-03, THM-NR-13-01, THM-NR-14-02 | HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_PERSISTENCE | D01, D02, D05, D08, D10 |
| THM-SAF-010 | THM-WP-SAF-10 | THM-NR-07-01, THM-NR-07-02, THM-NR-07-03, THM-NR-08-01, THM-NR-08-02 | HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D05 |
| THM-SAF-011 | THM-WP-SAF-11 | THM-NR-03-02, THM-NR-08-01, THM-NR-08-02, THM-NR-08-03, THM-NR-08-04, THM-NR-11-02, THM-NR-12-03, THM-NR-16-02 | BUILD_INSPECTION, HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING | D01, D02, D03, D07, D08, D09, D11 |
| THM-SAF-012 | THM-WP-SAF-12 | THM-NR-02-01, THM-NR-13-01, THM-NR-14-01, THM-NR-14-02, THM-NR-15-01, THM-NR-15-02, THM-NR-15-03, THM-NR-15-04 | HOST_MOCK, QUALIFIED_PROTECTION, QUALIFIED_RECOVERY, TARGET_PERSISTENCE, TARGET_TIMING | D01, D02, D03, D07, D10, D11, D12 |
| THM-SAF-013 | THM-WP-SAF-13 | THM-NR-02-02, THM-NR-02-03, THM-NR-07-04, THM-NR-23-03 | QUALIFIED_PROTECTION | D01, D02, D05, D07, D17 |
| THM-SAF-014 | THM-WP-SAF-14 | THM-NR-02-02, THM-NR-07-04, THM-NR-07-05, THM-NR-08-03, THM-NR-23-03 | QUALIFIED_PROTECTION | D01, D02, D04, D05, D07, D17 |

## Separate verification objectives and evidence requirements

### THM-SAF-001 — Default to safe output state; verify actual board-level off behavior under reset and partial power.

- **SAF-V-01-RESET:** Cold/warm restart and invalid identity. Expected: Heat authority remains inhibited; no old permit survives. Required evidence: HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-01-PRE_APP:** Pre-application and partial-power observation. Expected: Qualified independent evidence of actual safe output state; software state alone is insufficient. Required evidence: QUALIFIED_BOARD, QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-002 — Detect sensor open circuit.

- **SAF-V-02-OPEN:** Open-circuit indication for each required channel. Expected: Distinct open-circuit fault; no valid measurement or retained heating permission. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-02-OPEN_RECOVERY:** Recovery from open-circuit indication. Expected: Fresh qualified observations and reviewed re-arm required; no automatic heat restart. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-003 — Detect sensor short circuit.

- **SAF-V-03-SHORT:** Short-circuit indication for each required channel. Expected: Distinct short-circuit fault; no valid measurement or retained heating permission. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-03-SHORT_RECOVERY:** Recovery from short-circuit indication. Expected: Fresh qualified observations and reviewed re-arm required; no automatic heat restart. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-004 — Independently supervise PTC overtemperature.

- **SAF-V-04-PTC_LIMIT:** Element-channel limit violation while chamber channel remains valid. Expected: Independent element protection revokes heat within qualified limits; chamber validity cannot mask the violation. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-04-PTC_INVALID:** Invalid element channel with valid chamber channel. Expected: No heat admission based on chamber alone. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-005 — Independently supervise chamber overtemperature.

- **SAF-V-05-CHAMBER_LIMIT:** Chamber-channel limit violation while element channel remains valid. Expected: Independent chamber protection revokes heat within qualified limits; element validity cannot mask the violation. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-05-CHAMBER_INVALID:** Invalid chamber channel with valid element channel. Expected: No heat admission based on element alone. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-006 — Detect inadequate heat rise or contradictory actuator/sensor behavior.

- **SAF-V-06-INSUFFICIENT_RISE:** Admitted mock heating request with inadequate observed response. Expected: Fault identified under qualified envelope; heating permission revoked as required. Required evidence: HOST_MOCK, QUALIFIED_PLANT, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-06-CONTRADICTION:** Inconsistent requested, applied and observed state. Expected: Contradiction remains explicit; no inferred successful effect. Required evidence: HOST_MOCK, QUALIFIED_PLANT, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-007 — Reject stale, invalid and implausible samples; separate raw safety checks from smoothing.

- **SAF-V-07-STALE:** Delayed, missing, duplicate or out-of-order observations. Expected: Required channel cannot be falsely refreshed. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-07-IMPLAUSIBLE:** Invalid, incoherent, implausible or common-bias evidence. Expected: No falsely valid snapshot. Required evidence: HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-07-FILTER:** Raw adverse observation while filtered value appears acceptable. Expected: Safety decision does not wait for smoothing. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-008 — Watchdog and fault state must lead to safe behavior.

- **SAF-V-08-WATCHDOG:** Watchdog/progress failure in the isolated model. Expected: Heat authorization invalidated; actual watchdog/reset behavior requires separate qualified evidence. Required evidence: HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-08-STARVATION:** Lost progress or delayed control under adverse workloads. Expected: Independent inhibit meets reviewed deadline; unknown deadline is not a pass. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-08-RESET_REARM:** Restart following watchdog/fault event. Expected: Old authority remains invalid; actual safe output observation separately required. Required evidence: HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-009 — Power interruption must not cause unsafe automatic heating.

- **SAF-V-09-POWER_LOSS:** Power interruption with previously active mock intent. Expected: Prior heating/user fan intent is not restored; required protective cooling is separate. Required evidence: HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_PERSISTENCE. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-09-PERSISTENCE:** Restart with allowed preferences and fault records. Expected: Only reviewed valid durable data restored; fault record unavailable follows conservative policy. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_PERSISTENCE. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-010 — Enforce heater/fan interlocks based on verified physical needs.

- **SAF-V-10-INTERLOCK:** Missing, invalid, stale or contradictory cooling prerequisite. Expected: Heating permission unavailable or revoked under qualified policy. Required evidence: HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-10-RESIDUAL:** STOP with residual-energy cooling obligation. Expected: Heat remains inhibited; protective cooling governed by independent qualified policy. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-011 — Safety supervisor independent of regulation algorithm and network control.

- **SAF-V-11-REGULATION_LOSS:** Regulation unavailable or attempts unauthorized permission. Expected: Only supervisor may issue bounded permission; independent inhibit remains operative. Required evidence: BUILD_INSPECTION, HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-11-NETWORK_LOSS:** Network unavailable, overloaded or requests unauthorized mutation. Expected: Local STOP and independent safety not dependent on network. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-11-COMMIT_RACE:** Revoked permission before actual output commit. Expected: Obsolete permission cannot be applied. Required evidence: BUILD_INSPECTION, HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-012 — Safe update, recovery and configuration-failure behavior.

- **SAF-V-12-UPDATE:** Invalid or interrupted maintenance transaction. Expected: No admission of incompatible or unsafe image; preserve reviewed recoverability. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, QUALIFIED_RECOVERY, TARGET_PERSISTENCE. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-12-CONFIG:** Invalid, corrupt or partially committed configuration. Expected: Last valid state or explicit safe unavailability; no unsafe defaults. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_PERSISTENCE. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-12-FLASH_PRESSURE:** Maintenance/flash disruption with protection obligation. Expected: No bypass or renewal of heat permission; qualified timing evidence required. Required evidence: HOST_MOCK, QUALIFIED_PROTECTION, TARGET_TIMING. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-013 — Verify independent physical thermal protection.

- **SAF-V-13-INDEPENDENT_CUTOFF:** Independent physical protection evidence for actual unit. Expected: Qualified protection effectiveness is independently demonstrated; mock, software state or command is not sufficient. Required evidence: QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.

### THM-SAF-014 — Evaluate switch stuck-on and other single-point failures.

- **SAF-V-14-STUCK_SWITCH:** Qualified evaluation of stuck output hazard. Expected: Software off command is not proof of isolation; applicable independent protection evidence required. Required evidence: QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.
- **SAF-V-14-SINGLE_FAULT:** Applicable single-point failure analysis. Expected: Review actual board, protection and residual risk; unresolved failure prevents acceptance. Required evidence: QUALIFIED_PROTECTION. Status: NOT_EXECUTED / NOT_COLLECTED.

## Evidence routing to existing workflow milestones

Each route is planned only, not action authorization. First stage indicates the evidence-producing milestone; preparatory work may occur earlier within admitted scope. WF-17 remains non-actuating; WF-18 requires separate qualified authorization and verified prerequisites. WF-19 checks change impact and returns to responsible qualification stages as needed. WF-21 reviews applicable evidence for the exact frozen candidate. No waiver of required physical or safety evidence.

| Scenario | Tier | First stage | Required follow-up | Scope |
|---|---|---|---|---|
| SAF-V-01-RESET | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-01-RESET | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-01-RESET | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-01-PRE_APP | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-01-PRE_APP | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-02-OPEN | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN_RECOVERY | HOST_MOCK | WF-08 | WF-15 | MOCK_ONLY |
| SAF-V-02-OPEN_RECOVERY | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN_RECOVERY | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-02-OPEN_RECOVERY | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-03-SHORT | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT_RECOVERY | HOST_MOCK | WF-08 | WF-15 | MOCK_ONLY |
| SAF-V-03-SHORT_RECOVERY | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT_RECOVERY | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-03-SHORT_RECOVERY | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-04-PTC_LIMIT | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-04-PTC_LIMIT | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-04-PTC_LIMIT | QUALIFIED_PROTECTION | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-04-PTC_LIMIT | TARGET_TIMING | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-04-PTC_INVALID | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-04-PTC_INVALID | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-04-PTC_INVALID | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-04-PTC_INVALID | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-05-CHAMBER_LIMIT | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-05-CHAMBER_LIMIT | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-05-CHAMBER_LIMIT | QUALIFIED_PROTECTION | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-05-CHAMBER_LIMIT | TARGET_TIMING | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-05-CHAMBER_INVALID | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-05-CHAMBER_INVALID | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-05-CHAMBER_INVALID | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-05-CHAMBER_INVALID | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-06-INSUFFICIENT_RISE | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-06-INSUFFICIENT_RISE | QUALIFIED_PLANT | WF-18 | None additional | SEPARATELY_AUTHORIZED_THERMAL |
| SAF-V-06-INSUFFICIENT_RISE | QUALIFIED_PROTECTION | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-06-INSUFFICIENT_RISE | TARGET_TIMING | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-06-CONTRADICTION | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-06-CONTRADICTION | QUALIFIED_PLANT | WF-18 | None additional | SEPARATELY_AUTHORIZED_THERMAL |
| SAF-V-06-CONTRADICTION | QUALIFIED_PROTECTION | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-06-CONTRADICTION | TARGET_TIMING | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-07-STALE | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-07-STALE | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-STALE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-STALE | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-IMPLAUSIBLE | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-07-IMPLAUSIBLE | QUALIFIED_METROLOGY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-IMPLAUSIBLE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-FILTER | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-07-FILTER | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-07-FILTER | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-WATCHDOG | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-08-WATCHDOG | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-WATCHDOG | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-WATCHDOG | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-STARVATION | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-08-STARVATION | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-STARVATION | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-RESET_REARM | HOST_MOCK | WF-08 | WF-15 | MOCK_ONLY |
| SAF-V-08-RESET_REARM | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-08-RESET_REARM | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-09-POWER_LOSS | HOST_MOCK | WF-09 | WF-15 | MOCK_ONLY |
| SAF-V-09-POWER_LOSS | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-09-POWER_LOSS | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-09-POWER_LOSS | TARGET_PERSISTENCE | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-09-PERSISTENCE | HOST_MOCK | WF-09 | WF-15 | MOCK_ONLY |
| SAF-V-09-PERSISTENCE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-09-PERSISTENCE | TARGET_PERSISTENCE | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-10-INTERLOCK | HOST_MOCK | WF-08 | WF-15 | MOCK_ONLY |
| SAF-V-10-INTERLOCK | QUALIFIED_BOARD | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-10-INTERLOCK | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-10-INTERLOCK | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-10-RESIDUAL | HOST_MOCK | WF-08 | WF-15 | MOCK_ONLY |
| SAF-V-10-RESIDUAL | QUALIFIED_PROTECTION | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-10-RESIDUAL | TARGET_TIMING | WF-17 | WF-18 | ISOLATED_PREREQUISITE_THEN_QUALIFIED_THERMAL |
| SAF-V-11-REGULATION_LOSS | BUILD_INSPECTION | WF-15 | WF-16 | MOCK_THEN_EXACT_ADMITTED_LINK |
| SAF-V-11-REGULATION_LOSS | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-11-REGULATION_LOSS | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-11-REGULATION_LOSS | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-11-NETWORK_LOSS | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-11-NETWORK_LOSS | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-11-NETWORK_LOSS | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-11-COMMIT_RACE | BUILD_INSPECTION | WF-15 | WF-16 | MOCK_THEN_EXACT_ADMITTED_LINK |
| SAF-V-11-COMMIT_RACE | HOST_MOCK | WF-07 | WF-15 | MOCK_ONLY |
| SAF-V-11-COMMIT_RACE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-11-COMMIT_RACE | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-UPDATE | HOST_MOCK | WF-14 | WF-15 | MOCK_ONLY |
| SAF-V-12-UPDATE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-UPDATE | QUALIFIED_RECOVERY | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-UPDATE | TARGET_PERSISTENCE | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-CONFIG | HOST_MOCK | WF-09 | WF-15 | MOCK_ONLY |
| SAF-V-12-CONFIG | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-CONFIG | TARGET_PERSISTENCE | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-FLASH_PRESSURE | HOST_MOCK | WF-14 | WF-15 | MOCK_ONLY |
| SAF-V-12-FLASH_PRESSURE | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-12-FLASH_PRESSURE | TARGET_TIMING | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-13-INDEPENDENT_CUTOFF | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-14-STUCK_SWITCH | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
| SAF-V-14-SINGLE_FAULT | QUALIFIED_PROTECTION | WF-17 | None additional | ISOLATED_NON_ACTUATING |
