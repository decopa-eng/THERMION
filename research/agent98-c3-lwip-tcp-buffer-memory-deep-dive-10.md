# Agent 98 — ESP32-C3 LwIP TCP Buffer, PBUF Lifetime and Heap-Budget Deep Dive 10
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: pinned LwIP Kconfig/port options, C3 Wi-Fi adapter allocation hooks and SoC capability definitions
Status: source-contract research recorded; active THERMION socket profile and runtime allocation traces remain open

## 1. Executive findings

1. ESP-IDF v6.1.1 defaults TCP MSS to 1440 bytes, TCP send buffer to 5760 bytes (4 MSS), and TCP receive window to 5760 bytes (4 MSS). Smaller defaults can save RAM but reduce performance; the Kconfig recommends at least 2 × MSS. These are per-new-socket flow-control defaults, not a fixed 11,520-byte boot-time reservation per configured connection.
2. Default TCP out-of-order queueing is enabled, with LWIP_TCP_OOSEQ_MAX_PBUFS=4 for the non-PSRAM-preferred profile. Setting it to zero does not mean zero queued pbufs: Kconfig explicitly says zero disables the count limit. Espressif warns queued pbufs can prevent Wi-Fi from releasing RX buffers and may consume all MAC RX buffers.
3. The recommended Wi-Fi OOSEQ cap is 0 <= OOSEQ_MAX_PBUFS <= CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM / (MAX_TCP_NUMBER + 1). The effective MAX_TCP_NUMBER binding must be resolved before choosing a numeric cap. Do not use zero as a low-memory setting.
4. Default TCP receive mailbox is 6 per TCP socket; UDP receive mailbox is 6 per UDP socket; accept mailbox is 6 per listener; TCP/IP task mailbox is 32. These are slot capacities, not complete packet-buffer reservations. Full TCP/UDP mailboxes can drop packets; a full accept mailbox can cause connection failure/RST.
5. TCP_OVERSIZE defaults to one MSS (1440 bytes) of pre-allocation headroom; quarter-MSS is 360 bytes; disabled is zero headroom. Espressif says quarter-MSS may save RAM on small-write workloads; disabling oversize has the worst performance and fragmentation characteristics. Quarter-MSS is the first experiment, not fully disabled.
6. The C3 Wi-Fi adapter has generic wifi_malloc/realloc/calloc wrappers that call libc allocators, plus separate wrappers explicitly requiring MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL. Wi-Fi/LwIP memory is not one homogeneous heap: allocation owner and capability mask determine whether general heap or internal DMA-capable memory is required.
7. lwipopts.h sets LWIP_SUPPORT_CUSTOM_PBUF=1. A custom pbuf may retain and later release a driver-owned RX buffer rather than copying payload into a standalone pool. Measure the full ownership/refcount path; do not assume a generic PBUF_POOL_SIZE is the only C3 receive-buffer budget.

## 2. TCP defaults and memory semantics

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

Pinned LwIP port options:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h

### 2.1 MSS, send buffer and receive window

Defaults:
- CONFIG_LWIP_TCP_MSS = 1440 bytes.
- CONFIG_LWIP_TCP_SND_BUF_DEFAULT = 5760 bytes = 4 × MSS.
- CONFIG_LWIP_TCP_WND_DEFAULT = 5760 bytes = 4 × MSS.
- Window scaling is disabled by default and depends on PSRAM-preferred Wi-Fi/LwIP allocation configuration.

Kconfig allows a minimum send/receive value of 2440 when scaling is disabled, but also says send buffer should be at least 2 × MSS. With MSS 1440, the practical 2-MSS comparison point is 2880 bytes. Do not blindly set 2440 without checking the 2×MSS guidance and runtime behavior.

Interpretation:
- TCP_SND_BUF is a flow-control limit for outstanding TCP send data, not an unconditional 5760-byte boot-time reservation.
- TCP_WND is a receive-window/flow-control limit; actual receive pbuf/segment ownership grows with traffic and application consumption.
- Smaller defaults can limit peak buffered data per active socket but can constrain throughput and cause backpressure.
- Potential connections do not imply eagerly allocated send/receive windows.

For a one-socket application, a 4-MSS to 2-MSS A/B changes each configured bound from 5760 to 2880 bytes. The arithmetic reduction in configured send+receive limits is 5760 bytes per socket, but this is not a guaranteed 5760-byte heap recovery. It reduces permitted flow-control buffering under matching traffic.

### 2.2 Connection limits are admission controls

CONFIG_LWIP_MAX_ACTIVE_TCP and CONFIG_LWIP_MAX_LISTENING_TCP both default to 16. lwipopts.h maps them to MEMP_NUM_TCP_PCB and MEMP_NUM_TCP_PCB_LISTEN.

Kconfig explicitly says changing these values alone does not substantially change LwIP memory use; it prevents new connections after the limit is reached. The practical maximum is constrained by runtime heap.

Do not multiply 16 by every buffer/window setting and call the result committed SRAM. Measure active sockets, listeners, per-socket object memory and actual pbuf ownership.

## 3. OOSEQ: protect Wi-Fi RX buffers from reordering backlog

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

Defaults:
- LWIP_TCP_QUEUE_OOSEQ enabled.
- CONFIG_LWIP_TCP_OOSEQ_MAX_PBUFS range 0–12.
- Default 4 when PSRAM-preferred allocation is not enabled.
- Default 0 when PSRAM-preferred allocation is enabled and not ignored.
- Kconfig explicitly defines zero as TCP not controlling the OOSEQ pbuf count.

Espressif warns:
- Poor networks can produce many out-of-order TCP pbufs.
- OOSEQ retention can prevent Wi-Fi/Ethernet from releasing RX buffers.
- All MAC RX buffers can be consumed by OOSEQ.
- A per-PCB cap is intended to preserve enough RX buffers for new packets.

Documented Wi-Fi recommended range:
0 <= CONFIG_LWIP_TCP_OOSEQ_MAX_PBUFS <= CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM / (MAX_TCP_NUMBER + 1)

Important:
- The lower bound zero is syntactic; zero means unbounded by this count, not no queue.
- Resolve MAX_TCP_NUMBER and the actual STA/AP/Ethernet/socket topology before numeric tuning.
- A per-PCB cap times active PCBs gives a first-order pbuf count bound, not bytes: payload sizes, chains and custom-pbuf ownership vary.
- Disabling OOSEQ entirely saves memory but increases retransmissions for out-of-order segments. This is a separate reliability/throughput experiment.

Candidate policy:
- Keep default 4 as baseline.
- Resolve MAX_TCP_NUMBER.
- Test smaller positive caps under packet reordering, AP congestion, retransmission and RX bursts.
- Reject unbounded zero as a low-memory optimization unless separately justified and proven not to starve MAC RX.

## 4. Mailbox queues: per-socket amplification

Defaults:
- TCP/IP task mailbox: 32.
- TCP receive mailbox: 6 per TCP socket.
- UDP receive mailbox: 6 per UDP socket.
- TCP accept mailbox: 6 per listening socket.

The LwIP port maps these to TCPIP_MBOX_SIZE, DEFAULT_TCP_RECVMBOX_SIZE, DEFAULT_UDP_RECVMBOX_SIZE and DEFAULT_ACCEPTMBOX_SIZE. Kconfig says larger queues can improve throughput but use more memory. Full TCP/UDP mailboxes drop packets; a full accept mailbox can cause a TCP RST and failed connection.

This creates multiplication with socket count, but exact bytes depend on FreeRTOS queue representation, item size, queue storage and occupancy. Do not equate six mailbox slots with six complete 1440-byte packet buffers: queue pointers/references and payload ownership must be accounted separately.

Candidate:
- Inventory actual TCP/UDP/listener count.
- Measure queue high-water and full/drop events.
- Reduce only after proving bursts and consumer scheduling remain safe.
- A single blocked socket differs from many short-lived sockets.

## 5. TCP_OVERSIZE: small-write RAM optimization

Kconfig choice:
- MSS (default): TCP_OVERSIZE = TCP_MSS = 1440.
- Quarter MSS: TCP_OVERSIZE = TCP_MSS / 4 = 360.
- Disabled: TCP_OVERSIZE = 0.

Oversize pre-allocates transmit pbuf headroom and can reduce pbuf-chain length. It is not material to sockets that disable Nagle's algorithm. Kconfig says quarter-MSS may save RAM for workloads sending small amounts; disabled has the worst performance and fragmentation characteristics.

Experiment:
1. Keep MSS as baseline.
2. Test quarter-MSS with actual THERMION send-size distribution and Nagle settings.
3. Do not test disabled until quarter-MSS is evaluated.

Measure pbuf count/chain length, allocation count and size, largest-fit internal heap, transmitted segment count, throughput, ACK latency, retransmissions, CPU cycles and memory retained until ACK/retransmission cleanup.

## 6. Wi-Fi/LwIP allocator capability split

Pinned C3 adapter:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c

The adapter includes:
- wifi_malloc() -> malloc()
- wifi_realloc() -> realloc()
- wifi_calloc() -> calloc()
- separate internal allocation wrappers calling heap_caps_realloc/calloc with MALLOC_CAP_8BIT | MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL.

Implications:
- Not every Wi-Fi allocation necessarily uses the same heap capability mask.
- Some radio/DMA-owned buffers must remain internal, DMA-capable and byte-addressable.
- General Wi-Fi/LwIP structures may use a broader allocator path depending on adapter hooks/features.
- A single MALLOC_CAP_8BIT free-heap metric cannot prove DMA headroom.
- Track internal+DMA free and largest-fit separately from total 8-bit heap.
- Do not move DMA buffers or custom pbuf payloads to external memory merely because aggregate PSRAM is present.

The C3 SoC capability header examined here contains no PSRAM capability macros. Do not assume PSRAM-preferred defaults apply to this target without exact board/module and Kconfig proof.

## 7. Custom PBUF and ownership/lifetime accounting

Pinned LwIP port header:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h

The port sets LWIP_SUPPORT_CUSTOM_PBUF=1.

A custom pbuf can provide a custom free callback. In a Wi-Fi RX path, payload may be backed by a driver RX buffer and retained by pbuf references until the stack/application releases it. Therefore:
- Count pbuf metadata and retained payload/RX-buffer ownership separately.
- A pbuf reference increment does not imply payload copy.
- The custom-free callback may return the underlying RX buffer to the MAC/driver pool.
- OOSEQ, socket mailbox, application-held netbuf or slow consumers can extend that lifetime.
- Whether a path copies, references, chains or custom-backs a pbuf depends on exact code/configuration; the macro alone does not prove one universal path.

Required trace:
RX callback -> netif input -> custom pbuf create/ref -> IP/TCP receive -> OOSEQ/mailbox/application -> custom free callback.

Record buffer identity, refcount, owner transitions, capability and lifetime. Verify every drop/error branch returns the RX buffer exactly once. Stress out-of-order traffic, application stalls, reconnect and repeated drops while monitoring MAC RX starvation.

## 8. Ranked experiment matrix

| Rank | ID | Experiment | Candidate | Acceptance |
|---:|---|---|---|---|
| 1 | LWIP-OOSEQ-01 | Bound OOSEQ queue | Default 4; smaller positive cap only after MAX_TCP_NUMBER resolution | No MAC RX starvation; no unbounded zero |
| 2 | LWIP-OVERSIZE-02 | TCP oversize | MSS 1440 -> quarter MSS 360 | Throughput and fragmentation acceptable |
| 3 | LWIP-WINDOW-03 | Per-socket windows | 5760 -> 2880 (2 MSS) | No unacceptable backpressure/retransmission |
| 4 | LWIP-MBOX-04 | Mailbox sizing | Socket-count-aware reduction only | No mailbox-full drops or accept RST |
| 5 | LWIP-SOCKET-05 | Connection admission | Reduce 16 defaults only if topology needs fewer | No required connection blocked |
| 6 | LWIP-CUSTOMPBUF-06 | Ownership lifetime trace | No config change | Exactly-once buffer return and bounded retention |
| 7 | LWIP-HEAP-07 | Capability telemetry | Internal, DMA, 8-bit and largest-fit snapshots | No aggregate/alias double counting |

## 9. Reproducible measurement contract

Record exact ESP-IDF/compiler/board/sdkconfig; MSS/send/receive windows; scaling/oversize/OOSEQ/mailboxes; Wi-Fi RX buffer counts; actual sockets and tasks; pbuf payload/chain/refcount/free callback/owner/lifetime; queue high-water/drop counters; internal DMA free/largest-fit and total 8-bit heap; RSSI/AP/channel/DTIM, throughput/RTT/retries/loss/reconnect/OTA rate; task/CPU latency and control jitter.

Matched workloads: idle, telemetry, small-message bursts, bulk OTA, AP congestion, out-of-order reordering, dropped packets, blocked consumer and reconnect storm. No one-variable change is accepted without a matched baseline and recovery regression.

## 10. Clean-room and safety boundary

- Public ESP-IDF v6.1.1 Kconfig, LwIP port options, C3 adapter and SoC capability definitions only.
- No OEM firmware, private network payload or third-party implementation copied.
- No production Kconfig, TCP flow-control, Wi-Fi buffer or heap policy changed.
- No numeric THERMION RAM saving or throughput gain claimed.
- MAX_TCP_NUMBER, actual socket topology, custom-pbuf lifetime, final sdkconfig and runtime traces remain open.
- Clean-room staffing/review attestation and thermal P0 gates remain open.

## 11. References

1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/esp32c3/esp_adapter.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_init.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 12. Conclusion

The strongest LwIP RAM candidates are a topology-derived positive OOSEQ cap, quarter-MSS transmit oversize, and a 4-MSS versus 2-MSS per-socket window A/B. The critical constraint is that TCP pbuf ownership can retain scarce Wi-Fi RX buffers. Measure complete pbuf lifetime and internal DMA-capable heap rather than treating LwIP defaults as one fixed RAM reservation.
