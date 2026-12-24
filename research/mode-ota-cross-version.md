# Operating modes, command bounds and OTA control coordination

Date: 2026-12-24. Pinned official Panda_Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. Companion to [thermal control](thermal-control-cross-version.md) and [IRQ/persistence](irq-persistence-cross-version.md). [Structured evidence](mode-ota-evidence.json). Only official Panda Breath images examined this turn. No vendor UI/code/disassembly distributed.

## THM-MODE-001 — mode identity, independent activation

Direct extraction of the two plaintext embedded UIs (1.0.3 and 1.0.4) associates the three named user actions with the numeric work_mode field: Auto 1, Power On 2, Filament Drying 3. work_on is separately transmitted and handled; a selected mode is not an assertion that an output is energized. Both UIs also associate PLA and PETG with drying profile ordinals 1 and 2, and send 3 on custom-profile actions. Exact virtual anchors in evidence; no HTML or JS source reproduced. Other 1.x compressed UIs were not re-extracted this turn.

04.x command handler at 0x4200ecd8 distinguishes breath_start force and material_drying branches, passing internal mode ordinals 2 and 3 respectively to a shared mode-setting path at 0x4200ee04. The breath_auto_config path passes mode 1 at 0x4200f77a. This corroborates cross-family identity rather than assuming identical transports. 04.x setter 0x42008c50 updates a mode record at 0x3fc94a44 with mode at offset 0 and three separate byte enable fields at offsets 4, 5, 6; getter 0x42008c1c selects the corresponding enable field. Mode 0/default is a separate path; exact power-on default and restart policy remain open.

## THM-MODE-002 — observed 04.x command acceptance bounds

| Field | Static accepted interval | Evidence |
|---|---|---|
| chamber_target_temp_c | 15..60 | common unsigned range helper 0x42008c14; force/auto calls 0x4200edd4/0x4200f744 |
| fan_start_temp_c | 0..120 | unsigned upper-bound branch 0x4200f750 |
| heat_start_temp_c | 40..120 | offset and unsigned range branch 0x4200f75e |
| target_temp_c (drying) | 35..70 | offset and unsigned range branch 0x4200eef0 |
| duration_sec | 3600..356400 (1..99 h) | offset and unsigned range branch 0x4200ef18 |

These are command-validation comparisons, not thermal safety bounds or proof of physical operating range. The drying parser checks material_type against PLA, PETG_ABS and CUSTOM before numeric checks; 1.x UI profile 2 is labeled PETG, 04.x uses the combined token. No runtime acceptance test, proof of numeric parser overflow handling or authentication/authorization analysis. Treat force, auto config and drying as separate semantic requests, not direct actuator commands. Distinguish 1.x outgoing UI field names filament_temp/filament_timer from incoming custom_temp/custom_timer; do not assume identical units or wire representation.

## THM-MODE-003 — GPIO21 separate mode-dependent output

04.x app task uses mode-specific enable getter at 0x420091c6, then branches for modes 1,2,3. Mode 1 uses an OR-like decision from the two policy bytes (0x42009456/0x4200945e); mode 2 proceeds with the enable result to the common GPIO21 call; mode 3 checks a separate drying state and positive countdown (0x4200946a/0x42009478). The common decision is stored at 0x420091e6 and sent to GPIO21 at 0x420091ea. This is additional to the IRQ-controlled GPIO18/3 requests and the mode-indicator lookup; GPIO21 also appears in the earlier mode table. Physical load, pin polarity, whether a board multiplexes this output, and the exact filter-fan mapping remain OPEN. The automatic-policy compare paths use the fields at mode-record offsets 13/14 that are populated by the fan_start_temp_c and heat_start_temp_c parser. Upstream printer field semantics require separate validation.

## THM-OTA-001 — software control-output guard handshake (04.x)

At 0x42012b16 the OTA path invokes 0x42008bba with a nonzero argument. The setter stores the guard byte at 0x3fc9dd03 and invokes an app-notification helper. At 0x42012b1a it calls 0x42008acc, which reads the separate acknowledgment byte at 0x3fc9dd01 with ordering barriers. A branch on this result selects a path involving a control_outputs_off label or proceeds to a different OTA bookkeeping path; exact label success/error semantics not established. A selected cleanup path clears the guard at 0x42012d34. Additional OTA paths set/clear a distinct guard byte via 0x42008bce. This establishes software coordination, not a proof that every OTA write is guarded.

App task checks guard/state bytes, clears the two intermediate policy bytes at 0x42009032/36 on selected paths, invokes the thermal bridge, and may assert the acknowledgment at 0x4200929e after a state/freshness predicate. Mode-setting path checks three guard/state bytes before writing the record. The predicate at 0x42008ade checks initialized-state and an additional helper, an app timestamp, and a nominal elapsed comparison against 1999 milliseconds, then calls 0x420150ea. That latter function tests four state bytes, including GPIO18 and GPIO3 request bytes; zero request or state is not physical current/voltage verification. Timestamp source and nominal ms unit are corroborated by prior timer and ROM division findings. Need full state-writer reachability, timeout/cleanup on all error paths and measurement. No asserted guaranteed 2-second shutdown deadline.

THM-OTA-002 — busy admission example. The unbind handler calls 0x4200890a at 0x4200d500; its rejected branch builds an ota_busy failure at 0x4200d52a. The admission helper checks several guard/state bytes and increments a shared counter on success. Counter lifetime, exact synchronization primitive, authorization policy and exhaustive coverage of other commands remain unverified. Do not infer that all user controls are locked throughout OTA.

## Independent THERMION acceptance implications

Keep mode selection separate from permission to heat, maintain an independently validated safety supervisor, reject conflicting requests during update, and verify actual safe actuator state before disruptive operations. Use hardware-safe isolated test methods to evaluate event loss, stale state, failed update and reboot. No numeric vendor thresholds adopted as design defaults. No physical P0 gate closed; no runtime protocol replay, firmware deployment, full CFG or physical measurements. C++23 remains selected. Existing research records preserved.

**Stage 73 follow-up:** [THM-MODE-004–007](drying-session-lifetime.md) resolves selected drying seconds/hours setters, 64-bit elapsed decrement and rebase, local completion ordering and reporting. No measured timing or physical off proof.
