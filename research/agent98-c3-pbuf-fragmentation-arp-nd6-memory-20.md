# Agent 98 — ESP32-C3 PBUF, IP Fragmentation, ARP and IPv6 Neighbor-Queue Memory Audit 20
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: pinned ESP-IDF LwIP Kconfig, port lwipopts and component CMake source list
Status: configuration contracts derived; actual generated sdkconfig, vendor LwIP source tree, pbuf pool size and packet-lifetime traces remain open

## 1. Executive findings

1. The default LwIP port explicitly uses libc allocation (MEM_LIBC_MALLOC=1) and also maps MEMP objects through mem_malloc/mem_free (MEMP_MEM_MALLOC=1). Do not treat configured PCB counts as statically allocated object pools. This shifts analysis toward runtime heap pressure, fragmentation and capability-specific largest-fit measurements.
2. IPv4 outgoing fragmentation defaults enabled (CONFIG_LWIP_IP4_FRAG=y); incoming IPv4 fragment reassembly defaults disabled (CONFIG_LWIP_IP4_REASSEMBLY=n). IPv6 outgoing fragmentation defaults enabled when IPv6 is supported; incoming IPv6 reassembly defaults disabled. This is a deliberate asymmetry: the stack can fragment eligible outgoing datagrams but does not retain incoming fragment queues for reassembly under default Kconfig.
3. CONFIG_LWIP_IP_REASS_MAX_PBUFS defaults to 10 (range 10–100), but this is only a queue ceiling when reassembly is enabled. It is not a 10-pbuf boot-time reservation and does not itself enable IPv4/IPv6 reassembly.
4. The LwIP port warns that PBUF_POOL_SIZE must be greater than IP_REASS_MAX_PBUFS, so the stack can continue receiving even when the maximum fragment set is retained. The exact effective PBUF_POOL_SIZE is not defined in the inspected lwipopts.h and must be resolved from the vendored LwIP headers/build configuration. Do not invent a pool size or calculate a pbuf-byte budget before that resolution.
5. The default ARP port setting is ARP_QUEUEING=1. This permits multiple outgoing packets to be queued while hardware-address resolution is pending. Those packets retain pbuf ownership until ARP resolution succeeds/fails and the queue is released. It can reduce TCP startup delay but can increase transient packet retention under unresolved-neighbor bursts.
6. IPv6 neighbor resolution has a separately configured ND6 queue: default maximum 3 packets (range 3–20). IPv6 neighbor cache defaults to 5 entries (range 3–10). These are distinct resources from TCP mailboxes, Wi-Fi RX buffers and ARP.
7. Loopback packet queueing defaults to 8 packets per interface when loopback support is enabled. This is another independent pbuf-retention path; reducing it can conserve memory but can drop locally looped packets.
8. The CMake source list includes IPv4 and IPv6 fragmentation implementation files, but their runtime behavior is controlled by Kconfig-derived macros. Source inclusion alone does not prove that reassembly is enabled.
9. Because both libc and LwIP allocation paths are involved, heap telemetry must distinguish total internal 8-bit free bytes, DMA-capable largest block, allocation size/lifetime and repeated allocation churn. An aggregate free-heap number does not show whether a packet path can obtain a suitable contiguous buffer.
10. The most useful product-level controls are: avoid sending oversized UDP/datagrams that fragment without need; keep incoming IP reassembly disabled unless a supported requirement demands it; bound application-level unresolved-neighbor bursts; and measure ARP/ND6 queue retention during reconnect and OTA traffic.

## 2. Allocator policy

Pinned port options:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h

The port defines:
- MEM_LIBC_MALLOC = 1: memory allocation uses C-library malloc/free/realloc.
- MEMP_MEM_MALLOC = 1: LwIP MEMP objects use mem_malloc/mem_free rather than the dedicated fixed pool allocator.
- MEM_ALIGNMENT = 4.

Consequences:
- Active TCP PCBs, UDP PCBs and other MEMP-managed objects are created at runtime; configured maximum counts are not proof that all instances are allocated at boot.
- Runtime allocation size, allocator rounding, free-list fragmentation and lifetime matter.
- Repeated connect/disconnect, DNS, scan, OTA and packet-retry cycles can reveal fragmentation that a cold-start free-heap snapshot misses.
- DMA-capability requirements are separate from ordinary libc allocations; Wi-Fi DMA buffers cannot be assumed satisfiable from any arbitrary free block.

Measurement requirement: record allocation/free events by capability, size, caller, lifetime and largest-fit block. Capture before/after connection churn and under packet queue pressure.

## 3. IP fragmentation and reassembly: default asymmetry

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

Defaults:
- CONFIG_LWIP_IP4_FRAG=y when IPv4 is enabled.
- CONFIG_LWIP_IP6_FRAG=y when IPv6 is enabled.
- CONFIG_LWIP_IP4_REASSEMBLY=n.
- CONFIG_LWIP_IP6_REASSEMBLY=n.
- CONFIG_LWIP_IP_REASS_MAX_PBUFS=10, range 10–100.

The port maps the Kconfig options to IP_REASSEMBLY, IP_FRAG, LWIP_IPV6_REASS and LWIP_IPV6_FRAG respectively.

Interpretation:
- Outgoing fragmentation may be used when an emitted IP packet exceeds the interface MTU.
- Incoming fragment reassembly is a separate feature and remains off by default.
- IP_REASS_MAX_PBUFS is a cap for retained fragments only when the relevant reassembly implementation is active.
- Do not call the value 10 a reservation, pool size or guaranteed 10×packet RAM cost.
- Do not enable reassembly to improve compatibility without accounting for retained pbufs and fragment-timeout behavior.

The port defines IP_REASS_MAXAGE=3 and describes this as multiples of the IP timer interval. If reassembly is explicitly enabled, fragment buffers can remain held until completion or timeout. The global maximum retained pbuf count applies across reassembly queues, so the pbuf pool must preserve headroom for fresh packets.

### 3.1 PBUF pool size is an unresolved build input

The port's source comment explicitly requires PBUF_POOL_SIZE > IP_REASS_MAX_PBUFS. However, no PBUF_POOL_SIZE definition was found in the inspected components/lwip/port/include/lwipopts.h, and the vendored LwIP source header containing upstream defaults was not retrievable through this source pass.

Therefore:
- do not compute a pool byte total;
- do not lower IP_REASS_MAX_PBUFS below its Kconfig minimum merely to satisfy the comment;
- resolve the final macro with compiler preprocessor output (-dM on the actual component include path) and map the selected PBUF_POOL_SIZE to the vendored LwIP version;
- record whether reassembly is enabled in the actual THERMION sdkconfig.

## 4. ARP unresolved-neighbor packet retention

Pinned port option:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h

The port sets ARP_QUEUEING=1. Its comment explains that this allows multiple outgoing packets to be queued while hardware-address resolution is pending. The comment contrasts this with the single-most-recent-packet behavior and says multiple queuing is useful when more than one packet is emitted toward an uncached destination, reducing TCP startup time.

Memory and behavior implications:
- Outgoing packets awaiting ARP resolution remain represented by queued packet/pbuf ownership.
- A destination that never answers ARP can retain queued packets until the ARP/queue failure path releases them.
- Bursty traffic to a new destination can create transient memory pressure before the neighbor entry is resolved.
- This queue is not the same as TCP receive mailbox, TCP retransmission queue, Wi-Fi RX pool or event queue.
- Do not assume ARP_QUEUEING=1 means an unlimited queue; the actual queue length/limit is inherited from the vendored LwIP defaults and must be resolved from the exact source/header version.

Product rules:
1. Avoid sending a burst of independent UDP datagrams to a newly discovered destination before link-layer resolution.
2. Coalesce replaceable telemetry while neighbor resolution is pending.
3. Do not coalesce safety-critical commands unless protocol semantics explicitly permit it.
4. Measure pending ARP queue length, retained pbuf bytes and failure-release latency under silent/stale neighbor conditions.

## 5. IPv6 neighbor discovery: independent queue and cache

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

When IPv6 is enabled:
- CONFIG_LWIP_IPV6_MEMP_NUM_ND6_QUEUE defaults to 3 packets, range 3–20.
- CONFIG_LWIP_IPV6_ND6_NUM_NEIGHBORS defaults to 5 entries, range 3–10.
- lwipopts.h maps the ND6 queue to MEMP_NUM_ND6_QUEUE.

These resources are used while resolving an IPv6 neighbor's link-layer address and maintaining the neighbor cache. They are distinct from IPv4 ARP queue and TCP/IP mailbox resources.

Optimization boundary:
- A smaller ND6 queue reduces the number of unresolved-destination packets that can be retained but may drop traffic during neighbor resolution.
- A smaller neighbor table can cause churn/re-resolution in networks with many peers.
- Do not reduce these counts until IPv6 is confirmed as a product requirement or excluded; if IPv6 is disabled, verify the effective generated config rather than optimizing dormant values.

Test IPv6 DAD, router advertisements, neighbor solicitation/advertisement, gateway resolution, stale neighbor recovery and OTA/control traffic during neighbor-cache pressure.

## 6. Loopback packet queue

Kconfig default:
- CONFIG_LWIP_LOOPBACK_MAX_PBUFS=8 packets per interface when loopback support is enabled.
- Range 0–16.
- Reducing it may conserve memory but can drop locally looped packets.

This is relevant only if loopback netif support is enabled and local traffic uses it. Do not subtract eight packet buffers from the RAM budget unless the corresponding loopback interface and queued traffic are actually active.

## 7. Outgoing fragmentation: avoid unnecessary packet pressure

Because IP4/IPv6 fragmentation is enabled by default, an oversized UDP datagram may be split into multiple IP fragments. This creates more frames, per-fragment protocol/driver work and loss sensitivity: loss of one fragment can invalidate the whole datagram. Receiver-side compatibility may also fail where reassembly is disabled or constrained.

TCP normally segments according to MSS/path-MTU behavior, so this finding primarily affects application-generated datagrams, raw sockets and explicit fragmentation paths. Do not arbitrarily disable outgoing fragmentation: inspect UDP/raw users and ensure they do not rely on oversized datagrams. Prefer application payloads that fit the effective path MTU where protocol-compatible.

## 8. Ranked experiment matrix

| ID | Experiment | Baseline | Candidate | Acceptance |
|---|---|---|---|---|
| PBUF-ALLOC-01 | Allocator attribution | MEM_LIBC_MALLOC=1, MEMP_MEM_MALLOC=1 | Trace every pbuf/MEMP allocation | No heap alias/double-count; largest-fit tracked |
| IP-REASS-02 | Incoming reassembly | IPv4/IPv6 off | Keep off unless requirement | Fragment behavior documented; no retained-pbuf exhaustion |
| REASS-CAP-03 | Reassembly cap | 10 | No change until PBUF_POOL_SIZE resolved | PBUF_POOL_SIZE > cap and RX headroom proven |
| ARP-QUEUE-04 | Unresolved ARP burst | ARP_QUEUEING=1 | Bound/coalesce application bursts | No pbuf retention exhaustion; reliable first-packet delivery |
| ND6-QUEUE-05 | IPv6 neighbor queue | 3 | Workload-derived change only | No critical packet loss during resolution |
| ND6-CACHE-06 | IPv6 neighbor table | 5 | Workload-derived change only | No neighbor churn/re-resolution regression |
| LOOPBACK-07 | Loopback queue | 8 if enabled | Reduce only with usage proof | No local packet drop |
| FRAG-08 | Oversized datagrams | Current fragmentation | Keep app datagrams within path MTU where possible | No protocol change; fewer fragments and lower latency |

## 9. Runtime measurement contract

Record exact IDF commit, vendored LwIP version, compiler, C3 module and sdkconfig hash; preprocessor-resolved PBUF_POOL_SIZE, PBUF_POOL_BUFSIZE, IP_REASSEMBLY, LWIP_IPV6_REASS, IP_FRAG, LWIP_IPV6_FRAG, IP_REASS_MAX_PBUFS, ARP_QUEUEING, MEMP_MEM_MALLOC and MEM_LIBC_MALLOC; pbuf allocation/free count, size, type, chain length, owner and lifetime; reassembly queue high-water/timeouts/discards; ARP unresolved destination count, queue depth, queued pbuf bytes and release/drop latency; ND6 pending queue high-water, neighbor cache occupancy/eviction; loopback queue occupancy; internal 8-bit free heap, DMA-capable free/largest-fit and allocation failures; packet fragment count, loss, retransmissions, CPU cycles and thermal-control jitter.

Run normal TCP telemetry + MQTT + TLS; OTA with oversized/fragmented UDP diagnostics; unreachable ARP destination and burst-to-new-neighbor; IPv6 neighbor resolution/stale neighbor/DAD; fragmented ingress only in diagnostic builds with reassembly deliberately enabled; repeated reconnect/neighbor churn; and simultaneous network traffic during maximum thermal-control CPU load.

## 10. Clean-room and safety boundary

- Uses public ESP-IDF v6.1.1 Kconfig, LwIP port options and component CMake source list.
- No vendor Wi-Fi implementation, proprietary LwIP code, private firmware or packet captures are copied.
- No production fragmentation, reassembly, ARP, ND6, allocator or loopback setting is changed.
- No THERMION-specific pbuf pool size, RAM saving or runtime latency result is claimed.
- Exact vendored LwIP defaults for PBUF_POOL_SIZE and ARP queue length, actual IPv6 enablement, complete pbuf lifetime and runtime queues remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 11. References

1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/CMakeLists.txt

## 12. Conclusion

The next missing packet-memory layer is queue ownership, not another multiplication of socket maxima. ESP-IDF uses libc/LwIP heap allocation for MEMP objects, enables multiple-packet ARP queuing, and configures a bounded IPv6 ND6 queue. Incoming IP reassembly is disabled by default despite an independently configured pbuf cap of 10. Resolve actual pbuf-pool defaults and capture queue lifetimes before proposing numeric RAM savings.
