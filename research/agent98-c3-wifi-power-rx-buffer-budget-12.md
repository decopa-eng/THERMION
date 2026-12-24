# Agent 98 — ESP32-C3 Wi-Fi Power-Save, RX Buffer and IRAM Budget 12
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3 station-mode focus
Method: pinned Wi-Fi Kconfig/API/target adapter/SoC capability analysis, reconciled with the prior LwIP custom-pbuf and OOSEQ findings
Status: source contracts verified; no current product sdkconfig, RF test or power trace was available in this pass

## 1. Executive findings

This pass joins Wi-Fi modem power save with static/dynamic RX ownership, AMPDU receive windows and IRAM placement. These settings cannot be tuned independently.

1. The public API documents WIFI_PS_MIN_MODEM as the default. It wakes to receive beacons on each DTIM period. WIFI_PS_MAX_MODEM uses wifi_sta_config_t.listen_interval (in AP beacon intervals); a zero value defaults to 3. WIFI_PS_NONE disables Wi-Fi power save.
2. The default station minimum-active time is 50 ms. It is refreshed whenever packets are received/sent, and remains extended if packets are still pending when the timer expires. Frequent telemetry/acks can therefore keep the radio active and reduce realized power-save duty cycle.
3. ESP32-C3 default static RX count is 10, with approximately 1.6 KB per buffer, allocated at esp_wifi_init() and retained until esp_wifi_deinit(). This is approximately 16 KB of long-lived Wi-Fi RX memory before dynamic RX/pbufs are considered.
4. AMPDU RX is enabled by default, with a default Block Ack receive window of 6. Espressif recommends static RX buffer count to be equal to or greater than RX BA window for throughput and compatibility. Thus, 10 -> 6 is the first defensible static-RX reduction candidate, with a theoretical 4 × 1.6 KB ≈ 6.4 KB reduction. It is not an accepted product setting until STA/AP interoperability, loss/reordering and throughput are measured.
5. Dynamic RX defaults to 32. Each received frame is copied into a dynamically allocated RX buffer and handed to the TCP/IP stack; the buffer is released only after successful higher-layer reception. A configured 0 means unlimited allocation, not disabled buffering. Espressif explicitly warns this can exhaust RAM when frames arrive faster than the application can process them.
6. If a dynamic RX limit is set, ESP-IDF says it should be at least the static RX buffer count. The previous LwIP audit's OOSEQ cap formula must also be honored: per-PCB OOSEQ retention consumes RX buffer headroom. Do not tune dynamic RX without resolving effective MAX_TCP_NUMBER, real socket topology and pbuf ownership lifetime.
7. C3 defaults to dynamic TX buffers when PSRAM-preferred Wi-Fi allocation is not selected. Dynamic TX buffers are allocated per transmitted frame and freed after the Wi-Fi driver sends the frame; the default maximum count is 32. This is an allocation ceiling, not an eagerly reserved pool. Reducing it can lower burst concurrency but may cause TX allocation failure/backpressure.
8. ESP_WIFI_IRAM_OPT and ESP_WIFI_RX_IRAM_OPT default enabled in the general C3 configuration. Espressif warns that disabling them saves more than 10 KB and 17 KB IRAM respectively, but reduces Wi-Fi throughput/performance. Preserve them as the baseline; consider changes only after measured throughput/latency and final linker placement.
9. ESP_WIFI_SLP_IRAM_OPT puts beacon/TBTT receive-processing functions in IRAM and its Kconfig says average current in Wi-Fi power-save mode is reduced when enabled. Generic help describes an additional 7.4 KB IRAM cost if neither regular Wi-Fi IRAM option is enabled (or 7.3/1.3 KB incremental when overlapping options are already enabled). On C3 it is not enabled by the default SOC_WIFI_HE_SUPPORT condition, so explicit enablement is an IRAM-versus-power experiment, not a free default.
10. The C3 adapter uses general libc allocation for generic Wi-Fi malloc/realloc/calloc callbacks, but also provides explicitly internal+DMA+8-bit wrappers for allocations that require those capabilities. Total free 8-bit heap is not proof of DMA buffer availability.

## 2. Wi-Fi modem power-save semantics

Pinned public API:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h

Pinned type contract:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h

The public wifi_ps_type_t enum defines:
- WIFI_PS_NONE: no power save.
- WIFI_PS_MIN_MODEM: wake to receive a beacon every DTIM period.
- WIFI_PS_MAX_MODEM: beacon wake interval is determined by wifi_sta_config_t.listen_interval.

esp_wifi.h documents WIFI_PS_MIN_MODEM as the default for the set/get API descriptions.

wifi_sta_config_t.listen_interval is expressed in AP beacon intervals. A value of zero defaults to 3. This is not a wall-clock millisecond value; its effective latency depends on the connected AP's beacon interval and the selected power-save mode.

### 2.1 Control and telemetry implication

A station in modem sleep may not receive downlink traffic at arbitrary instants. Under minimum modem save, delivery can be synchronized to DTIM; under maximum modem save, the station may wait for the configured listen interval. This may affect command/telemetry responsiveness, TCP ACK/retransmission timing, MQTT keepalive and broker command latency, OTA receive throughput/burstiness, and the time received frames remain buffered by the AP/driver/stack.

These are architectural latency risks, not measured C3 latency values. AP beacon/DTIM settings, traffic pattern and driver buffering must be captured during hardware tests.

### 2.2 Minimum active time

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

CONFIG_ESP_WIFI_SLP_DEFAULT_MIN_ACTIVE_TIME:
- default 50 ms;
- range 8–60 ms;
- applies to station mode in MIN_MODEM and MAX_MODEM;
- after becoming active, the station remains active at least this long;
- packet TX/RX refreshes the period;
- if the timer expires while packets remain, it is refreshed again.

This explains why frequent small telemetry messages can prevent expected radio sleep. A low-volume but high-frequency keepalive can have a different current profile from larger, less frequent bursts.

### 2.3 Maximum keepalive behavior

The same Kconfig defines CONFIG_ESP_WIFI_SLP_DEFAULT_MAX_ACTIVE_TIME:
- default 10 seconds;
- range 10–60 seconds;
- station-only;
- if no packet has been sent within this interval, a null data packet is sent to maintain the AP connection;
- when BSS Max Idle is supported, the value is advertised as the BSS max-idle period in the association request.

Do not disable keepalive or increase its interval to save current without checking AP disassociation policy and reconnect behavior.

## 3. Static RX: persistent memory and AMPDU coupling

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM:
- default 10 in the non-PSRAM-preferred path;
- each buffer is approximately 1.6 KB;
- allocated at esp_wifi_init();
- retained until esp_wifi_deinit();
- Wi-Fi hardware uses them to receive 802.11 frames;
- higher count can improve throughput but consumes more memory;
- if AMPDU RX is enabled, Espressif recommends static RX count >= CONFIG_ESP_WIFI_RX_BA_WIN for throughput and compatibility.

CONFIG_ESP_WIFI_AMPDU_RX_ENABLED defaults enabled.
CONFIG_ESP_WIFI_RX_BA_WIN defaults 6 in the non-PSRAM-preferred path. Espressif says a larger BA window generally improves throughput/compatibility but costs memory; do not alter it without a specific reason and test.

### 3.1 First bounded static-RX experiment

Baseline:
- static RX = 10;
- RX BA window = 6;
- approximate static RX total = 10 × 1.6 KB = 16 KB.

Candidate:
- static RX = 6;
- RX BA window remains 6;
- approximate static RX total = 6 × 1.6 KB = 9.6 KB;
- theoretical difference = 4 × 1.6 KB ≈ 6.4 KB.

The 6-buffer candidate meets the documented numeric relation but sits directly on the recommended minimum. It may reduce burst headroom and compatibility margin. Treat it as the first A/B bound, not as a final production recommendation.

Required tests:
- multiple AP vendors and beacon/DTIM configurations;
- AMPDU aggregation and Block Ack reorder traffic;
- weak RSSI and interference;
- sustained TCP download/upload, UDP bursts and mixed bidirectional traffic;
- reconnect storms and channel changes;
- OTA plus MQTT traffic during thermal control activity;
- RX buffer allocation failures, dropped frames and TCP retransmission rate.

Reject the reduction if any supported AP/station combination shows interoperability or responsiveness regression.

## 4. Dynamic RX: allocation lifetime and unbounded-zero trap

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM:
- default 32;
- range 0–128 without LWIP window scaling (larger range with scaling);
- zero means unlimited allocation, provided free RAM exists;
- each buffer's size depends on the received frame;
- the driver copies each received 802.11 frame to a dynamic RX buffer before delivering it to the higher TCP/IP stack;
- the buffer is freed after successful higher-layer receive;
- if Wi-Fi receives faster than the application processes, unlimited buffers can exhaust memory;
- if a finite limit is set, it should be at least the number of static RX buffers.

### 4.1 Interaction with prior LwIP OOSEQ work

The earlier Agent 98 LwIP record establishes:
- CONFIG_LWIP_TCP_OOSEQ_MAX_PBUFS=0 means the per-PCB count limit is disabled/unbounded, not that the queue is disabled.
- Espressif warns OOSEQ can retain receive pbufs and consume MAC RX capacity.
- A Wi-Fi-specific upper-bound formula uses CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM / (MAX_TCP_NUMBER + 1).

Combined admission rules:
1. Keep dynamic RX finite.
2. Require dynamic RX >= static RX count.
3. Resolve the actual MAX_TCP_NUMBER definition and effective product maximum concurrent TCP connections.
4. Derive a positive OOSEQ per-PCB cap from the official formula and desired safety margin.
5. Trace custom-pbuf ownership/refcount so the moment a dynamic RX buffer is returned is known.
6. Verify memory under TCP reordering, blocked application consumers and OTA traffic.

Do not replace an unresolved MAX_TCP_NUMBER with LWIP_MAX_ACTIVE_TCP without proving the definitions cover the same interfaces/listeners/socket classes.

## 5. TX buffer mode and burst budget

The Kconfig choice defaults to dynamic TX buffers. It documents:
- Static TX buffers: fixed about 1.6 KB each, allocated at Wi-Fi init and retained until deinit.
- Dynamic TX buffers: allocated as frames are delivered from TCP/IP and freed after transmission; size depends on frame length.
- With PSRAM enabled, Espressif recommends static TX to guarantee sufficient buffers.
- Without PSRAM, Espressif recommends dynamic TX to improve RAM utilization.

For the inspected C3 configuration path, do not assume PSRAM-preferred allocation. Dynamic TX count defaults to 32, with frame-sized allocations.

Optimization hypothesis:
- A finite lower TX cap may reduce maximum concurrent TX allocation pressure.
- It can also increase probability of running out of TX buffers when TCP/IP emits bursts, especially UDP or OTA/telemetry overlap.
- It does not save a fixed N × 1.6 KB because dynamic TX buffers are variable-sized and not all allocated at init.

A/B candidate counts must be derived from measured TX in-flight high-water and burst concurrency, not selected arbitrarily.

## 6. Wi-Fi IRAM and sleep/beacon processing

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

### 6.1 General and RX hot-path optimization

- CONFIG_ESP_WIFI_IRAM_OPT defaults y. Disabling saves more than 10 KB IRAM but reduces Wi-Fi throughput.
- CONFIG_ESP_WIFI_RX_IRAM_OPT defaults y. Disabling saves more than 17 KB IRAM but reduces Wi-Fi performance.
- CONFIG_ESP_WIFI_EXTRA_IRAM_OPT defaults n on non-HE targets; disabling would save more than 5 KB only when its additional placement is enabled.

Do not count help-text figures as measured THERMION savings. Keep general and RX IRAM optimizations enabled as baseline. Evaluate only if IRAM pressure is proven to block another higher-priority allocation and target throughput/latency budget has measured headroom.

### 6.2 Sleep/beacon processing option

CONFIG_ESP_WIFI_SLP_IRAM_OPT:
- selects PM sleep default parameters, PM sleep functions in IRAM, peripheral-control functions in IRAM and PHY IRAM optimization;
- places Wi-Fi TBTT/beacon processing functions in IRAM;
- Kconfig states average current in Wi-Fi power-save mode is reduced when enabled;
- generic help indicates roughly 7.4 KB incremental IRAM if neither regular Wi-Fi IRAM option is enabled, or approximately 7.3/1.3 KB extra when the corresponding existing optimizations are already enabled.

Its default is y only when SOC_WIFI_HE_SUPPORT applies. The ESP32-C3 SoC capability file inspected in this pass does not expose the HE capability macro, so do not assume this option is active by default on C3. Explicit enabling is a power-vs-IRAM experiment, not an unconditional recommendation.

Test same AP, beacon interval, DTIM and traffic pattern; compare power-save off/min/max; with/without SLP IRAM optimization; average/peak current; wake-to-packet and command latency; IRAM/DRAM linker map and task/control timing.

## 7. Allocator capability boundary

Pinned C3 adapter:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c

Generic Wi-Fi allocation callbacks:
- wifi_malloc() -> malloc()
- wifi_realloc() -> realloc()
- wifi_calloc() -> calloc()

Separate internal wrappers explicitly allocate with:
MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL.

Implications:
- Not all Wi-Fi allocations share the same memory capability requirements.
- Radio/DMA-owned allocations must remain in internal DMA-capable memory.
- Aggregate 8-bit heap free space does not prove enough contiguous DMA-capable memory remains.
- Track free/largest-fit separately for internal 8-bit and internal DMA-capable capabilities.
- Never move a driver-owned DMA/RX buffer to external memory without a documented driver contract and test.

The LwIP port sets LWIP_SUPPORT_CUSTOM_PBUF=1; custom pbuf lifetime can extend the underlying RX allocation. The actual driver->custom-pbuf->TCP->application->free path must be traced to determine when a dynamic RX buffer returns.

## 8. Ranked experiment matrix

| Rank | ID | Experiment | Baseline | Candidate | Required proof |
|---:|---|---|---|---|---|
| 1 | WIFI-RX-STATIC-01 | Persistent static RX budget | 10 buffers | 8 then 6; keep RX BA window 6 | AP interoperability, AMPDU/reorder, throughput, drops |
| 2 | WIFI-RX-DYNAMIC-02 | Dynamic RX hard cap | 32 | topology-derived positive cap | No allocation starvation under OOSEQ/reconnect/OTA |
| 3 | WIFI-POWER-03 | Modem power-save | MIN_MODEM default | NONE / MIN / MAX with listen interval sweep | Current vs wake/command/ACK latency |
| 4 | WIFI-SLP-IRAM-04 | Beacon/TBTT IRAM | current default | explicit enable only as diagnostic | current reduction vs IRAM and latency |
| 5 | WIFI-TX-DYNAMIC-05 | Dynamic TX concurrency | 32 | measured high-water-derived cap | no TX starvation under burst/UDP/OTA |
| 6 | WIFI-IRAM-06 | General/RX IRAM | enabled baseline | measured component-level A/B only | throughput/latency and final memory map |

## 9. Matched measurement protocol

Freeze:
- ESP-IDF exact v6.1.1 commit/toolchain and full sdkconfig.
- ESP32-C3 revision, module, antenna, external flash and board revision.
- AP vendor/model, firmware, channel, bandwidth, beacon interval, DTIM and RSSI.
- Static/dynamic RX/TX counts, AMPDU RX and BA window, OOSEQ cap, TCP sockets and LwIP mailbox settings.
- Power-save mode, listen interval, minimum-active time and SLP IRAM option.
- IRAM/DRAM/BSS map and internal/DMA largest-fit.
- Wi-Fi allocation failures, RX/TX buffer high-water, pbuf refcount/lifetime, queue drops and TCP retransmits.

Workloads:
1. Idle connected station at a fixed AP DTIM.
2. Periodic small MQTT telemetry at several intervals.
3. Bursty bidirectional TCP and UDP.
4. Sustained OTA download while MQTT telemetry continues.
5. Packet reordering, AP congestion, weak RSSI and retry bursts.
6. Broker outage/reconnect storm.
7. AP DTIM/beacon changes and listen-interval tests.
8. Thermal sampling/control loop running concurrently; capture sample age, deadline misses and output jitter.

For each run report average/peak current, wake frequency, p50/p95/p99/max receive/command latency, throughput, retransmissions, loss, RX/TX buffer high-water, internal/DMA free/largest-fit, allocation failure count, pbuf release latency and thermal-control jitter. Do not infer current savings from a power-save enum alone.

## 10. Clean-room and safety boundary

- Uses public ESP-IDF v6.1.1 Kconfig, API headers, target adapter and SoC capability source.
- Reconciles prior Agent 98 LwIP custom-pbuf and OOSEQ findings; no OEM firmware source or private ROM implementation is copied.
- No power-save, RX/TX count, AMPDU, IRAM or production Kconfig is changed.
- No numeric current reduction or measured RAM savings are claimed.
- Actual THERMION AP behavior, module/board revision, active socket topology and runtime pbuf traces remain open.
- Clean-room staffing/review attestation and applicable thermal P0 safety gates remain open.

## 11. References

1. ESP-IDF v6.1.1 Wi-Fi Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
2. Wi-Fi power-save API:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
3. Wi-Fi type contract (WIFI_PS and listen_interval):
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h
4. ESP32-C3 Wi-Fi allocation adapter:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c
5. Wi-Fi initialization:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_init.c
6. LwIP port custom-pbuf and OOSEQ options:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
7. ESP32-C3 SoC capabilities:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 12. Conclusion

The first defensible Wi-Fi RAM experiment is to reduce static RX from 10 to 8 and then 6 while preserving the default AMPDU RX BA window of 6; the documented lower bound could free approximately 6.4 KB, but only matched AP/RF tests can accept it. Keep dynamic RX finite and above static RX, resolve OOSEQ topology before setting its cap, and treat modem sleep as a latency/current trade. Do not disable general/RX IRAM optimizations solely for their headline IRAM savings.
