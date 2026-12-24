# THERMION — Agent 98 R038 | Wi-Fi/lwIP resource envelopes and configuration baseline

**Date:** 2026-12-24  
**Baseline:** 677eb7fdc6bd280614637a34c5650f74bfc0724a  
**Status:** PINNED SOURCE REVIEW, FIVE REAL SDK CONFIGURATION PROFILES AND SEPARATE ANALYTICAL ENVELOPES COMPLETE / MEASURED RESOURCE AND RUNTIME ACCEPTANCE OPEN

## 1. Owner priorities and non-duplication

R037 closes the bounded prior desk/compile research and identifies firmware size, RAM, CPU and Wi-Fi as four high-priority optimization lanes. R038 starts the shared configuration baseline with Wi-Fi/lwIP, where one resource decision affects several lanes. Prior Agent 00 selected six-image static RX/TX findings and pbuf paths remain distinct from the new SDK defaults. Agent 99 measurement requirements and R004 resource-observation limits remain applicable. No vendor implementation or production configuration copied. No new OEM binary decoding.

Prior project references:
- [research/agent98/R037-closeout-optimization-priorities.md](https://github.com/decopa-eng/THERMION/blob/677eb7fdc6bd280614637a34c5650f74bfc0724a/research/agent98/R037-closeout-optimization-priorities.md) — blob 0c5b89800293c580533ab8cbadeeb37f7cb55a71
- [research/wifi-outbox-resource.md](https://github.com/decopa-eng/THERMION/blob/677eb7fdc6bd280614637a34c5650f74bfc0724a/research/wifi-outbox-resource.md) — blob be4bdcf5d33e2c8e58291205cd6572304e7975b5
- [research/tcp-pbuf-allocation.md](https://github.com/decopa-eng/THERMION/blob/677eb7fdc6bd280614637a34c5650f74bfc0724a/research/tcp-pbuf-allocation.md) — blob ed7af78918fd6af22ec63824a7a377b38e28b483
- [research/agent99/R004-measurement-resources.md](https://github.com/decopa-eng/THERMION/blob/677eb7fdc6bd280614637a34c5650f74bfc0724a/research/agent99/R004-measurement-resources.md) — blob d475a645ba9fc9b833c00fd43b2c8c06e79b70b7

## 2. Public SDK contracts and placement rules

Pinned ESP-IDF 051e4c4eb20346e043cdd47bc388fde75ff8af63:
- [components/esp_wifi/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/Kconfig) — blob c8803d747f5f3c51242ad2145b843585b0928ce2, selected lines 25–137,174–218,273–307.
- [components/lwip/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/Kconfig) — blob 9500ed266b2e1026a59e9dae1f4e6cacd3ab3809, selected lines 650–733.
- [components/esp_wifi/include/esp_wifi.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi.h) — blob d37c9da0e6e1c111f3b564fb677e27defbeea7a7, selected lines 359–390,721,732.
- [docs/en/api-guides/performance/ram-usage.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/ram-usage.rst) — blob 142ccdf864971c51004323ebddab3032b0a5db3a, selected lines 153,184.
- [docs/en/api-guides/wifi-driver/wifi-performance-and-power-save.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/wifi-driver/wifi-performance-and-power-save.rst) — blob 0f9fecfcf2106d86e6a70efd3e0602ae448d0b16, selected lines 17–67,465–492,1547–1561.
- [docs/en/api-guides/performance/size.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/size.rst) — blob 88156f6cbda98a8934279ad167eeed8ecb778098, selected lines 15,26.
- [docs/en/api-guides/performance/speed.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/performance/speed.rst) — blob e632a3f4d3f4a224b2d1f276bed33beb6bc5fa6a, selected lines 296–297.
- [docs/en/api-guides/lwip.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/lwip.rst) — blob 22a4d1c0019847de6f7e121937fb396b33163159, selected lines 595–640.
- [components/esp_wifi/linker.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/linker.lf) — blob 830cdef2de8456696a738a67d461cbde18f99b6c, selected lines 1–52,76–81,103–150 selected rules.
- [components/lwip/linker.lf](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/lwip/linker.lf) — blob 53f564cf84c6399d60f1beeeb4c6839cae488625, selected lines 1–4,84 selected conditions.

The old single wifi.rst path was not found; the actual split performance guide was located and reviewed.

- Static Wi-Fi RX and selected static TX buffers are allocated from heap at initialization and released at deinitialization. The documented approximately 1.6 kB per buffer is not an exact C3 allocation receipt. Dynamic buffers depend on frame size and residency. An RX dynamic limit of zero denotes unlimited allocation subject to available RAM, not zero memory use.
- Wi-Fi AMPDU receive block-ack window and static RX buffer count interact. The SDK recommends static RX >= RX BA window and a finite dynamic RX limit >= static RX. These are documented design recommendations, not proof of sufficient burst capacity.
- In non-PSRAM configurations the SDK favors dynamic TX utilization; static TX trades initialization residency for a different availability constraint. The selected legacy/04.x OEM counts 10 RX and 16 static TX differ from the generated SDK default of 10 static RX and 32 dynamic TX. Matching the OEM counts is a comparative scenario, not equivalent behavior.
- lwIP send and receive windows, MSS, mailboxes, actual connection count and overlap of closing/replacement sockets must be considered together. Window capacity is not a guaranteed allocation or measured traffic rate. Both TCP windows in the bounded request are 2880 B, two times the generated 1440 B MSS. TCP receive mailbox remains 6. A smaller mailbox or window can lower memory demand while increasing backpressure and affecting throughput.
- The Wi-Fi linker fragment maps selected Wi-Fi sections to flash by default and applies IRAM schemes under flags for libpp.a and libnet80211.a. Other sleep/extra IRAM conditions also exist. The lwIP fragment independently controls placement. Disabling the two selected Wi-Fi IRAM flags is a placement hypothesis, not removal of the code, elimination of all Wi-Fi IRAM or guaranteed binary shrinkage. The performance guide's numeric IRAM examples are conditional on other chip families; no such byte estimate transferred to C3.
- Default modem-sleep is minimum mode; latency depends on AP DTIM, or listen interval for maximum mode. Disabling sleep may reduce receiving delay but increases power use. No power-save mode changed in these experiments; actual energy, RF and CPU load remain unmeasured.
- The SDK size guide relies on the final linker map. Static library/object file sizes cannot establish final app image size or loaded IRAM/DRAM. Preserve all security, safety and compatibility requirements before comparing optimization candidates.

## 3. Actual SDK configuration experiment

[Run 51539539757](https://github.com/decopa-eng/THERMION/actions/runs/51539539757), job 159284850983, completed success. Exact head caef2d537d01bc07419be23c4f9ccefcfe8e9043, pinned SDK/container, source hash marker, five profile markers and completion marker verified in full normalized log (114,042 characters). Original [configuration harness](R038-config.py), [workflow](../../.github/workflows/agent98-r038-wifi-config.yml), [actual generated configuration receipt](R038-sdk-config-evidence.json) blob 4264360d6a8a3b452a90ac3d270d306d71900273. Five independent idf.py reconfigure operations in isolated temporary projects, Picolibc and size optimization requested and asserted. No application entry point, final link, ELF or BIN. These are configuration resolutions, not firmware builds or device runs.

| Profile | Static RX | Dynamic RX cap | Static TX | Dynamic TX cap | TCP TX/RX each B | Wi-Fi IRAM/RX IRAM | Generated delta keys |
|---|---:|---:|---:|---:|---:|---|---:|
| base | 10 | 32 | 0 | 32 | 5760 | y/y | 0 |
| bounded | 6 | 12 | 0 | 12 | 2880 | y/y | 10 |
| static_tx | 10 | 32 | 16 | 0 | 5760 | y/y | 10 |
| iram_off | 10 | 32 | 0 | 32 | 5760 | n/n | 4 |
| combined | 6 | 12 | 0 | 12 | 2880 | n/n | 14 |

Inactive TX count is absent in generated config; zero in the table is a modeled inactive-axis count only. All five configurations keep AMPDU RX/TX enabled, RX/TX BA windows 6/6, MSS 1440 B, TCP receive mailbox 6 and maximum sockets 10. lwIP IRAM optimization remains disabled. Selected WPA3-SAE and Wi-Fi MbedTLS crypto remain enabled. The harness asserts unchanged values for base keys matching specified security-related name patterns. This is a bounded configuration comparison, not a full security behavior proof. Both finite RX inequalities hold in each profile.

The bounded request changes five principal options and five generated aliases (10 key changes); the static TX choice changes five primary values/presence states and corresponding aliases; IRAM-off changes two flags and two aliases; combined has 14 generated key deltas. Complete key differences and raw sdkconfig hashes retained. All five model count vectors match actual generated active-count/window values. No product configuration adopted.

## 4. Independent resource envelope, not measured heap

[Original executed model](R038-resource-envelope.js), [source and numerical evidence](R038-envelope-evidence.json) blob 9ee57c22e389a019bb36b2eee32f8b65d31301e0. Five profiles x three equal hypothetical RX/TX payload sizes (256,800,1500 B) x four TCP connection counts (1–4) = 60 resource rows; 20 separate single-flow window/RTT rows; 36 independently checked base/bounded arithmetic differences. Three separate accounting axes:
- approximate static buffer demand = (static RX + static TX) x 1600 decimal B;
- illustrative dynamic slot payload capacity = (dynamic RX limit + dynamic TX limit) x assumed equal payload bytes;
- nominal TCP send+receive window capacity = active TCP connection count x (send window + receive window).

The following illustrative slice uses 1500-byte hypothetical payload and three TCP connections:

| Profile | Approx. static buffer bytes | Dynamic slot payload bytes | TCP window capacity bytes |
|---|---:|---:|---:|
| base | 16000 | 96000 | 34560 |
| bounded | 9600 | 36000 | 17280 |
| static_tx | 41600 | 48000 | 34560 |
| iram_off | 16000 | 96000 | 34560 |
| combined | 9600 | 36000 | 17280 |

Relative to base, bounded has 6400 B less approximate static buffer demand, 40 fewer configured dynamic slots (60000 B less hypothetical payload-slot capacity at 1500 B each), and 5760 B less nominal combined window capacity per TCP connection (17280 B for three). Static-TX comparison has approximately 25600 B additional static buffer demand relative to dynamic-TX base; that is not a measured heap loss or proof of lower peak in the dynamic variant. These axes **must not be summed into a real peak**, because actual sizes, alignment, driver management, copy overlap, socket state, allocation lifetime, and simultaneous residency are not established.

Idealized receive-window-limited single-flow ceiling = receive window x 8 / RTT. No congestion control, ACK timing, protocol overhead, retransmission, RF rate, application service or power save modeled. It is not measured goodput.

| Assumed RTT ms | Base window 5760 B, Mbit/s | Bounded window 2880 B, Mbit/s |
|---:|---:|---:|
| 10 | 4.60800 | 2.30400 |
| 50 | 0.92160 | 0.46080 |
| 100 | 0.46080 | 0.23040 |
| 250 | 0.18432 | 0.09216 |

This explicitly exposes a possible memory/latency-throughput trade-off instead of claiming savings or recommending a small window. The combined profile has the same buffer arithmetic as bounded but may have different runtime behavior due to placement; the model cannot quantify that difference.

## 5. Shared optimization evidence matrix

| Lane | First matched comparison | Required metrics before claiming improvement |
|---|---|---|
| OPT-FW | Same functional coverage, pinned toolchain, dependencies and actual generated linker inputs | Final app/bootloader/partition capacity, linker map flash text/rodata, per archive/member retained sections, normalized and exact identities |
| OPT-RAM | Base vs bounded, static TX separately, IRAM placement separately before combined | Static data/BSS/IRAM/DRAM, matching capability free/min/largest heap, allocation failures, per-task stack high-water bytes, concurrent resident demand at startup/idle/burst/reconnect |
| OPT-CPU | Same offered load, same feature set, no differing diagnostic overhead except paired instrumentation experiment | Task/interrupt counts, CPU runtime and latency distributions, independent thermal task deadline and jitter, service backlog, cache effects; static counts not cycle costs |
| OPT-WIFI | Same AP, channel, security, RSSI conditions, payload mix, power-save, concurrency and offered load; change one axis before combined | Reconnect success/time, actual useful throughput, RTT/jitter/loss, retransmission and queue pressure, application freshness, heap/CPU, energy only if measured |

Include local-only idle, normal telemetry, simultaneous printer traffic, reconnect with old/new socket overlap, bulk transfer/OTA-like non-actuating load, and adverse network/failure conditions with independently qualified safety behavior. Record actual workload, environmental conditions and observation overhead; do not assume all workloads have the same peak. No physical output tests authorized by this research. Keep existing 14 draft SAF and five physical P0 gates untouched.

The next useful evidence gap is retained component/section placement and actual compile/link resource attribution under nondeployable permitted profiles; actual device validation remains separate. No production setting, firmware build, physical operation, safety waiver, new OEM decompilation, deployment or standards/certification survey. Independent Clean-Room Firmware remains mandatory.
