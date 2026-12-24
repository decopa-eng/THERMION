# Stage 44 — Physical SRAM aliases, startup reservations and cache boundary

Ajan 00 / 2026-12-24. Six official Panda_Breath application BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](sram-cache-boundary-evidence.json). Public ESP-IDF v5.1.4/v5.3.3 comparison; selected static evidence only, no vendor code or firmware bytes distributed.

## THM-RES-049 — six-image memory-region descriptors

Five legacy images contain matching four-word, 16-byte records; 04.x contains five-word, 20-byte records, with an explicit startup-stack flag in the fourth row. All six have identical starts, sizes and instruction aliases for the five selected records. Exact region-table references resolve at 0x4200223e (legacy) and 0x42001dac (04.x). The latter reads adjacent count 5 and copies the records into a local array. The [legacy memory layout](https://github.com/espressif/esp-idf/blob/v5.1.4/components/heap/port/esp32c3/memory_layout.c) and [new layout](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/port/esp32c3/memory_layout.c) explain changed type indices and descriptor stride; the [new header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/include/heap_memory_layout.h) defines the fields.

| Start | Size B | Role |
|---|---:|---|
| 0x3fc80000 | 131072 | Shared SRAM region 1 |
| 0x3fca0000 | 131072 | Shared SRAM region 2 |
| 0x3fcc0000 | 116496 | Retention-capable region |
| 0x3fcdc710 | 14576 | Startup stack region |
| 0x50000000 | 8192 | RTC memory descriptor |

The first four total 393216 bytes (384 KiB), excluding the RTC region. They are pre-reservation descriptors, not the amount available for heap. Actual registration and post-startup reclaim are unmeasured.

## THM-RES-050 — physical alias accounting and selected startup reservations

The public [linker layout](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_system/ld/esp32c3/memory.ld.in) uses a shared instruction/data alias offset of 0x700000. Mapping the loaded IRAM intervals to their DRAM aliases yields no overlap with the loaded DRAM intervals in all six images.

| Image | File IRAM B | File DRAM B | Gap between loaded intervals B |
|---|---:|---:|---:|
| 1.0.1 | 55688 | 11172 | 120 |
| 1.0.2 | 55688 | 11172 | 120 |
| 1.0.3 | 55756 | 11180 | 52 |
| 1.0.4 | 55756 | 11204 | 52 |
| 1.0.5 | 55756 | 11204 | 52 |
| 04.00.00.02 | 65756 | 14016 | 292 |

The gap is not free memory. In 04.x the selected reservation walker references four 8-byte start/end records at 0x3c1209e4..0x3c120a04. These reserve RTC tail 24 B, RTC initial data 4 B, IRAM alias span 66048 B, and static DRAM span 63952 B. The latter two are contiguous and total 130000 B. Their boundaries agree with the file-backed IRAM/DRAM split but extend beyond file payloads. They represent linker/static reservations, not measured heap occupancy. No bootloader or eFuse state inferred.

## THM-RES-051 — cache ROM reference inventory

The pinned [ROM symbol map](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.ld) identifies selected instruction cache disable, enable, suspend, resume and invalidate entry addresses. Bounded direct-call screening finds seven selected references per 1.x image and five in 04.x; exact site/target pairs in JSON. 04.x suspend/resume helpers tail-dispatch to ROM 0x40000524/528, with resume reading a byte from internal RAM and shifting it before dispatch. Two direct references to each helper are identified. This corroborates selected cache control paths, not cache-miss rates, suspend duration, flash-write frequency or all indirect callers.

## THM-RES-052 — interrupt memory closure concern

Stage 28 previously identified a conditional output-update call from the 04.x IRAM GPIO callback. Reinspection against the actual image segment map confirms the callback at 0x4038186e has two conditional direct calls at 0x40381908/936 to 0x42047918, inside the file-backed flash-mapped IROM segment. The timer helper target is in IRAM. The output callee's local body and return paths are present in IROM; the caller's IRAM placement alone therefore does not prove full cache-off execution closure. The SDK [flash cache utility](https://github.com/espressif/esp-idf/blob/v5.3.3/components/spi_flash/cache_utils.c#L320-L380) distinguishes non-IRAM interrupt masking and cache suspension. Whether this callback is dispatched when cache is suspended, whether the conditional output path is taken then, and actual device behavior remain unverified. This is a static safety-relevant concern, not a reproduced fault. Do not energize the heater to test it. Independent acceptance requires complete code/data closure analysis, safe isolated timing evidence, and maintenance of physical independent protection requirements. No modification, deployment or P0 closure.

Next independent research: trace startup region subtraction, actual registered heap topology and deferred reclaim; assess cache-off closure without physical heater operation; measure CPU and cache costs only on an independently qualified test target. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 45 follow-up:** [THM-RES-053–056](startup-heap-reclaim.md) identifies the additional runtime ROM reservation, selected heap registration and deferred startup-stack registration before app_main. Static descriptor arithmetic is not actual free heap.

**Stage 91 follow-up:** [Six-image static SRAM budget](static-sram-budget-cross-version.md) resolves five legacy reservation tables and reconciles file-backed/BSS/extra spans. No runtime heap measurement.
