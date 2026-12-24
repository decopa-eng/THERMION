# Stage 86 — Source projection markers, per-field freshness and AUTO admission

Agent 00 / 2026-12-24. Official 04.00.00.02 image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](source-field-freshness-evidence.json). Extends Stages 19–21 and 84–85; selected static behavior only. No proprietary implementation, executable bytes, private topic values or credentials distributed.

## THM-NET-024A — Accepted report marker differs from field freshness

The selected parser token path compares against the public protocol marker `push_status` (DROM 0x3c0f5830), stores its comparison result at parser offset 408, and the finalizer reads that byte before the selected return-1 route. The callback tests result 1, obtains nominal time and writes the message timestamp at 0x3fc9dd50 before loading the projection bitmask. Actual bed temperature is conditionally transferred on bit 1 and target bed temperature on bit 2. The selected timestamp update is not gated on either of those bits. Consequently the local accepted-report timestamp cannot by itself establish a new actual or target observation. No assertion that every conceivable partial payload reaches acceptance, no runtime replay or authentication proof.

## THM-NET-025A — Two selected field-publication markers resolved

The target-temperature bit-2 path writes its numeric field and then literal 1 to byte 0x3fc9dd54. A separate bit-11 path checks the mapped-state source range (unsigned maximum 5), writes its mapped state and then literal 1 to byte 0x3fc9dd55. CONNECTED clears both bytes and invokes the parser reset established in Stage 21; that reset range does not contain the separately published record. These are selected field-publication markers, not a complete data-validity contract. Neither selected marker proves per-field TTL, identity, coherent sample generation or durable state. The earlier interpretation of two unspecified validity bytes is refined, not replaced by a claim of proven freshness.

A whole selected IROM/IRAM linear instruction screen for signed load/store immediates -688, -684, -683 returns zero loads and exactly five stores at the documented timestamp/marker sites. This reproduces the earlier bounded negative screen with the exact store inventory. Alternate bases, aliases, indirect access and nonlocal dataflow remain possible; do not conclude the fields have no readers.

## THM-NET-026A — Distinct subscription and AUTO local admission predicates

The selected Bambu SUBSCRIBED route writes state 3 and dispatches a request; the selected cloud route increments a subscription counter and writes state 3 after the threshold comparison. Neither selected local region checks an event message ID against a stored request identity. No claim about all event dispatch, broker acceptance or other correlation logic.

The selected AUTO Bambu path reads session state +4 and published bed actual/target fields +1140/+1144; subtract-3 and unsigned-less-than-one produce the state-equals-3 predicate. The alternate source repeats this predicate and joins the shared path. In that shared path mode enable and the state predicate gate both target comparisons. The selected admission window does not directly load the two field-publication markers or message timestamp. No full dominance, stale-data acceptance, physical output state or fault result inferred. Stage 21 correction that both thresholds use target remains in force.

Independent requirements proposed for review: separate subscription acknowledgement, current session epoch, authenticated source identity, individual field receipt/validity, field age, coherent snapshot and local supervisory permission. A message-level timestamp or session state must not substitute for an individually fresh required field. No production policy, timeout or vendor layout adopted. Physical P0 and independent analyst/implementer attestation remain open. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host-only checker verifies selected operands and bounded inventory; CI result recorded separately.

**CI execution follow-up:** [run 51545739099](https://github.com/decopa-eng/THERMION/actions/runs/51545739099), job 159305322212, exact commit 0e0a24c65106e8e4d4b5ff2b83cee3e1e7b48425. Success; 10/10 new selected static groups and all 42 prior PASS summary lines verified. [CI result](agent00-stage86-ci-result.json). No actual field freshness, broker or physical behavior measured.
