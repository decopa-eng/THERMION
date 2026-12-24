# THERMION — Agent 98 R042 | Official FIFO code size and nested stack-frame evidence

**Date:** 2026-12-24  
**Baseline:** f255bee50aa6f23d62992bd484aae9d805e85ee5  
**Status:** OFFICIAL SDK COMPILE-ONLY AND GENERIC STACK EVIDENCE COMPLETE / RUNTIME AND PRODUCT ACCEPTANCE OPEN

## Scope and provenance

R041 compared bounded payload storage and logical copy work. R042 closes the official SDK compile-only gap and measures the individual compiler-reported stack frames and observed local call structure, without changing the fixture or selecting a production queue. The retained R041 three source Git blobs, four host executable hashes and recorded stdout files, and two generic RV32 object hashes were checked locally. Host executions were not repeated. No additional host history counts are claimed.

Pinned public SDK references:
- [docs/en/api-guides/performance/ram-usage.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/ram-usage.rst) — blob 142ccdf864971c51004323ebddab3032b0a5db3a, lines 51–108
- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — blob a52179fccd3abb2515e13a7e5e153239a7d1a181, lines 1490–1535
- [docs/en/api-reference/system/freertos_idf.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/freertos_idf.rst) — blob b8231bb07725c8d391c0a8e5673144bc03655991, lines 92

IDF FreeRTOS task stack creation sizes and high-watermark return values are in bytes, not standard FreeRTOS words. The observed high watermark concerns the minimum remaining stack under the exercised workload, not every possible path. The RAM guide documents stack-overflow detection limitations and the need to exercise task states and retain margin. Static compiler reports, runtime observation and overflow detection are complementary evidence, not interchangeable. No task-stack reduction, guard disabling or task combination authorized.

## Actual local generic compiler stack evidence

[Generic stack receipt](R042-generic-stack-evidence.json) blob 72c0e4e728de7591e299d6fac25920007c46731d. Two actual Clang17 RV32IMC/ILP32 GNU C++23 compilations of unchanged R041-target.cpp with the previous flags plus -fstack-usage. Both object hashes match R041 exactly, so adding the reporting flag did not alter these objects. Eighteen static frame records match observed direct SP decrements (including six zero-frame wrappers at Os). Twenty-six static CALL_PLT relocation records; unresolved memcpy is the only external name. Os has six delegating wrappers and six separately emitted methods; O2 inlines those methods into the wrappers. Known fixture frames on a copy path, excluding memcpy and all callers: fixed push 32 B, fixed pop 16 B, each arena push/pop 32 B in both profiles. Two sequential copy sites are not simultaneous stack frames. No actual target call executed.

## Actual official SDK experiment

[Run 51547023734](https://github.com/decopa-eng/THERMION/actions/runs/51547023734), job 159309578496, success. Exact head 3a879d501d5f3c2e97cf25071ad97655c60486de, pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, pinned container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91. Complete normalized log 113,284 characters, unchanged source and harness blob markers, both profile and completion markers checked. Official GCC15.2 generated command ending with GNU C++23, Picolibc, base size optimization, appended O2 for second profile; response files not expanded. [Harness](R042-sdk-stack.py), [workflow](../../.github/workflows/agent98-r042-fifo-stack.yml), [actual SDK evidence](R042-sdk-stack-evidence.json) blob ce01af86ede7b4c9d61a3fc1ee9ad0c4ed74c23c. Two actual ELF32 RISC-V ET_REL compiles, entry zero, no program headers, no final ELF/BIN or target execution.

| Candidate | GCC Os public push+pop B | GCC O2 public push+pop B | Static NOBITS object B |
|---|---:|---:|---:|
| fixed | 206 | 278 | 1036 |
| arena1024 | 354 | 528 | 1042 |
| arena384 | 362 | 576 | 402 |
| Shared copy helper | 42 | 0 | — |
| Total | 964 | 1382 | 2480 |

The shared helper is counted once in the Os translation unit, not added to each candidate. All six global queue object observations (three per profile) are NOBITS; exact R041 sizes preserved. The code sum grows 418 B (43.36% relative to Os), not a final BIN delta. This includes source-level copy instrumentation; no actual provider cost included. GCC and generic Clang commands differ; comparison is not compiler-only.

| Profile | Reported static frames | Local wrapper frame B | Local helper frame B | Known nested subtotal at external copy B | Helper call relocations | memcpy call relocations |
|---|---:|---:|---:|---:|---:|---:|
| GCC Os | 7 | 32 | 32 | 64 | 10 | 1 |
| GCC O2 | 6 | 32 | Inlined | 32 | 0 | 10 |

All thirteen official static report entries match direct 32-byte SP decrements in their emitted functions. Os retains a separate 32-byte copy helper called from the 32-byte wrapper frame; its external memcpy call is non-tail with the frame active. O2 emits external calls from the wrapper without a separate helper. Known nested frame subtotal at the external call is therefore 64 versus 32 bytes for the observed copy paths, excluding memcpy itself, caller frames, asynchronous context and task machinery. This is not a task stack bound or observed RAM saving. Static call sites do not equal dynamic call frequency; multiple sequential copy sites reuse frames. Both objects leave memcpy unresolved, so provider and any additional stack remain unknown.

## Acceptance

This is a concrete local code-size versus nested-stack tradeoff under matched source: larger isolated O2 code with smaller known nested copy frame subtotal. Do not infer CPU speed, energy, Wi-Fi throughput or actual stack savings. Final placement, retention, memcpy provider, caller chain, real stack high water under matched workload, network pressure and independent thermal deadlines remain required. No production flags, stack sizes, queue capacities, firmware, hardware action, deployment, new OEM decoding or P0 closure. Independent Clean-Room Firmware mandatory.
