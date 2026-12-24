# Stage 103 — Target TLS placement and Picolibc compatibility resource boundary

Agent 00 / 2026-12-24. Baseline fae8e9377c2d270a9ebe5f91e607f7b854934ebc. Extends Stage 97, 99–102. [Pinned source ledger](task-tls-placement-evidence.json); exact SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63.

## Actual Stage 102 closure

[Run 51572855506](https://github.com/decopa-eng/THERMION/actions/runs/51572855506), job 159395540529, head 0e754c527c8b008e9a17b152d5ccd3b0695b3a92, SUCCESS. Actual multilib rv32imc_zicsr_zifencei/ilp32/no-rtti, C++23 macro 202302L and gthread support. Dynamic root object SHA-256 matches Stage 99 exactly. Both libstdc++ and libsupc++ define the registration symbol in atexit_thread.o; neither selected archive nor explicit Picolibc libc archive exports the checked implementation alternative. Explicit Picolibc archive exports neither checked registration symbol. Selected libstdc++ member resolves the registration symbol in an explicit partial link. [Actual receipt](agent00-stage102-provider-ci-result.json).

| Object | Executable allocated B | Other allocated non-NOBITS B | Allocated NOBITS B | TLS B (subset) |
|---|---:|---:|---:|---:|
| root | 118 | 0 | 5 | 5 |
| provider | 378 | 296 | 12 | 0 |
| partial | 496 | 296 | 17 | 5 |

The provider alone has 14 undefined symbols including five pthread calls, allocation/deallocation, guard helpers and unwind/personality support; combined partial object has 17 undefined symbols including fixture callbacks and __dso_handle. No final link or actual allocation measured. Provider's 264 B .eh_frame and 20 B exception-table input sections are not automatically retained in final firmware. Actual linker GC, COMDAT selection, wrappers, ROM resolution and profile matter; do not count all archive bytes as marginal flash, or sum TLS a second time with NOBITS. This confirms actual archive-member candidate and explicit ET_REL resolution, not final provider choice. Historical primary/source/abstract count 7,477 and five target object profiles remain separate from this successful partial link.

## New target linker evidence

- ESP32-C3 sections template includes common flash sections. [ld.flash.sections](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.flash.sections#L185-L228) explicitly maps initialized TLS to flash rodata and zero TLS to NOLOAD; aligns the end of initialized TLS to the zero section alignment and asserts adjacency. The port computes size from these final symbol ranges, not the sum of source declarations or ET_REL section payloads. Zero TLS reserves task storage but is not initialized flash payload.
- [ld.common](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/ld/ld.common#L131-L140) asserts Picolibc compatibility stub size exactly 16 B with Newlib compatibility and 4 B without. The four-byte errno object is placed first; three stdio TLS pointers are retained in compatibility mode. These are target source contracts, not a generated THERMION linker-map result.
- [Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/Kconfig#L15-L39) defaults the compatibility option on for Picolibc and documents limitations of prebuilt Newlib libraries. [getreent.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_libc/src/picolibc/getreent.c) returns the thread pointer in that compatibility path; accesses beyond the provided public fields can corrupt task storage. This is an upstream documented limitation, not a demonstrated THERMION defect. No recommendation to disable compatibility until every applicable dependency ABI is verified.

## Alignment arithmetic — illustrative only

Assume a hypothetical identical remaining linked TLS extent including padding in both profiles. Round the total extent up to 16 as in Stage 97. This isolates the arithmetic effect of the 12-byte stub difference; actual layout can change alignment and other symbols.

| Hypothetical other TLS B | Compat off rounded B | Compat on rounded B | Delta B |
|---:|---:|---:|---:|
| 0 | 16 | 16 | 0 |
| 4 | 16 | 32 | 16 |
| 5 | 16 | 32 | 16 |
| 8 | 16 | 32 | 16 |
| 12 | 16 | 32 | 16 |
| 16 | 32 | 32 | 0 |
| 20 | 32 | 48 | 16 |
| 32 | 48 | 48 | 0 |

A 12 B declared stub difference can produce zero or 16 B rounded difference in these examples, not a universal per-task 12 B saving. Task stack requests are allocations independent of the initial TLS reservation; an unchanged stack allocation does not release heap merely because its usable margin increases. No production size changes, measurement claims or new OEM scan. No full link, runtime fault injection or physical P0 closure. Independent Clean-Room Firmware mandatory.

## Handoff

Stage 102 bounded attribution complete. Distinguish actual object/provider evidence, final ELF/map attribution, and physical runtime evidence. Prioritize the latter only within authorized independent research; no repeat of the established archive experiment without concrete dependency.
