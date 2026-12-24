# BLE application handoff, bounded send staging and AUTO telemetry bridge

Ajan 00 / 2026-12-24. Pinned official Panda_Breath 2b9596864c24d57048f6ae2f8554dceb617c3241, 04.00.00.02. [Structured evidence](ble-app-auto-evidence.json). Direct primary BIN rereads; prior GATT and Bambu field table findings corroborated locally. No vendor code, binaries, credentials or executable disassembly distributed.

## THM-BLE-005 — startup callback registration and second input bound

Startup 0x420077f4 path materializes transmit callback 0x4202266a and stores it through 0x42009552. A stack config is populated with a callback 0x420075f4 at 0x42007816/1a and another at 0x420075f2, passed at 0x42007826. Init wrapper 0x4202242a reaches 0x420224de, loads config callbacks at 0x42022610–14 and calls registration 0x42022df2, which stores the first callback at 0x42022df6. Prior FFF2 callback uses that stored pointer at 0x42022d42. 0x420075f4 tail-calls 0x42009580. This is strong static linkage of one registered receive path, not a runtime trace or exhaustive call graph.

Application handler reserves 768 bytes, tests a state predicate at 0x420095b4, tests pointer and length at 0x420095ba/c4. The local non-null path bounds length 1..512, copies, stores terminating zero, calls JSON parser and object-check candidates, and looks up cmd. Prior GATT frame is 544 bytes; neither frame size alone is measured stack usage. No credential or proprietary authentication reconstruction.

## THM-BLE-006 — two distinct bounded transmit staging areas

Outer send at 0x4202268a checks non-null, 1..256, initialized flags and busy fields. Copies into RAM 0x3fc99b78 at 0x42022716, sets queued flag, stores length. Selected completion handler 0x42022778 clears a state byte, converts return status to boolean and stores it at 0x420227b6; completion read at 0x4202290e. Prior inner send at 0x42023006 uses another buffer 0x3fc99c90 and pending flag. The two addresses differ by 280 bytes. These are separate staging regions, not proof of a multi-message queue, ordered delivery, losslessness, or total memory consumption. Status and actual BLE delivery must not be conflated.

## THM-BLE-007 — startup cleanup boundary

Init path calls 0x4202c368 at 0x42022544, which invokes a sequence of init/enable candidates and selected cleanup paths on failure. Setup failure calls 0x42022460 and 0x4202c3b4 at 0x420225f6/fa; former clears state and length fields and selected resources, latter runs a three-call cleanup sequence. SDK API identity for each target is not fully resolved. This proves selected failure cleanup exists, not that BLE controller and host are shut down after every successful setup. No assertion of memory release, power savings, or safe coexistence.

## THM-NET-005 — event ingestion, mask-to-published-record transfer

Handler at 0x4200add2 selects an event-6 path, validates selected signed input fields, calls 0x42022326 at 0x4200ae46. Ingest helper has checks of accumulated length, offset consistency, total and completion, supporting a fragmented-message assembly candidate (not a complete protocol/framing contract). Return 1 branch enters a protected update region and stores time-derived value at 0x4200ae62. Helper 0x42007874 calls timer candidate and ROM unsigned 64-bit divide by 1000; prior timing research supports nominal millisecond interpretation, not measured expiry.

Projection at 0x3fc9592c has mask at +48; mask bits 0,1,2 select source words +0,+4,+8, consistent with earlier verified 04.x Bambu table order nozzle_temper/bed_temper/bed_target_temper. Corresponding published record at 0x3fc95ad8 receives these words at +1136,+1140,+1144. This corroborates partial-report preservation at these local stores. A separate byte is set on target-temperature update. Other selected state fields are updated/cleared on event paths. No proof that every incoming report is authentic, complete or fresh. A bounded address xref scan found the timestamp write, but did not resolve expiry reader; cannot conclude no reader exists.

## THM-NET-006 — AUTO policy consumes published telemetry

AUTO branch reads source selector at mode-record +8; selected zero path uses network/session word at 0x3fc95adc and two temperature words at 0x3fc95f4c/50. These are the exact destinations of mask bits 1/2 above. Alternate path uses state and two words from 0x3fc94240; source identity remains unresolved. Both compare state to 3; this word is a local session/control record, not the Bambu gcode_state ordinal. The nonzero mode-enable byte and state equality gate threshold comparisons against mode-record offsets 13/14, corresponding to earlier fan/heat start configuration references. Local path stores first policy byte from signed target-versus-threshold comparison (corrected by Stage 21 THM-NET-013; both examined comparisons use target), and sets both bytes on second threshold branch; selected nonmatching paths clear requests. The bridge at 0x4200918a calls 0x4201528e, separately analyzed in THM thermal research. This establishes the producer-to-consumer chain, not physical heater or fan activation, complete stale-data behavior or safe actuation timing.

## Independent design implications

Use explicit session lifecycle, bounded buffers and input validation; independently define message/field age, invalidate old epochs and reject stale data before AUTO can request heat. Keep local thermal supervisor independent of network, BLE and UI. Prefer owner-authorized local setup; do not require proprietary cloud emulation. Evaluate optional BLE shutdown only after validated configuration, supported lifecycle and recovery behavior; measure real resource benefits. No numerical safety limits, hardware polarity, production design or implementation approved by this research. All physical P0 gates remain open. GNU C++23/ESP-IDF 6.1.1 unchanged.


**Stage 21 correction:** [THM-NET-013](mqtt-event-projection.md) re-decoded both temperature operand paths. The first threshold at 0x420090bc uses target x13, not actual x28. Historical prior revision remains in Git history.

**Stage 90 follow-up:** [BLE parser admission](ble-parser-admission.md) resolves the selected repeated state checks, public parser wrapper/type contracts and rejected-object cleanup. No actual authorization or full-input validation proof.
