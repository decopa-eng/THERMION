# Stage 99 — Target C++23 thread-local storage object experiment

Agent 00 / 2026-12-24. Baseline 2d6c2f87ec6dafd149d2b31ffc7230b67ba90d3c. Extends Stage 97 and Stage 98. Exact SDK pin 051e4c4eb20346e043cdd47bc388fde75ff8af63. Original research-only fixture, no OEM or replacement implementation, no actuator interface, no final executable, no deployment.

## Coordination and residual question

Agent 02 [R026](agent02/components-r026.md) already demonstrates official component archive feasibility and effective C++23/Picolibc flags; [R022](agent02/libc-r022.md) demonstrates explicit libc partial link only. Agent 98 [R056](agent98/R056-optimization-closeout.md) closes the bounded optimization desk phase, with product/runtime acceptance open. Do not duplicate these experiments or add their counts to Agent 00's 7473 historical verified cases. Remaining distinct question: what target object evidence differentiates language TLS data, zero storage, dynamic initialization and destructor registration? Stage 97 established public SDK rounding and initial-frame contracts, not actual linked TLS extents.

## New experiment design

Five independently authored profiles: ordinary global baseline, zero TLS, constant initialized TLS, combined zero and initialized TLS, and dynamically initialized TLS with a nontrivial destructor. Each uses one original translation unit and exact generated C++23 SDK command. Pinned official SDK container and generated Picolibc config required. The runner verifies ELF32 ET_REL RISC-V with zero entry and program headers, collects allocated sections (including SHF_TLS), symbol/relocation tables, undefined symbols, object SHA256 and optional compiler stack-usage reports. Explicit arithmetic expectations for the first four profiles: initialized/zero TLS bytes 0/0, 0/4, 4/0, 4/4. Dynamic profile intentionally leaves external seed/sink unresolved; report actual compiler/runtime dependency symbols rather than hard-coding an ABI provider. These are pre-execution hypotheses, not observed results.

[Original fixture](../tools/agent00_tls_probe.cpp), [checker](../tools/verify_agent00_target_tls.py), [free runner workflow](../.github/workflows/agent00-stage99-tls.yml). No executable link, target operation, or actual task creation. This experiment does not prove final image TLS layout, destructor execution on task termination, total C++ runtime RAM, safe stack minima, or product memory savings. Those require a separately approved independent target build, actual map, lifetime and fault evidence. Do not alter SDK protections or remove language features solely from object sizes.

## Status

Workflow registered; actual runner result must be read and recorded separately. All physical P0 gates open. Independent Clean-Room Firmware mandatory.

## Verified runner result (24 December 2026)

Corrected [run 51571791195](https://github.com/decopa-eng/THERMION/actions/runs/51571791195), job 159392016720, head 1095cec2ce863ce233ef33b31d7d952d1c9d03d5, SUCCESS. Full job log confirms Picolibc generated config and all five profile completion markers, ET_REL checker PASS. [Structured actual evidence](agent00-stage99-tls-ci-result.json).

| Profile | Executable input section bytes | Initialized TLS | Zero TLS | Undefined symbols |
|---|---:|---:|---:|---|
| global | 10 | 0 | 0 | None |
| zero_tls | 20 | 0 | 4 | None |
| constinit_tls | 14 | 4 | 0 | None |
| both_tls | 28 | 4 | 4 | None |
| dynamic_tls | 118 | 0 | 5 | __cxa_thread_atexit, __dso_handle, witness_seed, witness_sink |

Dynamic profile has 4-byte object plus 1-byte TLS guard; its destructor, initializer and witness executable input sections are 10, 76 and 32 bytes. Compiler stack-usage reports 16 bytes for initializer and witness individually and zero for destructor. These are local function frame reports, not additive peak call-chain evidence, and exclude provider frames. Zero TLS fixture performs a read/write increment while initialized TLS and global fixtures read; differences are not matched operation performance comparisons. Five profiles passed, tracked separately from the 7,477 historical static/abstract records. No final link, runtime provider proof, physical measurement or savings.
