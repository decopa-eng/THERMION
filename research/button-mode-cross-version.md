# Stage 17 — button input objects, mode dispatch and indicator mapping

Date 2026-12-24. THERMION Ajan 00. Pinned primary Panda_Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](button-mode-evidence.json). Only six official primary BINs and prior THERMION records examined. No vendor source, firmware bytes or disassembly published.

## THM-UI-001 — six-image input and output initialization invariants

| Firmware | Button task entry | Input initializer | Output initializer | Mode table |
|---|---|---|---|---|
| 1.0.1 | 0x4200d1e0 | 0x4200dc8e | 0x4200d154 | 0x3c0e6b9c |
| 1.0.2 | 0x4200d0f6 | 0x4200dbc8 | 0x4200d06a | 0x3c0e69ac |
| 1.0.3 | 0x4200df56 | 0x4200eab2 | 0x4200dec6 | 0x3c0e6a34 |
| 1.0.4 | 0x4200e6dc | 0x420106a0 | 0x4200e64c | 0x3c0e6a94 |
| 1.0.5 | 0x4200ebf8 | 0x42010388 | 0x4200eaf6 | 0x3c0e6aac |
| 04.00.00.02 | 0x4200b662 | 0x42015010 | 0x4200b628 | 0x3c100b10 |

All six sequences pass GPIO8, 10, 2, 9 to the input-object initializer in that order, then GPIO21, 4, 5, 6 to a separate output initializer. 48 call anchors stored. In 1.0.5 initialization is delegated to 0x4200eb42. 04.x input config at 0x42014fda prepares a one-pin mask, input mode, pull-up enabled, pull-down disabled, interrupt disabled, before the GPIO config candidate. Its input state routine reads raw GPIO and increments a signed saturating counter on low, decrements on high. Active-low switch interpretation is strongly supported for this path, not a measured switch wiring or boot strap claim.

## THM-UI-002 — button event-to-mode connection
1.0.5 and 04.x each have four 44-byte input objects; initialization binds pin argument; each stores a function pointer at offset 40. The called accessor reads a 16-bit event at offset 36 and clears it on return (1.0.5 0x4201006e, 04.x 0x42014e1e). This demonstrates read-and-clear, not atomicity across tasks.

| Pin | Event code | 1.0.5 effect | 04.x effect |
|---|---:|---|---|
| 8 | 256 | store mode 1 and enabled byte 1 | mode setter(1,1) |
| 10 | 256 | store mode 2 and enabled byte 1 | mode setter(2,1) |
| 2 | 256 | store mode 3 and enabled byte 1 | mode setter(3,0), then separate conditional path |
| 9 | 256 | clear enabled byte and selected output/policy states | disable current mode if enabled |
| 9 | 2048 | separate action path | separate action path |

Modes mapped in prior THM-MODE-001. The second argument 0 in 04.x mode-3 call is observed, not proof of immediate activation. GPIO9 disable is ordinary application control, not a physical emergency disconnect. Event 2048 has a separate call sequence; exact user gesture and network side effects not yet proven, so do not label it factory reset or pairing. The event reader and writer may be concurrent; no race conclusion without full scheduling evidence.

## THM-UI-003 — exact mode-to-output table (6/6)
All six DROM regions contain the same 12 uint32 words, grouped as four rows of three: observed mode indices 0–3 and GPIO columns 21, 6, 5, 4. 1.0.5 lookup at 0x4200e60e checks index <=3 and reads third word of 12-byte row at 0x4200e626. Mode update routine invokes output-level wrapper with previous and current mode-related entries. Thus Auto maps GPIO6, Force GPIO5, Drying GPIO4. Index 0 maps GPIO21 and is also used by separate mode-related policy. This refines previous provisional output listing; table order differs from initialization order. It does not identify LED colors or establish whether GPIO21 drives a fan or indicator; 04.x has a separate mode-dependent GPIO21 path documented in THM-MODE-003. Physical load/active level remain open.

## THM-UI-004 — event sampling and state transition suppression
Both detailed versions initialize a shared timer candidate with period argument 1000. 1.0.5 task requests 200 ticks at 0x4200ec14; 04.x requests 50 ticks at 0x4200b77a. Nominal 1 kHz scheduler evidence from stage 08 supports approximate 200/50 ms delay arguments, not measured latency or guaranteed event capture. 04.x button state routine has a numeric 10 sampling gate, event candidates 256/512/1024/2048 and elapsed comparisons 500/1000/5000. Exact gesture names, timebase and long-press boundaries not fully resolved. 04.x also has mode-change-related suppression: reads four raw pin levels, waits while any are low, then captures a counter and tests elapsed unsigned difference against 1019 before clearing suppression flag. Counter getter loads a shared word at 0x3fc9dbc4; unit not independently resolved here. Do not infer a guaranteed 1.020-second debounce or safety response. Full interrupt/load timing and physical tests remain open.

## Independent requirements and limitations
Separate user input events from safety permission; verify held buttons at boot, bounce, simultaneous inputs, stale events, mode changes, release and cancellation with synthetic and isolated hardware tests. Do not automatically energize on startup, and preserve independent thermal safety. No vendor timings or pin mapping adopted as deployment defaults. No P0 closed, no firmware build or flash, no physical switch or LED verification. Strict independent-team clean-room certification and licensing remain open. GNU C++23 and ESP-IDF 6.1.1 target unchanged.

**Stage 65 correction/follow-up:** [THM-UI-005–008](button-event-lifetime.md) resolves selected timer/list, millisecond timebase, pending/published distinction and update-admission ordering. The earlier mode-change suppression attribution is superseded by the Stage 59 busy-generation getter linkage. Actual event delivery and gesture labels remain open.
