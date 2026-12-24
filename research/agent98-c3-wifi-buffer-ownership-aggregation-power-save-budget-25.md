# Agent 98 — ESP32-C3 Wi-Fi Buffer Ownership, AMPDU Windows and Modem Power-Save Budget 25
Date: 2026-12-24 | Framework: ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pinned SDK defaults/contracts verified; generated THERMION sdkconfig, driver runtime occupancy and current/latency measurements remain open.

## 1. Executive findings
1. The ESP-IDF Wi-Fi driver has multiple distinct packet-buffer classes. Static RX buffers are allocated at `esp_wifi_init()` and retained until `esp_wifi_deinit()`; dynamic RX buffers are allocated per received frame, copied/delivered upward and freed after the higher layer accepts the frame. These lifetimes must not be conflated.
2. Default static RX count is 10 when Wi-Fi/LwIP PSRAM-preferred allocation is not selected. Each static RX buffer is approximately 1.6 KB, giving an approximately 16 KB persistent reservation at that default. With PSRAM-preferred allocation, the default count becomes 16 (approximately 25.6 KB by the same estimate).
3. Dynamic RX buffer count defaults to 32. Zero means unlimited allocation subject only to available heap; Kconfig warns this can exhaust memory when frames arrive faster than the application/TCP-IP stack consumes them. A finite cap should be retained and must be at least the static RX count.
4. Default TX buffer type is dynamic. Dynamic TX count defaults to 32; each buffer scales with transmitted frame length and is released after transmission. Static TX mode instead allocates fixed approximately 1.6 KB buffers at Wi-Fi initialization; default static count is 16 if that mode is selected. Kconfig recommends dynamic TX when PSRAM is disabled and static TX when PSRAM is enabled.
5. RX management buffers default static, with 5 buffers of approximately 500 bytes each. Kconfig recommends static management buffers first to prevent memory fragmentation. This is separate from data RX and TX buffer pools.
6. AMPDU TX and RX are enabled by default. TX Block Ack window defaults to 6; RX Block Ack window defaults to 6 without PSRAM-preferred allocation and 16 when Wi-Fi/LwIP allocation prefers PSRAM. Larger Block Ack windows can improve throughput/compatibility but consume more memory; Kconfig explicitly says not to change defaults without a special measured reason.
7. When AMPDU RX is enabled, static RX count is recommended to be equal to or greater than RX BA window. The normal internal-RAM C3 defaults (10 static RX versus 6 RX BA) meet this documented relation; PSRAM-preferred defaults (16 versus 16) also meet it.
8. ESP32-C3 supports CSI, but CSI defaults disabled. Enabling CSI consumes approximately `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM` KB of RAM according to Kconfig. Unless THERMION actually uses CSI for diagnostics/localization, keep it disabled; do not count this dormant allocation as current RAM use.
9. Wi-Fi IRAM speed optimization and RX IRAM speed optimization default enabled. Disabling the general option saves more than 10 KB IRAM but reduces Wi-Fi throughput; disabling RX optimization saves more than 17 KB IRAM but reduces Wi-Fi performance. IRAM savings are not automatically equivalent to ordinary free heap and must be checked against linker map/memory-region pressure.
10. The public Wi-Fi API says power-save defaults to `WIFI_PS_MIN_MODEM`. `WIFI_PS_NONE`, `WIFI_PS_MIN_MODEM` and `WIFI_PS_MAX_MODEM` have different wake/listen behavior. Minimum modem wakes for each DTIM beacon; maximum modem uses the configured listen interval. This is principally a current-versus-network-latency trade, not a reliable RAM optimization.
11. Default power-save timing includes a minimum active window of 50 ms, keep-alive/null-data behavior after 10 seconds without transmitted packets, and 15 ms minimum wait for buffered broadcast data (only for modem power-save modes). These timers can affect command/telemetry latency and must be tested with the actual AP DTIM/listen interval.
12. For a thermal controller, use `WIFI_PS_NONE` only as a diagnostic latency/current baseline, not automatically as the production choice. Compare min-modem against none under the real AP, beacon/DTIM schedule, telemetry cadence, reconnect and OTA workload; maximum modem is unlikely to be appropriate for a low-latency control/monitoring link without explicit latency budget.
13. The largest safe RAM candidate is not to set dynamic RX to zero or arbitrarily shrink BA windows. First measure RX/TX pool high-water and exhaustion, then select a bounded RX count and keep BA/static RX compatibility. Dynamic TX is already the documented RAM-utilization choice when PSRAM is absent.

## 2. Wi-Fi data RX buffers: allocation and lifetime
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

| Setting | Default without PSRAM preference | Allocation/lifetime |
|---|---:|---|
| `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM` | 10 | Fixed approximately 1.6 KB each; allocated at Wi-Fi init and held until deinit |
| `CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM` | 32 | Frame-sized copies; freed after upper layer accepts frame |

Static RX rough reservation at default: `10 × 1.6 KB ≈ 16 KB`. This is a documented approximate buffer size, not a measured THERMION allocation.

Dynamic RX details:
- Each received frame is copied into a dynamic RX buffer before delivery to TCP/IP.
- Buffer is released after the higher layer successfully receives the frame.
- Count 0 means unlimited, not zero-memory/no-buffer mode.
- If frame arrival outpaces TCP/IP/application processing, unbounded allocation can consume all available RAM.
- If a finite limit is used, Kconfig says it should be at least the static RX count.

Product rules:
1. Keep a finite RX cap.
2. Do not shrink below the AMPDU RX BA window/static RX relationship.
3. Measure frame-copy and release latency under TCP/IP mailbox pressure, OOSEQ retention, TLS and OTA.
4. Monitor both RX buffer occupancy and LwIP pbuf lifetime; the same packet can pass through distinct ownership layers.
5. Test worst-case AP burst, retransmission/reordering and a deliberately stalled application consumer.

## 3. TX buffers: dynamic versus static
Default choice is dynamic TX.

| Setting | Default if dynamic mode | Behavior |
|---|---:|---|
| `CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM` | 32 | Frame-sized allocation per transmitted frame; freed after driver transmission |
| `CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM` | 16 if static selected | Fixed approximately 1.6 KB each; allocated at Wi-Fi init and held until deinit |

Kconfig recommends static TX if PSRAM is enabled to guarantee enough Wi-Fi TX buffers, and dynamic TX if PSRAM is disabled to improve RAM utilization. Static TX memory under its configured default is approximately `16 × 1.6 KB ≈ 25.6 KB`, but this is not the default C3 no-PSRAM configuration.

UDP and bursty application producers can deliver frames faster than Wi-Fi transmits them, exhausting TX buffers. A dynamic count cap is backpressure, not merely an allocation detail. Test queue-full/error handling and avoid unlimited upstream packet production.

PSRAM-specific cache TX buffers (`CONFIG_ESP_WIFI_CACHE_TX_BUFFER_NUM`, default 32) apply only under the PSRAM-preferred allocation path. They are not a C3 internal-RAM default to add to the normal memory budget.

## 4. Management RX buffers
Default choice is static management RX buffers. `CONFIG_ESP_WIFI_RX_MGMT_BUF_NUM_DEF` defaults to 5, each static management buffer is approximately 500 bytes. Dynamic management buffers allocate on frame arrival and free after driver processing, but Kconfig recommends selecting static first to avoid fragmentation.
Approximate default static management reservation: `5 × 500 B ≈ 2.5 KB` when that option is active. Keep management-frame pool accounting separate from data RX buffers.

## 5. AMPDU and Block Ack windows
Defaults from Kconfig:
- AMPDU TX enabled.
- AMPDU RX enabled.
- TX BA window 6.
- RX BA window 6 without PSRAM preference; 16 with Wi-Fi/LwIP PSRAM-preferred allocation.

Kconfig states larger TX/RX windows may improve throughput (and RX compatibility) but consume more memory. It explicitly recommends leaving defaults unchanged except for measured special cases such as controlled UDP throughput tests.

Compatibility relation: with AMPDU RX enabled, static RX buffer count is recommended to be at least RX BA window size. The normal no-PSRAM defaults (10 ≥ 6) and PSRAM-preferred defaults (16 ≥ 16) satisfy this relation.

Do not shrink RX BA below 6 or increase either BA window on intuition. A small AP compatibility regression or block-ack reorder/retry increase can consume CPU and airtime, offsetting any nominal buffer reduction.

## 6. CSI and IRAM: memory-type-specific savings
ESP32-C3 SoC capabilities confirm Wi-Fi CSI support. Kconfig defaults `CONFIG_ESP_WIFI_CSI_ENABLED=n` and states CSI takes approximately `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM` KB of RAM. Keep disabled unless channel-state measurements are a product requirement.

IRAM options:
- `CONFIG_ESP_WIFI_IRAM_OPT` defaults enabled; disabling saves more than 10 KB IRAM but reduces Wi-Fi throughput.
- `CONFIG_ESP_WIFI_RX_IRAM_OPT` defaults enabled; disabling saves more than 17 KB IRAM but reduces Wi-Fi performance.
- Additional IRAM option is default disabled on targets without Wi-Fi HE support unless selected by its conditional.

IRAM is a distinct memory region. A linker-map reduction in IRAM occupancy does not prove an equal increase in heap usable by arbitrary allocations. Validate IRAM/DRAM region layout, cache/interrupt path and throughput before any change. For a control-oriented product, retain the fast Wi-Fi paths unless measured IRAM pressure is the active constraint and network margin remains adequate.

## 7. Modem power-save modes and latency
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

The public API says default mode is `WIFI_PS_MIN_MODEM`.

| Mode | Documented behavior | Operational trade |
|---|---|---|
| `WIFI_PS_NONE` | No power save | Lowest modem sleep latency; higher current |
| `WIFI_PS_MIN_MODEM` | Wake to receive beacon each DTIM period | Default balance; AP beacon/DTIM shapes receive latency |
| `WIFI_PS_MAX_MODEM` | Beacon receive interval based on station listen interval | More aggressive saving; potentially longer downlink latency |

Relevant defaults:
- `ESP_WIFI_SLP_DEFAULT_MIN_ACTIVE_TIME=50 ms` for modem PS modes.
- `ESP_WIFI_SLP_DEFAULT_MAX_ACTIVE_TIME=10 s` keep-alive interval for station.
- `ESP_WIFI_SLP_DEFAULT_WAIT_BROADCAST_DATA_TIME=15 ms` for buffered broadcast data handling.

These are timing controls, not guaranteed end-to-end command latency. The AP DTIM, listen interval, traffic pattern, buffered multicast/broadcast, retransmissions and modem wake transitions affect actual delay.

Suggested profile policy:
- Provisioning/commissioning: use no-PS diagnostic baseline while measuring stability and latency.
- Normal telemetry: test MIN_MODEM against NONE with actual reporting interval and AP DTIM.
- OTA/control-critical maintenance: test NONE or a qualified low-latency policy only during explicitly bounded update windows; do not assume it removes flash cache blackout.
- Avoid MAX_MODEM unless measured power requirement outweighs the downlink latency budget.

## 8. Ranked experiments
| ID | Experiment | Baseline | Candidate | Acceptance |
|---|---|---|---|---|
| WIFI-RX-01 | Dynamic RX limit | 32 | Measure and bound near actual burst high-water | No RX alloc failure; lower peak heap |
| WIFI-RX-02 | Static RX count | 10 | Keep unless BA relation and throughput evidence justify change | Count ≥ RX BA; stable AP compatibility |
| WIFI-TX-03 | Dynamic TX limit | 32 | Measure producer/airtime burst and set safe cap | No silent TX loss or starvation |
| WIFI-MGMT-04 | Management RX | Static 5 | Keep static; dynamic only if proven necessary | No fragmentation/management-frame drops |
| WIFI-BA-05 | AMPDU windows | TX/RX 6 | Test only 6 baseline vs measured alternative | Throughput/CPU/RAM jointly improve; AP compatibility pass |
| WIFI-CSI-06 | CSI | Disabled | Enable only for explicit feature | Feature value justifies RAM; no RX starvation |
| WIFI-IRAM-07 | IRAM paths | Both optimizations enabled | Diagnostic disable one at a time | IRAM pressure relieved without unsafe Wi-Fi degradation |
| WIFI-PS-08 | Modem power save | MIN_MODEM | Compare NONE and MAX_MODEM | Current reduction meets product need and p99 downlink latency remains bounded |

## 9. Measurement contract
Record the actual generated `sdkconfig`, target revision, module/PSRAM BOM, static/dynamic RX/TX counts, management buffer type/count, AMPDU/BA settings, CSI, IRAM options and power-save mode.
Capture:
- Wi-Fi static RX/TX allocation at init and memory released at deinit;
- dynamic RX/TX high-water, allocation/free counts, allocation failures and frame-size distribution;
- management RX queue occupancy and drops;
- BA reorder/Block Ack retransmission and compatibility with multiple AP chipsets;
- Wi-Fi RX/TX throughput, packet loss, retry rate, RSSI and airtime;
- p50/p95/p99/max downlink command latency, uplink telemetry latency and reconnect time;
- CPU time per Wi-Fi task/interrupt and thermal-control jitter;
- current consumption across modem PS modes, actual AP beacon interval/DTIM/listen interval;
- internal 8-bit/DMA free heap and largest block before init, after init, at burst high-water and after deinit.

Stress matrix: idle link, periodic telemetry, burst UDP, MQTT/TLS, OTA, reconnect storm, scan, weak RSSI, AP with varied DTIM, broadcast/multicast pending, saturated TCP/IP consumer and combined worst-case thermal-control load.

## 10. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 Wi-Fi Kconfig/API/types and ESP32-C3 SoC capability headers only.
- No proprietary Wi-Fi firmware, driver binary, credentials or private radio captures copied.
- No product buffer counts, AMPDU windows, IRAM options or power-save mode changed.
- Approximate buffer bytes and IRAM savings are Espressif Kconfig statements, not THERMION runtime measurements.
- Actual THERMION sdkconfig, live buffer occupancy, AP interoperability, current and control-latency traces remain open.
- Independent clean-room review and applicable thermal P0 safety gates remain open.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_init.c

## 12. Conclusion
Wi-Fi RAM is dominated by distinct ownership lifetimes: persistent static RX, transient dynamic RX, frame-sized dynamic TX and independent management buffers. The defaults already bound dynamic RX/TX at 32, use dynamic TX for no-PSRAM efficiency, and keep AMPDU BA windows at 6. Avoid unlimited RX, preserve RX/BA compatibility, keep unused CSI disabled, and treat modem power save as a measured current-versus-downlink-latency trade rather than a RAM optimization.