# Agent 98 — ESP32-C3 Heap Capabilities, Fragmentation, Allocation Placement and Diagnostic-Overhead Budget 42
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned heap_caps allocator, multi_heap/TLSF wrapper, memory-region registration, poisoning implementation, heap Kconfig and official memory-allocation/heap-debug documentation.
Status: allocator policy and measurement semantics verified; actual THERMION heap-region map, largest-block time series, allocation trace and generated diagnostic sdkconfig remain open.

## 1. Executive findings
1. ESP-IDF does not expose one homogeneous heap. It registers multiple regions with capability masks; each allocation request is eligible only for heaps satisfying every requested capability bit. A total free-heap number across `MALLOC_CAP_8BIT` is not interchangeable with free internal, DMA-capable or executable memory.
2. On the default allocator path, standard `malloc()` calls `heap_caps_malloc_default()`. At startup the allocator's `malloc_alwaysinternal_limit` is initialized to `-1`, which disables external allocations; `malloc()` therefore requests `MALLOC_CAP_DEFAULT | MALLOC_CAP_INTERNAL` unless application code explicitly calls `heap_caps_malloc_extmem_enable()`. Do not assume that a large generic malloc is automatically moved to external RAM.
3. `heap_caps_malloc(size, MALLOC_CAP_DEFAULT)` is not guaranteed to follow the same placement policy as `malloc(size)`. The former asks for any heap matching the capability mask; the latter uses the default allocator policy, which may prefer/require internal RAM. Code review should record the exact API and requested capability mask for every large allocation.
4. Heap regions are sorted by ascending size when registered. The allocator walks from the head, so when multiple heaps satisfy the same capabilities, smaller matching heaps are used first, preserving larger contiguous regions for future large allocations. This is a fragmentation-management policy, not a promise that every request uses the smallest physical memory bank in all capability combinations.
5. ESP32-C3 has no PSRAM capability declaration in the inspected target capability header. A C3 design must not assume that moving arbitrary malloc/TLS/OTA buffers to PSRAM is available. Internal DRAM, D/IRAM and IRAM capability pools remain finite and compete with static code/data and cache-off requirements.
6. `MALLOC_CAP_DMA` is a distinct eligibility constraint. The official guide says it excludes external PSRAM in the general DMA allocation path. A buffer that is 8-bit addressable is not automatically DMA-capable; use the narrowest capability mask that matches the peripheral contract and confirm the returned pool.
7. D/IRAM memory can be allocated as either data RAM or instruction RAM. Allocating from a D/IRAM region decreases both the `MALLOC_CAP_8BIT` and `MALLOC_CAP_32BIT` free-space views. Summing those two capability totals double-counts overlapping physical memory and produces a false total-RAM number.
8. `MALLOC_CAP_32BIT` allows the allocator to use IRAM, but the returned pointer may only be accessed through 32-bit loads/stores. Byte/halfword/arbitrary unaligned accesses can fault; this is not a general-purpose heap for strings, packed protocol buffers or ordinary C/C++ objects.
9. The allocator's standard `free_size` aggregate and `largest_free_block` answer different questions. `heap_caps_get_free_size(caps)` sums every matching region; `heap_caps_get_largest_free_block(caps)` reports the largest single allocation possible with those capabilities. A system may have enough total free bytes but fail a TLS certificate, Wi-Fi DMA or OTA allocation because no individual matching block is large enough.
10. Fragmentation should be tracked per capability class as `largest_free_block / total_free_bytes` alongside absolute values and low-water marks. The ratio is a diagnostic indicator, not a universal pass/fail threshold; compare it with the largest expected request and its required capability mask.
11. `heap_caps_get_minimum_free_size()` adds the low-water marks of each matching registered heap. The documentation warns that each heap may have reached its minimum at a different time; the aggregate is a worst-case indication, not necessarily a snapshot that ever existed at one instant. Heaps dynamically registered after startup are not included in that minimum calculation.
12. The multi_heap layer uses TLSF pools and serializes each heap operation with its heap lock. Allocation/free updates free/minimum counters under that lock. Contention on one shared capability heap can therefore couple unrelated tasks that allocate from the same region; high-frequency ISR allocation is explicitly discouraged because heap calls can delay other interrupts.
13. A `realloc()` can resize in place when the adjacent free space permits; otherwise allocator work may require a new block and data movement. Large frequently growing buffers are therefore a fragmentation and CPU-cost risk. Prefer fixed-capacity buffers, bounded rings and explicit ownership over repeated grow/shrink cycles in control and network paths.
14. `heap_caps_malloc_prefer()` tries capability masks in the caller-supplied order and returns the first successful allocation. This is a useful explicit fallback mechanism, but the fallback must preserve semantic requirements: falling from DMA-capable internal memory to generic memory is not safe if the peripheral still performs DMA.
15. On allocation failure, the standard API returns NULL after invoking the allocation-failure reporting path; `CONFIG_HEAP_ABORT_WHEN_ALLOCATION_FAILS` defaults off. Product code must handle NULL at the call site. Enabling global abort is a diagnostic/policy choice, not a substitute for critical-path failure handling.
16. Heap poisoning defaults disabled. Light/comprehensive poisoning injects a header and tail canary around each allocation and changes memory layout/overhead; comprehensive mode also checks fill patterns. Measurements from a poisoning build are not production allocator-size/throughput measurements.
17. Poisoning's current implementation defines its per-allocation overhead as `sizeof(poison_head_t) + sizeof(poison_tail_t)`. On C3 the exact usable/block overhead also depends on allocator alignment and block metadata; do not publish a single universal byte cost without the actual ABI/build and allocation-size distribution.
18. Heap tracing defaults off. Enabling it adds code size and a small inactive overhead to malloc/free/realloc; while active it makes allocation/free operations substantially slower. Stack-depth increases trace-record size and slows allocations. The standalone record buffer can be external RAM, but then ISR allocations cannot be recorded.
19. Standalone tracing with list-only records uses less memory, but free operations get slower as the record list grows, especially in `HEAP_TRACE_ALL`. The optional hash map speeds lookup at the cost of map memory; default hash entry count is 512 and each entry uses 8 bytes. Diagnostic overhead must be isolated from clean CPU/RAM measurements.
20. Heap-trace 'leaks' are not automatically true leaks. The official guide lists late frees after trace stop, allocations from other tasks, libc stdio locks, floating-point printf allocations, Wi-Fi/Bluetooth/TCP buffers and TCP TIME_WAIT retention as common false positives. Repeated identical test runs and ownership/lifetime correlation are required.
21. The heap task-tracking feature can attribute allocations to tasks, but it changes instrumentation/runtime behavior and has a documented scheduler-state restriction: allocation/free or task-tracking API use while the scheduler is not running (for example after `vTaskSuspendAll`) can crash. It is a diagnostic profile, not a production baseline.
22. The strongest optimization policy for THERMION is to eliminate avoidable allocation churn first, retain fixed internal/DMA pools only where required, move noncritical long-lived byte buffers to an eligible larger memory class only if the hardware truly supports it, and test allocation peaks by capability rather than using one global free-heap number.

## 2. Capability semantics and C3 constraints
Key capability meanings:
| Capability | Contract |
|---|---|
| `MALLOC_CAP_8BIT` | Byte-addressable memory for ordinary data |
| `MALLOC_CAP_32BIT` | 32-bit-accessible memory; may include IRAM |
| `MALLOC_CAP_INTERNAL` | Internal memory that remains accessible when flash/PSRAM cache is disabled |
| `MALLOC_CAP_DMA` | DMA-capable memory; general guide excludes external PSRAM |
| `MALLOC_CAP_SPIRAM` | External SPI RAM, only where the SoC/board provides it |
| `MALLOC_CAP_EXEC` | Executable memory capability |

The C3 target capability header inspected here defines the single-core CPU, internal memory protection and other C3 peripherals, but does not define `SOC_SPIRAM_SUPPORTED`. Therefore do not include a PSRAM fallback in a C3 memory budget unless a separate module/board-specific supported memory controller and Kconfig configuration proves it exists.

Memory-view caveat:
- A D/IRAM region may satisfy multiple capability masks.
- `MALLOC_CAP_8BIT` and `MALLOC_CAP_32BIT` totals can overlap physically.
- `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT` is a stricter intersection than either capability alone.
- `MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT` is appropriate for internal byte-addressable DMA payloads when the peripheral requires all three.
- Never add free-size values from overlapping masks to estimate total RAM.

## 3. Default malloc vs explicit heap_caps placement
The heap allocator starts with external allocations disabled (`malloc_alwaysinternal_limit = -1`). `heap_caps_malloc_extmem_enable(limit)` changes that policy:
- If the limit is still -1, `malloc()` requests default + internal memory.
- If external allocation is enabled, allocations at/below the configured limit prefer internal memory; larger allocations prefer default + SPIRAM.
- If the preferred capability request fails, the default allocator retries with the less restrictive `MALLOC_CAP_DEFAULT` mask.

This behavior means enabling external-memory allocation globally changes placement for all libraries that use ordinary `malloc()`. Such a change must be audited across TLS, lwIP, event payloads, C++ standard library, logging and application code—not just one large buffer.

`heap_caps_malloc_prefer()` is more explicit: callers provide an ordered list of capability masks. Keep fallback order aligned with correctness. Examples:
- DMA payload: internal DMA-capable first; fail safely if no compatible fallback exists.
- TLS certificate/HTTP byte buffer on a C3: internal 8-bit only unless a proven alternative memory region exists.
- Long-lived telemetry history: may use a less constrained 8-bit pool only if the target has one and cache-off access is not required.

## 4. Multi-heap/TLSF mechanics and fragmentation
Each registered region gets its own multi_heap/TLSF pool. The wrapper tracks `free_bytes`, `minimum_free_bytes` and a lock. The allocator registers contiguous regions with the same memory type as coalesced heaps, then inserts registered heaps in ascending size order.

Allocation path concepts:
1. The public heap_caps API validates size/capability and selects every registered heap matching the requested capability mask.
2. The multi_heap wrapper locks the selected heap.
3. TLSF chooses a suitable block from that pool.
4. The wrapper updates free and minimum-free counters and releases the lock.
5. Free returns the block to the same owning heap and updates the counters under the same lock.

The largest free block is computed by walking free blocks in the TLSF pool. This value is more important than total free bytes for large contiguous demands. For every critical allocation class, capture:
- total free bytes;
- largest free block;
- minimum free bytes;
- largest/total fragmentation indicator;
- allocation request size and capabilities;
- allocation failure count and owning task/component.

Recommended capability-specific watch list for the product:
| Class | Typical consumers |
|---|---|
| Internal + 8-bit | FreeRTOS task/control objects, driver metadata, callback contexts |
| Internal + DMA + 8-bit | Wi-Fi/ADC/SPI/I2S DMA payloads and descriptors where required |
| 8-bit | General application buffers |
| 32-bit | Strictly aligned numeric/pointer arrays only; validate CPU access width |
| Executable/IRAM | ISR code and tightly constrained cache-off execution |

Do not infer that all Wi-Fi RX buffers, TLS buffers or GPTimer objects use the same heap. The relevant driver sources explicitly request different capabilities; preserve those component-level contracts.

## 5. Allocation-failure policy and ISR boundary
`heap_caps_register_failed_alloc_callback()` provides a failure hook. It should be concise, nonblocking and allocation-free because the hook is called from the allocation failure path. Avoid formatted logging that itself allocates or recursively triggers the allocator.

`CONFIG_HEAP_ABORT_WHEN_ALLOCATION_FAILS` defaults off. The product should distinguish:
- optional telemetry/history allocation failure: degrade/drop optional feature;
- critical control-state allocation failure: preallocate during startup or enter explicit safe state;
- DMA allocation failure: stop the associated transfer and preserve output safety;
- TLS/OTA allocation failure: abort the network/update operation without corrupting the running image.

Heap functions are technically callable from ISR according to the API guide, but explicitly discouraged because they may delay other interrupts and the support could be removed in a future update. Preallocate all ISR buffers and avoid heap operations in GPTimer/GPIO/ADC callbacks.

## 6. Diagnostics and measurement perturbation
Default diagnostic baseline:
| Feature | Default |
|---|---|
| Heap poisoning | Disabled |
| Heap tracing | Off |
| Heap trace stack depth when enabled | 2 by default (RISC-V no-frame-pointer profile may force 0) |
| Heap trace hash map | Off |
| Heap trace hash-map entries | 512 if enabled |
| Heap allocation failure abort | Off |
| Heap task tracking | Off unless selected |

Poisoning adds canary headers/tails and may fill allocated/freed memory. Light mode checks canaries; comprehensive mode adds more extensive fill-pattern checks. It materially changes the allocator's per-block geometry and CPU path.

Heap tracing:
- `HEAP_TRACE_ALL` records allocations and frees.
- `HEAP_TRACE_LEAKS` removes records after frees and therefore focuses on outstanding allocations.
- The standalone trace buffer must be initialized before tracing starts.
- External trace storage prevents recording ISR allocations.
- A stack-depth increase stores more caller frames and slows allocation.
- Hash map speeds free-record lookup but consumes memory; list-only uses less trace RAM but free becomes slower as records accumulate.

Use at least two distinct builds:
1. Diagnostic build: heap tracing/poisoning/task tracking enabled as needed to find ownership/lifetime faults.
2. Clean performance build: tracing and poisoning disabled; identical workload and telemetry points, measuring production allocation/latency.

Never compare a poisoning/trace run directly against the production heap watermark as if both used identical allocator behavior.

## 7. Fragmentation and high-water measurement protocol
Capture at controlled checkpoints:
1. after `app_main` initialization;
2. after Wi-Fi driver start and DHCP/IP acquisition;
3. after first TLS handshake and certificate verification;
4. after steady-state MQTT/HTTP/TCP traffic;
5. after repeated disconnect/reconnect cycles;
6. during maximum-size OTA download and flash write;
7. after OTA completion/TLS close and network idle;
8. after repeated full workload cycles.

At each checkpoint log `heap_caps_get_free_size`, `heap_caps_get_largest_free_block`, `heap_caps_get_minimum_free_size` and `heap_caps_get_info` for at least internal+8-bit, internal+DMA+8-bit, general 8-bit and 32-bit classes. Record both values and the largest expected next allocation. Add `heap_caps_get_info` block counts to correlate number of small free fragments.

Low-water semantics caveat: summed per-heap minima may have occurred at different times, and heaps dynamically added after startup are excluded. Use time-series snapshots for phase correlation and built-in minima for conservative historical bounds.

Run the same checkpoint series after repeated reconnect/OTA/NVS compaction and across warm resets. A growing gap between total free and largest free block, or a declining largest-block ratio after each cycle, is a stronger fragmentation signal than a single low free-heap sample.

## 8. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| HEAP-42-01 | C3 region/capability inventory | Dump registered heaps and SOC region descriptors | Every pool and overlapping capability understood |
| HEAP-42-02 | Default malloc policy | Confirm extmem limit and ordinary malloc placement | No unintended external-memory assumption; allocations use intended pool |
| HEAP-42-03 | Largest-block time series | Checkpoint during Wi-Fi/TLS/OTA/reconnect | All largest-block demands retain documented margin |
| HEAP-42-04 | DMA capability audit | Inventory every driver/application DMA allocation | All DMA addresses match peripheral capability/alignment |
| HEAP-42-05 | D/IRAM overlap | Compare 8-bit and 32-bit capability stats | No double-counting in RAM budget |
| HEAP-42-06 | Allocation churn | Heap trace repeated lifecycle cycles | No persistent growth; ownership and free timing accounted |
| HEAP-42-07 | TLS/OTA concurrent peak | Largest-block and internal/DMA tracking through handshake/download | No allocation failure at worst overlap |
| HEAP-42-08 | Failure path | Force controlled allocation failures per capability | Optional functions degrade; critical path enters safe state |
| HEAP-42-09 | Diagnostic perturbation | Trace/poison on vs off identical workload | Production metrics taken only from clean build |
| HEAP-42-10 | Fixed-buffer A/B | Replace repeated realloc/churn with bounded fixed storage | Lower churn/fragmentation with RAM cost quantified |

## 9. Measurement contract
Record exact IDF commit and generated sdkconfig; registered heap start/end/type/capabilities; available memory region map; ordinary malloc external-memory policy; all `heap_caps_malloc` callsites and capability masks; size/alignment distributions; heap owner/task; current and minimum free size; largest free block; allocated/free block counts; fragmentation indicator; failure callbacks; heap tracing/poisoning/task tracking settings; DMA descriptor/buffer requirements; IRAM/DRAM code/data placement.

Stress normal boot, Wi-Fi initialization, dynamic RX/TX, I2C and ADC buffers, TLS handshake, multiple TCP sockets, event payload bursts, reconnect churn, NVS compaction, OTA erase/write/finalize, flash cache-off periods and deliberate low-memory failure injection. Report p50/p95/p99/max allocation latency where measurable, not only bytes.

## 10. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 heap_caps/multi_heap/poisoning sources, headers, C3 SoC capabilities and official documentation only.
- No proprietary firmware, private binary, credentials or device dump copied.
- No allocator policy, heap capability, poisoning, tracing or task-tracking setting changed.
- No THERMION free-heap, fragmentation, CPU-overhead or RAM-saving result claimed.
- Actual region map, runtime allocation callsites, largest-block trace and generated sdkconfig remain open.
- No critical ISR performs dynamic allocation; independent thermal cutoff and safe output state remain mandatory.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/heap_caps.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/heap_caps_init.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/multi_heap.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/multi_heap_poisoning.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/Kconfig
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_caps.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/heap/include/esp_heap_trace.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/mem_alloc.rst
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/heap_debug.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 12. Conclusion
On C3, memory availability must be budgeted by capability and largest contiguous block, not one free-heap total. Standard `malloc()` defaults to internal byte-addressable memory until the application explicitly enables external allocation; DMA and cache-off buffers require stricter placement; D/IRAM statistics overlap; and diagnostics materially perturb allocator cost. The best next optimization is an allocation-callsite inventory and phase-based largest-block trace, followed by fixed-buffer/churn reduction only where measurements show a real peak or fragmentation problem.