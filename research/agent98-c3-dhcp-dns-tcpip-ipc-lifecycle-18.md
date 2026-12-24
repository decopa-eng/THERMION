# Agent 98 — ESP32-C3 DHCP, DNS and TCP/IP IPC Lifetime/Latency Audit 18
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: pinned ESP-NETIF/LwIP implementation, Kconfig, lwipopts and official DHCP conflict-detection documentation
Status: source contracts verified; THERMION netif topology, sdkconfig, DNS callers and runtime DHCP/IPC latency remain open

## 1. Executive findings

1. Many ESP-NETIF control APIs are synchronous cross-task calls. They package an API function, netif pointer and data pointer in a stack-local message; when called outside the TCP/IP thread, the caller waits for the TCP/IP thread to execute the function and signal completion. A Wi-Fi event callback that calls DHCP, DNS, hostname or interface-state APIs can therefore block the shared event-loop task on TCP/IP queue/lock latency.
2. If the API is invoked from the TCP/IP thread itself, ESP-NETIF detects local thread context and runs the function directly, avoiding a self-deadlock/round-trip.
3. With CONFIG_LWIP_TCPIP_CORE_LOCKING=n (default), ESP-NETIF serializes IPC calls through an API semaphore and waits for the TCP/IP message semaphore. With core locking enabled, it uses tcpip_send_msg_wait_sem() under the core-locking contract.
4. The TCP/IP task receive mailbox defaults to 32. Kconfig says larger queues can improve throughput but consume more memory, and it should be larger than per-socket UDP/TCP mailboxes. The TCP/IP task stack base defaults to 3072 bytes; actual allocation adds ESP task extra stack and depends on Newlib Nano.
5. DHCP client start resets interface IP information and clears global LwIP DNS server slots while preserving the fallback slot. DNS server state is global in the default lwIP setup, not per-netif. DHCP start on one interface can affect DNS state observed by another interface if the product runs STA+SoftAP/Ethernet/PPP or manipulates multiple netifs.
6. CONFIG_ESP_NETIF_SET_DNS_PER_DEFAULT_NETIF changes the storage/lookup model so ESP-NETIF saves DNS settings per netif and applies them when the default netif changes. Do not assume per-interface DNS isolation in the default configuration.
7. DNS defaults: maximum DNS servers = 3; maximum IP addresses returned for one host = 1; mDNS .local hostname queries are enabled. DNS server count is capacity, not proof all slots are populated.
8. DHCP address-conflict checking defaults to simple ARP check. Espressif documents two ARP probes and about 1–2 seconds. Full RFC 5227 ACD can take several seconds and may trigger DHCP DECLINE loops with APs that echo the station's own MAC in ARP replies. Disabling conflict detection is fastest but removes duplicate-address checking.
9. CONFIG_LWIP_DHCP_RESTORE_LAST_IP defaults off. When enabled, last valid DHCP configuration is stored in NVS and client attempts to reclaim it after reboot. This can avoid discovery if the address remains available, but stale/changed leases and conflicts still require normal DHCP validation. It is a startup-latency feature, not a RAM optimization.
10. CONFIG_LWIP_DHCP_OPTIONS_LEN defaults to 69 bytes when vendor class ID is disabled (default y), and 109 otherwise. It controls outgoing DHCP option capacity; reducing below the enabled option set can trigger lwIP assertions or failed negotiation.
11. DNS fallback server support defaults off and requires at least 3 DNS server slots. A fallback address can change privacy, routing and captive-portal behavior; do not enable it as an unexamined reliability shortcut.
12. DHCP start/stop, DNS changes and netif controls are ordered state-machine operations. Repeated starts return already-started status; stop resets IP state and changes IP-lost timer behavior. Parallel uncoordinated calls can create IPC pressure and duplicate transitions.

## 2. Synchronous ESP-NETIF to TCP/IP thread IPC

Pinned implementation:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/lwip/esp_netif_lwip.c

ESP-NETIF defines _RUN_IN_LWIP_TASK() and _RUN_IN_LWIP_TASK_IF_SUPPORTED() wrappers around esp_netif_lwip_ipc_call().

Call path:
1. Build a stack-local esp_netif_api_msg_t containing target netif, caller data pointer and API function pointer.
2. Check whether current thread is TCP/IP thread / owns the LwIP core context.
3. If local, invoke the API function directly.
4. If remote, enqueue a TCP/IP callback and synchronously wait for completion.
5. Return the function's esp_err_t.

For the default non-core-locking profile, esp_netif_lwip_ipc_call_msg() uses api_lock_sem to serialize access, sends the callback with tcpip_send_msg_wait_sem() and waits on api_sync_sem. With core locking enabled it calls the TCP/IP send/wait primitive under the core-locking model.

### 2.1 Event-loop latency consequence

A callback on sys_evt that calls esp_netif_dhcpc_start(), esp_netif_dhcpc_stop(), esp_netif_set_dns_info(), esp_netif_set_hostname(), esp_netif_up() or esp_netif_down() can wait for TCP/IP task progress.

If TCP/IP is busy with packet processing, timers, socket callbacks or other IPC calls, the event callback remains occupied. Since the default event loop serializes handlers, this can delay subsequent Wi-Fi/IP events.

Application rule:
- Event callbacks should not chain multiple synchronous ESP-NETIF APIs and long operations.
- Capture required state, notify a dedicated network-state worker, and let that worker perform ordered netif configuration.
- Do not invoke a synchronous ESP-NETIF API while holding an application lock needed by the TCP/IP-side callback.
- Never wait from an event callback for a worker whose progress depends on another event dispatched by the same loop.

The stack-local IPC message is valid because the caller waits until the TCP/IP callback completes. Do not copy this pattern into asynchronous APIs without explicit ownership/lifetime handling.

## 3. TCP/IP task resource budget

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

Defaults:
- CONFIG_LWIP_TCPIP_RECVMBOX_SIZE = 32.
- CONFIG_LWIP_TCPIP_TASK_STACK_SIZE = 3072 bytes.
- CONFIG_LWIP_TCPIP_TASK_PRIO = 18.
- CONFIG_LWIP_TCPIP_CORE_LOCKING = n.

The TCP/IP mailbox maps in lwipopts.h to TCPIP_MBOX_SIZE. Kconfig says larger mailboxes can improve throughput but use more memory; it should exceed TCP/UDP per-socket mailbox sizes.

Actual TCP/IP stack:
ESP_TASK_TCPIP_STACK = CONFIG_LWIP_TCPIP_TASK_STACK_SIZE + TASK_EXTRA_STACK_SIZE,
where TASK_EXTRA_STACK_SIZE is zero with Newlib Nano and 512 otherwise.

Do not report 3072 as the final task allocation without checking generated Newlib setting. Measure high-water under DHCP renew/rebind, DNS bursts, TCP reordering, OTA, simultaneous sockets, IPv6 neighbor discovery and callbacks.

## 4. DHCP client lifecycle and DNS coupling

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/lwip/esp_netif_lwip.c

DHCP client start:
- returns ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED if already started;
- resets ESP-NETIF IPv4 address information;
- clears DNS server slots with dns_clear_servers(true) when DNS is enabled;
- dns_clear_servers(true) clears all DNS servers except the last/fallback slot;
- clears current interface IPv4 address/netmask/gateway when netif is up;
- starts the IP-lost timer;
- calls dhcp_start() and sets client status STARTED after success.

When netif is not up, status is reset to INIT and DHCP is reinitialized later.

DHCP stop:
- calls dhcp_stop();
- resets IP information;
- disables IP-lost timer;
- sets DHCP status STOPPED;
- if CONFIG_LWIP_DHCP_RESTORE_LAST_IP is enabled, erases persisted last-IP record.

This makes start/stop ordering important. A reconnect manager must not interpret Wi-Fi link-connected as IP-ready; IP readiness follows DHCP/static configuration and the IP event path.

### 4.1 DNS is global unless explicitly configured otherwise

The public ESP-NETIF header documents that lwIP stores DNS server information globally by default and the esp_netif argument to DNS get/set is unused in the default configuration.

The source applies DNS servers globally with dns_setserver(). With CONFIG_ESP_NETIF_SET_DNS_PER_DEFAULT_NETIF, ESP-NETIF retains DNS values per netif and updates global lwIP entries when default netif changes.

Implications:
- Multiple active netifs can overwrite globally active DNS servers.
- Starting DHCP on another netif clears DNS slots (except fallback) and can affect name resolution on the current default interface.
- Network route changes and DNS changes should be treated as one ordered transition.
- Test STA + SoftAP, STA + Ethernet, default-netif switching, PPP and reconnect/renew races if supported.

Do not enable per-netif DNS storage without testing route priority/default-netif changes; it changes DNS selection semantics.

## 5. DNS capacity and mDNS behavior

Pinned Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig

Defaults:
- CONFIG_LWIP_DNS_MAX_SERVERS = 3 (range 1–4).
- CONFIG_LWIP_DNS_MAX_HOST_IP = 1 (range 1–8).
- CONFIG_LWIP_DNS_SUPPORT_MDNS_QUERIES = y.

DNS_MAX_SERVERS maps in lwipopts.h to CONFIG_LWIP_DNS_MAX_SERVERS; DNS_MAX_HOST_IP maps from CONFIG_LWIP_DNS_MAX_HOST_IP.

The max-host-IP setting is relevant to multi-IP DNS APIs; the caller's addr_cnt must satisfy 0 < addr_cnt <= DNS_MAX_HOST_IP or lwIP returns ERR_ARG.

mDNS queries allow standard hostname resolver APIs such as gethostbyname() to resolve .local addresses by sending a one-shot multicast mDNS query. This is separate from the ESP-IDF mDNS responder component.

Optimization/compatibility:
- Do not increase DNS slots beyond actual fallback/per-interface needs.
- Reducing host IP count below multi-IP API assumptions causes errors.
- Disabling mDNS query support prunes behavior only when .local resolution is not a product requirement.
- .local queries can create multicast traffic; do not infer unicast DNS failure from resolver latency alone.
- Record actual query path (unicast DNS, mDNS, fallback) during reconnect/OTA diagnostics.

## 6. DHCP address conflict detection: latency versus correctness

Official ESP-IDF v6.1.1 guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/lwip.rst

Default choice is CONFIG_LWIP_DHCP_DOES_ARP_CHECK.

Options:
- Simple ARP check: two ARP probes, roughly 1–2 seconds according to Espressif. It declines an offered IP if a reply for that IP comes from a different MAC than the interface MAC.
- ACD: RFC 5227 probe/announce behavior, more complete address conflict detection but can take several seconds. Some APs echo the station's own MAC in ARP responses, which upstream ACD may interpret as conflict and cause repeated DHCP DECLINE loops.
- No check: bind offered address without additional conflict detection. Fastest, but duplicate IP may manifest as intermittent connectivity.

Do not disable conflict checking to reduce a 1–2 second connection delay without an explicit deployment-network decision and duplicate-address fault test. If DHCP DECLINE loops occur, inspect AP ARP behavior before switching algorithms.

## 7. DHCP restore-last-IP and option budget

CONFIG_LWIP_DHCP_RESTORE_LAST_IP defaults n. If enabled, last valid DHCP configuration is stored in NVS and the client attempts to reacquire it after reset; when still available it can save a DHCP discovery exchange.

It is not static IP:
- DHCP server remains authoritative;
- address might have been reassigned;
- lease/network may have changed;
- conflict validation and DHCP state machine still matter.

Acceptance:
- reboot while lease remains valid;
- reboot after router lease was reassigned;
- change subnet/router/DNS;
- AP and DHCP server restart;
- NVS invalid/corrupt/erased state;
- conflict response from another host;
- verify stale IP is never treated as ready before DHCP confirms it.

CONFIG_LWIP_DHCP_OPTIONS_LEN defaults to 69 bytes when vendor-class ID is disabled (default y) and 109 otherwise. It is total outgoing DHCP option storage. Do not reduce below actual enabled option set; Kconfig warns larger values may be needed when options overflow and trigger lwIP assertions.

## 8. Ranked experiment matrix

| ID | Experiment | Baseline | Candidate | Acceptance |
|---|---|---|---|---|
| NETIF-IPC-01 | Synchronous IPC latency | Existing calls | Worker-owned serialized calls | Bound p95/p99 wait; no event-loop blocking/deadlock |
| NETIF-DNS-02 | Multi-netif DNS | Global DNS default | Per-default-netif only if required | Correct resolver on each supported default route |
| DHCP-STATE-03 | DHCP sequencing | Existing lifecycle | Single network-state manager | No duplicate starts, stale IP-ready or DNS-clear races |
| DHCP-ARP-04 | Offer conflict validation | Simple ARP default | Keep baseline; evaluate ACD only for requirement | No DECLINE loop; duplicate IP detected |
| DHCP-RESTORE-05 | Restore last IP | Disabled | Diagnostic A/B | Faster acquisition without stale address acceptance |
| DNS-MDNS-06 | mDNS hostname queries | Enabled | Disable only if .local unsupported | Required local names still resolve |
| TCPIP-MBOX-07 | TCP/IP mailbox | 32 | Workload-derived change only | No mailbox drop; latency and heap improve |
| TCPIP-STACK-08 | TCP/IP task stack | 3072 base + extra | High-water-derived size only | Margin under DHCP/DNS/IPv6/OTA stress |

## 9. Measurement protocol

Capture exact IDF commit/compiler/sdkconfig hash/board revision; TCP/IP task stack generated value/high-water/priority/affinity/core-locking; TCP/IP mailbox occupancy and drops; esp_netif_lwip_ipc_call count/caller/queue wait/execution/total blocking time; DHCP discover/offer/request/ack/renew/rebind/decline timestamps; conflict method and ARP source MAC; DNS table before/after DHCP start/stop/default-netif changes; unicast DNS vs mDNS/fallback counts/latency; reconnect, route priority, IP-lost and IP-ready transitions; internal/DMA heap before/during/after connection; event-task latency and control jitter.

Tests:
1. Single STA DHCP startup and lease renewal.
2. DHCP delay, no offer, NAK, DECLINE and duplicate-address reply.
3. APs that echo client MAC in ARP replies.
4. STA + SoftAP if supported.
5. Multiple netifs/default-netif route switching if supported.
6. DNS failure, fallback, .local lookup and DHCP-provided DNS replacement.
7. DHCP renew while MQTT/TLS and OTA are active.
8. Reconnect storm with event-loop and TCP/IP task load.
9. Restore-last-IP with valid, stale and conflicting lease.
10. IPv6 neighbor discovery and MLD if IPv6 is enabled.

## 10. Clean-room and safety boundary

- Public ESP-IDF v6.1.1 ESP-NETIF/LwIP sources, Kconfig, lwipopts and official DHCP docs only.
- No vendor Wi-Fi implementation, private firmware, credentials or network capture copied.
- No production DNS, DHCP, mailbox, task stack or conflict-check setting changed.
- No THERMION measured RAM, CPU or reconnect-latency gain claimed.
- Actual THERMION netif topology, DNS consumers, sdkconfig, DHCP options and IPC runtime traces remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 11. References

1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/lwip/esp_netif_lwip.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/include/esp_netif.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/Kconfig
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/lwip/port/include/lwipopts.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/lwip.rst

## 12. Conclusion

ESP-NETIF control APIs are synchronous TCP/IP-thread IPC operations while the default event loop serializes callbacks. Calling multiple network-control APIs inside a Wi-Fi/IP callback propagates TCP/IP load into event-loop latency. DHCP also clears global DNS slots by default, making multi-netif DNS a correctness concern. Preserve conflict detection, treat restore-last-IP as NVS-backed lease optimization rather than static addressing, and tune TCP/IP mailbox/stack only from measured high-water and queue wait.
