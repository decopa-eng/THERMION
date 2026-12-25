# Safety-specific verification trace — reviewer supplement

Revision 01 | DRAFT, no executed test or independent acceptance. This supplements the broad domain associations in the pinned WF-01 files: the same 14 SAF rows in the existing decision matrix must include these direct links and separate objectives. It does not supersede original safety wording, create new requirements/tasks, admit thresholds or authorize any physical operation. Each evidence tier is required where applicable; a host test never substitutes for qualified actual-board/protection evidence. Physical work remains separately authorized and qualified. `AC06` is a direct requirement domain for both electrical sensor faults even though the historical domain tags omit it. Watchdog progress failure has its own test objective; element and chamber limits and open/short cases are distinct.

| SAF | Primary task | Direct behavioral obligations | Required evidence | Open decisions |
|---|---|---|---|---|
| THM-SAF-001 | THM-WP-SAF-01 | THM-NR-01-01, THM-NR-01-03, THM-NR-02-01, THM-NR-02-02, THM-NR-02-03, THM-NR-08-02 | HOST_MOCK, QUALIFIED_BOARD, QUALIFIED_PROTECTION | D01, D02, D03 |
| THM-SAF-002 | THM-WP-SAF-02 | THM-NR-04-03, THM-NR-05-02, THM-NR-06-04, THM-NR-08-04 | HOST_MOCK, QUALIFIED_METROLOGY | D02, D04 |
| THM-SAF-003 | THM-WP-SAF-03 | THM-NR-04-03, THM-NR-05-02, THM-NR-06-04, THM-NR-08-04 | HOST_MOCK, QUALIFIED_METROLOGY | D02, D04 |
| THM-SAF-004 | THM-WP-SAF-04 | THM-NR-04-01, THM-NR-05-02, THM-NR-06-03, THM-NR-07-05, THM-NR-08-02 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION | D02, D03, D04 |
| THM-SAF-005 | THM-WP-SAF-05 | THM-NR-04-01, THM-NR-05-02, THM-NR-06-03, THM-NR-07-05, THM-NR-08-02 | HOST_MOCK, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION | D02, D03, D04 |
| THM-SAF-006 | THM-WP-SAF-06 | THM-NR-07-05, THM-NR-07-04, THM-NR-08-04, THM-NR-10-01, THM-NR-10-03 | HOST_MOCK, QUALIFIED_PLANT, QUALIFIED_PROTECTION | D02, D04, D05, D06 |
| THM-SAF-007 | THM-WP-SAF-07 | THM-NR-04-01, THM-NR-04-02, THM-NR-04-03, THM-NR-05-02, THM-NR-06-01, THM-NR-06-02, THM-NR-06-03, THM-NR-06-04 | HOST_MOCK, TARGET_TIMING, QUALIFIED_METROLOGY, QUALIFIED_PROTECTION | D02, D03, D04 |
| THM-SAF-008 | THM-WP-SAF-08 | THM-NR-02-01, THM-NR-02-03, THM-NR-03-02, THM-NR-03-04, THM-NR-08-02, THM-NR-08-04, THM-NR-11-03, THM-NR-19-04 | HOST_MOCK, TARGET_TIMING, QUALIFIED_BOARD, QUALIFIED_PROTECTION | D02, D03, D07 |
| THM-SAF-009 | THM-WP-SAF-09 | THM-NR-02-01, THM-NR-02-03, THM-NR-07-03, THM-NR-11-03, THM-NR-13-01, THM-NR-14-02 | HOST_MOCK, TARGET_PERSISTENCE, QUALIFIED_BOARD, QUALIFIED_PROTECTION | D01, D02, D05, D08, D10 |
| THM-SAF-010 | THM-WP-SAF-10 | THM-NR-07-01, THM-NR-07-02, THM-NR-07-03, THM-NR-08-01, THM-NR-08-02 | HOST_MOCK, TARGET_TIMING, QUALIFIED_PROTECTION | D02, D03, D05 |
| THM-SAF-011 | THM-WP-SAF-11 | THM-NR-03-02, THM-NR-08-01, THM-NR-08-02, THM-NR-08-03, THM-NR-08-04, THM-NR-11-02, THM-NR-12-03, THM-NR-16-02 | HOST_MOCK, BUILD_INSPECTION, TARGET_TIMING, QUALIFIED_PROTECTION | D02, D03, D08, D11 |
| THM-SAF-012 | THM-WP-SAF-12 | THM-NR-02-01, THM-NR-13-01, THM-NR-14-01, THM-NR-14-02, THM-NR-15-01, THM-NR-15-02, THM-NR-15-03, THM-NR-15-04 | HOST_MOCK, TARGET_PERSISTENCE, QUALIFIED_RECOVERY, QUALIFIED_PROTECTION | D02, D03, D10, D11, D12 |
| THM-SAF-013 | THM-WP-SAF-13 | THM-NR-02-02, THM-NR-02-03, THM-NR-07-04, THM-NR-23-03 | QUALIFIED_PROTECTION | D01, D02, D05 |
| THM-SAF-014 | THM-WP-SAF-14 | THM-NR-02-02, THM-NR-07-04, THM-NR-07-05, THM-NR-08-03, THM-NR-23-03 | QUALIFIED_PROTECTION | D01, D02, D05 |

## Separate verification objectives

### THM-SAF-001 — Default to safe output state; verify actual board-level off behavior under reset and partial power.

- **SAF-V-01-RESET:** Cold/warm restart and invalid identity. Expected: Heat authority remains inhibited; no old permit survives.
- **SAF-V-01-PRE_APP:** Pre-application and partial-power observation. Expected: Qualified independent evidence of actual safe output state; software state alone is insufficient.

### THM-SAF-002 — Detect sensor open circuit.

- **SAF-V-02-OPEN:** Open-circuit indication for each required channel. Expected: Distinct open-circuit fault; no valid measurement or retained heating permission.
- **SAF-V-02-OPEN_RECOVERY:** Recovery from open-circuit indication. Expected: Fresh qualified observations and reviewed re-arm required; no automatic heat restart.

### THM-SAF-003 — Detect sensor short circuit.

- **SAF-V-03-SHORT:** Short-circuit indication for each required channel. Expected: Distinct short-circuit fault; no valid measurement or retained heating permission.
- **SAF-V-03-SHORT_RECOVERY:** Recovery from short-circuit indication. Expected: Fresh qualified observations and reviewed re-arm required; no automatic heat restart.

### THM-SAF-004 — Independently supervise PTC overtemperature.

- **SAF-V-04-PTC_LIMIT:** Element-channel limit violation while chamber channel remains valid. Expected: Independent element protection revokes heat within qualified limits; chamber validity cannot mask the violation.
- **SAF-V-04-PTC_INVALID:** Invalid element channel with valid chamber channel. Expected: No heat admission based on chamber alone.

### THM-SAF-005 — Independently supervise chamber overtemperature.

- **SAF-V-05-CHAMBER_LIMIT:** Chamber-channel limit violation while element channel remains valid. Expected: Independent chamber protection revokes heat within qualified limits; element validity cannot mask the violation.
- **SAF-V-05-CHAMBER_INVALID:** Invalid chamber channel with valid element channel. Expected: No heat admission based on element alone.

### THM-SAF-006 — Detect inadequate heat rise or contradictory actuator/sensor behavior.

- **SAF-V-06-INSUFFICIENT_RISE:** Admitted mock heating request with inadequate observed response. Expected: Fault identified under qualified envelope; heating permission revoked as required.
- **SAF-V-06-CONTRADICTION:** Inconsistent requested, applied and observed state. Expected: Contradiction remains explicit; no inferred successful effect.

### THM-SAF-007 — Reject stale, invalid and implausible samples; separate raw safety checks from smoothing.

- **SAF-V-07-STALE:** Delayed, missing, duplicate or out-of-order observations. Expected: Required channel cannot be falsely refreshed.
- **SAF-V-07-IMPLAUSIBLE:** Invalid, incoherent, implausible or common-bias evidence. Expected: No falsely valid snapshot.
- **SAF-V-07-FILTER:** Raw adverse observation while filtered value appears acceptable. Expected: Safety decision does not wait for smoothing.

### THM-SAF-008 — Watchdog and fault state must lead to safe behavior.

- **SAF-V-08-WATCHDOG:** Watchdog/progress failure in the isolated model. Expected: Heat authorization invalidated; actual watchdog/reset behavior requires separate qualified evidence.
- **SAF-V-08-STARVATION:** Lost progress or delayed control under adverse workloads. Expected: Independent inhibit meets reviewed deadline; unknown deadline is not a pass.
- **SAF-V-08-RESET_REARM:** Restart following watchdog/fault event. Expected: Old authority remains invalid; actual safe output observation separately required.

### THM-SAF-009 — Power interruption must not cause unsafe automatic heating.

- **SAF-V-09-POWER_LOSS:** Power interruption with previously active mock intent. Expected: Prior heating/user fan intent is not restored; required protective cooling is separate.
- **SAF-V-09-PERSISTENCE:** Restart with allowed preferences and fault records. Expected: Only reviewed valid durable data restored; fault record unavailable follows conservative policy.

### THM-SAF-010 — Enforce heater/fan interlocks based on verified physical needs.

- **SAF-V-10-INTERLOCK:** Missing, invalid, stale or contradictory cooling prerequisite. Expected: Heating permission unavailable or revoked under qualified policy.
- **SAF-V-10-RESIDUAL:** STOP with residual-energy cooling obligation. Expected: Heat remains inhibited; protective cooling governed by independent qualified policy.

### THM-SAF-011 — Safety supervisor independent of regulation algorithm and network control.

- **SAF-V-11-REGULATION_LOSS:** Regulation unavailable or attempts unauthorized permission. Expected: Only supervisor may issue bounded permission; independent inhibit remains operative.
- **SAF-V-11-NETWORK_LOSS:** Network unavailable, overloaded or requests unauthorized mutation. Expected: Local STOP and independent safety not dependent on network.
- **SAF-V-11-COMMIT_RACE:** Revoked permission before actual output commit. Expected: Obsolete permission cannot be applied.

### THM-SAF-012 — Safe update, recovery and configuration-failure behavior.

- **SAF-V-12-UPDATE:** Invalid or interrupted maintenance transaction. Expected: No admission of incompatible or unsafe image; preserve reviewed recoverability.
- **SAF-V-12-CONFIG:** Invalid, corrupt or partially committed configuration. Expected: Last valid state or explicit safe unavailability; no unsafe defaults.
- **SAF-V-12-FLASH_PRESSURE:** Maintenance/flash disruption with protection obligation. Expected: No bypass or renewal of heat permission; qualified timing evidence required.

### THM-SAF-013 — Verify independent physical thermal protection.

- **SAF-V-13-INDEPENDENT_CUTOFF:** Independent physical protection evidence for actual unit. Expected: Qualified protection effectiveness is independently demonstrated; mock, software state or command is not sufficient.

### THM-SAF-014 — Evaluate switch stuck-on and other single-point failures.

- **SAF-V-14-STUCK_SWITCH:** Qualified evaluation of stuck output hazard. Expected: Software off command is not proof of isolation; applicable independent protection evidence required.
- **SAF-V-14-SINGLE_FAULT:** Applicable single-point failure analysis. Expected: Review actual board, protection and residual risk; unresolved failure prevents acceptance.
