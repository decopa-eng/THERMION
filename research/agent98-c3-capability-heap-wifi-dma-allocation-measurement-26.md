# Agent 98 — ESP32-C3 Capability Heap, Wi-Fi DMA Allocation and Measurement-Bias Audit 26
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pinned heap/Wi-Fi adapter contracts verified; THERMION generated sdkconfig, runtime allocation classes and hardware high-water remain open.

## 1. Executive findings
1. ESP-IDF's capability allocator separates memory by capabilities, not merely by a single free-RAM total. `MALLOC_CAP_8BIT`, `MALLOC_CAP_DMA` and `MALLOC_CAP_INTERNAL` describe different constraints. A large general 8-bit free total does not prove that an internal DMA-capable allocation can succeed.
2. The ESP32-C3 Wi-Fi adapter's internal realloc/calloc/zalloc callbacks explicitly request `MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL`. This is direct implementation evidence for a stricter Wi-Fi allocation class. Do not use only `heap_caps_get_free_size(MALLOC_CAP_8BIT)` to claim Wi-Fi headroom.
3. ESP-IDF documents that `MALLOC_CAP_DMA` excludes external PSRAM in the generic allocator contract. For the Wi-Fi adapter's internal callbacks, the explicit INTERNAL requirement further prevents interpreting external-memory capacity as a substitute for the required internal DMA heap.
4. `heap_caps_get_free_size(caps)` sums free bytes across every region matching the capabilities. Fragmentation can make a single allocation impossible even if the sum is large. `heap_caps_get_largest_free_block(caps)` reports the maximum single allocation possible for that capability set and must be tracked alongside total free bytes.
5. The capability allocator's minimum-free metric is aggregated from per-region low-water marks. The API warns that regions can reach their individual minima at different times, so this total may be lower than the global all-time minimum observed at one instant. Runtime-added heaps are not included in the minimum-free calculation.
6. Wi-Fi allocation callbacks in the target adapter use DMA+INTERNAL+8BIT together. The product's relevant pressure metric must therefore include free, minimum and largest-block readings for the intersection, not merely internal, DMA or 8-bit separately.
7. Heap task tracking is explicitly discouraged except for debugging: it adds non-negligible RAM, severely impacts allocator performance and its own memory is not visible in the task statistics. It must not be enabled in performance-baseline or final CPU/RAM acceptance builds.
8. Enabling heap tracing adds a moderate amount of IRAM code and minor malloc/free/realloc CPU overhead even when no trace is running. Stack-depth increases trace-record size and slows allocation. Keep tracing disabled in the production-measurement build and use a separate diagnostic image.
9. A standalone heap-trace record buffer is expected to reside in internal RAM; the public API permits external RAM but then allocations made from ISRs cannot be recorded. The trace buffer itself consumes the scarce memory being measured and must be included in diagnostic-build accounting.
10. The default heap-trace hash map is disabled. List-only tracing uses less memory but makes `free` slower as records grow, especially in `HEAP_TRACE_ALL`; list+hash keeps free lookup faster at additional RAM cost. Trace mode and data-structure choice therefore bias both CPU and memory measurements.
11. Heap hooks can be invoked from an ISR if allocations/frees occur there, although ESP-IDF strongly discourages heap allocation/free from ISRs. Hook callbacks must remain short and non-blocking; never print, allocate or perform blocking work in them.
12. The correct validation protocol is three matched builds: clean production baseline (all heavy diagnostics off), short diagnostic heap-trace build for ownership/leak attribution, and optional task-tracking/debug-poison build for allocation-owner/corruption investigation. Compare product decisions against the clean build only.

## 2. Wi-Fi capability-allocation evidence
Target adapter source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c

The C3 adapter defines internal allocation wrappers:
- `realloc_internal_wrapper()` -> `heap_caps_realloc(..., MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`.
- `calloc_internal_wrapper()` -> `heap_caps_calloc(..., MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`.
- `zalloc_internal_wrapper()` -> `heap_caps_calloc(1, size, MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`.

These are the Wi-Fi adapter's internal-allocation callbacks; this audit does not claim every Wi-Fi buffer is allocated through these three wrappers. The separate Wi-Fi static/dynamic RX/TX Kconfig budgets remain as captured in Stage 25.

## 3. Capability intersection and correct heap queries
Public capability definitions:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_caps.h

Relevant meanings:
- `MALLOC_CAP_8BIT`: byte-addressable memory.
- `MALLOC_CAP_DMA`: memory accessible to DMA; generic ESP-IDF documentation says this excludes external PSRAM.
- `MALLOC_CAP_INTERNAL`: internal memory that remains available when flash/PSRAM cache is switched off.
- Combined flags request memory satisfying all supplied constraints; they are not additive pools.

Recommended runtime telemetry (use a matched target/toolchain and avoid formatting/logging in the hot path):
- General byte-addressable pool: `heap_caps_get_free_size(MALLOC_CAP_8BIT)` and `heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)`.
- Wi-Fi internal DMA intersection: `heap_caps_get_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`.
- Largest contiguous Wi-Fi internal DMA block: `heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`.
- All-time capability low-water: `heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`; interpret per-region aggregation carefully.
- If a specific consumer uses another capability set, record that exact intersection separately.

Never add the free-size results of overlapping capability queries. The same physical block may satisfy more than one query and would be double-counted.

## 4. Total free versus largest block: fragmentation proof
`heap_caps_get_free_size()` sums all free bytes across matching heap regions. That total answers aggregate capacity only. The API explicitly directs users to `heap_caps_get_largest_free_block()` when checking whether one allocation of a given size can be satisfied.

Record both values at identical checkpoints. A widening gap between total free and largest block is evidence of fragmentation or memory distributed across smaller regions. A falling largest DMA/internal block with a comparatively healthy total 8-bit heap is a warning that the next large Wi-Fi/DMA allocation may fail.

The minimum-free API aggregates each eligible region's own low-water mark; those minima may have occurred at different times. Runtime heaps registered after startup are excluded from that minimum calculation. It is therefore not a timestamped global simultaneous snapshot.

## 5. Heap diagnostics and measurement bias
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/heap_debug.rst
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_trace.h

### 5.1 Heap tracing
Enabling the heap trace API increases IRAM code size moderately and adds minor CPU overhead to heap allocation functions even when no trace is active. The configured stack depth controls stored call frames; greater depth uses more trace-buffer memory and slows allocation.

Standalone tracing requires a caller-supplied record buffer. ESP-IDF's example puts this buffer in internal RAM. The API permits external RAM but then ISR-originated allocations cannot be recorded. Count the buffer against diagnostic internal RAM and do not compare diagnostic heap values directly to an uninstrumented production image.

### 5.2 List versus hash map
Standalone tracing can use a linked list alone or list+hash map. List-only has lower memory use but free lookups become slower as the trace grows, especially in HEAP_TRACE_ALL mode. The hash map preserves faster free lookup at additional memory cost. The default hash-map option is off; hash-map entries are 8 bytes each and default size is 512 when enabled. Do not enable the map without considering its own RAM footprint.

### 5.3 Heap task tracking
ESP-IDF documentation explicitly discourages heap task tracking outside debugging because it uses non-negligible RAM and severely affects allocator performance. The feature's own bookkeeping allocation is not included in the reported statistics. Static task deletion is also not detected automatically. It must not be used to produce final CPU/heap claims.

### 5.4 Hooks and ISR behavior
Allocation/free hooks may run from ISR context if a heap operation occurs there. ESP-IDF strongly discourages heap allocation/free from ISRs. Keep any enabled hook minimal and non-blocking; do not log, allocate, free, lock a blocking mutex or call complex telemetry from the hook.

## 6. Three-build measurement protocol
| Build | Configuration | Purpose | Valid use |
|---|---|---|---|
| P0 — clean baseline | Heap tracing off; task tracking off; poisoning basic/off; production Kconfig | Product RAM/CPU/latency baseline | Acceptance and optimization comparisons |
| D1 — allocation attribution | Heap tracing enabled with bounded standalone buffer; short HEAP_TRACE_LEAKS window around one scenario | Find leaked/unexpected allocations and call sites | Qualitative attribution; do not use timing/heap numbers as production baseline |
| D2 — owner/corruption diagnosis | Task tracking or heap poisoning only for targeted debugging | Identify allocation owner, use-after-free or overwrite | Debug diagnosis only; never final performance comparison |

Each build must record exact sdkconfig hash, ELF/map, IDF commit, compiler, board/flash revision and test workload. Re-run P0 after a diagnostic finding to determine whether the proposed change improves the uninstrumented product.

## 7. Required Wi-Fi/RAM stress checkpoints
At each checkpoint record timestamp, workload and task state with:
- total free and largest block for 8-bit memory;
- free, minimum and largest block for 8-bit+DMA+internal memory;
- static Wi-Fi RX/TX and management buffers already allocated at Wi-Fi init;
- dynamic Wi-Fi RX/TX high-water and allocation failures;
- LwIP pbuf, TCP OOSEQ, event payload and TLS/OTA peak allocation context;
- Wi-Fi RX/TX burst, RSSI, retries, TCP/IP/event queue drops and OTA progress;
- thermal-loop release/start/end jitter and sensor sample age.

Required phases: cold boot before/after Wi-Fi init; steady telemetry; burst RX; UDP TX burst; MQTT/TLS handshake; HTTPS OTA erase/write; weak-RF reordering/OOSEQ; reconnect storm; scan; AP loss/recovery; deinit/reinit if the product supports it.

## 8. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| HEAP-CAPS-01 | Capability snapshots | Record 8-bit and 8-bit+DMA+internal free/min/largest at every phase | No false headroom from overlapping pools; required allocation succeeds |
| HEAP-FRAG-02 | Fragmentation | Compare total free with largest block through repeated reconnect/TLS/OTA | Largest required block retains declared margin |
| WIFI-DMA-03 | Wi-Fi allocator path | Attribute internal callback allocations and failures | DMA/internal pressure visible independently of general heap |
| TRACE-BIAS-04 | Instrumentation effect | P0 vs D1 vs D2 matched workload | Product conclusions based only on P0 |
| TRACE-DEPTH-05 | Trace capacity | Bounded buffer and stack-depth A/B | No trace overflow; diagnostic overhead quantified |
| HEAP-HOOK-06 | Hook safety | ISR/task alloc/free path review | Hooks bounded and nonblocking; no ISR heap use introduced |

## 9. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 C3 Wi-Fi adapter, heap capability API, heap trace/task-tracking implementation and official docs only.
- No proprietary Wi-Fi firmware, private binary, credentials or packet capture copied.
- No THERMION allocator policy, buffer counts or diagnostic Kconfig changed.
- No measured THERMION heap/CPU improvement claimed.
- Actual product allocation callsites, generated sdkconfig, heap snapshots and runtime stress traces remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 10. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_caps.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/heap_caps.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_trace.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_task_info.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/heap_task_info.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/heap_debug.rst
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/mem_alloc.rst

## 11. Conclusion
The correct C3 Wi-Fi headroom metric is not generic free heap: the adapter's internal allocation callbacks require the intersection of byte-addressable, DMA-capable and internal memory. Track free, low-water and largest block for that exact capability set. Keep intrusive heap diagnostics out of performance builds; trace in a dedicated instrumented image, then confirm every candidate in a clean uninstrumented build.