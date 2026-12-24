# Agent 98 — Independent Optimization Research 01
Date: 2026-12-24
Scope: ESP32-C3 / ESP-IDF 6.1.1 public-contract research; flash, internal RAM, CPU timing and Wi-Fi resource/power optimization.
Status: DESK RESEARCH RECORDED. No firmware implementation, target build, physical measurement, or safety-gate closure.

## 1. Executive result

The prior Agent 00 catalogue already contains substantial primary-image reverse-engineering and arithmetic. This report does not repeat those observations as new discoveries. It cross-checks the remaining optimization decisions against the official ESP-IDF 6.1.1 ESP32-C3 documentation and turns them into a ranked, independently measurable experiment plan.

The strongest new, numerically bounded RAM candidate is the Wi-Fi static RX pool: the existing six-image reverse-engineering record identifies 10 static RX buffers and RX AMPDU enabled with a block-ack window of 6. The official ESP-IDF 6.1.1 guide explicitly describes a 10-to-6 reduction as saving 6,400 bytes and cautions against going below 6 while AMPDU is enabled. This is a configuration experiment, not an approved production change or measured saving.

A second major candidate is comparing the observed 16 × approximately 1,600-byte static TX pool (approximately 25,600 bytes of requested buffer capacity) against the official dynamic-TX mode. Dynamic TX is allocated per transmitted frame and is freed after transmission; it trades fixed reservation for variable heap demand and must be stress-measured. It is not a guaranteed 25.6 KB reduction.

## 2. Evidence reconciliation and optimization candidates

### 2.1 Wi-Fi static RX: bounded 6,400-byte experiment

**Existing THERMION evidence:** Stage 34 records, across all six pinned primary images, 10 static RX buffers, 16 static TX buffers, dynamic RX limit 32, TX dynamic count 0, RX AMPDU enabled and RX BA window 6. These are extracted configuration requests, not measured concurrent heap residency.

**Independent public contract:** The ESP-IDF 6.1.1 ESP32-C3 Wi-Fi driver guide states that the default static RX pool is 10 × 1,600 bytes, that the pool is allocated at `esp_wifi_init()` and released at `esp_wifi_deinit()`, and that reducing it from 10 to 6 saves 6,400 bytes. It explicitly advises against values below 6 unless AMPDU is disabled.

**Candidate:** Keep RX AMPDU enabled and BA window at 6; test only static RX count 6 against baseline 10. This is the lowest public-doc-supported candidate consistent with the currently observed BA window. Do not infer that the driver will maintain throughput or loss behavior with the smaller pool.

**Required acceptance:** Measure internal free heap, largest DMA-capable block where applicable, packet loss, retransmission, throughput, callback/telemetry latency and thermal-control scheduling jitter under steady telemetry, burst RX, reconnect, AP congestion and provisioning. Reject the candidate on unacceptable loss, tail latency, or control jitter. Never lower below 6 with AMPDU enabled.

### 2.2 Wi-Fi TX: static-to-dynamic comparison

**Existing THERMION evidence:** Stage 34 identifies 16 static TX buffers and no dynamic TX buffers in all six images. At the public guide's approximate 1,600-byte capacity per static buffer, the configured static capacity is approximately 25,600 bytes.

**Independent public contract:** ESP-IDF 6.1.1 documents static TX buffers as 16 × approximately 1,600 bytes by default. The alternative dynamic TX mode allocates a buffer when LwIP passes a frame to the Wi-Fi driver, sizes it according to the frame, and frees it after transmission. Static and dynamic TX modes are mutually exclusive. The frame is copied from the LwIP pbuf in either path.

**Candidate:** Build an A/B profile with dynamic TX enabled and a bounded dynamic TX count; compare it to the existing static-TX baseline. Do not assume the static 25,600-byte capacity is recovered as usable heap at every point, or that dynamic mode has lower peak usage. Include pbuf retention, allocator overhead, fragmentation, retransmission and concurrent outbound messages.

**Required acceptance:** Record TX queue occupancy, allocation failures, current free and largest free DMA-capable block, high-water usage, throughput and tail latency under bursty MQTT/HTTP telemetry and reconnect. Keep RX and TX experiments separate so attribution is possible.

### 2.3 Dynamic RX cap and buffer ownership

The official guide describes the dynamic RX buffer as a variable-length heap allocation that holds a copy of the static DMA RX buffer and remains associated with the LwIP pbuf path until consumed/released. The configured dynamic RX count limits the number of unfreed dynamic RX buffers; it is not a fixed byte reservation.

**Candidate:** Retain the existing dynamic RX cap of 32 for the baseline. After the static RX A/B experiment, evaluate a conservative cap sweep only where the exact ESP-IDF 6.1.1 Kconfig constraint is met (the configured dynamic RX limit must not be below the static RX pool). Use representative packet sizes and slow-consumer tests. A lower count may bound memory pressure but can reduce burst tolerance. No byte saving can be claimed from count alone.

### 2.4 Flash: compiler and configuration matrix

The official ESP-IDF 6.1.1 ESP32-C3 size guide establishes that:
- `idf.py size`, `size-components` and `size-files` expose static code, read-only data and static RAM contributors; the linker map identifies included archive members, discarded sections, final symbols and their source objects.
- The build already uses function/data sections and linker garbage collection (`-ffunction-sections`, `-fdata-sections`, `--gc-sections`) to discard unreachable sections. Do not claim these are a new optimization or add duplicate linker flags without evidence.
- `CONFIG_COMPILER_OPTIMIZATION_SIZE` (`-Os`) is the first size-oriented candidate. A matched `-O2` comparison is also warranted because the official guide notes that it can sometimes be smaller than the default. Undefined behavior can become visible under stronger optimization, so the full test suite and warnings matter.
- Disabling dynamic log-level/tag support is appropriate only if runtime per-module log control is not a product requirement. The guide quantifies an approximately 1 KB flash, 260-byte IRAM and 264-byte DRAM reduction for the documented option combination. Treat these as official guide deltas, not THERMION measurements.
- `CONFIG_COMPILER_SAVE_RESTORE_LIBCALLS` is available for RISC-V and trades a little performance for smaller code. It merits a separate benchmark after the actual compiler/toolchain is pinned.
- Disabling WPA3-SAE, SoftAP or enterprise security may reduce Wi-Fi code, but these options are feature/security decisions, not free compiler optimizations. The guide specifically notes WPA3 is mandatory for new Wi-Fi device certifications. Do not disable any security mode until the product threat model and required interoperability/certification profile explicitly permit it.
- Raising `CONFIG_ESP32C3_REV_MIN` can reduce size only when the physical silicon revision is verified and the supported-device policy allows dropping older revisions. It is not admissible as a paper-only size tweak.
- Silent assertions, silent panic, and removal of error-name lookup reduce diagnostic information. They are not recommended as default product changes in a thermal-control system; any experiment must retain an independently usable debug/witness profile and explicit fault-diagnosis acceptance.

**Experiment rule:** freeze the feature/configuration manifest, compile `-Os` and `-O2` independently, then vary one Kconfig candidate per build. Compare .bin, partition occupancy, ELF section totals, per-component/file size, IRAM/DRAM/BSS and test results. Do not compare a reduced-feature binary against a feature-complete baseline as if the compiler produced the saving.

### 2.5 RAM: const placement, stack sizing, Picolibc, and task count

The official ESP-IDF 6.1.1 ESP32-C3 RAM guide states:
- Read-only structures and buffers should be `const` so they can reside in flash instead of consuming RAM, where the APIs can accept const-qualified pointers. This is a low-risk source-level candidate for immutable tables and message templates.
- FreeRTOS task stacks are heap allocations. On ESP32-C3, `uxTaskGetStackHighWaterMark()` reports minimum remaining stack in **bytes**, not words. Measure after the task has traversed its peak-workload paths; leave margin for unobserved paths and future changes.
- The guide recommends the ESP32 hardware stack guard as the default/recommended stack-overflow protection. Preserve it; do not trade overflow detection away to claim lower overhead.
- Avoid stack-heavy formatting and large automatic arrays. The guide specifically identifies Picolibc as reducing `printf()` stack use substantially compared with Newlib; this independently supports the already-selected Picolibc toolchain direction.
- Combining tasks can reduce stack RAM only when their work can safely be serialized. It is not appropriate to collapse independent thermal supervision, fault handling, watchdog feeding or time-critical acquisition merely to reduce task count.
- Wi-Fi and other feature buffers may be allocated from heap at feature initialization and freed at deinitialization. Distinguish lifecycle peak RAM from static `.data/.bss`; moving a buffer from static to dynamic allocation does not necessarily reduce peak memory.

**Candidate sequence:** (1) make truly immutable lookup tables const; (2) collect per-task stack high-water values under each stress profile; (3) compare Picolibc formatting paths; (4) review task consolidation only for noncritical serialized jobs. No stack-size reduction is accepted from source inspection alone.

### 2.6 CPU and Wi-Fi power policy

The ESP-IDF 6.1.1 power-management guide describes CPU/APB dynamic frequency scaling and automatic Light-sleep as lock-driven. Components acquire power-management locks to express clock and sleep requirements; the guide advises minimizing lock use because higher requested frequencies and disabling Light-sleep increase current. It also documents added interrupt latency when power management is enabled; the exact cost depends on frequency transitions and target configuration.

The ESP32-C3 Wi-Fi low-power guide distinguishes:
- Modem-sleep: maintains the Wi-Fi connection while the PHY sleeps between required intervals; CPU and other modules remain powered.
- Modem-sleep + DFS: combines radio sleep with CPU/APB frequency control.
- Automatic Light-sleep: can reduce idle current further but pauses CPU execution and requires compatible tickless-idle/wakeup configuration.
- Longer Wi-Fi listen intervals can improve power use while increasing response latency. Broadcast reception and timely control messages must be included in the acceptance criteria.

**Candidate:** do not select a global low-power mode from average-current claims. Instrument power-lock acquire/release ownership, CPU/APB residency, time spent idle, RF active intervals, inbound control latency, reconnect latency, sensor sample age and task jitter. Evaluate modem-sleep first; test DFS separately; only test automatic Light-sleep once every wake source and timer/ISR requirement is enumerated. A thermal-control deadline must never depend on an unbounded network wake interval.

## 3. Ranked experiment backlog

| Rank | Experiment | Candidate / expected resource direction | Primary risk | Minimum evidence |
|---:|---|---|---|---|
| 1 | Static RX 10 → 6 | Officially documented 6,400 B static-pool reduction | RX loss/throughput under bursts | Stress packet loss, latency, heap and control jitter |
| 2 | Static TX → dynamic TX | Replace ~25,600 B configured static capacity with frame-sized dynamic allocations | Heap fragmentation, DMA allocation failure, burst latency | Peak/largest DMA heap, queue depth, allocation-failure and burst tests |
| 3 | `-Os` vs `-O2` | Smaller flash/possibly better execution depending on code | UB exposure; changed timing | Same-feature reproducible builds, full tests, map/ELF comparison |
| 4 | Const data placement | Move immutable initialized data from RAM to flash | Incorrect mutability assumptions / access cost | Map-file placement audit and tests |
| 5 | Picolibc formatting path | Lower stack demand for formatting | libc/API behavior and formatting compatibility | Format test corpus and high-water measurement |
| 6 | Stack tuning with guard retained | Reduce unused stack allocation | Overflow under rare/deep paths | All-task high-water data under stress plus safety margin |
| 7 | DFS + modem-sleep | Lower average CPU/RF power | ISR/task/network latency | Lock trace, latency distribution, sample age, current trace |
| 8 | Logging footprint | Reduce flash/IRAM/DRAM only where runtime dynamic tags are unnecessary | Loss of field diagnostics | Separate production and debug profiles; fault diagnosis test |

## 4. Matched-profile measurement contract

Every A/B build must record:
1. Exact repository commit, ESP-IDF tag/commit, compiler/binutils versions, target revision, sdkconfig hash, feature manifest and build command.
2. `.bin`, partition occupancy, ELF/map files, `idf.py size`, `size-components`, `size-files`, static IRAM/DRAM/BSS and per-component deltas.
3. Runtime internal heap by capability: current free, largest free block and low-water mark; note that capability heap APIs and per-region historical minima are not necessarily a synchronized snapshot.
4. Per-task stack size and minimum remaining bytes, task state/count, queue occupancy, allocation failures and cleanup after disconnect/reconnect.
5. CPU execution and scheduling-latency distributions; ISR-to-worker latency; sensor sample age; thermal control jitter; watchdog and fault response.
6. Wi-Fi RSSI/channel/AP/DTIM, TX/RX throughput, packet loss/retry, reconnect time, radio mode/lock residency and supply current trace.
7. Repeated trials across boot, disconnected idle, associated idle, telemetry steady-state, reconnect storm, provisioning, OTA staging and safe isolated fault-injection. Change one optimization variable at a time.

Report median and tail/worst-case observations with sample counts; averages alone are insufficient. Preserve raw machine-readable artifacts and verifier scripts. A setting is not accepted because it compiles or because its theoretical allocation is smaller.

## 5. Clean-room, safety and provenance boundaries

- This report uses public ESP-IDF documentation as implementation-neutral platform contracts. It does not transfer Panda Breath, EmberCore or EmberBase implementation details into THERMION.
- Existing Agent 00 six-image observations remain analyst evidence; they are not a product configuration specification or a safety proof.
- The 6,400-byte RX number and ~25,600-byte TX capacity are configuration arithmetic, not achieved THERMION savings.
- Do not infer GPIO mappings, heater/fan behavior, NTC calibration, independent cutoff, reset behavior, partition layout or secure-boot/eFuse state from these optimization documents.
- No target firmware build, flash, energization, physical measurement, clean-room staffing attestation or P0 closure is claimed.
- The mandatory independent clean-room analyst/implementer separation and review process remains open.

## 6. Public source references (ESP-IDF 6.1.1, ESP32-C3)

1. Binary size, linker map and compiler/configuration optimizations: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html
2. RAM, stack, Picolibc, task and heap optimization: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/ram-usage.html
3. Wi-Fi buffer data paths and sizes: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/wifi-driver/overview.html
4. Power management and lock behavior: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/power_management.html
5. Wi-Fi low-power modes: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/low-power-mode/low-power-mode-wifi.html
6. Heap diagnostic APIs and their semantics: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/heap_debug.html
7. FreeRTOS task stack high-water API: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/freertos_idf.html

## 7. Conclusion

The next optimization pass should prioritize the 6,400-byte static-RX A/B experiment and static-versus-dynamic TX comparison, followed by size-optimization builds and real task/heap profiling. No numeric performance or product budget is approved until an independent THERMION build is measured on the verified target. Keep the thermal safety and clean-room gates intact.
