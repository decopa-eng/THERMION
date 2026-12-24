# Agent 98 — ESP32-C3 TCP/IP Windows, Mailboxes, OOSEQ Retention and Retransmission Budget 35
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned ESP-IDF Kconfig/lwipopts/docs plus exact esp-lwip submodule commit `c6f2f878e7b0f86033214b85547d579be43351e3`; inspected TCP input/out-of-order retention and TCP transmit allocation paths.
Status: SDK defaults and ownership behavior verified; THERMION socket topology, generated sdkconfig, actual pbuf occupancy and on-device latency/heap measurements remain open.

## 1. Executive findings
1. ESP-IDF documents lwIP RAM as predominantly on-demand. Lowering pool/window/mailbox limits may not lower idle heap but can sharply reduce peak heap when multiple sockets, receive queues, retransmission and out-of-order data are active. Do not model all peak buffers as permanently allocated at boot.
2. Default TCP MSS is 1,440 bytes; per-socket send buffer and receive window both default to 5,760 bytes (4 × MSS). These settings are tuned for throughput and can be reduced to save per-connection RAM, but the official Kconfig explicitly warns that lower send buffer reduces performance and lower receive window significantly reduces performance.
3. Default per-socket TCP receive mailbox is 6 entries; accept mailbox is also 6. The TCP/IP task receive mailbox defaults to 32. These queues are separate: TCP receive mailbox is per socket, accept mailbox is per listening socket, and TCPIP mailbox feeds the central TCP/IP task.
4. With a configured maximum of 16 active TCP PCBs, a theoretical full receive-mailbox bound can reach 16 × 6 = 96 queued TCP packet/message references, while the global TCPIP mailbox adds a separate 32 message slots. This is a queue-capacity upper bound, not 128 preallocated full packet buffers; payload memory is on-demand and pbuf-backed.
5. The default TCP out-of-order queue is enabled. It retains pbuf references until missing sequence data arrives or the queue is otherwise pruned. The ESP-IDF Kconfig explicitly warns that poor RF/reordering conditions can retain Wi-Fi RX buffers long enough that all MAC RX buffers may be consumed, starving further packet reception.
6. On a non-PSRAM-preferred build, `CONFIG_LWIP_TCP_OOSEQ_MAX_PBUFS` defaults to 4 pbufs per PCB. With Wi-Fi dynamic RX buffer count 32 and configured maximum active TCP count 16, the Kconfig's recommended bound is `floor(32 / (16 + 1)) = 1` pbuf per PCB if the product truly permits the configured maximum number of TCP connections. This makes the default 4 a materially looser memory-retention limit than the cross-layer recommendation. The actual safe value depends on how many TCP connections can be active simultaneously and the real RX pool configuration.
7. When the PSRAM-preferred Wi-Fi/LwIP allocation configuration is selected, the OOSEQ cap defaults to 0, which means unlimited pbuf count per PCB. That may be appropriate only with a measured external-memory RX ownership profile; it is not an internal-RAM optimization and should not be inherited blindly on a small-memory design.
8. The pinned `esp-lwip` upstream default `MEMP_NUM_TCP_SEG` is 16. This is a segment-descriptor pool and is distinct from `PBUF_POOL_SIZE=16` (Stage 27), Wi-Fi RX buffers (Stage 25), and per-socket mailbox entries. These counts must not be summed as if they were equivalent packet buffers.
9. TCP send-side `TCP_OVERSIZE` defaults to one MSS. It lets `tcp_write()` allocate extra pbuf capacity ahead of the immediately requested payload to reduce pbuf-chain length on future writes. The Kconfig says 25% MSS may save RAM for small writes; disabled oversize uses least RAM but has worst performance/fragmentation characteristics. If Nagle is disabled (`TCP_NODELAY`), the Kconfig says oversize makes no difference.
10. `LWIP_MAX_ACTIVE_TCP=16` and `LWIP_MAX_SOCKETS=10` are admission ceilings, not fixed preallocated per-connection RAM reservations. Reducing these limits does not materially reduce baseline memory by itself; it prevents additional connections and can accelerate recycling of `WAIT_CLOSE` sockets when another socket is needed.
11. TCP MSL defaults to 60 seconds and FIN-WAIT timeout to 20 seconds. These state lifetimes can keep PCB/socket resources unavailable after application `close()`. Shortening them may recycle resources faster, but changes TCP state-machine behavior and must be evaluated against delayed segments, reconnect patterns and peer interoperability.
12. TCP timer interval defaults to 250 ms. Shortening it can cause retransmission timers to revisit unacknowledged data sooner, but increases timer/CPU work and can amplify retries on a lossy Wi-Fi link. Do not lower the interval as a generic latency optimization.
13. High-speed retransmission support defaults enabled. Maximum data retransmissions default to 12; SYN retransmissions default to 12 when high-speed retransmission is enabled (6 if disabled). This trades recovery persistence against connection lifetime/resource retention. Preserve defaults unless network characterization proves a different policy.
14. ESP-IDF defaults IPv4 and IPv6 on. Official RAM/size documentation estimates disabling IPv6 can save about 39 KB firmware, 2 KB RAM at power-up and 7 KB once TCP/IP is running; disabling IPv4 can save about 26 KB firmware, 600 B at power-up and 6 KB runtime RAM. These are SDK guide estimates, not THERMION measurements. Disable a family only after proving the deployment network and all services do not require it.
15. The TCP/IP FreeRTOS task defaults to priority 18 and configured stack size 3,072 bytes (plus `TASK_EXTRA_STACK_SIZE` where that build option applies). On the single-core C3 this task competes directly with the thermal-control task. Raising its priority may improve throughput but can starve application work; lowering it may increase packet latency and queue occupancy.
16. The official lwIP guide explicitly recommends lowering mailbox sizes only when the throughput/packet-drop trade is accepted. A full receive mailbox drops packets; a full accept mailbox sends TCP RST and the client fails to connect. Smaller queues are not a free RAM optimization.
17. lwIP timers-on-demand defaults enabled, so IGMP and MLD6 timers are activated only when group membership/query activity requires them. This avoids always-on timer CPU/power overhead when multicast group management is unused; do not disable the on-demand behavior without a measured reason.

## 2. Exact pinned stack and default configuration
ESP-IDF v6.1.1 pins the lwIP submodule to `espressif/esp-lwip` commit `c6f2f878e7b0f86033214b85547d579be43351e3`.

Key defaults:
| Item | Default | Allocation/scope |
|---|---:|---|
| `LWIP_MAX_SOCKETS` | 10 | Maximum open BSD sockets; admission ceiling |
| `LWIP_MAX_ACTIVE_TCP` | 16 | Maximum active TCP protocol control blocks |
| `LWIP_MAX_LISTENING_TCP` | 16 | Maximum listening TCP PCBs |
| `TCP_MSS` | 1,440 B | Per-segment payload limit |
| `TCP_SND_BUF` | 5,760 B | Default send buffer per TCP socket |
| `TCP_WND` | 5,760 B | Default receive window per TCP socket |
| TCP receive mailbox | 6 entries | Per TCP socket |
| TCP accept mailbox | 6 entries | Per listening TCP socket |
| TCPIP receive mailbox | 32 entries | Central TCP/IP task |
| TCP out-of-order queue | Enabled | Retains pbuf references per PCB |
| OOSEQ pbuf cap | 4 | Per PCB on non-PSRAM-preferred path |
| `MEMP_NUM_TCP_SEG` | 16 | Global TCP segment descriptor pool, upstream default |
| `TCP_OVERSIZE` | 1 MSS | Send pbuf spare capacity policy |
| TCP timer interval | 250 ms | TCP protocol timer cadence |
| TCP MSL | 60,000 ms | Maximum segment lifetime |
| FIN-WAIT timeout | 20,000 ms | FIN-WAIT-2 resource lifetime |
| TCP max data retransmissions | 12 | Retransmission policy |
| SYN retransmissions | 12 with high-speed retransmission | Connection establishment policy |
| TCP/IP task priority | 18 | Single-core scheduling priority |
| TCP/IP task stack | 3,072 B + conditional extra | Task stack allocation |

`LWIP_MAX_SOCKETS`, `LWIP_MAX_ACTIVE_TCP`, `LWIP_MAX_LISTENING_TCP`, queue counts and pbuf pool counts represent different resources. An application can have fewer BSD descriptors than active protocol control blocks during closing/recovery states.

## 3. Per-connection memory envelope
The official ESP-IDF guide provides this conceptual peak-memory formula:
`lwip_dynamic_peak = udp_connections × udp_connection_state + tcp_connections × (tcp_tx_window + tcp_rx_window + tcp_connection_state)`.

At defaults, send+receive windows sum to 11,520 bytes per TCP connection before per-PCB, pbuf, mailbox, retransmission and allocator overhead. At 16 active TCP connections, that window envelope alone is 184,320 bytes if fully occupied. This is not a fixed boot reservation and not a measured THERMION heap value; actual use depends on outstanding/unacknowledged data, pbuf chains, receive consumption, allocator behavior and queue state.

The guide warns that a client can close one TCP socket and create another while the old connection remains in closing states, so multiple connection PCBs can coexist temporarily. A retry-on-error implementation that creates a fresh socket before the old one has actually closed can multiply transient memory use.

Recommended application rules:
- Reuse long-lived connections when security/protocol permit rather than reconnecting on every telemetry message.
- Bound simultaneous TCP connections explicitly at the application layer.
- Close and drain sockets deliberately; track `TIME_WAIT`, `FIN_WAIT_2` and `WAIT_CLOSE` occupancy.
- Treat send/receive window settings as per-connection peak budgets, not just global network settings.
- Do not increase window sizes without a measured throughput requirement and enough internal/external memory.

## 4. Mailbox topology and saturation semantics
Three key mailbox levels:
1. `TCPIP_RECVMBOX_SIZE=32`: messages from interface/socket-facing callers to the TCP/IP task.
2. `TCP_RECVMBOX_SIZE=6`: packets delivered from lwIP core to each TCP socket's receiving application.
3. `TCP_ACCEPTMBOX_SIZE=6`: pending accepted connections for each listening socket.

Failure behavior matters:
- A full TCP receive mailbox can cause lwIP to drop packets.
- A full TCP accept mailbox causes lwIP to send RST and connection establishment fails.
- A full central TCPIP mailbox increases producer backpressure and can propagate packet loss/latency upstream.
- Each queue stores references/objects, not a preallocated full MSS payload for every slot.

Do not reduce mailbox sizes solely to make the idle heap graph look smaller. Test packet loss, throughput, application read scheduling, connection bursts and TCPIP task starvation. On C3, one long-running high-priority task can delay the TCPIP consumer and fill otherwise adequate queues.

## 5. OOSEQ retention is a Wi-Fi RX ownership problem
Sources:
- ESP-IDF `components/lwip/Kconfig`
- pinned upstream `src/core/tcp_in.c`
- Agent 98 Stage 25 Wi-Fi dynamic RX pool audit
- Agent 98 Stage 27 PBUF/RX ownership audit

Out-of-order TCP segments are retained in `pcb->ooseq` while earlier sequence data is missing. The upstream code references the queued pbuf so it is not freed while held by the queue. When the configured byte/pbuf limit is exceeded, the stack frees the segment that crosses the limit and all later queued segments.

ESP-IDF Kconfig explains the practical failure chain:
1. Poor Wi-Fi conditions cause reordered TCP frames.
2. OOSEQ keeps pbufs referencing received frame storage.
3. The Wi-Fi/Ethernet driver cannot return those RX buffers to its MAC pool yet.
4. With enough queued frames, all MAC RX buffers may be occupied.
5. New incoming frames are dropped in hardware because the RX pool is exhausted.

Cross-layer default calculation for the audited C3 Wi-Fi profile:
- Wi-Fi dynamic RX buffers: 32 (Agent 98 Stage 25).
- Maximum active TCP connections: 16.
- Kconfig recommendation: `0 <= TCP_OOSEQ_MAX_PBUFS <= CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM / (MAX_TCP_NUMBER + 1)`.
- Conservative integer ceiling: `floor(32 / 17) = 1` per PCB when all configured active connections may be used.
- Default non-PSRAM OOSEQ cap: 4 per PCB.

This reveals a cross-layer tuning gap, not proof of a runtime defect: the default 4-per-PCB limit is looser than the Kconfig's own recommended bound when the full 16-connection ceiling is reachable. If the application truly allows only one or two TCP connections, the recommended cap can be higher. Derive it from actual simultaneous connections and measure reordering/throughput before changing it.

PSRAM-preferred allocation changes the default cap to zero (unlimited) per PCB. This is not automatically safe just because some buffers may be allocated in PSRAM: verify which RX buffers remain internal/DMA-constrained, how long the Wi-Fi driver retains them and the actual number of simultaneous connections.

## 6. TCP transmit oversize and Nagle interaction
`CONFIG_LWIP_TCP_OVERSIZE_MSS` is the default. `tcp_write()` may reserve up to one MSS of extra space in a pbuf so subsequent writes can append data and reduce pbuf-chain count.

Available strategies:
- MSS: best general default; may improve throughput/reduce chain length, but spare allocation can increase RAM for small writes.
- 25% MSS: may save RAM for small payload writes at some chain/CPU cost.
- Disabled: least spare allocation, but Kconfig warns of worst performance and fragmentation characteristics.

The Kconfig notes this oversize setting does not make a difference for sockets with Nagle disabled (`TCP_NODELAY`). Therefore do not evaluate it without recording Nagle state, typical write sizes, batching and pbuf chain lengths.

## 7. Socket limits, close-state recycling and retransmission
`LWIP_MAX_SOCKETS=10` and `LWIP_MAX_ACTIVE_TCP=16` are admission caps, not preallocated connection slabs. ESP-IDF documentation says reducing the maximum socket count helps peak RAM and causes TCP sockets in `WAIT_CLOSE` to be recycled more rapidly when a new socket is needed.

TCP close-state lifetimes:
- MSL default: 60 s.
- FIN-WAIT-2 lifetime default: 20 s.

Shortening these can recycle resources sooner but can affect handling of delayed/duplicate segments and peer interoperability. Prefer avoiding unnecessary reconnect churn, use connection reuse, and measure close-state occupancy before shortening protocol timers.

Data segment retransmissions default to 12. SYN retransmissions default to 12 with high-speed retransmission enabled (the feature itself defaults on). TCP timer cadence defaults to 250 ms. Shortening timer cadence or retransmission counts changes recovery behavior and may worsen performance on weak RF links; no such changes are proposed here.

## 8. IPv4/IPv6 flash and RAM choices
Both IPv4 and IPv6 default enabled. ESP-IDF's official guide documents approximate savings from disabling a family:
| Change | Firmware size | RAM at power-up | RAM with TCP/IP running |
|---|---:|---:|---:|
| Disable IPv6 | ~39 KB | ~2 KB | ~7 KB |
| Disable IPv4 | ~26 KB | ~600 B | ~6 KB |

These are guide estimates, not measurements from THERMION. The product must prove whether it needs IPv6 link-local/SLAAC, mDNS/service discovery, IPv6-only networks, DHCPv4, IPv4 management, OTA/API endpoints, DNS and recovery interfaces before removing either family. Disabling a network family can break deployment even if the development LAN uses only the other.

## 9. TCP/IP task CPU and stack
The TCP/IP task defaults to priority 18 and configured stack 3,072 bytes. The ESP-IDF lwIP guide states fixed priority 18 and recommends tuning affinity/priority when tasks compete for CPU. On single-core C3, affinity cannot move work to another core.

Implications:
- A high-priority TCP/IP task can improve packet throughput but preempt lower-priority application work.
- Lowering its priority can protect application CPU but increase packet mailbox occupancy and TCP latency.
- Stack limits depend on log level and call depth; Kconfig raises minimum accepted stack size at higher logging levels.
- Keep lwIP callbacks short; never block or perform flash writes, TLS parsing or large format logging inside core callbacks.

## 10. lwIP timers-on-demand and power
`CONFIG_LWIP_TIMERS_ONDEMAND` defaults enabled. IGMP and MLD6 timers are activated only when joining multicast groups or receiving query packets. The official guide explains this avoids always-on timer CPU/power cost when multicast group management is not used.

Keep on-demand behavior unless a specific multicast/MLD timing requirement proves a different configuration is needed. Do not confuse this lwIP timer optimization with ESP Timer's system timer or FreeRTOS software timers.

## 11. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| TCP-BUF-01 | Window sizing | Compare 4×MSS default to smaller validated windows | Lower peak heap without unacceptable throughput/latency regression |
| TCP-MBOX-02 | Mailbox budgets | Measure occupancy and drop/RST counts under load | No queue drops; minimum RAM that passes stress |
| TCP-OOSEQ-03 | Cross-layer RX retention | Test cap 1/2/4 per PCB under reordering and 1/2/16 connection profiles | Wi-Fi RX buffers return; loss/retransmission remains acceptable |
| TCP-SEG-04 | Segment pool | Measure MEMP_TCP_SEG allocation failures and queue lengths | No segment starvation; only increase with evidence |
| TCP-OVERSIZE-05 | MSS/quarter/disabled | Test actual write sizes with Nagle on/off | Better peak RAM/CPU/chain length jointly |
| TCP-CONN-06 | Connection lifecycle | Reconnect storm and close-state instrumentation | Bounded PCB/socket count; no exhaustion |
| TCP-TIME-07 | MSL/FIN-WAIT/retransmit | Inject loss, delay, peer reset and weak RF | Recovery interoperates; resource retention acceptable |
| TCP-IPV6-08 | Protocol-family pruning | Audit every endpoint and deployment network | All field networks, discovery and recovery paths remain supported |
| TCP-TASK-09 | TCPIP task stack/priority | High traffic + thermal loop + logs | Stack margin and control p99/max stay within limits |
| TCP-TIMER-10 | Timers-on-demand | Default on vs multicast workload | No multicast regression; no unnecessary timer overhead |

## 12. Measurement contract
Record exact ESP-IDF and esp-lwIP commits, generated sdkconfig, compiler flags, IPv4/IPv6 features, MSS, send/receive windows, all three mailbox sizes, active/listening TCP ceilings, socket count, segment pool, OOSEQ cap, Wi-Fi dynamic RX count, TCP_OVERSIZE selection, Nagle setting, MSL/FIN-WAIT/retransmit settings, TCPIP task priority/stack and timer on-demand setting.

Capture per-connection current/peak send+receive bytes; per-mailbox current/high-water/full events; MEMP_TCP_SEG allocation failures; pbuf chain lengths/refcounts; OOSEQ bytes/pbufs retained per PCB; Wi-Fi RX buffers retained/returned; socket/PCB states (`ESTABLISHED`, `CLOSE_WAIT`, `FIN_WAIT_2`, `TIME_WAIT`, `WAIT_CLOSE`); retransmissions, RTT, RTO and drops; TCPIP task CPU/stack; internal/DMA heap largest block; thermal control jitter.

Stress normal MQTT/TLS, HTTPS OTA, long-lived telemetry, concurrent clients, server listen/backlog, Wi-Fi reordering/weak RSSI, app receive stalls, reconnect loops, abrupt peer resets, multicast joins, IPv4/IPv6 dual stack and full thermal-control load. Compare p50/p95/p99/max latency and peak capability heap.

## 13. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 lwIP Kconfig/port options/docs and the exact pinned esp-lwIP source only.
- No proprietary Wi-Fi firmware, private binaries, credentials or packet captures copied.
- No TCP window, mailbox, OOSEQ, socket, timer, retransmission or IP-family configuration changed.
- Documented memory figures and calculated window bounds are not THERMION runtime measurements.
- Actual concurrent sockets, generated settings, packet reordering, pbuf high-water and control timing remain open.
- No safety-critical control or independent thermal-cutoff guarantee is delegated to TCP networking.

## 14. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/lwip.rst
4. https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/opt.h
5. https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/tcp.c
6. https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/tcp_in.c
7. https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/tcp_out.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task.h

## 15. Conclusion
The key Wi-Fi/TCP memory interaction is not only the nominal 5,760-byte TCP send and receive windows. Per-socket mailboxes and out-of-order pbuf retention can keep driver RX buffers owned by the network stack under weak RF conditions. The current SDK defaults are throughput-oriented; the product must derive OOSEQ limits from actual simultaneous TCP connections and Wi-Fi dynamic RX capacity, then validate mailbox, retransmission and connection-close behavior together.