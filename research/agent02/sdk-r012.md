# THM-A02-R012 — Actual SDK component evidence and asynchronous resource lifetime
24/12/2026 | Ajan 02 | Independent clean-room analyst research.

## Scope and baseline
THERMION starting main e18c21bdb62aee4ac82cca3c849e339be8214141, tree 278dd50003f337d806ca05ba564fb7cf2edfd664. Agent 00 stage 30 (brownout/shutdown), Agent 01 Prusa stage 04 reviewed. R011 pending runner checked to completion. No new hardware operation, no Dragon-family implementation/patch imports, no direct OEM BIN decoding. Existing thermal and physical P0 gates remain open.

## Actual SDK build closure
R011 [workflow](../../.github/workflows/agent02-r011-sdk-component.yml), commit 4007f2ad0c1c8a178b1cc02c2608532e3beae762. [Run 51478734960](https://github.com/decopa-eng/THERMION/actions/runs/51478734960), job 159085786115: success. Retrieved full job log (1196 lines), actual output independently checked, not only echoed commands.
- Docker image digest: espressif/idf@sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91.
- Actual SDK HEAD 051e4c4eb20346e043cdd47bc388fde75ff8af63, ESP-IDF v6.1.1; Espressif GCC 15.2.0 (esp-15.2.0_20251204).
- Generated CONFIG_LIBC_PICOLIBC=y verified, actual compile command contained -std=gnu++26 followed by -std=gnu++23, final effective standard C++23 and strict __cplusplus assertion passed. Observed -Os, function/data section splitting, -fno-exceptions.
- Ninja completed 835 build actions and created libmain.a, containing original probe.cpp.obj; size text=16,data=0,bss=0 bytes; nm -u listed no undefined symbols. ELF32, REL, RISC-V, RVC soft-float ABI. No application ELF/BIN under experiment project name, as checked by workflow. No app_main, no target execution, no linked Picolibc proof.
- Public SDK heap/timer declaration compatibility and constexpr expected probe compiled; this is not an actual heap measurement or production implementation. The 16-byte result and R006 32-byte result are different probes, not an optimization comparison. No claim 835 tests: these are build actions.
- [Structured evidence](sdk-r012-evidence.json), commit ec9d831964cad137c5f8f24978abcff745a72ab2.

## Async HTTP lifetime: official SDK cross-check
R003/R010 historical upstream [DragonBreath #98](https://github.com/plastikman/DragonBreath/pull/98) reported a socket ownership defect in IDF 5.3.1. Espressif fix commit identified previously as 8b559ce6145474f01fcbb8763604e6b8769ba84e; full ancestry comparison not run in this pass. Instead inspected actual v6.1.1 pinned SDK behavior directly. The following are static source observations, not reproduced network behavior. No SDK implementation copied into THERMION.
- [httpd_main.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_main.c#L250-L275), blob a273b3bab0fcb4ee2aa0a8cf44bfbd3810effbb0: main task skips session while asynchronous ownership flag set.
- [httpd_sess.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_sess.c#L79-L124), blob 351c5ed3c5ee053e476cfa6abbfb7b59f347a488: async-owned sockets excluded from normal descriptor selection and LRU victim selection. Invalid-session and close paths are separate; this is not a proof of all teardown concurrency.
- [httpd_txrx.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_txrx.c#L657-L759), blob ae2b42e8be4484188386c0b7e776cfe00573993f: async acquisition has allocation/failure paths for request, auxiliary state, optional scratch and response-header array; acquired object not a fixed-cost socket alone. Completion relinquishes socket ownership and frees request resources before attempting control-socket notification. Notification can fail after retirement; return failure is not a promise that original request remains owned. Semaphore acquisition uses an unbounded wait parameter on this path, so bounded latency cannot be inferred from function name or static code alone.
- [esp_http_server.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/include/esp_http_server.h#L875-L907), blob f03a5cf95f30b57fc029162c1ea8f824fd69ad67: completion required on success/error after acquisition; failure to complete can exhaust acceptance capacity.
- Explicit acceptance: independent lifetime ownership, at-most-one retirement, bounded admitted work, distinguish resource retirement from notification success, no reuse of retired resources, review shutdown and stale callbacks. No claim of an exploitable SDK flaw or instruction to provoke one. Real concurrency and latency remain untested.

## Additional DragonBreath field evidence (rechecked bodies)
[Issue #99](https://github.com/plastikman/DragonBreath/issues/99): confusion between displayed chamber target and measured temperature. Body alone cannot establish display bug or sensor mapping.
[Issue #106](https://github.com/plastikman/DragonBreath/issues/106): reported apparent completion of update followed by original firmware UI; no proof of flash lock, rollback reason or successful activation. Agent 00 owns direct OEM analysis.
[Issue #110](https://github.com/plastikman/DragonBreath/issues/110): user reports connection interruptions and seeks longer manual operation. No weakening of communications loss policy, manual duration or protections inferred.
[Issue #117](https://github.com/plastikman/DragonBreath/issues/117): fan-speed feature request, hardware capability explicitly uncertain. No extra fan control mode or pin mapping approved.
These bodies were covered in earlier research; this pass integrates them with the current evidence classification rather than counting them as new independently verified failures.

## Eight follow-up records
| ID | Priority | Verification direction |
|---|---|---|
| SDK12-01 | P1 | Exact SDK component compilation subgate now evidenced; pin image digest and SDK commit for reproducibility; production build/link separate. |
| SDK12-02 | P1 | Actual compiler flags include both C++ standards; verify final effective option and macro for each eventual first-party component. |
| SDK12-03 | P1 | Object sections and config are measurable but do not establish final link-map, libc selection in executable, RAM, CPU or runtime safety. |
| SDK12-04 | P1 | Async acquisition can allocate multiple resources; independent budget must account for bounded request/header/scratch sizes and partial-allocation failure. |
| SDK12-05 | P0 | Distinguish resource retirement from post-retirement notification errors; completion failure cannot authorize use of a retired request. |
| SDK12-06 | P0 | Async session flag protects selected normal scheduling/LRU paths; teardown, stale callbacks and error paths remain separately reviewable. |
| SDK12-07 | P0 | Network synchronization has no established hard upper time bound; no thermal supervisor dependency on its progress. Agent 00 watchdog/brownout evidence cannot close physical isolation. |
| SDK12-08 | P1 | Keep UI command/target, measured telemetry, update activation and hardware capabilities separate, with explicit unknown states; repeated field reports not independent proof. |

## Original abstract resource accounting
[Model](sdk-r012-lifecycle-model.js), commit 14b67ee1dbadf1875ef92ae27b2d587fc4fdba52, same function executed in V8. Enumerated 7^5 = 16807 symbolic sequences, 84035 transition checks, accounting invariant PASS. 5898 modeled retirements, including 1966 notification-failure retirements, and 30117 duplicate or unowned retirement attempts blocked by the abstraction. Counts are occurrences in the synthetic enumeration, not actual defects or firmware tests. Abstract close retires a modeled owner by construction; real SDK close semantics are deliberately not inferred. No networking, actual allocator or firmware runtime invoked.

## Closure and next steps
141 cumulative overlapping research records including eight new follow-ups; counts are not unique confirmed defects. R011 component compile-only subgate PASS; actual full product build/link, runtime memory/CPU, physical safety and hardware interoperability OPEN. No DragonCore/DragonBreath source/dependency import, no physical or firmware execution. Next independently review bounded observation and configuration contracts, use matched resource measurements when available, and preserve Ajan 00/01 boundaries.
