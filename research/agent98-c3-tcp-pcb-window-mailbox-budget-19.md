# Agent 98 — ESP32-C3 TCP PCB, Window, Mailbox and Retransmission Memory Budget 19
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Status: source contracts verified; THERMION sdkconfig, socket topology and runtime heap high-water remain open

## 1. Executive findings

1. Default TCP MSS is 1440 bytes; default per-socket send and receive windows are each 5760 bytes (four MSS). These are per-connection capacities, not one global budget.
2. Default active TCP PCB limit is 16, listening PCB limit 16, and UDP PCB limit 16. Kconfig says changing these maxima alone does not substantially change memory; they are admission ceilings, not static reservations.
3. Default TCP receive mailbox is 6 entries per socket. With 16 active sockets, the configured slot product is 96 packet slots, excluding packet storage, queue metadata and socket buffers.
4. Default TCP accept mailbox is also 6 per listening socket. A full accept mailbox causes LwIP to send RST and the client connection fails. With 16 listening PCBs, the configured slot product is 96 pending accept slots; actual occupancy depends on live listeners/backlog use.
5. Default send+receive window capacity is 11,520 bytes per connection. At 16 active connections this is 184,320 bytes (180 KiB) nominal capacity, excluding PCB/netconn, pbuf, segment queues, mailboxes, retransmission and application buffers. This is not guaranteed boot-time allocation.
6. TCP out-of-order queueing (OOSEQ) defaults enabled. Default per-PCB cap is 4 pbufs in the non-PSRAM path, but 0 on the PSRAM-preferred Wi-Fi/LwIP path. A cap of 0 means no count control, not an empty queue.
7. Kconfig warns OOSEQ can retain pbufs and delay Wi-Fi/Ethernet RX buffer release; all MAC RX buffers can become held in poor networks. Disabling OOSEQ saves RAM but increases retransmissions when segments arrive out of order.
8. Recommended Wi-Fi OOSEQ bound is dynamic RX buffer count divided by (MAX_TCP_NUMBER + 1). MAX_TCP_NUMBER represents maximum Wi-Fi STA+SoftAP and Ethernet TCP connections; do not replace it with LWIP_MAX_ACTIVE_TCP until actual definitions are reconciled.
9. TCP timer interval defaults 250 ms, MSL 60,000 ms and FIN-WAIT timeout 20,000 ms. High-speed retransmission defaults enabled; data retransmission max 12 and SYN max 12 in this mode. Faster timer settings increase CPU/radio activity.
10. Initial TCP RTO defaults 1500 ms with high-speed retransmission enabled (3000 ms otherwise). The high-speed option changes coupled SYN retry/RTO defaults; do not change only one field without a matched network test.
11. TCP oversize defaults to MSS. 25% MSS can save RAM for small writes; disabled uses least RAM but worsens performance/fragmentation. Oversize has no effect for sockets with Nagle disabled.
12. lwipopts sets MEMP_MEM_MALLOC=1: LwIP uses mem_malloc/mem_free rather than dedicated MEMP pool allocation for MEMP objects. Configured PCB/socket maxima are not preallocated arrays; runtime heap depends on actual object creation and traffic.
13. TCP/UDP receive mailboxes multiply per socket. Too small causes drops (TCP may retransmit; UDP generally cannot); too large retains more packet objects and pbuf memory. Tune from consumer lag/high-water.

## 2. Default TCP configuration matrix

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

| Option | Default | Scope |
|---|---:|---|
| LWIP_MAX_ACTIVE_TCP | 16 | Maximum active TCP connections |
| LWIP_MAX_LISTENING_TCP | 16 | Maximum listening TCP connections |
| LWIP_MAX_UDP_PCBS | 16 | Maximum active UDP control blocks |
| LWIP_TCP_MSS | 1440 B | TCP maximum segment size |
| LWIP_TCP_SND_BUF_DEFAULT | 5760 B | Per-socket send buffer; minimum 2× MSS, default 4× |
| LWIP_TCP_WND_DEFAULT | 5760 B | Per-socket receive window; smaller saves RAM but significantly reduces performance |
| LWIP_TCP_RECVMBOX_SIZE | 6 | Per-socket TCP receive mailbox |
| LWIP_TCP_ACCEPTMBOX_SIZE | 6 | Per-listener accepted-connection mailbox |
| LWIP_TCP_QUEUE_OOSEQ | y | Retains out-of-order pbufs |
| LWIP_TCP_OOSEQ_MAX_PBUFS | 4 normally; 0 PSRAM path | Per-PCB cap; zero means no count control |
| LWIP_TCP_OOSEQ_TIMEOUT | 6 RTOs | Timeout multiplier for queued OOSEQ pbuf |
| LWIP_TCP_HIGH_SPEED_RETRANSMISSION | y | High-speed retransmission mode |
| LWIP_TCP_MAXRTX | 12 | Data segment retry maximum |
| LWIP_TCP_SYNMAXRTX | 12 when high-speed enabled | SYN retry maximum |
| LWIP_TCP_TMR_INTERVAL | 250 ms | TCP timer interval |
| LWIP_TCP_MSL | 60,000 ms | Maximum segment lifetime |
| LWIP_TCP_FIN_WAIT_TIMEOUT | 20,000 ms | FIN-WAIT timeout |
| LWIP_TCP_RTO_TIME | 1500 ms | Initial RTO with high-speed mode |
| LWIP_TCP_OVERSIZE_MSS | selected default | Send pbuf oversize policy |
| LWIP_WND_SCALE | n | Requires PSRAM-preferred Wi-Fi/LwIP allocation |

Defaults are consistent: 4 × 1440 = 5760 bytes for both send buffer and receive window.

## 3. Per-connection capacity arithmetic

These are configured capacities, not guaranteed allocations:
- Send window per socket: 5760 B.
- Receive window per socket: 5760 B.
- Combined nominal capacity: 11,520 B/socket.
- 4 sockets: 46,080 B (45 KiB).
- 8 sockets: 92,160 B (90 KiB).
- 16 sockets: 184,320 B (180 KiB).

Excluded: tcp_pcb/netconn/socket objects, receive/accept mailboxes and queue control blocks, pbuf payload/header, TCP segment/retransmission nodes, OOSEQ retention, TLS/MQTT/HTTP buffers, Wi-Fi custom-pbuf ownership, allocator alignment and fragmentation.

Do not sum all maxima as if everything is allocated at boot. Conversely, do not ignore simultaneous sockets when OTA, MQTT, provisioning, local management and update/status requests overlap.

## 4. Socket maxima are guards, not static reservations

Pinned lwipopts mapping:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h

Mappings:
- MEMP_NUM_NETCONN -> CONFIG_LWIP_MAX_SOCKETS
- MEMP_NUM_TCP_PCB -> CONFIG_LWIP_MAX_ACTIVE_TCP
- MEMP_NUM_TCP_PCB_LISTEN -> CONFIG_LWIP_MAX_LISTENING_TCP
- MEMP_NUM_UDP_PCB -> CONFIG_LWIP_MAX_UDP_PCBS

Kconfig explicitly says changing active/listening TCP maxima alone does not substantially change memory, except that new connections are rejected after the limit. This is a capacity policy, not a direct RAM saving unless fewer live objects/mailboxes/queues result.

Product process:
1. Inventory every socket creator, listener, TLS transport and reconnect path.
2. Establish maximum simultaneous live sockets in normal, provisioning, OTA, recovery and diagnostic modes.
3. Enforce a product-level connection budget and verify every close/error path.
4. Set ceilings just above the validated maximum with recovery margin.
5. Measure heap during connection churn and after FIN-WAIT/TIME_WAIT/reconnect storms.

## 5. Receive mailbox multiplication

Kconfig describes TCP receive mailbox as per socket. LwIP posts packets into the mailbox; the application consumes later. Up to TCP_RECVMBOX_SIZE packets may be cached per TCP socket. Default product: 6 × 16 = 96 configured packet slots.

If too small, mailbox fills and LwIP drops packets. Larger values consume more memory. The accept mailbox is also per listener; full accept mailbox sends RST. Default configured product: 6 × 16 = 96 pending accept slots, not necessarily all allocated/occupied.

UDP receive mailbox defaults to 6 and Kconfig recommends 6. Unlike TCP, UDP has no stream retransmission to recover dropped application packets. Preserve enough mailbox depth for required control/telemetry.

## 6. OOSEQ and Wi-Fi RX-buffer interference

Defaults:
- OOSEQ enabled.
- Timeout 6 RTOs.
- Per-PCB max pbufs 4 in normal internal allocation path.
- Per-PCB max pbufs 0 when PSRAM-preferred Wi-Fi/LwIP allocation is selected and PSRAM absence is not ignored.

The documented Wi-Fi bound is:
TCP_OOSEQ_MAX_PBUFS <= CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM / (MAX_TCP_NUMBER + 1)

This protects RX-buffer availability; it is not a generic performance formula. Resolve MAX_TCP_NUMBER and include supported Wi-Fi STA+SoftAP and Ethernet connection counts.

Candidates:
- Keep OOSEQ but enforce a finite cap derived from dynamic RX count and actual topology.
- Disable OOSEQ in a diagnostic profile; expect more retransmissions under reorder.
- Do not accept zero/unbounded OOSEQ on internal-RAM-constrained C3 without proving the PSRAM allocation path and RX ownership margin.

Test poor RF, reordering, loss, duplicates, delayed ACK, OTA+MQTT. Record dynamic RX high-water, pbuf refcount/lifetime and DMA-capable largest block.

## 7. MSS, windows and TCP oversize

MSS defaults to 1440 B; a lower MSS can save RAM but default 1460/1440 IPv4/IPv6 values provide best throughput. IPv6 MSS valid lower limit is 1220.

Send buffer defaults 5760 B, 4× MSS, and must be at least 2× MSS. Receive window defaults 5760 B; shrinking saves RAM but Kconfig warns performance drops significantly.

Oversize:
- MSS mode allocates ahead up to MSS.
- Quarter-MSS may save RAM for small writes.
- Disabled uses least RAM but worst performance/fragmentation.
- No benefit when Nagle is disabled.

Thermal control traffic consists of small periodic messages; OTA is a sustained transfer. Test control and bulk-transfer sockets separately. Where supported, use per-socket buffer options instead of globally constraining all traffic. Verify Nagle/delayed-ACK interactions and control tail latency. Do not lower MSS globally without throughput, TLS record and AP/router tests.

## 8. Retransmission and connection-state retention

Defaults: high-speed retransmission enabled; max data retries 12; max SYN retries 12; timer 250 ms; initial RTO 1500 ms; MSL 60 s; FIN-WAIT 20 s.

Shorter timer intervals may redeliver unacknowledged packets sooner but increase processing/radio activity on a single-core C3 shared by Wi-Fi, event loop, TCP/IP and thermal control.

MSL/FIN-WAIT govern how long closed connection state remains relevant. Connection churn can create transient pressure after application handles close. Measure connection admission under short-lived TLS/MQTT/HTTP session bursts, peer resets, half-open sockets and reconnect storms.

Avoid opening a new TCP/TLS connection for every telemetry sample when a bounded persistent session is permitted. Otherwise use capped concurrent handshakes and randomized reconnect backoff.

## 9. Ranked experiments

| ID | Experiment | Candidate | Acceptance |
|---|---|---|---|
| TCP-SOCKETS-01 | Live socket budget | Explicit per-mode socket budget | No exhaustion in OTA/provisioning/recovery |
| TCP-MBOX-02 | Receive mailbox | Workload-derived value around default 6 | No mailbox drops/RST; peak heap improved |
| TCP-WINDOW-03 | Per-socket windows | Separate control vs OTA socket tuning | Control p99 stable; OTA throughput acceptable |
| TCP-OOSEQ-04 | Reorder retention | Finite topology-derived cap / diagnostic off | RX buffers return; retransmissions acceptable |
| TCP-OVERSIZE-05 | TCP oversize | Quarter MSS for small-write profile | Lower allocation without fragmentation/CPU regression |
| TCP-MSS-06 | MSS | Narrow lower-MSS A/B only | AP compatibility and throughput pass |
| TCP-TIMER-07 | Retransmission timer | No change absent measured need | CPU/radio duty and p99 both improve |
| TCP-CHURN-08 | Connection lifecycle | Persistent bounded sessions | Less churn/fragmentation; recovery reliable |

## 10. Measurement contract

Record exact IDF/compiler/board/sdkconfig/build hash; max active/listening TCP and UDP; actual simultaneous sockets per mode; per-socket SO_SNDBUF/SO_RCVBUF and mailbox limits; PCB/segment/pbuf allocation failures; retransmission/duplicate/OOSEQ counters; OOSEQ pbuf count/cap/lifetime; Wi-Fi dynamic RX high-water/release latency; close/FIN-WAIT/TIME_WAIT admission; TCP/IP CPU/runtime; thermal jitter; internal 8-bit and DMA largest-fit; MQTT/OTA throughput and control p50/p95/p99/max latency.

Run: persistent MQTT/TLS telemetry; HTTPS OTA plus MQTT; short-lived TLS churn; provisioning listener; poor RSSI/reordering/delayed ACK; broker outage during OTA; receive-consumer stall; peer reset/FIN loss/half-open; maximum configured sockets; long-duration fragmentation test.

## 11. Clean-room and safety boundary

- Public ESP-IDF v6.1.1 LwIP Kconfig and lwipopts only.
- No OEM firmware, proprietary protocol implementation, credentials or private captures copied.
- No production Kconfig, TCP timer, window, socket ceiling or OOSEQ setting changed.
- No THERMION measured RAM/CPU/throughput improvement claimed.
- Exact MAX_TCP_NUMBER, effective PSRAM configuration, THERMION socket topology and runtime pbuf traces remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 12. References

1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

## 13. Conclusion

The most material C3 TCP RAM risks are live per-socket windows, per-socket receive/accept mailboxes, retained OOSEQ pbufs and concurrent TLS/OTA buffers—not PCB maxima by themselves. Keep socket counts bounded, treat OOSEQ zero as uncontrolled retention, preserve enough mailbox depth to avoid drops/RST, and tune control versus bulk-transfer sockets independently. Accept savings only after simultaneous MQTT+OTA+poor-RF stress, not Kconfig arithmetic alone.
