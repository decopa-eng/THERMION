# THERMION — Agent 98 R048 | Official FreeRTOS runtime-statistics instrumentation cost

**Date:** 2026-12-24  
**Baseline:** da291fbec640c0b33207de34575bff86f5e23406  
**Status:** ACTUAL SDK CONFIGURATION AND ISOLATED OBJECT/ABI EVIDENCE COMPLETE / TARGET MEASUREMENT OPEN

## Scope

R047 identified measurement validity questions: actual clock and counter width, deferred accounting and snapshot overhead. R048 resolves the effective C3 ESP-timer U32/U64 configuration and quantifies the associated isolated kernel/port input-section and status-record ABI differences. This is not a production configuration decision or a runtime benchmark. No new OEM decoding.

Pinned public SDK references:
- [components/freertos/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/Kconfig) — blob 7df72816bff068275caf7593f3f2afaf35789462, lines 256–317,502–540
- [components/freertos/config/include/freertos/FreeRTOSConfig.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/config/include/freertos/FreeRTOSConfig.h) — blob 4634a2dec086b823e4994e2dad391ead7cc5180e, lines 160–177
- [components/freertos/FreeRTOS-Kernel/tasks.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/tasks.c) — blob ee5b800eabd136efded02fdcfb179f6a07ef4495, lines 444–472,550–563,2970–3045,3669–3697,5552–5663
- [components/freertos/FreeRTOS-Kernel/include/freertos/task.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/task.h) — blob a52179fccd3abb2515e13a7e5e153239a7d1a181, lines 162–188
- [components/freertos/FreeRTOS-Kernel/include/freertos/FreeRTOS.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/include/freertos/FreeRTOS.h) — blob cc7cff29f9f364a8c564089f97d11777df3a6c85, lines 1003–1008,1298–1323
- [components/freertos/FreeRTOS-Kernel/portable/riscv/port.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/freertos/FreeRTOS-Kernel/portable/riscv/port.c) — blob 61c02998fb700d614c0e5cc1b3a5c9acdba8500b, lines 946–957

The actual RISC-V port obtains ESP timer time and converts it to the configured counter type. The general Kconfig clock-overflow explanation must be interpreted in this port/type context. Runtime-statistics enablement selects trace and formatting facilities, so the enabled/off comparison is a bundled configuration change, not isolation of one counter operation. The kernel contains conditional per-task counter and trace fields; StaticTask_t includes corresponding dummy fields. The full TCB size was not measured.

The formatting helper allocates a task-status array and uses sprintf and strlen; the source recommends raw status access rather than the convenience formatter in production. Its integer formatting path also uses unsigned-int conversions in the non-long-format branch. A wide raw counter does not automatically ensure full-width rendered diagnostics. No formatting execution, resolved formatting provider, text output capacity, allocation cost or timing measured. The raw snapshot API itself remains perturbing and requires appropriate buffer capacity and identity/epoch handling (R047).

## Actual SDK evidence

[Run 51556572805](https://github.com/decopa-eng/THERMION/actions/runs/51556572805), job 159341134609, completed success on the authorized standard public runner. Exact head a84bbd416a06b42975abfece2fa73de532ef2b58, pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63, container sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91. Full normalized log 187,002 characters; harness, all three profile and completion markers verified. [Harness](R048-runtime-stats.py), [workflow](../../.github/workflows/agent98-r048-runtime-stats.yml), [complete structured evidence](R048-evidence.json) blob 7cffad9e0a6786979f1a96b20049b9cc98ebbe23.

Three actual ESP-IDF 6.1.1 C3 reconfigurations, Picolibc, size optimization, unicore. Both enabled profiles select ESP timer and trace/formatting. The requested U32/U64 selections are effective. Six actual SDK source object compiles (tasks.c and RISC-V port.c for each profile), two original C++23 status-layout witnesses in enabled profiles; eight ELF32 RISC-V ET_REL header checks, zero entry, zero program headers, no app entry point, final ELF or BIN. Generated commands recorded; response files unexpanded.

| Profile | Kernel executable input B | Port executable input B | Sum executable B | Sum NOBITS B | Sum other allocated PROGBITS B |
|---|---:|---:|---:|---:|---:|
| off | 10552 | 884 | 11436 | 2228 | 3123 |
| u32 | 11902 | 902 | 12804 | 2236 | 3232 |
| u64 | 12050 | 892 | 12942 | 2244 | 3232 |

Relative to off, U32 adds 1368 B executable input, 8 B NOBITS and 109 B other allocated PROGBITS in these two objects. U64 adds 1506 B, 16 B and 109 B respectively. U64 versus U32 adds 138 B executable input and 8 B NOBITS, with other allocated PROGBITS unchanged. No other allocated section types were counted. These are sums of raw allocated input section sizes, not retained image bytes or measured RAM use. No linker placement, extraction, garbage collection, padding, provider closure, or other component costs measured. The ABI witness arrays are artificial metadata encodings and excluded from these sums.

| Profile | vTaskSwitchContext B | uxTaskGetSystemState B | xPortGetRunTimeCounterValue B | Two counter globals B each |
|---|---:|---:|---:|---:|
| off | 222 | not observed | not observed | not observed |
| u32 | 278 | 246 | 18 | 4 |
| u64 | 326 | 250 | 8 | 8 |

The switch function grows from 222 B to 278 B and 326 B; the U64 counter-return function is smaller than U32 in the observed objects. Static sizes are not execution times or context-switch overhead. Each of the two observed local globals is 4 B in U32 and 8 B in U64. No inference of total per-task storage from these global symbols.

## Status-record ABI and observation memory

| Enabled profile | sizeof(TaskStatus_t) B | Alignment B | Counter offset B | Counter size B |
|---|---:|---:|---:|---:|
| u32 | 36 | 4 | 24 | 4 |
| u64 | 40 | 8 | 24 | 8 |

The enabled-profile ABI measurement confirms a 4-byte increase per snapshot record and different alignment. For N records the nominal array payloads are 36N and 40N bytes, excluding allocator metadata, actual lifetime and any caller/output storage. For an illustrative 20 records, 720 versus 800 B; 20 is not a measured product task count. Do not equate TaskStatus_t with the private TCB or infer total heap delta. The off-profile ABI witness was intentionally not compiled. Correction to a harness comment: the pinned task.h declares TaskStatus_t independent of trace facility; the conditional availability concerns the system-state API, not necessarily the type itself. No claim of off-profile layout or type absence.

The effective U64 configuration, raw status field and global counter size, and inspected port cast establish the configured width for this experiment. They do not prove overflow handling, complete snapshot accounting, accurate displayed percentages or target uptime behavior. R047's runtime and epoch concerns remain open.

## Acceptance and progress

Compare the same workloads with instrumentation off/on, actual counter width/time base and valid accounting boundaries, actual snapshot RAM, linked Flash and IRAM costs, switch latency distribution, task deadlines and Wi-Fi service pressure. Do not enable statistics in production or reduce safety margins based only on static evidence. No target execution, actual CPU/heap/RF measurement, final link, product settings, deployment or physical P0 closure. The fixed [optimization index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%): R048 strengthens the existing CPU/RAM/FW static evidence, but no new runtime or final image checkpoint qualifies. Independent Clean-Room Firmware mandatory.
