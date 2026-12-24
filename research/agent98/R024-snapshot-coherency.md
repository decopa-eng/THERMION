# THERMION — Agent 98 R024 | Snapshot coherency, sequence wrap and buffer reuse

**Date:** 2026-12-24  
**Baseline:** [fb25fab8028cf313a497888e9c862133f3557de6](https://github.com/decopa-eng/THERMION/tree/fb25fab8028cf313a497888e9c862133f3557de6)  
**Status:** ORIGINAL ABSTRACT INTERLEAVING EVIDENCE COMPLETE / ACTUAL CONCURRENCY AND PRODUCT ACCEPTANCE OPEN

## 1. Scope and nonduplication

Agent 00 Stage 57 established selected static publication observations: separate field updates, a loop timestamp that may advance without a fresh sample, and abstract role/gate combinations. Agent 99 R005 covers lifetime and ownership. R002 covers epoch ambiguity; R017 measured platform dependencies of compiler atomic helpers. R024 adds a different question: can a validation token repeat during a reader's multi-field observation, and can more than one writer invalidate an apparently stable even counter? No OEM algorithm, record layout or code is adopted. No new OEM decompilation.

## 2. Public contracts and distinction between model and language

The [C++ draft data-race clause](https://eel.is/c++draft/intro.races) makes unsynchronized conflicting accesses with at least one non-atomic operation undefined behavior in the applicable concurrent-thread case. Rejecting a previously read value after the fact does not legalize such accesses. The [WG21 P1478R8 proposal](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p1478r8.html) discusses the atomic payload requirement in sequence-counter patterns; it is a proposal reference, not evidence of an available C++23 API. Volatile or a lone counter does not independently prove a race-free payload or object lifetime.

Pinned SDK contract sources:

- [components/freertos/FreeRTOS-Kernel/include/freertos/queue.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/queue.h) — blob 2b131bc2f9b4578e1b219fbf101aaa09789aa5fe, selected lines 108,172,478–492,993–1018.
- [components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h) — blob 3228e979fed969c0ea6cbfe97d1e16489eb37240, selected lines 376.
- [components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h) — blob 462fd852e6dba6f216e12fdf85b4d622b4465956, selected lines 506–547.

The queue interface copies configured item bytes, rather than implicitly retaining a reference to the item. A copied pointer still does not copy the pointee. The documented overwrite operation is intended for a one-item queue and has a separate ISR variant. Ordinary semaphore give has a different ISR contract. The RISC-V critical-section macros differ across SDK multicore/unicore configuration paths. These facts identify candidate synchronization/ownership questions; they do not establish latency, task/ISR safety, lock selection or a specific product publication implementation. Do not infer that copying a queue item from an independently mutating source creates a coherent source snapshot.

## 3. Executed bounded model

The original [model](R024-snapshot-model.js) was executed as JavaScript, with receipt in [R024-evidence.json](R024-evidence.json). It explores **sequential interleavings of indivisible abstract steps**, not real C++ shared accesses, weak memory, hardware interrupts or FreeRTOS execution. Values are invented generation labels, initial fields both zero. Coherent means only equality of the two field labels; it does not mean valid, current, complete, or authorized.

### Sequence family

One ordered writer performs four steps per publication: increment sequence, write field A, write field B, increment sequence. The reader performs four steps: first sequence read, A read, B read, second sequence read. Exhaustively enumerate every relative interleaving preserving writer and reader local order, for one through four publications. Counter modulus zero means no wrap in the model; moduli 2/4/8/16 are deliberately tiny counterexamples, not product widths. Three policies are considered: even and equal sequence observations, equal only (without the even condition), and no validation. Equal-only and no-validation cases are run only without wrap. A reader that rejects is not retried; no progress or deadline proof.

### Two-slot family

One ordered writer alternates between two slots: write A to next slot, write B to next slot, then publish its index. The reader captures the active index, reads A and B from that captured slot, and reads the active index again. Compare accepting without checking the ending index to requiring equality. No reader reservation, writer exclusion or buffer reclamation protocol is present. This is a deliberate incomplete design model, not an implementation recommendation.

### Four-publication results

| Family | Counter modulus | Policy | Interleavings | Accepted | Accepted mixed | Rejected |
|---|---|---|---:|---:|---:|---:|
| sequence | unbounded | even_equal | 4845 | 5 | 0 | 4840 |
| sequence | 2 | even_equal | 4845 | 535 | 300 | 4310 |
| sequence | 4 | even_equal | 4845 | 293 | 170 | 4552 |
| sequence | 8 | even_equal | 4845 | 158 | 104 | 4687 |
| sequence | 16 | even_equal | 4845 | 5 | 0 | 4840 |
| sequence | unbounded | equal_only | 4845 | 65 | 20 | 4780 |
| sequence | unbounded | no_validation | 4845 | 4845 | 2413 | 0 |
| two_slots | n/a | index_once | 1820 | 1820 | 603 | 0 |
| two_slots | n/a | index_recheck | 1820 | 876 | 315 | 944 |

Across all 36 single-writer policy/length profiles: 56170 evaluations, 13021 accepted, 5466 accepted mixed, 43149 rejected. These aggregate counts deliberately include re-evaluation of the same schedules under different policies; they are not independent tests, probabilities or field-failure rates. Exact per-profile partitions and first witnesses are preserved.

No mixed acceptance occurs with the single-writer even-and-equal policy when the model cannot complete a counter cycle during the reader interval. With wrap, equality alone no longer proves unchanged publication. Four publications with modulus 8 produce 104 mixed acceptances. Equal-only without wrap also accepts mixed observations during an odd counter value. For two slots, even checking the index twice admits 21 mixed cases with two publications and 315 with four. The writer can reuse a captured slot before the reader finishes; a repeated index is not a lifetime proof.

A symbolic bound: with an even power-of-two counter of width b and two increments per completed publication, the same even token recurs after 2^(b-1) complete publications. A future design would need an independent maximum separation/advance bound and writer serialization, along with race-free data accesses. This arithmetic is not a selected counter width, deadline or correctness proof beyond the abstract model.

## 4. Additional two-writer counterexample

The second executed function enumerates every interleaving of two writers (each four steps, distinct labels A=1 and B=2) and one four-step reader. Each writer increments the same abstract unbounded sequence at start/end. No writer serialization. Both writers can be active simultaneously and make the sequence even despite neither being finished.

| Observation | Count |
|---|---:|
| Schedules | 34650 |
| Accepted by even-and-equal test | 2894 |
| Accepted mixed labels | 1482 |
| Accepted while a writer active at an endpoint | 2752 |
| Rejected | 31756 |

First mixed witness: {"trace":"AAABBRRRBRAB","lo":2,"hi":2,"x":2,"y":1,"activeAtStart":2,"activeAtEnd":2}. This is an exact abstract schedule, not a real race reproduction. Equal field labels can still be uncommitted; the accepted-active count overlaps other categories. A single-writer proof cannot be generalized to multiple producers.

## 5. Independent acceptance questions

- Establish all producers, ISR/task contexts, ownership, lifecycle and writer serialization; do not treat a sequence number or index as a replacement for a memory-model proof.
- Require race-free representation and access; determine actual compiler/SDK atomic providers and timing independently.
- Prove counter advance bounds, reader completion and safe buffer reuse, including delayed readers, restarts and interrupted publication. A rejected read needs an independently bounded handling policy, not indefinite spinning.
- Keep coherence, source provenance, successful capture age, generation, validity and authorization separate. Neither equality of field generations nor queue reception certifies a current physical observation.
- Compare independently qualified copy/queue, ownership or critical-section alternatives only under actual target and physical evidence. No synchronization implementation or production flag selected.

Total 90820 abstract schedule-policy evaluations, no actual device concurrency, target firmware, physical validation or new OEM decompilation. No standards/certification survey, deployment or P0 closure. Independent Clean-Room Firmware remains mandatory.
