# Stage 11 — resolved PC-relative calls, task decomposition, and ROM cross-check

Date: 2026-12-24. Six official Panda_Breath images re-read at the manifest source snapshot, with expected connector Git blob identities and ESP XOR. Existing IRQ, persistence and thermal-control records preserved. No physical action or implementation transfer. [CFG evidence](stage-11-resolved-cfg.json), [button callees](stage-11-button-callees.json), [ROM and resource accounting](stage-11-rom-resources.json).

## THM-RE-CFG-011 — adjacent AUIPC/JALR resolution
Four registered entry roles per firmware, 24 bounded walks. Windows: temp 1024 B, policy and button 2048 B, IRQ 512 B. Adjacent AUIPC/JALR pair treated as one instruction unit; direct targets computed. Calls assumed to return and not descended. Conditional edges both followed; unresolved indirect jumps and tail candidates stop. Eight synthetic decoder checks passed. No full opcode legality, full function boundaries, interprocedural or runtime proof. Counts are per-walk (not necessarily distinct global locations).

| Firmware | Temperature units / calls | Policy units / calls | Button units / calls | IRQ units / calls |
|---|---:|---:|---:|---:|
| 1.0.1 | 11 / 7 | 115 / 13 | 325 / 45 | 70 / 3 |
| 1.0.2 | 11 / 7 | 103 / 11 | 337 / 47 | 70 / 3 |
| 1.0.3 | 11 / 7 | 103 / 11 | 377 / 47 | 70 / 3 |
| 1.0.4 | 11 / 7 | 103 / 11 | 377 / 47 | 70 / 3 |
| 1.0.5 | 11 / 7 | 89 / 11 | 9 / 4 | 70 / 3 |
| 04.00.00.02 | 246 / 34 | 384 / 30 | 144 / 27 | 69 / 3 |

Totals: 3186 decoded units, 391 resolved callsite candidates, 65 adjacent PC-relative call pairs, 19 calls to prior vTaskDelay anchors, 20 unresolved indirect-call candidates, 0 overlapping halfword observations within individual walks, 1 outside-window successor observations. A 1.x temp task has seven resolved calls and one delay site in each version; 04.x temperature entry has 34 resolved callsites and two delay sites. Counts are static, not execution rates, timing, complexity or safety measures. The 04.x app role is not identical in scope to 1.x ptc_task. Presumed returning calls can overestimate reachability.

## THM-RE-CFG-012 — structural prefix comparison
32 linear decoded units per registered entry, coarse opcode classes with operands/immediates discarded. Edit distance zero means the coarse tokens match, not equivalence. The linear prefix can extend into adjacent code if the function is short; use only as a neighborhood metric.

| Pair | Temperature | Policy | Button | IRQ | IRQ setup |
|---|---:|---:|---:|---:|---:|
| 1.0.1 → 1.0.2 | 0 | 11 | 0 | 0 | 0 |
| 1.0.2 → 1.0.3 | 0 | 0 | 0 | 0 | 0 |
| 1.0.3 → 1.0.4 | 0 | 0 | 0 | 0 | 0 |
| 1.0.4 → 1.0.5 | 0 | 10 | 28 | 0 | 0 |
| 1.0.5 → 04.00.00.02 | 31 | 27 | 30 | 14 | 24 |

All four adjacent 1.x comparisons have identical coarse temperature, IRQ and IRQ setup prefixes, even though raw halfwords differ. This supports structural continuity of these neighborhoods but not semantic identity or timing invariance. 04.x is substantially different in this metric.

## THM-RE-CFG-013 — 1.0.5 button-task decomposition
The registered button entry contains nine reachable units and four callsites including delay. The three non-delay targets were expanded independently in 2048-byte bounded windows. Each has a return path and further calls.

| Callee | Units | Direct calls | Indirect call candidates | Branch candidates |
|---|---:|---:|---:|---:|
| 0x4200eb42 | 36 | 10 | 0 | 0 |
| 0x4200e63c | 120 | 10 | 4 | 5 |
| 0x4200ea0c | 74 | 12 | 0 | 4 |

This is evidence of delegation to separate callable routines, not proof of which legacy button functions were retained or moved. No complete feature parity, runtime button action or physical GPIO assignment. Do not sum independently walked windows as unique global code.

## THM-RE-CFG-014 — external ROM call reconciliation
Of 391 resolved callsite candidates, 368 target mapped executable image segments and 23 target symbols at addresses documented by matching SDK ROM linker scripts. 0 remain unmapped/unresolved among these direct callsite candidates; 20 indirect-call candidates remain outside this metric. Symbol matches do not prove runtime semantics, register argument values or physical safety. Official linker files read for both SDK tags; source blob IDs in structured evidence.

| ROM symbol | Address |
|---|---|
| memset | 0x40000354 |
| memcpy | 0x40000358 |
| __divdi3 | 0x400007b4 |
| __divsf3 | 0x400007bc |
| __fixunssfsi | 0x400007f0 |
| __floatsisf | 0x40000800 |
| __mulsf3 | 0x40000854 |
| __subsf3 | 0x40000898 |
| __udivdi3 | 0x400008ac |

## THM-RE-RES-011 — file-backed resource accounting
Group the prior verified 36 segment maps by ESP32-C3 address ranges. These are file-backed segment lengths only, not runtime heap, BSS, stack, occupied physical RAM or free memory. IRAM and DRAM can share physical SRAM; do not treat the sum as independent capacity. Overhead includes headers, padding and digest.

| Version | Flash mapped data | Flash mapped executable | IRAM | DRAM | RTC/other | File overhead |
|---|---:|---:|---:|---:|---:|---:|
| 1.0.1 | 202000 | 854152 | 55688 | 11172 | 4 | 120 |
| 1.0.2 | 201624 | 853952 | 55688 | 11172 | 4 | 120 |
| 1.0.3 | 370848 | 880272 | 55756 | 11180 | 4 | 116 |
| 1.0.4 | 393056 | 887540 | 55756 | 11204 | 4 | 120 |
| 1.0.5 | 222632 | 886748 | 55756 | 11204 | 4 | 120 |
| 04.00.00.02 | 199324 | 953976 | 65756 | 14016 | 4 | 108 |

## Boundaries
The analysis was executed in connector JavaScript and evidence written to GitHub; no standalone updated CLI delivered or executed in this stage. Existing stage-09 CLI is still the older direct-only tool, not an implementation of this stage's new walker. No complete decompilation, hardware measurements, deployable firmware, or physical safety closure. The 57-image ancillary corpus and six release-only inaccessible packages remain unchanged; no organization-wide completion claim. Independent clean-room implementation, licensing and all P0 gates remain open.
