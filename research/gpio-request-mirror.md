# Stage 87 — GPIO request application and software-mirror provenance

Agent 00 / 2026-12-24. Six official Panda Breath application images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](gpio-request-mirror-evidence.json). Refines THM-IRQ-002, THM-SENS-004 and Stage 63. No vendor code, binary bytes or disassembly distributed.

## THM-CTL-005 — Post-call request reload, six of six

All six selected GPIO7 callback paths compare the current byte request with a software comparison cache. On difference, they invoke the selected GPIO18 or GPIO3 level wrapper, then reload the same request from RAM and publish the reloaded value into the cache. In the five legacy versions the wrapper forwards its input as the level with a constant pin argument and calls the same driver candidate for both pins within that image. The callback does not locally branch on the returned status before reloading and storing the request. This refines the earlier generic description of cache update: the stored value is a post-call request read, not a saved call argument or independent electrical observation. No actual difference between these two reads, failed driver call, concurrency hazard or physical mismatch demonstrated.

| Version | GPIO18 call / reload | GPIO3 call / reload |
|---|---|---|
| 1.0.1 | 0x40381f6e / 0x40381f76 | 0x40381f88 / 0x40381f90 |
| 1.0.2 | 0x40381f6e / 0x40381f76 | 0x40381f88 / 0x40381f90 |
| 1.0.3 | 0x40381fde / 0x40381fe6 | 0x40381ff8 / 0x40382000 |
| 1.0.4 | 0x40381fde / 0x40381fe6 | 0x40381ff8 / 0x40382000 |
| 1.0.5 | 0x40381fde / 0x40381fe6 | 0x40381ff8 / 0x40382000 |
| 04.00.00.02 | 0x40381908 / 0x4038190c | 0x40381936 / 0x4038193a |

## THM-CTL-006 — Private comparison cache and public mirror are distinct in 04.x

The two selected 04.x callback branches call the directly identified level driver, then store each reloaded request into two distinct byte locations. The private cache pair is used in the next selected callback comparison. The other pair is read by the logical idle helper already identified in Stage 23. These four locations are distinct from the two request bytes. No driver-return test or pad read occurs in the selected post-call sequence. The checked initialization path instead branches on each initial level call result before zeroing the public mirror pair. The startup and callback paths therefore have different selected status handling.

## THM-CTL-007 — Logical idle is not physical confirmation

The existing idle helper reads the two request bytes and two public mirrors, returning true when all four are zero in the selected local path. It does not read the private comparison cache pair in that window. This cross-link establishes where the mirror values originate; they are software values derived from request reloads, not independent verification of de-energization. Stage 23's freshness predicate and OTA guard use this logical idle criterion as part of a larger coordination path. Neither logical idle nor successful register write proves current/voltage, SSR state, fan motion, physical cutoff, or measured shutdown latency. No conclusion of an actual race or failed-off event.

Independent review criteria: distinguish requested state, accepted driver operation, applied-state evidence and independent physical protection; define ownership of a command snapshot and failure handling; validate missing event, failed write, reset and stuck-switch behavior with isolated load-safe hardware. No vendor implementation or numeric safety settings adopted. All physical P0 gates remain open; no device execution or deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host replay verifies two selected callback groups per image and two additional 04.x idle/init groups. CI separately recorded.

**CI execution follow-up:** [run 51547550018](https://github.com/decopa-eng/THERMION/actions/runs/51547550018), job 159311320761, exact commit db279bcac2f96a6a3a42428fe8d551d63d9bf455. Success; 14/14 new selected static groups and all 43 prior PASS summary lines verified. [CI result](agent00-stage87-ci-result.json). No actual driver failure or physical output measured.
