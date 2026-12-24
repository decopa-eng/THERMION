# Agent 98 — ESP32-C3 IRAM/DRAM/Flash Placement, ROM Reuse and Silicon Revision Budget 29
Date: 2026-12-24 | Framework: ESP-IDF v6.1.1 | Target: ESP32-C3
Status: linker-memory and official optimization constraints verified; THERMION ELF/map, board revision inventory, generated sdkconfig and runtime cache-off paths remain open.

## 1. Executive findings
1. ESP32-C3 has a unified SRAM resource exposed through instruction and data aliases. ESP-IDF's memory script defines an instruction SRAM window and a data SRAM window that map to the same physical region with different CPU access ports. Treating IRAM and DRAM as wholly independent physical RAM pools double-counts capacity.
2. The linker script explicitly subtracts the 16 KB instruction cache reservation from the SRAM address boundaries. Static IRAM text allocation reduces the DRAM that remains available for runtime heap; the ESP-IDF RAM-usage guide explicitly states that available DRAM heap is reduced by static IRAM usage. Reclaiming IRAM can therefore increase runtime heap headroom, but only if the relocated functions are not required in cache-disabled/ISR paths.
3. The linker script's C3 RTC memory map has 8 KB total unified RTC FAST RAM, with a portion reserved for timer/bootloader retained data. It is not a general replacement for application DRAM; the available `rtc_iram_seg` is reduced by `RESERVE_RTC_MEM`.
4. FreeRTOS and ring-buffer functions are already placed in flash by default to save IRAM. Turning those options off/on blindly can move code into constrained IRAM or make an ISR-dependent path unavailable when cache is disabled. Inspect the actual generated linker map and ISR call graph.
5. Wi-Fi IRAM and RX-IRAM optimizations trade IRAM capacity for Wi-Fi performance. Disabling them may free IRAM, but can reduce throughput and increase latency; any resulting DRAM heap gain must be measured alongside Wi-Fi packet loss, retry, and thermal-control jitter.
6. SPI flash ROM implementation can free IRAM, but the official RAM guide warns that it removes ESP-IDF `esp_flash` bug fixes and support for newer flash chips. Treat this as a driver-feature/maintenance trade, not a generic safe switch.
7. Placing heap allocator functions into flash is documented as safe only when SPI master ISR-in-IRAM is not enabled and heap functions are not incorrectly used from ISR. Otherwise the cache-off/ISR call graph may execute flash-resident heap code and fail.
8. The official size guide says increasing `CONFIG_ESP32C3_REV_MIN` to revision 3 can reduce firmware size, especially with Wi-Fi, because some functionality moved to ROM. Secure Boot v2 is available for ESP32-C3 from revision v0.3 (ECO3) onward. Revision 3 is therefore both a code-size and a security-feature compatibility boundary.
9. A higher minimum revision is a hard fleet compatibility promise, not an optimization preference. It must be derived from actual module/board inventory and factory/repair stock; an older C3 unit may reject or fail to run a firmware built for a later ROM baseline.
10. Linker map cross-reference tables include symbols from discarded sections as well as live sections. Seeing a symbol in the cross-reference table does not prove that it consumes flash/RAM. Confirm its section under the final memory map or inspect discarded sections.
11. ESP-IDF's generated linker fragments place code/data by section and archive/object/symbol mapping. Custom linker fragments and LTO can be incompatible because LTO may merge object code and erase the object-file identity used by linker placement rules. Do not enable project-wide LTO in a component relying on custom linker fragments without verifying the toolchain/build-system exclusions.
12. The correct optimization target is not 'minimum IRAM'. It is the joint feasible balance: IRAM-safe ISR/flash paths fit, static DRAM/BSS and runtime internal-DMA heap retain margin, Wi-Fi keeps required performance, and OTA/bootloader/secure-boot compatibility remains intact.

## 2. ESP32-C3 SRAM and cache geometry
Pinned linker memory template:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/ld/esp32c3/memory.ld.in

The template documents:
- fixed 16 KB instruction cache (`ICACHE_SIZE=0x4000`);
- shared SRAM exposed through instruction-side and data-side address windows;
- `iram0_0_seg` uses the instruction-side SRAM range;
- `dram0_0_seg` uses the data-side range;
- the memory script describes these as aliases of the same physical region with different CPU access ports;
- RTC memory total is 8 KB unified FAST RAM, with retained timer/bootloader data reserved.

Implications:
- Do not sum IRAM capacity + DRAM capacity as if they were separate physical SRAM chips.
- Static IRAM growth reduces the memory left for DRAM heap.
- Static DRAM/BSS, Wi-Fi static buffers, TLS/NVS initialization and runtime heap must be analyzed as one constrained on-chip SRAM budget.
- RTC retained memory must be accounted separately and not treated as a general-purpose heap pool.

## 3. IRAM-to-DRAM heap coupling
Official guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/ram-usage.rst

The guide explicitly states that available DRAM for runtime heap is reduced by static IRAM use. Therefore, relocating non-critical code out of IRAM can increase runtime DRAM/heap availability, but only if the code may safely execute from flash.

Required comparison for every candidate:
1. Static IRAM `text` before/after.
2. Static DRAM `data+bss` before/after.
3. Runtime internal 8-bit free heap and largest block.
4. DMA+internal+8-bit free heap and largest block.
5. Cache-disabled/IRAM ISR call-graph validity.
6. Wi-Fi throughput/retry/latency and thermal-control jitter.

Do not report IRAM bytes freed as equal heap bytes until the linker map and runtime heap prove the resulting usable capacity.

## 4. C3 memory placement defaults and risks
The RAM-usage guide documents these baseline placements:
- FreeRTOS functions are already placed in flash by default to save IRAM.
- Ring-buffer functions are already placed in flash by default to save IRAM.
- Wi-Fi has dedicated IRAM and RX-IRAM options; disabling them frees IRAM at the cost of Wi-Fi performance.
- SPI flash ROM implementation can free IRAM but loses ESP-IDF esp_flash bug fixes and newer flash-chip support.
- Heap functions can be placed into flash only when SPI master ISR-in-IRAM is not enabled and heap functions are not used from ISR contexts.
- Log V2 constrained-context fallback can cost about 1.2 KB IRAM on chips without ROM vprintf; removing it requires explicit `ESP_DRAM_LOGx` use for ISR/cache-off logs.

Optimization rules:
- Keep every function/data item needed while flash cache is disabled in internal memory.
- Keep ISR code and all transitive callees/data in IRAM/DRAM; annotating only the ISR entry is insufficient.
- Never move an API to flash based solely on its own source annotation; audit its callers and callbacks.
- Preserve SPI interrupt service requirements while flash erase/write is in progress.
- Evaluate ROM implementation only against the exact fitted flash chip and ESP-IDF support/bug-fix requirements.

## 5. Flash cache-off constraints
SPI flash APIs and APIs built on top of them (including NVS and partition operations) disable cache during critical operations. While cache is disabled, code/data outside internal memory cannot be accessed and flash-resident functions are unavailable. Non-IRAM interrupt handlers are not executed.

Therefore, IRAM reduction must be coordinated with the earlier Agent 98 OTA/control audit:
- normal tasks are suspended during built-in flash writes;
- non-IRAM ISRs are delayed/not serviced during the cache-off window;
- control paths that must continue require an IRAM-safe complete call graph or hardware/peripheral execution;
- moving heap/FreeRTOS/ring-buffer/driver functions to flash must be checked against ISR use and flash-operation concurrency.

Do not disable SPI master ISR-in-IRAM to claim an IRAM saving unless the product can tolerate SPI master interrupts not being serviced during flash writes and no affected device depends on it.

## 6. ESP32-C3 ECO3/revision-3 ROM optimization gate
Official size guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

Espressif explicitly documents that setting `CONFIG_ESP32C3_REV_MIN` to revision 3 can reduce binary size, particularly with Wi-Fi, because some functionality was moved to ROM code.

Security compatibility:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/security/secure-boot-v2.rst

Secure Boot v2 is available for ESP32-C3 from revision v0.3 (ECO3) onward; the documentation requires the minimum revision to be at least v0.3 to expose the feature.

Hard acceptance gate:
1. Enumerate every physical C3 module/board and read silicon revision from eFuse/chip info.
2. Include manufacturing stock, repair/replacement inventory and any customer-deployed hardware.
3. Define the oldest supported revision contract.
4. Build/test on the oldest revision that remains supported.
5. Validate Wi-Fi ROM behavior, bootloader compatibility, Secure Boot/flash-encryption provisioning and OTA rollback on the full supported matrix.
6. Do not increase the minimum revision if any supported unit is older; use distinct firmware variants only if product/update operations can reliably select the correct one.

Revision-3 code-size optimization and Secure Boot v2 compatibility align at ECO3, but one does not automatically enable the other. Secure Boot must be explicitly configured, provisioned and validated.

## 7. Linker map and fragment reverse-engineering method
ESP-IDF size guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

Map analysis workflow:
1. Record ELF, BIN, map, sdkconfig hash, IDF commit, compiler/toolchain and partition table.
2. Use `idf.py size`, `idf.py size-components`, `idf.py size-files` to attribute text/rodata/data/bss.
3. Inspect map memory configuration and output sections for flash, IRAM, DRAM, RTC and heap.
4. Inspect `Archive member included to satisfy reference by file (symbol)` to understand why a component object entered the link.
5. Inspect `Discarded input sections` to identify unused functions/data actually removed by linker GC.
6. Treat cross-reference table as a navigation aid only; it includes discarded symbols too.
7. Inspect generated linker scripts and fragment mappings to understand why specific IRAM/DRAM functions remain resident.
8. After one isolated change, compare final live section totals, not just archive or object-file sizes.

ESP-IDF uses function/data sections and linker garbage collection, so unreferenced functions and variables can already be removed. Avoid deleting source components or manually pruning symbols before proving they survive the final link.

## 8. LTO and custom linker-fragment caveat
The build-system source and linker-fragment documentation describe a key constraint: LTO merges code from translation units and may not preserve individual object-file identity. Linker fragments that place sections by archive/object can therefore lose the granularity they need.

ESP-IDF's build system records components that must not use compile-time LTO and handles them separately. Any LTO experiment must:
- inspect the exact build-system LTO opt-in and per-component exclusions in the pinned IDF tag;
- check custom `LDFRAGMENTS`, IRAM/DRAM placement and bootloader components;
- verify final map placement after LTO;
- inspect stack high-water because cross-translation-unit inlining may replace multiple small frames with fewer, larger frames;
- validate debug/symbolication and panic backtraces.

No blanket LTO recommendation is made in this pass; the product's component graph and exact LTO support settings have not been verified.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| MEM-PLACE-01 | IRAM-to-heap attribution | Compare map IRAM and runtime capability heap | Actual internal DMA heap margin increases; all ISR paths safe |
| MEM-PLACE-02 | Wi-Fi IRAM options | Disable each option separately in diagnostic build | Throughput/latency and control jitter remain within limits |
| MEM-PLACE-03 | SPI flash ROM implementation | Compare ROM vs IDF driver with actual flash | Chip support, bug fixes, OTA/recovery and timing all pass |
| MEM-PLACE-04 | Heap functions in flash | Audit SPI ISR/heap ISR call graph | No cache-off/ISR flash execution; driver tests pass |
| MEM-PLACE-05 | Ring-buffer/FreeRTOS placements | Confirm defaults and actual config | No IRAM ISR caller depends on flash-resident function |
| ROM-REV-06 | C3 revision floor | Inventory eFuse revision and build min revision | All fleet units meet floor; ROM behavior/secure boot tested |
| LINK-07 | Fragment/GC attribution | Map live and discarded sections | Each optimization targets actually linked bytes |
| LTO-08 | LTO with fragment consumers | Per-component A/B, map and stack trace | Placement preserved, stack margin and debug adequate |

## 10. Measurement contract
Record C3 module/silicon revision, IDF/bootloader/compiler, sdkconfig, partition table, linker fragments, ROM/flash driver choice, final ELF/BIN/map hashes; `.text/.rodata/.data/.bss`, IRAM/DRAM/RTC segment sizes, available heap after static linking, runtime 8-bit/internal-DMA largest block, Wi-Fi buffer high-water, flash cache-off duration, ISR latency, Wi-Fi throughput/retries, task stack high-water, thermal-loop jitter/deadline misses, OTA boot/rollback and secure-boot results.

All A/B builds must use identical source and workloads except for the single selected setting. Keep a clean production baseline separate from instrumented diagnostic builds.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 C3 linker memory template, RAM/size guides, secure-boot guide, build/linker generator and compiler Kconfig.
- No proprietary ROM implementation, private firmware or vendor binary copied.
- No IRAM placement, flash driver, linker fragment, LTO or minimum revision changed.
- No THERMION binary-size, heap or CPU gain claimed.
- Physical revision inventory, generated linker map, cache-off ISR call graph and runtime timing remain open.
- Secure Boot, OTA rollback, independent thermal cutoff and cache-off execution gates remain mandatory.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/ld/esp32c3/memory.ld.in
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/ld/esp32c3/sections.ld.in
3. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/ram-usage.rst
4. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst
5. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/security/secure-boot-v2.rst
6. https://github.com/espressif/esp-idf/blob/v6.1.1/tools/ldgen/ldgen.py
7. https://github.com/espressif/esp-idf/blob/v6.1.1/tools/cmakev2/component.cmake
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig

## 13. Conclusion
On ESP32-C3, IRAM is not a separate free bonus: static IRAM use reduces the DRAM left for heap, while cache-off/ISR constraints limit what can be moved back to flash. The highest-confidence route is map-driven placement review, not indiscriminate IRAM removal. ECO3/revision-3 ROM reuse is a compelling code-size candidate only when every supported unit meets the revision floor; Secure Boot v2's availability at ECO3 makes revision inventory and boot/update qualification essential.