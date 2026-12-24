# Stage 104 — Residual C++ TLS dependency ledger and initialization ordering

Agent 00 / 2026-12-24. Baseline df41871a79fa93b920ebb3ee5f88f2f7928283ac. Extends [Stage 102 actual receipt](agent00-stage102-provider-ci-result.json) and [Stage 103](task-tls-placement-compatibility.md). No new OEM binary decoding or copied implementation. [Structured evidence](task-tls-residual-dependencies-evidence.json).

## 17 unresolved symbols reconciled

Every undefined symbol from the successful explicit one-member ET_REL partial link is assigned exactly once. These are source-level provider candidates, not a final linked symbol map.

| Category | Count | Symbols |
|---|---:|---|
| sdk guard and dso | 4 | `__cxa_guard_abort`, `__cxa_guard_acquire`, `__cxa_guard_release`, `__dso_handle` |
| sdk conditional unwind wrappers | 2 | `_Unwind_Resume`, `__gxx_personality_v0` |
| sdk pthread | 5 | `pthread_getspecific`, `pthread_key_create`, `pthread_key_delete`, `pthread_once`, `pthread_setspecific` |
| gcc cpp allocation candidates | 3 | `_ZSt7nothrow`, `_ZdlPvj`, `_ZnwjRKSt9nothrow_t` |
| libc exit candidate | 1 | `atexit` |
| fixture callbacks | 2 | `witness_seed`, `witness_sink` |

Target SDK pin 051e4c4eb20346e043cdd47bc388fde75ff8af63. Exact GCC pin 0dbf584943ac179894690b389f3a37926bb4cd33.

- [C++ guards](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/cxx_guards.cpp#L113-L225) supplies guard functions and __dso_handle; non-TEE component link policy forces its dummy symbol. First scheduler-active guard preparation may allocate one mutex and one counting semaphore, shared globally; their cost is not a per-TLS-object allocation. Waiting and release depend on task scheduling, no latency bound measured.
- [C++ link policy](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/CMakeLists.txt) conditionally applies unwind/personality wrappers in exceptions-disabled or TEE configuration. [Stub bodies](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/cxx_exception_stubs.cpp#L139-L190) abort for selected unsupported operations. Thus the 378-byte provider's undefined unwind references do not prove full unwinder inclusion in a final image. Exact generated link policy, reachable error paths and retained sections still require a map. No proposal to weaken exception/safety behavior.
- [pthread local storage](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/pthread/pthread_local_storage.c) defines four key/value operations, using a global key list and per-task value list. Key creation allocates one entry; initial value registration can separately allocate a list head and value entry. Lookup costs depend on list lengths. Key deletion removes the key entry, not all tasks' associated values. Distinguish storage cleanup, destructor invocation and logical key ownership.
- GCC new_opnt.cc, del_ops.cc and new_handler.cc contain candidates for nothrow new, sized delete and the nothrow object respectively. new_op.cc and del_op.cc show additional allocation/free dependency contracts; exact archive selection/exception behavior remains open. The atexit provider is not resolved here. Fixture callbacks intentionally remain external. No full-archive extraction or repeated target compile required for these source findings.

## THM-A00-FIND-104-01 — Initialization publication ordering (source/abstract only)

The exact target [pthread_once source](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/pthread/pthread.c#L595-L610) checks arguments, claims initialization using compare-and-set, invokes the callback only for the successful claimant, and then returns. The losing path does not explicitly wait for callback completion. The exact compiler fallback reviewed in Stage 101 uses gthread once to create its TLS cleanup key. Stage 102 actual member references pthread_once and key operations. This is a concrete integration question: can a different caller observe the claimed flag before the initializer publishes its key? The source alone does not establish target reachability, scheduling/preemption, actual race, or user impact.

An independent abstract order model uses first-caller events claim -> init-complete -> return, and second-caller events observe-already-claimed/return -> use. Enumerate all 10 order-preserving interleavings, retain the six in which the designated first caller claims before the second observes. Three allow the abstract second return before completion; one allows abstract use before completion. This is a deliberately small event-order witness, not a probability, firmware execution, real scheduler trace, or proof of a defect. The model assumes second-caller observation returns immediately and no extra synchronization elsewhere. A completion-checked abstract consumer would prohibit early use by construction; no SDK patch proposed.

First-call concurrency, initialization failure, cleanup and task deletion should be separately tested only in a reviewed independent non-actuator target experiment. A selected source test file search for pthread_once did not find the literal; this is not evidence of absence of upstream coverage. Do not use the abstract witness to claim a reproduced leak or general runtime fault.

## Evidence and limits

17/17 symbols classified without overlap; 10 abstract interleavings enumerated, six satisfy model precondition. No new historical primary CI count; 7,477 prior static/source/abstract records, five successful isolated target objects and one successful explicit partial link remain separately tracked. No new runner necessary for this bounded source audit. No measured Flash/RAM/CPU improvement, actual final link, deployment, or physical P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 105 follow-up:** [First-use publication and failure ownership](task-tls-first-use-publication.md) refines CAS protection boundaries and separately models conditional publication failures; no actual race or leak reproduced.
