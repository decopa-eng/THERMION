# Thermal control and timing — cross-version evidence

Date: 2026-12-24. Official Panda_Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. Companion to [IRQ reachability](irq-persistence-cross-version.md), [IRQ timing](irq-timing-cross-version.md), [stage 09 bounded CFG](stage-09-control-flow.md). [Structured evidence](thermal-control-evidence.json). All six real official BINs reread via GitHub; local decoding and limited register/address tracking, detailed control windows in 1.0.4 and 04.x. No vendor implementation/disassembly or binary distributed.

## THM-CTL-001 — request data flow and threshold regulation

All six callbacks read two byte-sized request locations which correspond to GPIO18 and GPIO3 call edges corroborated in THM-IRQ-001. The five 1.x control windows contain writes to these locations. In 04.x the app task stores intermediate policy requests, then calls a separate bridge function which writes the IRQ-visible requests.

| Firmware | GPIO18 request | GPIO3 request | 104 literal | 104 unsigned compare |
|---|---|---|---|---|
| 1.0.1 | 0x3fc9674a | 0x3fc96749 | 0x4200c030 | 0x4200c034 |
| 1.0.2 | 0x3fc9675a | 0x3fc96759 | 0x4200bf9a | 0x4200bf9e |
| 1.0.3 | 0x3fc9bcd2 | 0x3fc9bcd1 | 0x4200cd90 | 0x4200cd94 |
| 1.0.4 | 0x3fc9cac2 | 0x3fc9cac1 | 0x4200d492 | 0x4200d496 |
| 1.0.5 | 0x3fc9cb7a | 0x3fc9cb79 | 0x4200d4a8 | 0x4200d4ac |
| 04.00.00.02 | 0x3fc9de84 | 0x3fc9de83 | 0x42015326 | 0x4201532c |

In 1.0.4, on a conditional nonzero controller-state path, the task checks sensor-record offset 1 against 104 and offset 0 against the selected target (0x4200d496 / 0x4200d49e). It writes the GPIO18 request based on these branches, while the GPIO3 request has a separate decision path. 04.x bridge has a corresponding comparison at 0x4201532c and target compare at 0x42015334 followed by GPIO18 request store at 0x42015338. In both inspected versions another state path bypasses this particular target comparison and propagates requests differently. Therefore 104 is not established as an unconditional limit or independent hardware safety cutoff. With prior ADC record evidence, offset 1 is PTC temperature candidate, offset 0 chamber temperature candidate. GPIO18 is a strong heating-related output candidate; GPIO3 may be an associated fan or other load. Physical function, polarity and exact electrical circuit remain unverified. Observed paths are consistent with binary threshold regulation, not proof that no PID or other controller exists elsewhere.

## THM-CTL-002 — elapsed-time supervision and temperature change

Both public ESP-IDF ROM linker symbol files, [v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld) and [v5.3.3](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.libgcc.ld), resolve 0x400007b4 to signed 64-bit division and 0x400008ac to unsigned 64-bit division. In the control regions, the prior identified microsecond time getter is followed by a division call with divisor 1000; this corroborates a nominal millisecond time base.

| Image | 11999 comparison literal anchor | 59999 comparison literal anchor | 15 literal | 79 literal |
|---|---|---|---|---|
| 1.0.1 | 0x4200bda4 | not located | not located | not located |
| 1.0.2 | 0x4200bce4 | 0x4200be64 | 0x4200bef2 | not located |
| 1.0.3 | 0x4200cada | 0x4200cc5a | 0x4200cce8 | 0x4200caf8 |
| 1.0.4 | 0x4200d1dc | 0x4200d35c | 0x4200d3ea | 0x4200d1fa |
| 1.0.5 | 0x4200d1ea | 0x4200d36a | 0x4200d400 | 0x4200d208 |
| 04.00.00.02 | 0x4201549e | 0x420151b6 | 0x42015388 | 0x420154c6 |

11999 comparison is located in all six bounded control windows; 59999 in five of six. Detailed 1.0.4 and 04.x comparisons indicate elapsed time greater than 11999 and 59999, nominal 12 and 60 seconds respectively. 1.0.1 operand roles and branch directions were not exhaustively reconciled (the 11999 compare uses swapped register roles relative to later images); do not assume all branches are semantically identical. A missing literal in this bounded scan is not proof of feature absence.

In 1.0.4 helper 0x4200d0aa and 04.x bridge region 0x420153e8 onward, two byte-sized temperature baselines and a 64-bit timestamp are captured. Later paths compare positive temperature changes and time elapsed, with small integer comparison values including 3 and 2, and set shared state words to 1 or 2. This corroborates timed temperature-change supervision; state labels, relationship to hardware recognition, fault semantics and exact accepted physical temperature rise remain OPEN. In selected paths both request bytes are cleared and state-update callbacks invoked. In 1.0.4 the second timer helper 0x4200d2bc checks a request byte and a previously set condition before its 59999 comparison; 04.x helper 0x42015124 has analogous request/state/timestamp gating and clears both IRQ-visible requests when its elapsed branch is taken. These are conditional software paths, not universal shutdown deadlines.

15 and 79 numeric temperature comparisons were located in later windows; exact contexts examined in 1.0.4 and 04.x only. No thresholds, timer values, or vendor control parameters approved as production requirements. No claim that 12/60 s are safe response times.

## THM-CTL-003 — 04.x event-driven policy and bridge separation

App task at 0x42008f6e calls target 0x420e61a0 at 0x4200900c with bit mask 1, clear-on-exit 1, wait-all 0, timeout 200 ticks. The target materializes xEventGroupWaitBits, event_groups.c and multiple assertions. Public [FreeRTOS event group API](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/include/freertos/event_groups.h) corroborates argument semantics. Nominal 200 ms maximum blocking argument from THM-RE-021; events may wake earlier, and scheduler/other work can delay execution. A separate conditional vTaskDelay(5) call is at 0x420092de. Do not conflate this with fixed polling or guaranteed deadlines.

App task distinguishes ordinal modes 1, 2 and 3, with a separate default branch and a timer-related path in mode 3. It writes two intermediate policy request bytes (0x3fc9dce8 / 0x3fc9dce7); their getters 0x42008bf0 / 0x42008bfa are called by bridge 0x4201528e, itself called at 0x4200918a. The bridge reads the two sensor status fields, handles additional state, and writes IRQ-visible request bytes. A mode-related indicator output and state notification are processed separately. Do not assign user-facing mode labels from numeric ordinals alone. The observed 0x0ff0000f instructions in the app region decode as RISC-V FENCE with iorw predecessor/successor masks, indicating ordering barriers around selected state accesses, not proof of atomicity or full concurrency correctness.

## THM-CTL-004 — fault path and independent acceptance boundaries

In 1.0.4 status fields at offsets 2/3 are read and a nonzero branch clears a separate enable-like byte and calls state update functions. In 04.x bridge similar reads lead to calls and state clearing. Both paths include additional conditions; a zero request can be observed in selected later branches but all fault-to-load paths are not resolved. Do not assert every fault immediately shuts off both loads. The only physical output update evidence is static GPIO reachability, with external-event dependence documented earlier.

Independent THERMION design requirements to evaluate: separate policy intent, validated thermal control, and actuator application; reject invalid/stale sensor data; ensure loss of event source or Flash access cannot leave heating enabled; require deterministic safe output state and measured shutdown behavior; verify physical independent cutoff and stuck-switch safety. Define control gains/limits/timeouts from independent engineering and isolated measurements, not observed vendor values. No physical P0 gate closed. No full decompilation, HIL, build, flash or energized target. No other firmware project consulted in this analysis. C++23 remains owner-selected; no SDK/language policy changed.

**Stage 58 follow-up:** [THM-FAULT-001–004](thermal-fault-routing.md) corroborates selected conditional policy disable, separate notification masks and logical request-clear paths. Universal persistent latch, re-arm rules and physical output timing remain OPEN.
