# Stage 101 — C++ TLS destructor provider and ownership boundary

Agent 00 / 2026-12-24. Baseline e52592dbcb3b5313d64ad703ecd71c35ac0e7f8f. Extends [Stage 100](task-tls-cleanup-lifetime.md), [Stage 99](task-cpp23-tls-object-experiment.md) and [Stage 97](task-stack-target-contract.md). Independent research, no source implementation copied or adapted, no production configuration decisions.

## Exact compiler source provenance

The recommended Espressif GCC release tag esp-15.2.0_20251204 in espressif/gcc resolves through annotated tag e757560077403ba526071b4853e4f6a61092c9f5 to commit 0dbf584943ac179894690b389f3a37926bb4cd33. [Destructor-registration source](https://github.com/espressif/gcc/blob/0dbf584943ac179894690b389f3a37926bb4cd33/libstdc%2B%2B-v3/libsupc%2B%2B/atexit_thread.cc), blob 58e611a3b5f7ddc4a3f93ffac953c1c471d5c234, matches the blob in upstream GCC 15.2.0 commit 5115c7e447fc07457443df874bf57840e8316d5f. This proves equality of this selected source file, not equality of the compiled archive, configuration or target provider.

The source distinguishes a libc-provided __cxa_thread_atexit, an implementation-delegating wrapper, and a fallback cleanup-list implementation. Only the latter conditional branch is reviewed below; compiled branch selection remains unproved. Public [gthread POSIX adapter](https://github.com/espressif/gcc/blob/0dbf584943ac179894690b389f3a37926bb4cd33/libgcc/gthr-posix.h) blob eeb84f32d8fec7540b8a5793a5d074e95ef5b762 and generic [gthread contract](https://github.com/espressif/gcc/blob/0dbf584943ac179894690b389f3a37926bb4cd33/libgcc/gthr.h) blob 557417997f4019a5e945d4762c1c162af44b9050 distinguish key operations and return statuses. An initial search for headers under libgcc/config returned 404; correct paths verified. Actual selected toolchain gthread configuration not yet read.

## Conditional ownership, resource and failure implications

In the fallback branch (selected source lines 74–213), registration uses one cleanup node per successful nontrivial TLS object registration, stores a destructor/object/next tuple, and maintains a per-thread cleanup list if threading is active, otherwise a separate single-thread list. The reviewed non-Windows tuple has three pointers, so 12 bytes is a conditional RV32 field-width subtotal before any padding and allocator metadata; actual object size, alignment and heap cost require compiler/archive evidence. Cleanup invokes the destructor and releases each node. Key setup, per-thread key/value allocation, possible runtime allocation helpers, TLS object storage itself and task stack/context remain separate. Do not multiply this estimate by all tasks or add it to the stack TLS extent as if both were inside the same allocation.

The source checks cleanup-node allocation failure and returns an error. The selected fallback calls to gthread key creation and value publication do not explicitly consume the return value. This is a source-level error-path review question, not a proven leak, vulnerability, target branch selection or a reproduced failure. A future controlled test should distinguish failed key creation, first value allocation, subsequent value replacement and cleanup, without assuming registration success. No optimization recommendation to suppress destructors or alter runtime failure semantics.

## Target SDK integration and upstream test intent

Target SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63.

- [C++ component link policy](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/CMakeLists.txt), blob 8ce7bb6005a39f5462d817aea30d2ac3562bc483, lines 59–99: libstdc++, compiler runtime, pthread and libc ordering; this is build policy not final map evidence.
- [pthread component policy](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/pthread/CMakeLists.txt), blob b6891f2aa88898eec595c0b2a2f4b9964d2dd191, lines 13–28: local storage unit and forced link hooks.
- [C library component policy](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/CMakeLists.txt), blob ce2529d143c31fdaa0f697f090b59352721f9db0, lines 78–98 and 146–151: selected Picolibc sources and pthread inclusion hook. Stage 100 already distinguishes pthread key cleanup from the language TLS area.
- [Official C++ test intent](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/test_apps/general/main/test_cxx_general.cpp#L248-L276), blob 0bb43803a0f0ef5cf23389f326a96af3b982ef89: a raw FreeRTOS task accesses a nontrivial thread-local object, signals, self-deletes, and the test expects the destructor flag after an idle-service delay. This establishes an explicit upstream expectation for that test profile, stronger than inference from generic TLSP callbacks alone. It is not a test execution by THERMION, a bounded reclaim latency, evidence for every configuration, or a guarantee for externally deleting a live task.

## Evidence and closure boundary

Stage 100 [run 51571791065](https://github.com/decopa-eng/THERMION/actions/runs/51571791065), job 159392016466, exact commit 1095cec2ce863ce233ef33b31d7d952d1c9d03d5 completed successfully; logs show 4/4 TLSP cleanup groups and prior regression groups. Cumulative 7,477 counted records: 510 OEM static, 8 public source, 6,953 synthetic/abstract and 6 arithmetic. Stage 101 is a new bounded source audit, not a new primary binary instruction scan or extra test count.

Stage 99 corrected run 51571791195, job 159392016720, last observed in progress; no target object result claimed. Next verify the actual five-profile result, then examine the selected archive member and actual unresolved dependencies if warranted. The official SDK test is not reproduced in this turn. Actual final target link, destructor execution and allocation-fault injection are open; no device action, measured savings or physical P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 99 result update:** corrected five-profile run 51571791195 completed SUCCESS. Dynamic object has 5 B zero TLS and 118 B executable input sections, undefined __cxa_thread_atexit and __dso_handle plus two fixture callbacks. [Actual receipt](agent00-stage99-tls-ci-result.json). This identifies the actual compiler dependency, not the final archive provider or execution.
