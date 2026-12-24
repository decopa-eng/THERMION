# THM-A02-R004 — ESP32-C3 / Panda Breath GPIO evidence audit
24/12/2026 | Ajan 02 | Independent clean-room research, not a board-support configuration.

## Evidence boundary
Owner requested particular depth on pins and authorized standard free GitHub runners if necessary. Baseline THERMION main 9c5182d485f24efaa15cb01914c27e2587e7e98b, tree bb04a5fed4fba9292eb4e0f116107d1c6732ae7f (complete). Agent 00 primary-image records are cited as prior static analysis, not independently repeated decoding. Agent 01 printer scope unchanged. No production source, GPIO init sequence, external code, LUT, vendor binary or disassembly imported. No GPIO access, target build, live test, flash, eFuse change or mains operation.

### Sources
- P1 [observations](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/observations.md), THM-RE-005/010/011.
- P2 [IRQ persistence](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/irq-persistence-cross-version.md), THM-IRQ-001–003.
- P3 [IRQ timing](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/irq-timing-cross-version.md), THM-IRQ-004–006.
- P4 [button/mode](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/button-mode-cross-version.md), THM-UI-001–004.
- P5 [sensor freshness](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/sensor-status-freshness.md), THM-SENS-001–004.
- P6 [thermal timing](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/stage-07-thermal-timing.md), THM-RE-016.
- P7 [thermal control](https://github.com/decopa-eng/THERMION/blob/9c5182d485f24efaa15cb01914c27e2587e7e98b/research/thermal-control-cross-version.md), THM-CTL-001/004.
- D1 [DragonBreath hardware report](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/docs/HARDWARE.md), blob 2f885f0a8b3c8900145bb036a610bc883c2730f3. Third-party claimed hardware observations, not our measurement.
- D2 [floating reference report](https://github.com/plastikman/DragonBreath/pull/31), [swapped sensors](https://github.com/plastikman/DragonBreath/issues/116), [mapping report](https://github.com/plastikman/DragonBreath/issues/129). Prior R001–R003 evidence.
- E1 [ESP-IDF 6.1.1 ADC mapping header](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/soc/esp32c3/include/soc/adc_channel.h), blob 644c38c04e4059b7a04d7b2f80e9174b439b2977, lines 9–21.
- E2 [ESP-IDF 6.1.1 SoC capabilities](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/soc/esp32c3/include/soc/soc_caps.h), blob 95f472f90e692a1e1d8e55db3533e3c87f1f09f9, lines 100–103 and 165–187.
- E3 [Espressif C3 hardware guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html), sections Strapping Pins, IO MUX Pin Functions, Power-Up Glitches on Pins, ADC, USB; mutable HTML retrieved 24/12/2026.
- E4 [ESP-IDF C3 GPIO guide v6.1.1](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/gpio.html), GPIO Summary and IO Configuration, retrieved 24/12/2026.
- O1 [official Panda Breath tree](https://api.github.com/repos/bigtreetech/Panda_Breath/git/trees/2b9596864c24d57048f6ae2f8554dceb617c3241?recursive=1), 115 entries, not truncated. Mechanical STEP files include V1.0 and V1.1 mockups, not electrical netlists. Filename inventory found no obvious schematic/PCB layout/PDF in the filtered tree; no proof of absence in other sources or mechanical files.

## Complete 22-GPIO reconciliation
All numbers below are GPIO IDs, not chip/package/module pad numbers. E1/E2 confirm chip-level capacity, not accessible module pads. P evidence is STATIC for firmware behavior only. D1 claims are secondary. Board role and physical polarity remain OPEN unless independently verified later. Do not treat table as authorization to drive any pin.

| GPIO | Primary firmware evidence | Third-party reported role | Chip-level competing function / audit |
|---:|---|---|---|
| 0 | ADC channel 0, P1/P5 | chamber NTC candidate | ADC1_CH0 / RTC; role routing can change in 04.x |
| 1 | ADC channel 1, P1/P5 | PTC NTC candidate | ADC1_CH1 / RTC; role routing can change in 04.x |
| 2 | mode-3 input event, P4 | Dry button | strap; ADC1_CH2; reset behavior distinct from runtime active-low |
| 3 | IRQ-visible output edge 6/6, P2 | fan drive reported | ADC1_CH3; physical load and polarity not confirmed |
| 4 | mode-3 indicator output 6/6, P4 | Dry LED | ADC1_CH4 / pad JTAG MTMS |
| 5 | mode-2 indicator output 6/6, P4 | On LED | ADC2_CH0 / pad JTAG MTDI |
| 6 | mode-1 indicator output 6/6, P4 | Auto LED | pad JTAG MTCK, startup glitch and reset pull dependent on eFuse |
| 7 | input/IRQ registration 6/6, P2/P3 | mains-event input reported | pad JTAG MTDO, startup glitch; physical source unknown |
| 8 | mode-1 input event, P4 | Auto button | strap; SPI-boot selection does not require HIGH here when GPIO9 high |
| 9 | disable and separate event path, P4 | Power button | strap; ROM boot selection; not a hardware emergency disconnect |
| 10 | mode-2 input event, P4 | On button | non-strap in E3; startup glitch; alternate SPI function |
| 11 | no assigned product role established in selected reports | none | VDD_SPI-related mux; availability not established, not free GPIO |
| 12 | no product role established | none | flash-related, reserve |
| 13 | same | none | flash-related, reserve |
| 14 | same | none | flash-related, reserve |
| 15 | same | none | flash-related, reserve |
| 16 | same | none | flash-related, reserve |
| 17 | same | none | flash-related, reserve |
| 18 | IRQ-visible output edge 6/6; 04.x zero-level initialization, P1/P2/P7 | heater SSR candidate, D1 labels inferred | default USB D−; documented startup high pulse; critical physical hazard |
| 19 | reference-selection input, P1/P6 | resistor variant candidate | default USB D+; startup USB pull and transitions may affect identification |
| 20 | primary role not established in selected records | UART RX reported | U0RXD / startup glitch; bridge topology unverified |
| 21 | mode-0 output 6/6 plus separate path, P4 | power LED / UART TX shared, D1 | default U0TXD; ROM/boot/application console may conflict; LED role not physical proof |

15 pins with at least one candidate role (including GPIO20 secondary-only), six reserved flash-related IDs, one unresolved VDD_SPI-related ID. Not 15 verified electrical connections.

## Key corrections and 12 independent findings
| ID | Priority | Evidence / consequence | Verification direction |
|---|---|---|---|
| PIN-01 | P0 | E3 lists GPIO18 power-up high pulse with typical 50 us duration. Combined with P2 and D1 this is a concrete pre-application hazard candidate. Typical duration is not guaranteed maximum or proof that SSR activates. | Qualified isolated observation of actual switch-input waveform and load isolation, cold/warm/ROM/brownout/partial power. No software-only claim. |
| PIN-02 | P0 | GPIO18/19 default USB PHY roles overlap load and board-ID candidates. E3 describes D+ startup transitions and pull behavior. | Prove exclusive lifecycle ownership and safe physical states before software runs; no native USB product diagnostic profile admitted. |
| PIN-03 | P0 | D1 overgeneralizes strap buttons: E3 says GPIO8 may be either level in documented SPI boot when GPIO9 high, GPIO2 is recommended high for glitches but not actual mode selector. GPIO9 low with GPIO8 high corresponds to joint download boot. | Document all eight sampled strap combinations; ambiguous states remain unknown. Do not infer button-held behavior without board pulls/eFuses and measurements. |
| PIN-04 | P0 | E3 GPIO3 reset input/high impedance; GPIO18 reset/USB behavior differs. P1 records application zero-level calls, which do not guarantee safe electrical off or reset behavior. | Establish external pull, driver polarity and safe default independently, including disconnected MCU, USB-only and asymmetric power. |
| PIN-05 | P0 | P3 classifies GPIO7 timing compatible with full-cycle frequency but no physical waveform proof. D1 reports zero-cross detector. Missing events could leave an event-mediated output unchanged. | Require independent verified shutdown path and actual end-to-end latency; distinguish event lost, extra, delayed and stuck. Never assume a later edge will arrive. |
| PIN-06 | P0 | P3 finds potentially uninitialized pull-down field in five 1.x local GPIO7 setup sequences, 04.x explicitly zero; this is not established hardware failure. | Full explicit configuration, check all SDK results, fail closed on initialization failure; verify target pin state and isolation. |
| PIN-07 | P0 | GPIO19 shared USB and reported board-identification uncertainty; D2 reports common cold bias and cold/warm reset dependence. | Identity ambiguity inhibits heat; no inferred resistor fallback, physical rail and resistance measured independently. |
| PIN-08 | P0 | E1 confirms ADC1_CH0/1 silicon mapping; P5 proves 04.x conditional logical role swap. P1's fixed physical labels are not universal. | Separate physical channel, logical role, calibrated sample validity and per-channel age. Validate both sensors without energizing the heater. |
| PIN-09 | P1 | GPIO4–7 alternate pad JTAG signals; GPIO6 reset pull depends on JTAG-related eFuse in E3; GPIO6/7 startup pulses also documented. | Exclude external pad JTAG from candidate product pin ownership; read actual chip state only in an authorized qualified future session; no eFuse writes. |
| PIN-10 | P1 | GPIO21 ROM UART TX conflicts with mode-0 output candidate; D1 reports shared LED. GPIO20 UART RX reported, not primary-confirmed; E3 notes startup glitch. | Separate diagnostic UART and indicator ownership in design review; verify bridge, boot logs, reset and electrical effect before enabling console. |
| PIN-11 | P0 | E2 all-22 GPIO capability mask is silicon capability, not permission; GPIO11 VDD_SPI-related and GPIO12–17 flash-associated. | Deny reassignment until exact module and flash topology verified; pin metadata must distinguish silicon support from board authorization. |
| PIN-12 | P0 | D1 third-party component list and board-revision mapping are not official electrical schematics; O1 only locates mechanical mockups. | Require physical PCB revision, traced nets, qualified power-off continuity evidence and isolated measurement of both load paths and independent protector. No fan modulation or hardware changes authorized. |

## Executed abstract checks
[Original model](pin-audit-model.js) commit f2eaa4c26824f89b7612e90c65206da3b3d9445c; [results](pin-audit-results.json) commit 92c75284bffaf054555be49e8ac80cd0b36aaa62. V8 isolate executed the same run function serialized to the standalone JS file. Five consistency checks PASS:
- inventory: 22 distinct GPIO IDs, chip function group overlaps listed;
- strap: eight ideal sampled digital combinations (4 SPI, 2 joint download, 2 unspecified); excludes physical glitches, actual eFuse/strap circuit and undocumented cases;
- reset ambiguity: 60 abstract combinations across five phases, three polarity classes and four level classes; 10 active-level witnesses, 40 unknown, 10 opposite-level cases. Not measured GPIO states or failure probabilities;
- ownership: 225 ordered candidate pairs, 15 same-pin collisions;
- event dependence: eight Boolean combinations, one witness of request-off while previously on and no event; does not prove vendor runtime stays on.

Total 301 enumerated combinations plus inventory, five checks, not 301 firmware tests. No external dependency, runner or target needed for this model. Standalone Node reproduction command: node research/agent02/pin-audit-model.js (Node not executed separately). No CI result claimed. Standard free hosted runner remains authorized for later needed host/compile-only work.

## Handoff / closure boundaries
R004 adds 12 follow-up records to 41 previous records (53 cumulative, overlapping findings not 53 unique defects). Static chip/pin audit complete for all 22 IDs. Physical board net mapping, module pad mapping, actual polarity, independent cutout, reset and ROM behavior, zero-cross source, GPIO19 reference circuit, board variants and exact safe timing remain OPEN. THM-OPEN-001–004/005/007/009 retain their existing gates. Next independent task: official module-pad document cross-check and board-revision evidence inventory, then exact SDK GPIO/ADC/interrupt API and host/compile-only tests without target actuator backend; coordinate with Agent 00 to avoid duplicate primary decoding. No production pin map or release admitted.
