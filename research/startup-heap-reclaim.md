# Stage 45 — Startup heap registration and deferred stack reclaim

Ajan 00 / 2026-12-24. Official 04.00.00.02 BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](startup-heap-reclaim-evidence.json). Selected local binary operands, branches and call targets; public ESP-IDF v5.3.3 comparison. No vendor implementation or raw binary distributed.

## THM-RES-053 — runtime ROM reservation and region subtraction

The selected maximum-count helper combines the five region records, four file-backed reservations and one additional runtime reservation. At 0x42001d80 the available-region candidate copies the five 20-byte descriptors. At 0x42001dea it loads the ROM layout pointer from 0x3ff1fffc, reads the word at offset +4 and places it into the first reserved-range start. The end is 0x3fce0000. The remaining four entries are copied from the Stage 44 reservation table. A sort call with eight-byte records and a selected start-address comparator follows, then word-boundary alignment and range ordering/overlap checks. The selected overlap path calls an abort candidate. The output path rejects size <=16, copies surviving 20-byte records and includes selected hole-split updates. This strongly matches public [memory_layout_utils.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/port/memory_layout_utils.c) and the [ROM symbol map](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.ld). The runtime ROM reservation start is not a file-backed value; no exact resulting heap topology or full branch coverage is claimed. The separately attempted ROM-layout header path did not resolve; the matching public utility and ROM symbol establish the selected field interpretation.

## THM-RES-054 — initial region merging and heap descriptor construction

The selected initialization candidate 0x42001b4c calls the maximum-count and available-region helpers, then compares adjacent region end/start, type and startup-stack flag. Selected matching records are merged and the count decremented. It builds 36-byte heap descriptors, copying capability words and storing start/end, with handle at +28 and linked-list next at +32. For a nonzero startup-stack flag it writes a null handle; otherwise it calls the registration helper 0x42001ad0. The latter calls 0x420e859e with the selected span and stores the handle. This matches public [heap_caps_init.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/heap_caps_init.c) and [heap_private.h](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/heap_private.h). The permanent descriptor-array path checks capability 2052 (internal and 8-bit), allocates through the Stage 42 multi-heap allocator, copies descriptors, binds locks and inserts into the linked list at 0x3fc9db74. Actual allocation success and runtime descriptor count are not established.

## THM-RES-055 — deferred startup-stack registration

The selected helper 0x42001b18 traverses the registered heap list, skips nonnull handles, attempts registration of a null-handle record, binds its lock only if registration returns a nonnull handle, then continues to the next record. The direct caller at 0x420e5ef4 lies inside the main-task entry 0x420e5ef0, preceding the previously established task-watchdog setup and app_main call at 0x420e5f32. This matches public [heap_caps_enable_nonos_stack_heaps](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/heap_caps_init.c) and [FreeRTOS app startup](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/app_startup.c). This is evidence of the selected deferred registration path, not proof of reclamation before main-task creation, registration success or actual bytes reclaimed. The full 14576-byte startup-stack descriptor is only a pre-reservation upper span.

## THM-RES-056 — bounded static budget arithmetic

| Quantity | Bytes |
|---|---:|
| Shared SRAM descriptors | 393216 |
| Selected static SRAM reservations | 130000 |
| SRAM remainder before dynamic ROM reservation | 263216 |
| Full deferred startup-stack descriptor | 14576 |
| SRAM remainder excluding full deferred descriptor | 248640 |
| RTC remainder after static reservations | 8164 |
| Combined candidate excluding deferred descriptor | 256804 |
| Combined candidate including full deferred descriptor | 271380 |

These are arithmetic differences of known descriptors and static reservations, not observed initial/free heap, actual contiguous allocation capacity, or guaranteed registration. The runtime ROM reservation can reduce the descriptor spans, and heap metadata, descriptor storage, alignment, stack/task allocations and runtime allocations further change available capacity. The RTC region has separate capability constraints. No summation of prior network/TLS request sizes as simultaneous residency. Independent acceptance requires measured capability-specific registered ranges, before/after deferred registration free/minimum/largest block and allocator overhead under isolated workloads. No firmware changes, target execution, hardware operation or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.
