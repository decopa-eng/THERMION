# THERMION — Agent 98 R013 | Measured SDK provider resolution and transitive runtime dependencies

**Date:** 2026-12-24  
**Executed revision:** [ff3105ca12a714fba61d038fa5852c663b28cca0](https://github.com/decopa-eng/THERMION/tree/ff3105ca12a714fba61d038fa5852c663b28cca0)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** R012 CI COMPLETE / FIVE HELPER DEFINITIONS RESOLVED / TWELVE RESIDUAL SYMBOLS / FINAL SDK LINK AND PHYSICAL ACCEPTANCE OPEN

## 1. Evidence admission

The [R012 run 51502743343, job 159165055021](https://github.com/decopa-eng/THERMION/actions/runs/51502743343/job/159165055021) completed successfully on a standard free public Ubuntu runner. Live metadata, job steps and full log were read. The source and launch record [R012](R012-sdk-providers.md) is retained unchanged as a historical snapshot. This R013 report extracts measured results from that completed run and adds targeted source analysis; no new run was dispatched in R013.

The exact SDK container digest, SDK commit, compiler version, original R007 source blob and logged SHA256, generated Picolibc/FreeRTOS/float-library config, effective GNU C++23 command and multilib are preserved in [R013-evidence.json](R013-evidence.json). The command contains an earlier GNU C++26 SDK default and later explicit GNU C++23 selection; the runner checked the last dialect option. The selected SDK archive build completed its reported 1002 Ninja steps, which are build operations, not 1002 tests. It produced selected archives and a partial ELF32 RISC-V ET_REL object with zero entry and no program headers. No application ELF/BIN was generated.

## 2. Actual provider inventory and extraction

| Archive | SHA256 | Matching definitions among the five queried helpers |
|---|---|---|
| libc.a | `586c29ebc3968fabe65aec8253db372b016edf3bf79986e8a87ceed61633d07c` | None in the selected inventory |
| libgcc.a | `576efde2afce3254cc32a2057fa7653e774b2f5bf0010719706b3698e5ea9ef5` | __udivdi3 |
| libcxx.a | `509abba90dbc7f6689e9369f4dea1553b1f9f74ad05dc6227b984139809d2892` | __cxa_guard_acquire, __cxa_guard_release |
| libesp_libc.a | `06b60706ba3b118b355d16473253b95eddc1db022a292716372b821bccd6298f` | __atomic_fetch_add_4, __atomic_fetch_add_8 |

The Picolibc archive digest matches Agent 02 R022 exactly. That existing strlen/strtoul experiment remains separate; no duplicate execution is counted.

| Original unresolved symbol | Provider in this explicit partial link |
|---|---|
| `__atomic_fetch_add_4` | libesp_libc.a / stdatomic.c.obj |
| `__atomic_fetch_add_8` | libesp_libc.a / stdatomic.c.obj |
| `__cxa_guard_acquire` | libcxx.a / cxx_guards.cpp.obj |
| `__cxa_guard_release` | libcxx.a / cxx_guards.cpp.obj |
| `__udivdi3` | libgcc.a / _udivdi3.o |
| seed | Deliberately unresolved original fixture input |

All five targeted helpers are defined in the actual partial object. Picolibc is not the direct provider of any of those five. It does supply transitively extracted members in this link. The selected GNU ld group deliberately bypasses final SDK ROM mapping and normal link order/wrapping; the selected configuration enables the GCCLIB float-library option. The actual final provider of wide division can still differ from this explicit archive extraction because the C3 ROM script also declares a provider. No physical ROM address or cache-off closure is accepted by this evidence.

### Archive-member extraction chain

The actual map lists 13 extracted members, including dependencies required by those members. The table preserves extraction reasons, not a complete runtime call graph.

| Member | Referencing file/member | Trigger symbol |
|---|---|---|
| libcxx.a / cxx_guards.cpp.obj | probe.cpp.obj | __cxa_guard_acquire |
| libesp_libc.a / abort.c.obj | libcxx.a(cxx_guards.cpp.obj) | abort |
| libesp_libc.a / assert.c.obj | libcxx.a(cxx_guards.cpp.obj) | __assert_func |
| libesp_libc.a / stdatomic.c.obj | probe.cpp.obj | __atomic_fetch_add_4 |
| libesp_libc.a / memcpy.c.obj | libesp_libc.a(assert.c.obj) | memcpy |
| libesp_libc.a / memcmp.c.obj | libesp_libc.a(stdatomic.c.obj) | memcmp |
| libgcc.a / _udivdi3.o | probe.cpp.obj | __udivdi3 |
| libgcc.a / _clz.o | libgcc.a(_udivdi3.o) | __clz_tab |
| libc.a / memset.S.o | libesp_libc.a(abort.c.obj) | memset |
| libc.a / strlen.c.o | libesp_libc.a(assert.c.obj) | strlen |
| libc.a / libc_stdlib_itoa.c.o | libesp_libc.a(abort.c.obj) | itoa |
| libc.a / libc_stdlib_utoa.c.o | libc.a(libc_stdlib_itoa.c.o) | __utoa |
| libc.a / libc_string_strcat.c.o | libesp_libc.a(abort.c.obj) | strcat |

The map explicitly reports no discarded input sections. A single extracted object can contribute unrelated sections to this partial link. It is invalid to treat the entire extracted member cost as the runtime cost of its one triggering symbol. Separate archive presence, extraction, section retention and executed path evidence.

## 3. Measured section categories

| Object | TEXT (B) | DATA (B) | BSS (B) | Category sum (B) |
|---|---:|---:|---:|---:|
| probe.cpp.obj | 220 | 4 | 16 | 240 |
| partial.o | 10193 | 4 | 36 | 10233 |
| Difference | 9973 | 0 | 20 | 9993 |

The 220-byte input TEXT category expands to 10,193 bytes with the explicit grouped extraction. This is a real static measurement for the experiment, not a proposed product memory budget, a regression, or an attribution to one helper. GNU size TEXT can include read-only data; BSS may include TLS-related storage and is not a measured heap cost. No final placement, garbage collection, ROM selection, startup, actual latency, dynamic allocation or task-stack replication is measured. Source and artifact hashes were obtained from logs; the binary bytes were not independently acquired/rehashed in this review.

## 4. Residual closure

Original fixture had six unresolved symbols; five targeted helpers resolved, one intentional input remained, and eleven additional external symbols appeared in the linked object. All twelve are retained explicitly:

| Category | Count | Symbols |
|---|---:|---|
| Original fixture | 1 | `seed` |
| System/cache | 2 | `esp_system_abort`, `spi_flash_cache_enabled` |
| Port interrupt/critical paths | 4 | `vPortClearInterruptMaskFromISR`, `vPortEnterCritical`, `vPortExitCritical`, `xPortSetInterruptMaskFromISR` |
| RTOS synchronization | 4 | `xQueueCreateCountingSemaphore`, `xQueueCreateMutex`, `xQueueGenericSend`, `xQueueSemaphoreTake` |
| RTOS scheduler | 1 | `xTaskGetSchedulerState` |

No stubs were inserted. The successful job means the scoped ET_REL experiment passed, not that the SDK application links without unresolved symbols. The remaining set is not a proven direct call graph and may include unused functions in retained archive members.

## 5. Incremental pinned public SDK review

- [components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/semphr.h) — blob `3228e979fed969c0ea6cbfe97d1e16489eb37240`, selected lines 279, 428, 632–678.
- [components/freertos/FreeRTOS-Kernel/portable/riscv/port.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/port.c) — blob `61c02998fb700d614c0e5cc1b3a5c9acdba8500b`, selected lines 487–500, 602–619.
- [components/spi_flash/cache_utils.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/spi_flash/cache_utils.c) — blob `d18f81dc474025e2baa554d470a947a6efd9542b`, selected lines 377.

- The semaphore header explicitly maps ordinary take/give calls to queue operations. Mutex creation uses dynamic allocation, and mutexes cannot be used from ISR context. This corroborates the R012 source-level guard dependency, now supported by actual extraction and unresolved queue symbols. A successful first invocation from a task does not prove admissibility from a time-critical or ISR path.
- The selected RISC-V port source defines interrupt masking/restoration and critical-section entry/exit. Their actual appearance in the partial object's residual set confirms further platform dependencies, not timing bounds or runtime interrupt behavior.
- The SDK cache-query definition is marked IRAM_ATTR in its source. This is a source annotation, not independent final-link placement or transitive cache closure. No claim that this one annotation makes all retained assert/abort paths safe.
- Source-level provenance, ABI constraints and conditional placement from R012 remain mandatory. New evidence distinguishes four physical archives, five resolved helper definitions, thirteen extracted members and twelve unresolved symbols. These counts describe different evidence classes and must not be added into a test total.

## 6. Next evidence objectives

A narrowly scoped next study should attribute helper-specific costs with separately compiled one-root probes, controlled section retention and map receipts, then compare exact target final-map providers when an admissible nondeployable profile exists. Do not silently build an application, substitute fake safety providers or change synchronization/placement flags. Actual official SDK final link, cache-off timing, task/ISR constraints, physical validation and independent clean-room admission remain open. All existing physical P0 gates unchanged. No new OEM decompilation, product code reuse, application execution, deployment or standards/certification survey.
