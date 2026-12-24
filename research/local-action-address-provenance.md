# Stage 72 — Bounded control-flow address provenance

Ajan 00 / 2026-12-24. Official 04.00.00.02 application image at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](local-action-address-provenance-evidence.json). Targeted methodology extension of Stage 71 and Stage 60; no vendor code, disassembly or firmware bytes published.

## THM-UI-016 — New search hypothesis and boundary

An adjacent materialization or linear call-reset screen can miss an address held in a callee-preserved register. Independently walk a single tracked register from each full-width LUI/AUIPC seed whose value is within 8192 bytes of either selected interval: the record storage span and the five-word control/state span. Follow both conditional successors, direct jumps, supported immediate/copy operations and standard ABI-preserved registers across call fallthrough. Limit each walk to 96 steps and deduplicate states within each seed. No memory-loaded pointers, indirect targets, stack spill recovery, general multi-register arithmetic or feasibility proof. This is a bounded candidate screen, not a full control-flow graph or complete decoder.

The first analyst pass enumerated 357,562 mixed-width instruction candidates, 2,685 seeds, 82,238 visited per-seed states and 570 arrivals at the step limit. These are analysis counters, not coverage percentages, independent discoveries or executed instructions.

## THM-UI-017 — Selected hits and method validation

| Site | Kind | Address | Seed |
|---|---|---|---|
| 0x42007e8a | address | 0x3fc9dc9c | 0x42007e84 |
| 0x42007ecc | store | 0x3fc9dca0 | 0x42007ec8 |
| 0x42007f12 | load | 0x3fc9dc94 | 0x42007f06 |
| 0x42007f50 | load | 0x3fc9dc90 | 0x42007f4c |
| 0x42007f58 | address | 0x3fc94794 | 0x42007f54 |
| 0x42007f5e | store | 0x3fc9dc90 | 0x42007f4c |
| 0x42007f68 | load | 0x3fc9dc98 | 0x42007f64 |
| 0x42007f8a | store | 0x3fc9dc94 | 0x42007f06 |

The two additional hits relative to the linear call-reset comparison are the already locally corroborated depth load and publication store. Both trace back to a callee-preserved register holding a page base before the selected critical-section call. This establishes that the broader method can recover known references missed by the simpler screen. It does not discover a new consumer. Two of the eight hits are address materializations; six are selected memory accesses. The existing insertion and startup containment evidence remains unchanged.

## THM-FAULT-014 — Notification and consumer limits

No additional candidate consumer or clear was produced by this bounded walk. A negative result is explicitly conditional on the decoder, seed set, ABI assumption and step bound. Do not infer that the record is dead, a notification is never consumed, or actual event loss occurs. The notification producer and adjacent word remain separate from the record-depth and head candidate. Further scans using the same assumptions have diminishing value; a genuinely new pointer/indirect-call hypothesis or authorized independent runtime evidence is required.

Host replay independently verifies the selected hit inventory and walk counters. Neither replay nor the analyst scan executes the original image. No production queue layout or behavior adopted. No device execution, physical P0 closure or deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51522157064](https://github.com/decopa-eng/THERMION/actions/runs/51522157064), job 159228284169, exact commit a78250147a4aabd4bd778644f510e4f1128d73a9. Completed successfully; 8/8 selected hits, 1/1 bounded inventory and all prior regression groups passed. [CI result](agent00-stage72-ci-result.json). No actual consumer or physical verification.
