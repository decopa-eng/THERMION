# Agent 98 — Wi-Fi Memory and Power-Management Contract Deep Dive 02
Date: 2026-12-24
Target scope: ESP32-C3, ESP-IDF v6.1.1 public contracts
Research lane: independent optimization research; no firmware implementation
Status: documentation/Kconfig evidence cross-check complete; target-specific configuration and measurement remain OPEN

## 1. Why this pass exists

Agent 98 report 01 identified Wi-Fi RX/TX buffer A/B experiments and modem-sleep + DFS as candidates. This pass resolves the actual ESP-IDF v6.1.1 Kconfig ranges, defaults and dependency semantics, then connects them to ESP32-C3 heap capabilities and the documented power/latency trade-off. It does not claim new measurements from THERMION hardware.

Primary project baseline already recorded by Agent 00:
- All six primary application images select 10 static RX buffers, 16 static TX buffers, dynamic RX limit 32, no dynamic TX buffers, RX AMPDU enabled and RX BA window 6.
- The six-image record is reverse-engineered configuration evidence, not a THERMION sdkconfig or runtime heap trace.
- The target is ESP32-C3, but the exact board/silicon revision, external memory presence and final SDK configuration have not yet been verified.

## 2. Exact ESP-IDF v6.1.1 Wi-Fi Kconfig contract

Source: ESP-IDF v6.1.1 ESP32-C3 Configuration Options Reference:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/kconfig-reference.html

### 2.1 Static RX buffer count

`CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM`:
- Range: 2–25.
- Default: 10.
- Each buffer: approximately 1.6 KB.
- Lifetime: allocated at `esp_wifi_init()`, released at `esp_wifi_deinit()`.
- The buffers receive 802.11 frames. A higher count may improve throughput at increased memory cost.
- With RX AMPDU enabled, Espressif recommends count equal to or greater than `CONFIG_ESP_WIFI_RX_BA_WIN` for better throughput and compatibility.

The six-image observed pair is 10 static RX buffers and RX BA window 6. Therefore a count of 6 is the smallest value aligned with the documented recommendation for that observed BA window; it is not a hard minimum imposed by Kconfig. Values 2–5 are syntactically permitted but depart from the recommendation when AMPDU is enabled.

Arithmetic:
- Baseline configured capacity: 10 × ~1.6 KB = ~16.0 KB.
- Candidate capacity: 6 × ~1.6 KB = ~9.6 KB.
- Nominal configured-capacity delta: ~6.4 KB (6,400 bytes using the guide's decimal approximation).
- This delta is not a measured reduction in free heap and must not be reported as a realized saving.

### 2.2 Dynamic RX count

`CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM`:
- Range: 0–128 on the documented ESP32-C3 v6.1.1 configuration.
- Default: 32.
- Value 0 means unlimited allocations subject to available memory.
- Each buffer size varies with received frame length.
- A frame is copied into a dynamic RX buffer and delivered to the higher layer; the dynamic buffer is freed after the higher layer successfully receives the frame.
- A finite limit should be at least the static RX buffer count.

Important correction to simplistic capacity reasoning: dynamic RX count is not a byte budget. It is a concurrency ceiling over variably sized frame allocations. A value of 0 removes the count ceiling and can lead to memory exhaustion when ingress outruns application/network-stack consumption. The six-image value 32 is a selected firmware request, not proof that 32 buffers are simultaneously allocated.

Candidate policy:
- Keep 32 as baseline.
- Do not sweep dynamic RX below static RX.
- Consider a bounded downward sweep only after packet-size distribution, consumer lag, pbuf retention and loss/retry are observable.
- Do not change static RX and dynamic RX in the same experiment.

### 2.3 Static versus dynamic TX

`CONFIG_ESP_WIFI_TX_BUFFER` selects one of two mutually exclusive allocation strategies:
- Static TX: allocated on Wi-Fi initialization and released on deinitialization; each buffer is fixed at approximately 1.6 KB.
- Dynamic TX: allocated as each frame is passed from the TCP/IP stack to the driver; frame-sized allocation is freed after transmission.
- ESP-IDF v6.1.1 Kconfig explicitly recommends Static when PSRAM is enabled, to guarantee enough Wi-Fi TX buffers, and Dynamic when PSRAM is disabled, to improve RAM utilization.

Count options:
- Static TX count: 1–64, default 16 when static mode is selected.
- Dynamic TX count: 1–128, default 32 when dynamic mode is selected.
- The driver copies each upper-layer TX packet into a Wi-Fi TX buffer.
- In static mode, when static buffers are exhausted, the driver can cache upper-layer packets in a dedicated queue. This introduces a queue/buffering dimension beyond the nominal static pool.

Decision consequence:
- If the final controller is confirmed to have no PSRAM, Dynamic TX deserves the first comparison profile because the official target-specific Kconfig help recommends it.
- If PSRAM is present/used for Wi-Fi/LwIP allocations, do not select Dynamic based solely on the C3 family name; the documented recommendation changes to Static.
- ESP32-C3 module/board identity and actual PSRAM configuration are therefore an explicit decision input, not an assumption.
- Dynamic TX may reduce fixed initialization reservation but increases variable heap pressure and allocation-failure exposure during bursts. Static TX may reserve more memory continuously but provide a predictable pool. Neither is universally superior.

### 2.4 RX management buffers

The same v6.1.1 reference reports:
- Static RX management buffers are allocated at Wi-Fi initialization and released at deinitialization.
- Each static management buffer is approximately 500 bytes.
- Dynamic management buffers are allocated when a management frame is received and freed after the driver processes it.
- The Kconfig help says static should be selected first to prevent memory fragmentation.
- The documented default management count is 5.

The previous six-image inventory records management buffer type/count as static / 5. This creates a separate ~2.5 KB nominal management-buffer capacity that must not be conflated with the 802.11 data RX pool. The value is an approximate configured footprint, not a measured heap delta.

## 3. Allocation-capability consequences on ESP32-C3

Source: ESP-IDF v6.1.1 ESP32-C3 Heap Memory Allocation:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/mem_alloc.html

Relevant contracts:
- ESP32-C3 has capability-separated DRAM, IRAM and D/IRAM heaps.
- `MALLOC_CAP_DMA` requests memory suitable for DMA engines and excludes external PSRAM.
- `MALLOC_CAP_8BIT` means byte-addressable memory; DRAM heaps provide this capability.
- `MALLOC_CAP_32BIT` may allow IRAM to be used, but the returned storage may only be accessed using 32-bit loads/stores. Byte/string operations can trigger a fatal LoadStoreError.
- D/IRAM allocations reduce the free accounting for both DRAM and IRAM because they consume a shared physical region.
- A lower total-free figure and a lower largest-free-block figure are different constraints. A buffer may fail even when aggregate free bytes appear sufficient if the required capability/contiguous block is unavailable.
- Heap functions are thread-safe, but ESP-IDF explicitly discourages heap calls from ISR because they may delay other interrupts; ISR buffers should be preallocated.

Implications for Wi-Fi and network optimization:
1. Generic `heap_caps_get_free_size(MALLOC_CAP_8BIT)` is not sufficient to prove that a requested DMA-capable allocation will succeed.
2. Every runtime memory experiment should log at least `MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA`-compatible free and largest block where those are the actual component requirements, alongside default/8-bit heap metrics. Confirm exact capability masks used by the pinned ESP-IDF component before designing the logger.
3. Do not add DRAM, IRAM and D/IRAM free values together; aliases/shared regions can double-count capacity.
4. Do not move radio/ISR-owned buffers into 32-bit-only memory without proving that all accesses are word-sized and aligned.
5. Prefer fixed/preallocated storage for deadline-sensitive ISR paths. Do not allocate/free on the critical thermal or interrupt path merely to improve average RAM utilization.
6. A dynamic buffer strategy changes allocation timing and fragmentation exposure; it does not guarantee lower peak memory.

## 4. Wi-Fi power-management timing and latency contract

Source: ESP-IDF v6.1.1 ESP32-C3 Wi-Fi Low-Power Mode:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/low-power-mode/low-power-mode-wifi.html

### 4.1 Three independent power variables

The official guide separates:
- Interval: how often Wi-Fi-related modules are active. Larger intervals generally improve power under otherwise identical conditions, but slow response.
- Period: how long Wi-Fi remains active during each opportunity. Shorter active duration can improve power, but reducing it can affect communication reliability.
- Base current: current while Wi-Fi-related modules are inactive. Reducing this can improve total consumption, but powering down other modules affects function and wake-up time.

This means a current reduction cannot be evaluated separately from packet timeliness and delivery reliability.

### 4.2 Modem-sleep and listen interval

- Modem-sleep powers down the Wi-Fi PHY between Wi-Fi activities while the CPU and other modules remain powered.
- The station wakes according to DTIM or a configured listen interval, and can also wake to transmit.
- Minimum modem sleep follows the AP's DTIM cycle and wakes before each DTIM to receive beacon/broadcast information.
- Maximum modem sleep allows a configured listen interval; a larger interval can save more power but can miss DTIMs and broadcast data.
- The public API contract is `esp_wifi_set_ps(WIFI_PS_NONE | WIFI_PS_MIN_MODEM | WIFI_PS_MAX_MODEM)`.
- If Maximum Modem is selected, the station listen interval in `wifi_config_t` also has to be configured.

For THERMION, do not use Max Modem as an unattended default. It creates a direct trade-off between reduced radio wake frequency and timely delivery of unsolicited network/control messages. Any candidate must be tested against the actual AP DTIM, retransmission behavior, reconnect timing and product command-latency requirement.

### 4.3 Official sample current: context only

The ESP-IDF 6.1.1 guide includes ESP32-C3 Wi-Fi scenario values for a recommended Minimum Modem + DFS profile (160 MHz maximum CPU, 1 kHz RTOS tick, XTAL minimum frequency, automatic Light-sleep disabled). The published table reports average current 11.35 mA at DTIM 1, 10.71 mA at DTIM 3 and 10.32 mA at DTIM 10; corresponding DFS-off values are 21.47, 20.82 and 20.67 mA.

At DTIM 1 the sample difference is 10.12 mA, approximately 47.1% lower than the DFS-off sample. This is an Espressif documentation test result under its stated setup, not a THERMION prediction or measured saving. The guide's own methodology states the values are average current and were obtained in a shielded box. Board regulator, module, RF environment, AP, application load, traffic, sensor sampling and firmware configuration can change results.

### 4.4 DFS and interrupt response

Source: ESP-IDF v6.1.1 Power Management:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/power_management.html

Power management adjusts CPU/APB clock and can enter Light-sleep based on component lock ownership. Locks are reference-counted: every acquire must be matched by a release. Excessive locks prevent low-power states or higher-frequency reduction.

The public guide reports additional interrupt latency from enabling power management; it depends on frequency/transition state. The documented range includes a maximum 40 μs example for a 40-to-80 MHz transition on interrupt entry (with frequency scaling enabled), and a minimum 0.2 μs case under a different configuration. These figures are framework examples, not a worst-case THERMION ISR guarantee.

Acceptance must include:
- Lock owner, lock type, acquire/release timestamp and hold duration.
- CPU/APB frequency residency and transition count.
- ISR-entry and ISR-to-worker latency distributions, including transition cases.
- Thermal sample-to-decision and decision-to-output jitter.
- Watchdog servicing and independent fault response under Wi-Fi bursts and reconnect.
- A bounded policy for components that require a clock or no-Light-sleep lock.

### 4.5 Automatic Light-sleep is a separate experiment

The Wi-Fi low-power guide distinguishes modem-sleep (CPU remains on) from automatic Light-sleep (CPU paused). These modes are not interchangeable. Automatic Light-sleep requires compatible tickless-idle and wake-source configuration. Do not add it to the first modem-sleep + DFS A/B. Only investigate it after every required timer, GPIO interrupt, sensor wake source, communication latency and thermal-control scheduling dependency has been enumerated and measured.

## 5. Updated experiment matrix and decision gates

| ID | Baseline | Single variable | Required checks | Acceptance boundary |
|---|---|---|---|---|
| WIFI-RX-01 | Static RX 10, BA window 6, dynamic RX 32 | Static RX 6 | DMA-capable heap, RX loss, retries, throughput, latency, thermal jitter | Keep AMPDU; do not treat lower-than-BA as equivalent |
| WIFI-RX-02 | Static RX chosen and fixed | Dynamic RX count sweep, always >= static RX | Frame-size distribution, consumer lag, pbuf lifetime, allocation failure | No unlimited (0) buffer mode for production without hard memory proof |
| WIFI-TX-01 | Static TX 16 | Dynamic TX with bounded count | PSRAM status, DMA/internal heap, burst queue, largest block, allocation failures, tail latency | Select only after actual board memory configuration is known |
| WIFI-MGMT-01 | Static management buffers, count 5 | No change initially | Fragmentation, management-frame bursts, initialization peak | Preserve static as baseline; avoid simultaneous variable |
| WIFI-PM-01 | Existing/default power policy recorded exactly | Minimum Modem | RF current trace, DTIM, packet latency, command delivery, reconnect | No unacceptable command or telemetry delay |
| WIFI-DFS-01 | PM/DFS off or existing pinned state | Minimum Modem + DFS | Lock audit, CPU transition, ISR/task jitter, current | All control deadlines and fault paths pass |
| WIFI-LS-01 | Modem-sleep + DFS baseline | Automatic Light-sleep | Wake-source coverage, tickless idle, control/ISR latency | Separate approval after complete wake-source review |

## 6. Reproducible logging contract for the independent build

For each sample, persist:
- Monotonic timestamp and workload phase.
- Free bytes and largest block separately for default, internal, DMA-capable, and 8-bit capabilities as applicable.
- Allocation request size/capability, result, owner subsystem and lifetime class for instrumented allocations.
- Wi-Fi static/dynamic buffer counts and active mode from the exact sdkconfig.
- RX/TX packet counters, retries/loss, queue occupancy and reconnect timestamps.
- CPU frequency, APB frequency and PM-lock state transitions.
- Per-task stack high-water bytes and scheduling/ISR latency histograms.
- Current trace metadata: instrument, sample frequency, board revision, regulator, supply voltage and RF environment.
- Firmware commit, ESP-IDF exact commit/tag, compiler, sdkconfig hash and feature manifest.

Do not run heavy heap walking or verbose logging in a hard real-time path. Use low-overhead counters and export them outside the measured critical interval; separately quantify instrumentation overhead.

## 7. Corrections and clarifications to Agent 98 report 01

1. Static RX count 6 is not an absolute hardware/Kconfig minimum. The v6.1.1 Kconfig range is 2–25; count >= RX BA window is a recommendation when AMPDU RX is enabled. Six is the recommendation-aligned candidate only because the observed BA window is 6.
2. Dynamic RX count 32 is a count ceiling, not a known 32-buffer byte reservation or a fixed 32 × 1.6 KB cost.
3. The official Kconfig recommends Dynamic TX when PSRAM is disabled and Static TX when PSRAM is enabled. Board/module memory configuration must be verified before selecting a THERMION policy.
4. The approximate 25,600-byte static TX capacity is not automatically available to general heap if TX is changed to Dynamic. Dynamic TX creates variable frame-sized allocations and may increase fragmentation/peak pressure.
5. `MALLOC_CAP_DMA`, `MALLOC_CAP_INTERNAL`, `MALLOC_CAP_8BIT` and generic default heap figures represent different capability sets. Do not aggregate or substitute them without checking the actual allocation contract.
6. The official power sample values are a shielded-box reference result, not a product estimate. The approximately 47.1% difference at DTIM 1 is arithmetic over the documented averages only.
7. Modem-sleep + DFS and automatic Light-sleep are distinct designs. Do not enable the latter as a hidden extension of the former.

## 8. Sources

1. ESP-IDF v6.1.1, ESP32-C3 Kconfig Reference — exact static/dynamic RX and TX options, ranges, defaults, PSRAM guidance and management buffer behavior:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/kconfig-reference.html
2. ESP-IDF v6.1.1, ESP32-C3 Heap Memory Allocation — memory capabilities, DMA, D/IRAM shared accounting and ISR heap warning:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/mem_alloc.html
3. ESP-IDF v6.1.1, ESP32-C3 Wi-Fi Low-Power Mode — DTIM, listen interval, modem-sleep, DFS and documented sample power:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/low-power-mode/low-power-mode-wifi.html
4. ESP-IDF v6.1.1, ESP32-C3 Power Management — CPU/APB locks, DFS and interrupt-latency considerations:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/system/power_management.html
5. ESP-IDF v6.1.1, ESP32-C3 Minimizing Binary Size — map file and optimization accounting:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html

## 9. Status

New documentation-backed Kconfig and allocation-capability constraints are recorded. No target board PSRAM determination, sdkconfig, independent firmware build, packet stress test, heap trace, current trace, control jitter measurement, physical validation or safety acceptance was performed. No numerical product optimization is claimed. The clean-room boundary and all applicable P0 safety gates remain intact.
