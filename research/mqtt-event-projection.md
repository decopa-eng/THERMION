# Stage 21 — MQTT event semantics, projection lifecycle and AUTO operand correction

Ajan 00 / 2026-12-24. Official primary 04.00.00.02, source 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](mqtt-event-projection-evidence.json). No proprietary implementation, binaries, disassembly or credentials distributed. SDK reference: ESP-IDF v5.3.3 esp-mqtt submodule [cac1552e62b0474c162547b7cce345d7cd1aecfe](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/include/mqtt_client.h), lines 42–75 and 188–213. SDK identities matched by event IDs, RV32 structure offsets and local behavior, not recovered ELF symbols.

## THM-NET-010 — event state and transport readiness
Five callback branches match SDK enum ERROR=0, CONNECTED=1, DISCONNECTED=2, SUBSCRIBED=3, DATA=6. Six pointer/length loads match RV32 event offsets 8–28; four signed length/offset fields have negative checks. SUBSCRIBED stores event ID 3 at session-record +4 (0x4200b072) before selected request queue path. DISCONNECTED conditionally replaces previous state 3 with 2 (0x4200b056); ERROR has selected state-7 path. CONNECTED clears two validity bytes and resets parser projection. Subscription/transport state is distinct from data receipt, and not evidence of physical shutdown timing. No exhaustive authentication or subscription-result analysis.

## THM-NET-011 — assembly and projection-reset boundary
Selected ingestion helper checks initial topic length/equality, continuation state, identical total length, contiguous offset and remaining length before feed. Completion invokes finalizer with distinct success result. These are static local checks, not proof of every fragmented input case. Reset helper 0x42022318 passes length 424 to ROM memset 0x40000354. Wrapper uses 0x3fc9592c; reset range [0x3fc9592c,0x3fc95ad4) ends before published record 0x3fc95ad8. CONNECTED explicitly resets selected other published fields but the two bed-temperature offsets 1140/1144 are not zeroed by these selected stores. This does not establish stale-data behavior across all paths. No negative runtime experiment performed.

## THM-NET-012 — expanded projection coverage
Ten numeric bits have observed transfer stores. Bits 0–7 use consecutive word offsets 1136..1164; bits 8 and 9 both write offset 1168 with bit 9 later on the selected linear path. Bit 10 converts a word to boolean; bit 11 gates a range-checked state value (max 5), subsequently mapped. Extra field labels remain unassigned without producer evidence. No adoption of vendor layout.

## THM-NET-013 — Stage 19 AUTO operand correction
Stage 19 incorrectly attributed first comparison 0x420090bc to actual bed temperature. Both source paths show x28 holds actual (0x420090a0 / 0x42009364), x13 target (0x420090a4 / 0x42009368); BOTH comparisons 0x420090bc and 0x420090d0 consume x13. Actual is separately compared/stored in change-tracking snapshot 0x42009104/0x42009138; target 0x4200910a/0x4200913c. Earlier first-threshold interpretation superseded; historical version preserved in Git. Local operand correction, not a claim about all thermal paths, physical output roles or safe production limits.

## Remaining boundary
Timestamp reader and per-field TTL remain unresolved. Stage 20 session timers are not field expiry. Independently require separation of connected/subscribed/valid/fresh states and explicit session epoch invalidation; these are research recommendations only. No physical P0 closed. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 86 follow-up:** [Source field freshness](source-field-freshness.md) resolves the two selected publication marker setters/clears, accepted-report marker, timestamp-before-mask ordering and local AUTO state predicate. No field TTL or actual stale-data acceptance established.
