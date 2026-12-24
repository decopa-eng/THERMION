# Ajan 99 — R003: thermal safety, authority and fault-recovery comparative review

Date: 2026-12-24. Previous: [R002](R002-pinned-evidence.md). Exposed comparative analyst; quarantine only. **Independent Clean-Room Firmware** remains the project objective. This is not an implementation specification or an independently staffed clean-room attestation.

## Intake and method

The two private reference snapshots were identical to R002. Five EmberCore source/test files were fetched for structural screening (heater, fan, policy, automation and thermal test); nine selected line ranges across three application modules were then read for behavior and failure-path review. Four EmberBase research records were read at the pinned revision, covering consumer call attribution, numeric contracts, oracle evidence and isolated PID link evidence. Four public THERMION primary-research records were cross-checked at [a58ad8d7ea237b6e6d4bb79e2e06c14ac5ad107d](https://github.com/decopa-eng/THERMION/tree/a58ad8d7ea237b6e6d4bb79e2e06c14ac5ad107d). This is bounded static inspection, not exhaustive control-flow proof. Private paths, source snippets, configuration values, pin assignments, algorithms, private test cases and internal wire/storage representations are not republished. No private implementation is an admitted THERMION input. The public record intentionally does not constitute a complete private-source receipt. Existing public README prohibition remains unchanged; analyst exception is limited to this workstream.

## Comparative questions and independent verification designs

All entries OPEN. The source review is a reason to ask questions, not authority for a particular answer. Independently establish policy, thresholds, physical mapping, timing and test inputs from admissible sources. In the table, a test is a conceptual non-actuating scenario; no test has been executed.

| ID | Risk / research question | Original abstract validation scenario and expected evidence | Existing draft relationship |
|---|---|---|---|
| A99-042 | Output transition fails or has not completed | Mock output service reports an unsuccessful or incomplete state change. A status report must not turn uncertainty into evidence of physical deenergization; retain evidence of attempted operation and its result. | SAF-001/014 |
| A99-043 | Physical load does not follow a successful logical command | Abstractly distinguish reported command success from measured current. An observation with inconsistent physical feedback requires review, not a successful safety certificate. | SAF-006/013/014 |
| A99-044 | New hazard arrives during fault acknowledgement | Enumerate orderings of an acknowledgement request, a new hazard and acknowledgement completion; an old acknowledgement must not erase a newer unresolved safety event. | SAF-008/011 |
| A99-045 | Fault information cannot be made durable | Mock storage refusal and interruption at multiple phases; separately assess current inhibition, durable record validity and restart authorization. No assumption that retry alone ensures durability. | SAF-008/009/012 |
| A99-046 | Fault acknowledgement is conflated with a request to restart heating | Model hazard resolution, acknowledgement, and subsequent user intent as different events. Confirm the independently approved restart policy rather than infer authorization from a clear operation. | SAF-009/011 |
| A99-047 | Emergency stop request is accepted before its effect is observable | Distinguish ingress, decision, output command and independently observed effect; assess delay distribution and missing completion without adopting reference timing. | SAF-001/008 |
| A99-048 | A fault path waits on unrelated storage or network work | In a non-actuating scheduling model, delay background work and observe whether the critical path misses an independently justified deadline. No target timing claim. | SAF-008/011, OPEN-006 |
| A99-049 | Network process temperature differs from local sensor temperature | Use synthetic contradictory observations; verify that a regulation input cannot substitute for valid local protection evidence. Do not infer physical sensor location or a permissible limit. | SAF-004/005/007/011 |
| A99-050 | Controller changes source, mode or session while previous demand remains pending | In abstract traces, change each input identity independently; require reviewed behavior for old state, new state and no valid observation. No reference control algorithm adopted. | SAF-007/011 |
| A99-051 | Numeric controller output is invalid | Feed nonfinite or invalid abstract results to a mock interface; invalid result is not evidence of safe or authorized heat. Controller arithmetic and protective decisions remain separate. | SAF-007/011 |
| A99-052 | Requested cooling is mistaken for effective airflow | Record requested state, output acknowledgement and physical airflow as separate evidence; test unknown or contradictory observations without assigning pin, switching scheme or sensor hardware. | SAF-006/010/014 |
| A99-053 | Timing or observation events are missing, duplicated or delayed | Synthetic event sequences test whether freshness, output status and actual cooling proof remain distinct; no vendor or reference edge filtering parameters used. | SAF-007/010 |
| A99-054 | Expired remote intent is confused with a newly authorized command | Evaluate abstract current, expired and superseded command states and overlapping local/remote events. Determine expected precedence independently; no private wire or lease design adopted. | SAF-009/011, OPEN-008 |
| A99-055 | Explicit stop, natural completion and power interruption have different meanings | Enumerate all three outcomes for each independently supported mode. Require a distinct reviewed restart disposition; do not inherit reference behavior or auto-resume settings. | SAF-009 |
| A99-056 | Update or reset admission depends on incomplete output evidence | Supply a simulated maintenance request when a physical-off witness is missing; do not report readiness as hardware safety. | SAF-001/012/013 |
| A99-057 | Interrupted configuration leaves conflicting old and new state | Mock incomplete writes, missing records and inconsistent reads. Identify independently justified recovery state and whether prior operating authority remains invalid. | SAF-009/012 |
| A99-058 | Valid JSON syntax is mistaken for valid application data | Use original abstract test classes for integer, fractional, missing, nonfinite representation and out-of-domain data; specify application semantics independently from parser acceptance. | SAF-007, OPEN-008 |
| A99-059 | Numeric comparison in a test oracle does not establish exact representation | Independently distinguish value equivalence, serialized equality and field-specific domain semantics. Do not adopt private oracle implementation or corpus. | OPEN-008/009 |
| A99-060 | Isolated target PID linkage is mistaken for validated control | Require separate evidence for target build, numerical accuracy, bounded behavior under modeled faults, representative plant and physical validation; link success proves none of these by itself. | SAF-011, OPEN-002/009 |
| A99-061 | Textual call-site inventory is mistaken for complete reachability | Distinguish direct text matches, configured link graph, indirect edges and actual execution. Unobserved references alone do not justify removal. | OPEN-006/009 |

## Primary evidence cross-check — independent THERMION research only

| Public primary record | What is established in that record | What remains unproven / relevant A99 items |
|---|---|---|
| [Thermal control across versions](../thermal-control-cross-version.md) | Selected software request flow and conditional control decisions across official firmware versions. | Full control-flow dominance, physical mapping, unconditional protection, actual heater behavior, all-path safety; A99-042/043/049/050/052. |
| [Thermal state persistence](../thermal-state-persistence.md) | Routing-associated persisted state and separate readiness timebases; selected update admission relationship. | Durable writes, restore integrity, fresh per-channel readings, all-path protection, approved restart semantics; A99-045/055/056/057. |
| [Startup watchdog](../startup-watchdog.md) | Static watchdog startup configuration and selected output initialization order/failure branches. | Actual control-task monitoring, physical pin behavior before init, timing/latency and safe failure after task exit; A99-047/048/056/061. |
| [Brownout shutdown](../brownout-shutdown.md) | Selected brownout registration/reset and callback lifecycle evidence. | Measured rail behavior, physical load isolation, reset/partial-power safety and recovery; A99-043/045/055. |

The cross-check is prioritization only; these primary records do not verify the private references and the private references do not prove the primary product's behavior.

## Priority validation queue (proposed, not new gates)

1. Physical-off evidence and independent protection (OPEN-001/004): retain as physical P0, no software proxy accepted.
2. Local temperature validity, cooling evidence and control stop latency (OPEN-002/003): establish independent test oracle and measurement scope before actuation.
3. Recovery and interruption (OPEN-005): establish actual boot chain and storage semantics; distinguish interruption, acknowledgement, reboot and new authorization.
4. Public SDK ABI and resource evidence (OPEN-006/009): establish actual configured profile, link and runtime boundaries separately.
5. Independent analyst/implementer review (OPEN-010): explicitly review provenance; do not deliver private algorithms, fixtures or interfaces to implementers.

## Accounting and continuation

20 new research questions (A99-042 to A99-061); 61 cumulative R001–R003, all analyst leads rather than accepted requirements. Five private source/test files structurally screened, nine focused range reads in three of them, four private research records consulted, four public primary-research records cross-referenced. No new primary binary decoding, no executed tests, no physical operations, no independently accepted requirements, no imported code, no changes to policy/spec or other agents' records, no safety gate closures. R004 should concentrate on sensor acquisition/quality, resource and boot evidence not already reviewed, then public SDK corroboration; avoid duplicate analysis and do not claim independently staffed separation without verification.
