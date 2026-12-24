# Stage 35 — lwIP core thread and mailbox allocation boundary

Ajan 00 / 2026-12-24. Six official Panda_Breath BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](lwip-mailbox-resource-evidence.json). Direct binary rereads, bounded local operand analysis and pinned public SDK comparison. No vendor executable code, credentials or disassembly distributed.

## THM-RES-013 — six-image TCPIP thread configuration

All six images have a localized executable reference to the TCPIP mailbox creation failure diagnostic, with neighboring direct mailbox creation and thread creation candidates. The selected call sequences request mailbox capacity 32, stack 3584 bytes (4096 minus 512), priority 18 and null thread argument. Thread entry addresses and exact literal/call anchors are in JSON. Public pinned lwIP [legacy tcpip.c](https://github.com/espressif/esp-lwip/blob/f79221431fa9042b3572d271d687de66da7560c4/src/api/tcpip.c) and [new tcpip.c](https://github.com/espressif/esp-lwip/blob/392707e5c3a5d8e2531461db77843b9759cd5a43/src/api/tcpip.c#L608-L617), with ESP-IDF [lwipopts.h](https://github.com/espressif/esp-idf/blob/v5.3.3/components/lwip/port/include/lwipopts.h), corroborate the structure. This is an additional named upstream task creation path, not another independent task on top of the generic wrapper site counted in Stage 32.

## THM-RES-014 — 04.x mailbox allocation and failure handling

The mailbox creation candidate 0x420629d0 allocates an eight-byte object, stores its pointer, then requests a queue of caller-supplied length and four-byte item size. The selected failure path frees the mailbox object and returns -1; success clears object offset +4 and returns zero. This matches [sys_arch.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/lwip/port/freertos/sys_arch.c#L206-L236) structurally. A 32-slot pointer queue implies 128 bytes of item storage, plus the eight-byte mailbox object, excluding the queue control block, allocator overhead and pointed-to message/pbuf allocations. This is selected sizing arithmetic, not a heap trace. Another direct call at 0x420643aa requests six slots with destination record offset +16; full role not assigned. Queue creation failure does not establish that every caller or the whole device recovers safely.

## THM-RES-015 — dynamic thread wrapper linkage

The 04.x thread creation wrapper at 0x42062ba6 forwards the entry, name, stack, argument and priority into the same task-create target 0x420e7cc0 recorded in Stage 32. The selected call 0x42062bbe supplies an affinity argument of 0x7fffffff, a handle output and checks the success result 1, returning the task handle or zero. This matches the public sys_thread_new wrapper structure. Stage 32's unresolved generic entry remains dynamic; the selected tcpip_init caller supplies the 3584/18 values. No claim about CPU affinity actually scheduled, worst-case stack high-water mark or network task CPU utilization.

## THM-RES-016 — TLS evidence boundary and independent measurement

Pinned public ESP-IDF v5.3.3 [esp_tls.c](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp-tls/esp_tls.c#L152-L181) describes context allocation, error tracker creation, failure free, socket close and destroy. [MbedTLS Kconfig](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/Kconfig) documents reference defaults for asymmetric content lengths (16384 input, 4096 output) and dynamic buffers disabled by default. These are upstream reference values ONLY. In 04.x an SSL setup failure error-name string was localized, but a selected direct diagnostic reference and actual SSL record allocation sizes were not resolved by the bounded scan. No inference of vendor TLS configuration from default values. The pinned mbedTLS and lwIP submodule identities are recorded for subsequent research.

Independent measurement targets: per-connection TLS handshake and steady-state heap peaks, actual SSL record capacities, fragmentation, queue occupancy, pbuf lifetimes, TCP window/send-buffer configuration and scheduling latency under reconnect. No production size change selected; no firmware build, target execution or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 36 follow-up:** [THM-RES-017](netconn-pbuf-resource.md) attributes the selected six-slot call to netconn receive-mailbox allocation. Listening accept queue capacity remains unresolved.

**Stage 38 follow-up:** [THM-RES-025](tls-record-allocation.md) corroborates selected 16717/4429-byte record-buffer allocation arguments in all six BINs. Actual TLS peak and runtime buffer lifecycle remain unmeasured.

**Stage 51 follow-up:** [THM-RES-077–078](queue-mutex-resource.md) corroborates the selected 84-byte queue control structure. The core mailbox wrapper + queue requests sum to 220 B (six-slot per-netconn receive mailbox: 116 B), excluding allocator overhead and payloads. The earlier 136 B subtotal omitted queue control bytes; no runtime heap measured.
