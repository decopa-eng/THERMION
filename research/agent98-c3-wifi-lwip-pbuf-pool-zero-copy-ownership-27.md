# Agent 98 — ESP32-C3 Wi-Fi/LwIP PBUF Pool, RX Ownership and TX Copy/Reference Audit 27
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned ESP-IDF tag and exact esp-lwip submodule gitlink; Wi-Fi netif glue, ESP-NETIF receive/transmit wrappers, LwIP pbuf/ARP implementations and Kconfig overrides.
Status: source-level pool and ownership contracts verified; effective generated macros, hardware packet traces and THERMION workload remain open.

## 1. Executive findings
1. The ESP-IDF v6.1.1 tag pins its `components/lwip/lwip` submodule to `espressif/esp-lwip` commit `c6f2f878e7b0f86033214b85547d579be43351e3`. The exact upstream LwIP configuration at that immutable commit defaults `PBUF_POOL_SIZE` to 16. This closes the previously unresolved upstream default; it is not a runtime count observed on THERMION hardware.
2. `PBUF_POOL_BUFSIZE` defaults to an aligned expression sized for one full TCP frame: `TCP_MSS + PBUF_IP_HLEN + PBUF_TRANSPORT_HLEN + PBUF_LINK_ENCAPSULATION_HLEN + PBUF_LINK_HLEN`. The exact byte size is build-dependent because effective TCP MSS, IPv4/IPv6 selection, link header and alignment macros must be resolved from the generated build.
3. LwIP allocates `PBUF_POOL` as a chain of `MEMP_PBUF_POOL` objects when packet length exceeds one pool buffer. Pool exhaustion causes the partial chain to be freed and allocation to fail. Pool size 16 is therefore a count of pool objects, not sixteen complete simultaneous network connections or a complete Wi-Fi RX buffer count.
4. The pool default of 16 and the configured `IP_REASS_MAX_PBUFS=10` have a strict relationship: IPv4-only reassembly requires `PBUF_POOL_SIZE > IP_REASS_MAX_PBUFS`; when IPv4 and IPv6 reassembly are both enabled, the upstream source says the requirement becomes `PBUF_POOL_SIZE > 2 * IP_REASS_MAX_PBUFS`. With defaults 16 and 10, the dual-stack condition is not satisfied. Both reassembly options default disabled in the ESP-IDF profile, so this is a latent configuration constraint, not a claim that the default build is broken.
5. `ARP_QUEUEING=1` does not imply an unlimited queue. The pinned upstream defaults are `ARP_QUEUE_LEN=3` packets per unresolved neighbor and `MEMP_NUM_ARP_QUEUE=30` queue records globally. A packet can be cloned or reference-counted before queueing; the entry itself consumes a separate MEMP record.
6. In ARP queueing, the stack checks `PBUF_NEEDS_COPY`. If a pbuf chain is volatile and must survive beyond the current call stack, LwIP clones the packet into `PBUF_RAM`; otherwise it takes another reference with `pbuf_ref()`. This makes unresolved-neighbor traffic a variable-cost memory path, not just a fixed three-packet queue.
7. When the per-neighbor ARP queue reaches 3, the ESP-IDF integration path drops/frees the new queued packet and returns `ERR_MEM`; it does not necessarily evict the oldest packet. This is important for understanding first-packet/control reliability during unresolved-neighbor bursts.
8. The Wi-Fi driver glue's default transmit callback invokes `esp_wifi_internal_tx()`, whose public contract says it makes a copy of the input buffer before forwarding it to the driver. The alternate `esp_wifi_internal_tx_by_ref()` increments the network-stack buffer reference and lets the Wi-Fi driver free that reference after processing.
9. `wifi_transmit_wrap()` selects `tx_by_ref` only when `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP && !CONFIG_SPIRAM_IGNORE_NOTFOUND` is enabled; otherwise it falls back to the copy-based `esp_wifi_internal_tx()` path. On a normal ESP32-C3 internal-RAM-only build, do not assume zero-copy TX. Verify the generated PSRAM configuration and actual adapter path.
10. ESP-IDF's LwIP port sets `LWIP_NETIF_TX_SINGLE_PBUF=1`, but its comment explicitly says the stack only tries to make one pbuf and may perform a CPU memcpy. It also says drivers must not assume every output pbuf is contiguous; a driver may need `pbuf_clone()` when a single block is required.
11. The default pbuf copy-safety policy marks volatile pbuf data as needing copy when it must be retained beyond the current call stack. Disabling copy behavior for zero-copy changes the application ownership contract: the caller must not reuse the buffer after handing it to LwIP and must release its own reference correctly.
12. Receive ownership also crosses APIs: the Wi-Fi netif glue registers an RX callback that calls the configured `esp_netif_receive`; its driver-free callback returns the original Wi-Fi RX buffer through `esp_wifi_internal_free_rx_buffer`. The actual stack-input callback is configurable, so this audit does not assert a single universal pbuf-copy path for every interface.
13. The correct RAM model separates Wi-Fi driver's static/dynamic RX pools, LwIP `MEMP_PBUF_POOL` objects, TCP OOSEQ references, ARP queue copies/references, application buffers, and TX copy/reference buffers. Summing their maxima as if each is fully allocated at boot would overstate static RAM; ignoring simultaneous ownership would understate burst pressure.

## 2. Exact pinned LwIP revision
ESP-IDF `.gitmodules` identifies the submodule path `components/lwip/lwip` and URL `espressif/esp-lwip`. The GitHub Contents API for the v6.1.1 tag reports the submodule gitlink SHA `c6f2f878e7b0f86033214b85547d579be43351e3`.

Exact upstream source links:
- https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/opt.h
- https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/pbuf.h
- https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/pbuf.c
- https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/ipv4/etharp.c

## 3. PBUF pool defaults and buffer geometry
From the pinned upstream `src/include/lwip/opt.h`:
- `PBUF_POOL_SIZE = 16` unless overridden by the build.
- `PBUF_POOL_BUFSIZE = LWIP_MEM_ALIGN_SIZE(TCP_MSS + PBUF_IP_HLEN + PBUF_TRANSPORT_HLEN + PBUF_LINK_ENCAPSULATION_HLEN + PBUF_LINK_HLEN)` unless overridden.
- `IP_REASS_MAX_PBUFS` upstream fallback is 10; ESP-IDF port explicitly maps it to `CONFIG_LWIP_IP_REASS_MAX_PBUFS`.
- `ARP_QUEUE_LEN = 3` unless overridden.
- `MEMP_NUM_ARP_QUEUE = 30` unless overridden.

ESP-IDF's inspected v6.1.1 `lwipopts.h` does not override `PBUF_POOL_SIZE`, `PBUF_POOL_BUFSIZE`, `ARP_QUEUE_LEN` or `MEMP_NUM_ARP_QUEUE`; the upstream defaults therefore apply unless project build flags or another generated include overrides them.

Do not multiply 16 by a guessed buffer size. Resolve the actual preprocessor values from the exact THERMION build (`compile_commands.json` or component compile invocation with `-dM`) because `TCP_MSS`, IP header family, `ETH_PAD_SIZE`, encapsulation header and `MEM_ALIGNMENT` influence buffer bytes.

### 3.1 Pool exhaustion behavior
`pbuf_alloc(PBUF_POOL, length)` allocates one `MEMP_PBUF_POOL` object at a time. It computes the payload length available in each object, links objects into a pbuf chain and continues until the requested length is covered. If any allocation fails, it frees the already allocated partial chain and returns NULL.

Consequences:
- A pool object count is not the same thing as packet count: one large packet may consume multiple pbuf objects.
- A chained packet can retain multiple pool objects until its last reference is released.
- TCP out-of-order queues, IP reassembly (if enabled), application stalls and other pbuf owners compete for the same pool.
- A pool-exhaustion event can cause packet drops even if other capability heaps still have free space.

## 4. Reassembly compatibility constraint
ESP-IDF port Kconfig defaults `CONFIG_LWIP_IP_REASS_MAX_PBUFS=10`; upstream LwIP source comment states:
- IPv4 or IPv6 individually: `PBUF_POOL_SIZE > IP_REASS_MAX_PBUFS`.
- IPv4 and IPv6 both enabled for reassembly: `PBUF_POOL_SIZE > 2 * IP_REASS_MAX_PBUFS`.

With upstream default pool 16 and ESP-IDF configured reassembly cap 10:
- Single-family condition: 16 > 10, satisfied if that family is enabled.
- Dual-family condition: 16 > 20, not satisfied.

Both `CONFIG_LWIP_IP4_REASSEMBLY` and `CONFIG_LWIP_IP6_REASSEMBLY` default off in the inspected ESP-IDF Kconfig. Therefore no default reassembly exhaustion is asserted. If a project enables both, it must increase the pool or lower the effective reassembly cap with a demonstrated packet-receive headroom margin. A larger pool consumes RAM; a lower cap reduces fragmented-datagram tolerance.

## 5. ARP unresolved-neighbor queue: exact bounds and copy behavior
Pinned defaults:
- `ARP_QUEUEING=1` in ESP-IDF `lwipopts.h`.
- `ARP_QUEUE_LEN=3` packets per unresolved destination in pinned upstream `opt.h`.
- `MEMP_NUM_ARP_QUEUE=30` queue records total in pinned upstream `opt.h`.

The ARP output path checks whether a queued pbuf must be copied:
1. If the pbuf chain requires a copy (`PBUF_NEEDS_COPY`), LwIP clones it as `PBUF_RAM`.
2. Otherwise it takes another pbuf reference with `pbuf_ref()`.
3. It allocates an independent `MEMP_ARP_QUEUE` entry.
4. It appends to that neighbor's queue.
5. When the per-neighbor queue length reaches 3, ESP-IDF's configured ARP integration frees the newly rejected packet/entry and returns `ERR_MEM`.

Thus the upper queue bounds are not 30 packets per neighbor. There are up to 30 queue metadata entries globally and no more than 3 packets per unresolved neighbor; multiple unresolved peers share the global MEMP pool. Actual pbuf payload memory depends on whether a packet is cloned or reference-counted.

Product policy:
- Bound the number of simultaneous first packets to unresolved peers.
- Coalesce only replaceable telemetry; never silently coalesce safety commands.
- Treat `ERR_MEM` from ARP queueing as a surfaced transmit failure, not success.
- Record clone-vs-ref path, queue occupancy and time until neighbor resolution/release.

## 6. Wi-Fi RX ownership path
Wi-Fi glue source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_netif.c

Observed source flow:
1. `esp_wifi_register_if_rxcb()` stores the target netif and registers an interface callback through `esp_wifi_internal_reg_rxcb()`.
2. STA/AP/NAN receive wrappers call the registered `esp_netif_receive_t` callback with the relevant netif, Wi-Fi-provided buffer, length and opaque metadata.
3. The Wi-Fi glue's `wifi_free()` calls `esp_wifi_internal_free_rx_buffer()` to return the original RX buffer to the Wi-Fi driver.
4. `esp_netif_receive()` forwards the buffer to the configured `lwip_input_fn`; it does not itself show a universal unconditional payload copy.
5. `esp_netif_free_rx_buffer()` calls the driver's configured free callback when the network stack signals that the original RX buffer can be released.

Ownership rule: do not infer that RX memory has been freed merely because the receive callback returned. Trace the configured input function and the precise point at which it invokes the RX-buffer free callback. Record the original Wi-Fi RX buffer separately from any subsequent LwIP pbuf copy/reference.

## 7. Wi-Fi TX copy versus reference path
Public Wi-Fi API contract:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_private/wifi.h

- `esp_wifi_internal_tx()` makes a copy of the input buffer before forwarding it to the Wi-Fi driver.
- `esp_wifi_internal_tx_by_ref()` increments a reference on the supplied network-stack buffer and forwards it; the Wi-Fi driver releases its reference after processing.
- `wifi_transmit_wrap()` in `wifi_netif.c` chooses `tx_by_ref` only when `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP && !CONFIG_SPIRAM_IGNORE_NOTFOUND` is true; otherwise it falls back to copy-based `esp_wifi_internal_tx()`.

On a typical C3 internal-RAM-only build, the copy-based path is the expected branch. Confirm generated sdkconfig before claiming zero-copy. The reference path also requires correct ref/free callbacks and lifetime discipline; it is not safe to switch merely to avoid memcpy.

## 8. Single-pbuf transmit setting and hidden copy cost
ESP-IDF `lwipopts.h` sets `LWIP_NETIF_TX_SINGLE_PBUF=1`. The upstream pbuf header/source explains:
- The stack tries to put output data in one pbuf for compatibility with DMA MACs that cannot scatter-gather.
- This may involve a CPU memcpy that would not otherwise be needed.
- Drivers must still inspect whether the pbuf is actually contiguous; they may clone with `pbuf_clone()` if a single block is required.

THERMION should not disable this port behavior without checking the C3 Wi-Fi netif driver and all enabled transmit paths. The documented single-pbuf policy may reduce downstream scatter-gather complexity but can increase CPU and transient memory. Measure copied bytes, clone count, TX buffer peak and thermal-control CPU jitter before changing it.

## 9. PBUF copy safety and reference-count ownership
Upstream `pbuf.h` defaults `PBUF_NEEDS_COPY(p)` to the volatile-data flag. The header warns that redefining it to avoid copies changes the application contract: buffers handed to LwIP without a copy must not be reused by the application, and the application must release its reference in the correct order.

Reference-counted lifetime can outlive the call that submitted the packet. Every owner must release exactly one reference. Double-free, premature reuse or a missing release can respectively corrupt memory, transmit modified payload, or exhaust RX/TX pools.

Acceptance tests must include:
- reference count before and after queueing/driver submission/completion;
- caller buffer reuse only after ownership returns;
- allocation failure after partial pbuf-chain construction;
- driver transmit failure and cleanup path;
- ARP unresolved/reply/timeout path;
- Wi-Fi stop/deinit while buffers remain outstanding.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| PBUF-POOL-01 | Resolve actual pool geometry | Capture compiler macros for PBUF_POOL_SIZE/BUFSIZE, TCP_MSS, headers, alignment | Build values reconcile with pinned source and map |
| PBUF-EXHAUST-02 | Controlled pool exhaustion | Diagnostic-only bounded allocation/consumer stall | Partial chains return; no leak/double-free; failure surfaced |
| IP-REASS-03 | Reassembly compatibility | Test IPv4-only then dual-stack reassembly profiles | Pool > required cap with RX headroom; no hidden default assumption |
| ARP-BOUNDS-04 | Multi-neighbor ARP pressure | Burst toward 1, 4, 10 unresolved peers | Per-peer 3/global 30 bounds and ERR_MEM handling verified |
| ARP-OWN-05 | Clone vs ref | Exercise volatile and nonvolatile pbufs | Correct pbuf lifetime and exactly-once release |
| WIFI-RX-06 | RX buffer return | Instrument Wi-Fi RX allocate/deliver/free path | No retained original RX buffers after consumer completion |
| WIFI-TX-07 | Copy vs by-ref | Compare current copy path with qualified by-ref profile | Reduced CPU/heap with no ownership violations |
| WIFI-PBUF-08 | Single-pbuf cost | Count clones/copied bytes and CPU time | Any config change improves total CPU/RAM and preserves driver contract |

## 11. Measurement contract
Record exact ESP-IDF tag/commit and esp-lwip gitlink SHA; generated sdkconfig and preprocessor macros; PBUF_POOL_SIZE/BUFSIZE; PBUF pool current/minimum/high-water; MEMP_PBUF_POOL allocation failures; pbuf chain length and refcount; pbuf clone count/copied bytes; Wi-Fi RX buffer count and return latency; ARP queue entries per peer/global; ARP ERR_MEM count; TX copy/by-ref branch; bytes copied per TX; internal DMA largest block; TCP OOSEQ and reassembly occupancy; CPU cycles and thermal-loop jitter.

Run normal MQTT/TLS telemetry, OTA, UDP bursts, AP loss/reconnect, multiple unresolved gateways/peers, weak RF/reordering, TCP OOSEQ pressure, application RX stall, TX completion delay and concurrent thermal control. Record p50/p95/p99/max for allocation, release and control timing.

## 12. Clean-room and safety boundary
- Uses the public ESP-IDF v6.1.1 Wi-Fi netif glue, ESP-NETIF and pinned esp-lwip source only.
- No proprietary Wi-Fi firmware, private binaries, credentials or packet captures copied.
- No production PBUF, ARP, copy/reference, TX or RX behavior changed.
- No THERMION RAM/CPU/throughput gain claimed; all numbers are source defaults or derived conditional bounds.
- Effective build macros, actual Wi-Fi buffer ownership timing and runtime pbuf high-water remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 13. References
1. ESP-IDF v6.1.1 pinned submodule gitlink: https://github.com/espressif/esp-idf/tree/v6.1.1/components/lwip/lwip
2. Pinned upstream LwIP options: https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/opt.h
3. Pinned upstream pbuf contract: https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/include/lwip/pbuf.h
4. Pbuf allocator/reference implementation: https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/pbuf.c
5. ARP queue implementation: https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/ipv4/etharp.c
6. IPv4 reassembly and fragment pool: https://github.com/espressif/esp-lwip/blob/c6f2f878e7b0f86033214b85547d579be43351e3/src/core/ipv4/ip4_frag.c
7. ESP-IDF LwIP port options: https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
8. Wi-Fi netif glue: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_netif.c
9. ESP-NETIF glue: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/lwip/esp_netif_lwip.c
10. Wi-Fi private API contracts: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_private/wifi.h

## 14. Conclusion
The C3 packet path has multiple distinct ownership layers. The exact pinned upstream pool defaults to 16 pbuf objects; reassembly caps and dual-stack requirements must be matched to that pool. ARP queueing is bounded at three packets per unresolved peer and thirty queue entries globally, with copy-versus-reference behavior determined by pbuf volatility. Wi-Fi TX copies by default and selects buffer-by-reference only under a PSRAM-preferred configuration. Treat copy avoidance as a measured ownership redesign, not a free switch.