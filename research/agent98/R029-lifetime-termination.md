# THERMION — Agent 98 R029 | Partial construction, resource release and termination boundaries

**Date:** 2026-12-24  
**Baseline:** [e9e7acc6f78a7675045db36a94e146144fe1bb0e](https://github.com/decopa-eng/THERMION/tree/e9e7acc6f78a7675045db36a94e146144fe1bb0e)  
**Status:** ACTUAL HOST EXECUTION AND PINNED CONTRACT REVIEW COMPLETE / TARGET ACCEPTANCE OPEN

## 1. Distinct objective

Agent 02 R021 tested ownership tokens and cleanup count in an abstract model. Agent 99 R005 covered asynchronous retirement, Agent 00 Stage 71 selected local record ownership, and R028 simulated re-entry during failure reporting. R029 adds a real C++ object-lifetime and process-termination witness with successful small allocations and deterministic acquisition refusal. Four prior records screened; no vendor code, schema, resource or behavior adopted.

## 2. Public contract

- [docs/en/api-guides/cplusplus.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/cplusplus.rst) — blob 435246da61d1fde262d3f3bdb31108eecb4db0df, selected lines 60–84,209.
- [components/cxx/cxx_exception_stubs.cpp](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/cxx_exception_stubs.cpp) — blob 7e794755c0727f034386a298ad4dcf832624a7ef, selected lines 12–99 selected matches.
- [components/cxx/CMakeLists.txt](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/cxx/CMakeLists.txt) — blob 8ce7bb6005a39f5462d817aea30d2ac3562bc483, selected lines 20–51,74–76,101–102.

The pinned C++ guide documents exception support disabled by default, a configurable emergency pool and additional stack, image and execution costs when exceptions are used. Those documented estimates are not measured here. The component source contains aborting exception/unwind stubs under its disabled-exception configuration and conditional linker wrapper options. The exact effective target configuration and dependency ABI remain separate questions. The guessed components/cxx/Kconfig path did not exist; no findings attributed to it.

C++23 draft [class.base.init](https://timsong-cpp.github.io/cppwp/std23/class.base.init) distinguishes fully constructed subobjects and enclosing constructor completion. [stmt.jump.general](https://timsong-cpp.github.io/cppwp/std23/stmt.jump.general) covers reverse destruction on ordinary scope exit. [support.start.term](https://timsong-cpp.github.io/cppwp/std23/support.start.term) separates ordinary exit from immediate termination. Resource release by a destructor is a language-level property under applicable control flow, not an independent physical fault-containment guarantee.

## 3. Actual host experiment

[Original C++23 source](R029-lifetime.cpp), [Python reproduction harness](R029-run.py). Both committed Git blobs exactly match actual local source bytes. GCC 14.2 and Clang 17, x86_64, ISO C++23. Each compiler builds with exceptions on/off and ordinary -Os or -O1 plus UndefinedBehaviorSanitizer (UBSan, nonrecovering). Eight actual builds, 32 subprocess executions. Eight normal fixture runs exit zero; 24 isolated termination runs return the expected status 7. All stderr streams empty. Four UBSan builds, sixteen subprocesses; no reported diagnostic, not comprehensive safety evidence.

The fixture has four resource-owning members. Each successful acquisition calls real host malloc(16); refusal at acquisition 1 through 4 is injected before calling malloc. Stage 5 is a separate post-acquisition initialization failure. Stage 0 succeeds. No forced host exhaustion, throwing allocator, product object or physical resource used. Unexpected real malloc refusal terminates the test rather than being treated as injection.

Explicit-status variant fully constructs an initially empty enclosing object, then acquires resources sequentially and returns a status. Exception-enabled variant throws a custom marker from a member constructor or the enclosing constructor body. The fixture asserts acquired/released counts, result, reverse release order, and enclosing-destructor count. No exception syntax exists in the disabled profile after preprocessing.

| Refusal stage | Acquired and released (each variant) | Release order | Explicit enclosing destructor | Throwing enclosing destructor |
|---:|---:|---|---:|---:|
| 0 (success) | 4 | 4,3,2,1 | 1 | 1 |
| 1 | 0 | — | 1 | 0 |
| 2 | 1 | 1 | 1 | 0 |
| 3 | 2 | 2,1 | 1 | 0 |
| 4 | 3 | 3,2,1 | 1 | 0 |
| 5 (body failure) | 4 | 4,3,2,1 | 1 | 0 |

Across eight builds: 48 explicit-status case executions and 24 exception case executions, 168 acquisitions and 168 releases, 52 enclosing destructor calls. Twenty incomplete throwing constructions do not execute the enclosing destructor body, yet all successfully acquired member resources are released. These are repeated controlled cases, not unique product tests. A failure returned from an explicit initialization method and an exception escaping the constructor are different lifetime states. Do not place cleanup exclusively in the enclosing destructor body when construction might not complete.

## 4. Actual process termination experiment

The isolated process creates an automatic marker, registers an atexit marker and flushes the initial observation. No actual allocation failure or resource operation is performed in these termination cases.

| Termination path | Process status | Automatic destructor observed | atexit observed | Repetitions |
|---|---:|---|---|---:|
| return from main | 7 | yes | yes | 8 |
| std::exit | 7 | no | yes | 8 |
| std::_Exit | 7 | no | no | 8 |

Exact output order checked by the harness. This demonstrates that a program can terminate without running the automatic object's destructor, even if ordinary return is well tested. The result does not establish what ESP-IDF reset/panic, task deletion, watchdog or power loss does; those require independent contracts and physical evidence. Do not rely on C++ scope cleanup as the sole safe-output mechanism.

## 5. Evidence and acceptance objectives

- Independently verify every partial-acquisition and post-acquisition failure, ownership transfer, cleanup order and resource retirement; preserve the distinction between construction completion and readiness.
- Review target exception settings, effective dependency flags, constructor error paths and allocation failure contracts separately. No exception-policy or product implementation selected.
- Do not extrapolate host ELF sizes to target cost. Exception-enabled fixture binaries contain additional test code, so even the observed host file-size difference is not an isolated exception-overhead measurement.
- Preserve independent safe behavior on fatal termination and physical reset, without assuming application cleanup. Test actual SDK behavior only under authorized nondeployable conditions. No new OEM decoding, target execution, actual OOM, firmware, deployment, standards survey or physical P0 closure.

[Machine-readable actual execution receipt](R029-evidence.json). Independent Clean-Room Firmware remains mandatory.
