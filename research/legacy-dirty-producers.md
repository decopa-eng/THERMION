# Stage 81 — Legacy persistence producer inventory and expiry attribution correction

Ajan 00 / 2026-12-24. Official primary images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](legacy-dirty-producer-evidence.json). Selected static observations only.

## THM-NVS-024 — Bounded producer inventory

Mixed-width linear IROM/IRAM scan includes JAL, compressed J/CALL and adjacent AUIPC/JALR transfers. Each selected transfer to the Stage 80 dirty setter is immediately preceded by a literal into the first argument register. Not complete CFG, path-sensitive dataflow or runtime reachability.

| Version | Direct sites | Literal 8 | Literal 72 | Mode-bit sites |
|---|---:|---:|---:|---:|
| 1.0.1 | 26 | 11 | 0 | 11 |
| 1.0.2 | 28 | 11 | 0 | 11 |
| 1.0.3 | 31 | 11 | 1 | 12 |
| 1.0.4 | 40 | 18 | 1 | 19 |
| 1.0.5 | 33 | 11 | 1 | 12 |
| Total | 158 | 62 | 3 | 65 |

Combined 72 is 8 OR 64, present in 1.0.3–1.0.5. Bit 8 selects the mode-record write; 64 belongs to the previously identified restart/action path. No ordering or durable success inferred.

## THM-FAULT-022 — Distinct immediate fault and expiry paths

Stage 79 selected sensor-fault branch invokes two flag setters, with report consumers resolved in Stage 80. The provisional Stage 74 evidence keys dirty_call/dirty_target actually refer to the first reporting flag setter in all five images, not the NVS dirty setter. The selected expiry suffix calls that helper and transfers to its local continuation. No direct dirty request in that suffix. This supersedes the provisional attribution, retaining historical checker input. Neither selected immediate path proves that the event is never persisted; indirect coupling and other writers remain possible.

## THM-NVS-025 — Separate ownership

All five images contain an explicit live-record byte-zero store followed by literal-8 dirty request, distinct from the selected fault clear and expiry reporting route. Some explicit paths invoke the first report setter before requesting persistence; 1.0.5 includes a separate helper doing both. Report flags do not equal persistence request or durable commit. The selected worker clears bit 8 before writing and does not immediately test the wrapper result (Stage 80). Independent acceptance must separate inhibition, report projection, persistence request, durable acknowledgment, retry/coalescing and deliberate re-arm. No adopted vendor layouts, executable bytes, disassembly, production policy, hardware operation or P0 closure.

Host-only replay checks histogram, exact mode-bit inventory, fault/expiry targets and selected live-record linkage. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51536304511](https://github.com/decopa-eng/THERMION/actions/runs/51536304511), job 159274321925, exact commit 6482b2e2ae33262270b691554bc98f3608c8427d. Success; 20/20 new selected static groups and all 37 prior PASS summary lines verified. [CI result](agent00-stage81-ci-result.json). No actual persistence or physical acceptance.
