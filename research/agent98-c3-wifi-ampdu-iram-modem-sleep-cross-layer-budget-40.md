# Agent 98 — ESP32-C3 Wi-Fi AMPDU, IRAM, Modem-Sleep and Cross-Layer Queue Budget 40
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned Wi-Fi Kconfig/init defaults, public Wi-Fi configuration structures, C3-specific throughput/power-save guide and driver buffer ownership diagrams. Earlier Stages 25–27 remain the base buffer inventory; this stage adds cross-layer sizing, IRAM-vs-throughput and latency/power semantics.
Status: SDK defaults and documented interactions verified; generated THERMION sdkconfig, AP beacon/DTIM behavior, actual traffic profile and device-level RF/current/latency measurements remain open.

## 1. Executive findings
1. C3 default static RX pool is 10 buffers. Each is approximately 1.6 KiB and is allocated by `esp_wifi_init()` and retained until `esp_wifi_deinit()`. The static pool is a DMA hardware receive list, so its memory is a persistent internal/DMA reservation, not an on-demand application buffer.
2. Dynamic RX pool defaults to 32. The driver copies each received 802.11 frame into a dynamic RX buffer before delivering it to the upper TCP/IP stack; the buffer is freed after the upper layer successfully receives/releases the frame. Zero means unlimited allocation and is explicitly unsafe for workloads where frames arrive faster than the application can process them. The Kconfig says a finite dynamic RX limit should be at least the static RX buffer count.
3. Static TX buffers default off; dynamic TX buffers default on with a maximum of 32. Dynamic TX allocation sizes follow actual transmitted frames and buffers are freed after the Wi-Fi driver sends them. This is the recommended configuration when PSRAM is disabled because it uses RAM more flexibly. Static TX is required when PSRAM is used to guarantee DMA-capable TX buffers.
4. A static TX buffer is approximately 1.6 KiB and is allocated for every configured slot at Wi-Fi initialization. The default static TX count, if static mode is selected, is 16. Do not multiply this cost into the default C3 profile while dynamic TX is selected.
5. Default AMPDU TX and RX are enabled; TX and RX Block Ack windows both default to 6. Kconfig warns that larger BA windows generally improve throughput but require more memory. Most applications should keep the default unless measurements justify a change.
6. For RX AMPDU, the performance guide recommends `RX_BA_WIN <= min(2 × STATIC_RX_BUFFER_NUM, DYNAMIC_RX_BUFFER_NUM)`. With C3 defaults this is `min(20, 32) = 20`; the default BA window 6 is comfortably bounded. Increasing it toward 20 could increase burst absorption but consumes more resources and should be tested with the actual AP.
7. The performance guide recommends coupling each TCP stream's lwIP receive window with the Wi-Fi dynamic RX buffer capacity (expressed in KB), and proportionally reducing it when several concurrent streams are allowed. It gives the analogous TX recommendation for `TCP_SND_BUF_DEFAULT` versus Wi-Fi dynamic TX buffers. This is a throughput-oriented sizing heuristic, not a requirement to set every TCP socket window to 32 KiB regardless of connection count.
8. These cross-layer rules expose a trade that the earlier isolated pool inventory did not fully show: Wi-Fi dynamic RX, lwIP PBUF/OOSEQ retention, TCP receive windows and TCP socket mailboxes can all retain references or buffers at different stages. Increasing each limit independently can multiply peak RAM rather than simply improve throughput.
9. Wi-Fi RX and lwIP RX share the same buffer by reference by default in the documented path. This means the application can extend ownership indirectly: slow socket reads, OOSEQ retention and receive-mailbox backlogs delay release of the same packet storage. Tune all queues as one end-to-end credit system.
10. The default modem power-save type is `WIFI_PS_MIN_MODEM`. In this mode the station wakes every AP DTIM interval. The official guide states packet reception delay may be as long as the DTIM cycle in minimum modem-sleep mode. It reduces RF/PHY/BB active time, but is not a zero-latency always-on receive path.
11. `WIFI_PS_MAX_MODEM` wakes according to station `listen_interval`, defaulting to 3 AP beacon intervals when set to zero. Longer listen intervals save more power but may miss AP broadcast traffic because the station can be asleep during DTIM. It is not suitable for control messages that require prompt broadcast/multicast delivery unless the AP/application behavior is proven compatible.
12. `WIFI_PS_NONE` minimizes receive delay and disables modem-sleep, at higher power consumption. It does not guarantee continuous RF activity when coexistence scheduling applies; the documentation says Wi-Fi sleeps during non-Wi-Fi coexistence time slices even if PS_NONE is requested.
13. The default minimum active time after waking is 50 ms. RX/TX activity refreshes this time; if data remains pending, the active period is refreshed again. This explains why measured current draw depends strongly on burst frequency and not just nominal power-save mode.
14. The default broadcast wait time is 15 ms. When the AP beacon indicates queued broadcast traffic, the station waits this period before entering sleep; further broadcast data can refresh the wait. This adds a documented power/latency parameter that should be treated separately from the DTIM/listen interval.
15. Wi-Fi normal IRAM optimization defaults enabled; RX IRAM optimization also defaults enabled. Kconfig says disabling them can save more than 10 KiB and more than 17 KiB IRAM respectively, at reduced Wi-Fi throughput/performance. These are Kconfig lower-bound statements, not guaranteed C3-specific byte savings; the guide's exact per-target tables are conditional and do not provide a C3-specific IRAM delta.
16. `ESP_WIFI_EXTRA_IRAM_OPT` defaults off on C3 because it defaults on only for HE-capable SoCs; C3 is not an HE target in the inspected capability profile. Do not count HE-only extras in the C3 IRAM budget.
17. The `ESP_WIFI_SLP_IRAM_OPT` path defaults on only for HE-capable SoCs, so it is not enabled by default for C3. When enabled on supported targets, it moves TBTT/beacon functions to IRAM and reduces average current in power-save mode, with approximately 7.4 KiB additional IRAM when neither normal Wi-Fi IRAM option already covers overlapping functions. That is a conditional non-C3 default, not a C3 savings claim.
18. The Wi-Fi driver configuration is a single initialization-time resource contract: `WIFI_INIT_CONFIG_DEFAULT()` maps Kconfig values into RX/TX counts, AMPDU flags, BA windows, task core, management buffers and stack. Always start from this macro and override only measured fields; a hand-constructed struct risks leaving newly added fields undefined.
19. CSI is disabled by default. Kconfig warns that enabling CSI costs approximately `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM` KiB of RAM; at the default static RX count 10, that is an additional approximately 10 KiB budget before runtime CSI output storage. Disable CSI when not used.
20. Management RX buffers default to static with 5 buffers of approximately 500 bytes each. Static management buffers are recommended first to reduce fragmentation; dynamic management buffers are allocated per received management frame and freed after processing.
21. Short management buffers default to 32 entries. They are dynamically allocated, sized by the management packet, and are used for packets below 64 bytes. This is a distinct pool from management RX buffers, data RX buffers and the TCP/lwIP mailboxes.
22. WPA3 SAE, SAE-H2E, SAE-PK and OWE support default enabled in Kconfig. Removing unused security features can reduce code/crypto footprint but must be checked against the deployment AP/security matrix. Never disable PMF or server authentication solely as a performance shortcut.
23. The C3 Wi-Fi guide reports a lab/shield-box iperf baseline for its specific test sdkconfig and firmware commit; these values are not product guarantees. The lab/air throughput differs materially from shield-box results, so optimization comparisons must use identical antenna, AP, RSSI, channel width, RF environment and sdkconfig.

## 2. C3 default Wi-Fi resource profile
| Resource | Default | Allocation/lifetime |
|---|---:|---|
| Static RX buffers | 10 | ~1.6 KiB each; allocated at init, held until deinit |
| Dynamic RX buffers | 32 | Variable-sized; allocated per received data frame, freed after upper-layer release |
| TX mode | Dynamic | Buffer follows frame size, allocated on demand, freed after TX |
| Dynamic TX maximum | 32 | Finite backpressure/credit limit |
| Static TX count (if static mode selected) | 16 | ~1.6 KiB each; not active in default dynamic mode |
| RX management buffers | 5 | Static by default, ~500 B each |
| Management short buffers | 32 | Dynamic, packet-dependent, for management frames under 64 B |
| AMPDU TX | Enabled | BA TX window default 6 |
| AMPDU RX | Enabled | BA RX window default 6 |
| CSI | Disabled | Enabling costs approximately static RX count in KiB |
| Wi-Fi IRAM optimization | Enabled | Throughput-oriented code placement |
| Wi-Fi RX IRAM optimization | Enabled | RX performance-oriented code placement |
| Extra Wi-Fi IRAM optimization | Disabled on C3 | HE-target default only |
| Wi-Fi SLP IRAM optimization | Disabled by C3 default gating | HE-target default only |
| NVS persistence | Enabled | Wi-Fi config persistence |

All values above are SDK defaults, not a verified THERMION generated sdkconfig.

## 3. AMPDU Block Ack window and RX credit model
AMPDU aggregation improves air-time efficiency by aggregating multiple MPDUs and acknowledging a block. The BA window determines the maximum outstanding/reorder window and consumes driver resources.

RX safety bound from the v6.1.1 performance guide:
`RX_BA_WIN <= min(2 * STATIC_RX_BUFFER_NUM, DYNAMIC_RX_BUFFER_NUM)`.

Using C3 defaults:
- `STATIC_RX_BUFFER_NUM = 10`.
- `DYNAMIC_RX_BUFFER_NUM = 32`.
- Derived upper heuristic = `min(20, 32) = 20`.
- Default `RX_BA_WIN = 6`.

Do not immediately change RX BA window from 6 to 20. Verify memory delta, AP interoperability, retransmission/reordering behavior, packet bursts and end-to-end TCP latency. A larger radio BA window can hold more data in the driver while lower layers are already holding pbufs and TCP receive queues.

TX BA window similarly defaults to 6. Kconfig says 9–12 is a common shield-box iperf test range, not a normal product recommendation. For a thermal controller that sends short state updates rather than bulk throughput, maximum iperf settings are likely wasteful.

## 4. Cross-layer Wi-Fi ↔ lwIP ↔ application ownership
The documented RX path is hardware DMA buffer → Wi-Fi RX buffer → lwIP RX buffer → application. By default Wi-Fi and lwIP share the same RX buffer by reference. The driver does not necessarily deep-copy at every layer.

The packet is only reusable after upper-layer processing releases its reference. That makes the following one end-to-end credit system:
- Static RX hardware descriptors.
- Dynamic Wi-Fi RX frame buffers.
- lwIP PBUF pool and packet references.
- TCP out-of-order queue and per-socket receive mailbox.
- Application socket receive/read cadence.

An application that stops reading from a TCP socket can retain buffers and cause pressure back to the Wi-Fi RX path. Increasing dynamic RX, PBUF pool, TCP window, OOSEQ cap and socket mailbox together can increase worst-case retained memory substantially. Tune the tightest observed bottleneck first.

The documented TX path uses the lwIP TX buffer for TCP/IP encapsulation, then a Wi-Fi TX buffer for MAC encapsulation. Wi-Fi TX buffers copy the upper-layer packet in the documented generic path. The previous Stage 27 TX reference/copy analysis remains the source for exact path variants; do not assume one global zero-copy path.

Cross-layer high-throughput heuristic:
- TCP receive window should be sized against Wi-Fi dynamic RX capacity per expected active stream.
- TCP send buffer should be sized against Wi-Fi dynamic TX capacity per expected active stream.
- With multiple concurrent streams, reduce per-stream window/queue budgets proportionally.
- Validate with realistic application traffic rather than iperf-only maximum throughput.

## 5. Modem-sleep power and latency semantics
Default mode: `WIFI_PS_MIN_MODEM`.

Mode behavior:
| Mode | Wake behavior | Benefit | Cost/limitation |
|---|---|---|---|
| `WIFI_PS_NONE` | No modem-sleep | Lowest Wi-Fi receive delay | Highest average RF/PHY/BB power |
| `WIFI_PS_MIN_MODEM` | Wake every AP DTIM | Moderate power reduction; broadcast data preserved after DTIM | RX latency can approach DTIM interval |
| `WIFI_PS_MAX_MODEM` | Wake each station listen interval | Greatest modem-sleep opportunity | Broadcast may be missed during AP DTIM; latency can approach listen interval |

The station's `listen_interval` is measured in AP beacon intervals and defaults to 3 when zero. Longer intervals save more power but increase the time until the station wakes to receive unicast traffic and increase broadcast/multicast loss risk.

Other timing defaults:
- Minimum active time after waking: 50 ms.
- Maximum keep-alive interval: 10 s; when no packet is sent within this time a null data packet can be sent to maintain connection.
- Wait for AP broadcast data before sleep: 15 ms.

Power-save mode is available for station-only mode after connection. When disconnected, modem-sleep stops; separate disconnected-state PM can turn off RF/PHY/BB while station mode is idle if enabled.

Coexistence caveat: `WIFI_PS_NONE` cannot override non-Wi-Fi coexistence time slices. Any Bluetooth or other radio coexistence requirement changes the effective receive availability.

## 6. IRAM versus throughput versus available heap
Kconfig defaults on C3:
- `CONFIG_ESP_WIFI_IRAM_OPT=y`.
- `CONFIG_ESP_WIFI_RX_IRAM_OPT=y`.
- `CONFIG_ESP_WIFI_EXTRA_IRAM_OPT=n` due to non-HE target default gate.
- `CONFIG_ESP_WIFI_SLP_IRAM_OPT=n` due to non-HE target default gate.

Kconfig help says disabling normal Wi-Fi IRAM optimization saves more than 10 KiB IRAM with reduced throughput; disabling RX IRAM optimization saves more than 17 KiB with reduced Wi-Fi performance. These should be treated as an optimization candidate only after a clean map-file check and identical throughput/CPU benchmark. It may free scarce IRAM but shifts code execution to flash/cache-sensitive paths and can reduce throughput.

The performance guide gives exact IRAM byte deltas only under target-specific conditional sections; its ESP32/S2, C6 and other tables cannot be applied to C3. Keep this distinction in the evidence record and do not claim an exact C3 number from generic Kconfig text.

## 7. Power-save wake timing and the thermal-control path
For a thermal controller that mostly sends low-rate telemetry but must receive remote commands promptly, `WIFI_PS_MIN_MODEM` is a reasonable default baseline. It is not appropriate to claim sub-DTIM command latency. Measure the actual AP DTIM interval and station wake behavior.

Test at least:
- Periodic telemetry uplink only.
- Downlink unicast command at random phase relative to DTIM.
- Broadcast/multicast discovery and configuration.
- AP beacon interval/DTIM changes.
- Weak RF with retries and reconnect.
- Simultaneous TLS/OTA plus thermal-control work.

Use a local independent control loop for heater safety and PID timing; do not make the control loop wait for a Wi-Fi packet, event loop or network wake.

## 8. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| WIFI-40-01 | Generated config audit | Compare sdkconfig with Stage 25–27 baseline | Actual pool and AMPDU values recorded |
| WIFI-40-02 | RX pool sweep | Static RX 6/10/14; dynamic RX bounded values | No RX starvation; peak internal RAM and loss measured |
| WIFI-40-03 | BA window sweep | RX/TX BA 6 vs 9/12; verify RX formula | AP compatibility and p99 packet/control latency pass |
| WIFI-40-04 | End-to-end queue pressure | Stall socket reader while traffic arrives | All retained references and max memory understood |
| WIFI-40-05 | TCP/lwIP window scaling | One vs multiple simultaneous streams | TCP windows proportionally fit Wi-Fi pool credits |
| WIFI-40-06 | TX mode A/B | Dynamic default vs static only when needed | Peak RAM/throughput trade accepted; DMA constraints pass |
| WIFI-40-07 | Modem-sleep latency | NONE/MIN/MAX with AP DTIM and listen interval trace | Command latency and current draw both within product budget |
| WIFI-40-08 | SLP active/wait defaults | Sweep 50 ms minimum active and 15 ms broadcast wait | Current and receive latency understood |
| WIFI-40-09 | IRAM map/throughput | IRAM options on/off with map and identical RF conditions | IRAM gain is real and throughput/CPU regression quantified |
| WIFI-40-10 | CSI and management pools | CSI off/on; static/dynamic mgmt RX | Actual feature need justifies memory allocation |

## 9. Measurement contract
Record exact IDF commit, target revision, generated sdkconfig, static/dynamic RX/TX counts and sizes, management buffer type/count, AMPDU TX/RX flags and BA windows, CSI state, NVS flag, IRAM options, Wi-Fi task stack/priority/core, `wifi_ps_type_t`, AP beacon interval/DTIM, station listen interval, minimum active time, keep-alive interval and broadcast wait.

Measure internal 8-bit and DMA-capable heap/largest block; per-pool current/high-water and allocation failure; BA retry/reorder occupancy; Wi-Fi RX/TX packet counts/drops/retries; lwIP PBUF/OOSEQ references; socket mailbox occupancy; CPU time for Wi-Fi RX/TX task; RSSI/noise/channel width; current draw; one-way downlink latency p50/p95/p99/max; thermal-control jitter under network load.

Use identical AP, RF path, antenna orientation, channel, channel width, beacon/DTIM, traffic, firmware and instrumentation across tests. Keep diagnostic heap trace off for production performance runs.

## 10. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 Wi-Fi Kconfig, public init/API structures and official Wi-Fi driver performance/power-save guides.
- No proprietary Wi-Fi controller firmware, private radio calibration, credentials or traffic capture copied.
- No Wi-Fi pool, BA window, IRAM, power-save or task priority configuration changed.
- SDK default values and generic Kconfig memory estimates are not THERMION measurements.
- Actual AP DTIM, generated product config, runtime pool high-water, RF current and latency remain open.
- Heater control, independent over-temperature cutoff and safe output state must remain local and independent of modem-sleep/network/event delivery.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_init.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-driver/wifi-performance-and-power-save.rst
6. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-driver/overview.rst
7. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-driver/station-scenarios.rst

## 12. Conclusion
The C3 Wi-Fi stack is already configured for moderate throughput: 10 persistent DMA RX buffers, 32 bounded dynamic RX buffers, dynamic TX up to 32, AMPDU on with BA windows of 6 and modem-sleep MIN by default. The strongest tuning insight is end-to-end credit alignment: Wi-Fi RX/TX pools, AMPDU BA windows, lwIP per-stream windows and application socket consumption must be budgeted together. Power-save receive delay is bounded by AP DTIM/listen interval, so keep the thermal control loop local and validate remote-command latency under the actual AP.