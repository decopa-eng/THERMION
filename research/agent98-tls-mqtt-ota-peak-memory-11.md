# Agent 98 — TLS, MQTT Outbox and HTTPS OTA Peak-Memory Interference 11
Date: 2026-12-24
Primary framework reference: ESP-IDF v6.1.1
Target focus: ESP32-C3
Additional source: public espressif/esp-mqtt master at commit a121793a7bad09b6008167ffbfaa0b11ab91f32e (2026-12-22)
Status: source-level lifetime/configuration contracts recorded; exact THERMION MQTT revision and hardware peak-heap traces remain open

## 1. Executive findings

This pass joins three subsystems that are often budgeted separately but can overlap: TLS record buffers, MQTT reliability/outbox storage and HTTPS OTA download/write buffers.

1. ESP-IDF v6.1.1 default preset already enables asymmetric TLS content lengths: input 16,384 bytes, output 4,096 bytes. Kconfig says this saves about 12 KB dynamic memory per TLS connection versus symmetric maximum-size buffers. Do not credit that saving again if THERMION already uses this preset.
2. Dynamic TLS buffers are separate from asymmetric lengths. With CONFIG_MBEDTLS_DYNAMIC_BUFFER, RX/TX buffers are allocated when needed and freed after data is consumed/sent. Kconfig excludes DTLS and variable-buffer-length mode. This reduces persistent allocation but moves peak allocation to handshake/record activity and increases allocator churn.
3. ESP-IDF documents an additional OTA-specific RX opportunity: partial HTTP download with 4 KB request size lets mbedTLS RX buffer fall from 16 KB to 4 KB, an estimated 12 KB reduction. This requires Range support and known content length; chunked transfer encoding makes partial download infeasible.
4. HTTPS OTA allocates its own separate staging buffer. The v6.1.1 implementation allocates max(http_config.buffer_size, 1024) bytes for ota_upgrade_buf, independently of mbedTLS RX record buffers. The documented TLS saving is not the entire OTA staging-buffer reduction.
5. MQTT QoS 1/2 messages are copied into an outbox-owned allocation in the inspected upstream ESP-MQTT source and retained until protocol acknowledgement, expiry, deletion or client destruction. QoS 0 does not use this reliable outbox retention path.
6. Publishing while disconnected is allowed by default: CONFIG_MQTT_SKIP_PUBLISH_IF_DISCONNECTED defaults off. QoS 1/2 publishes can therefore queue during broker outage.
7. The actual outbox limit is a runtime config field. The admission function treats limit 0 as unlimited. A finite explicit limit is needed to bound disconnected-publish growth.
8. Outbox logical size sums message.buffer_length, not payload length. It omits outbox-node metadata, message-struct size, allocator headers/rounding and client/transport buffers.
9. The strongest validation target is simultaneous peak memory: Wi-Fi/LwIP RX ownership + MQTT outbox + TLS handshake/record buffers + HTTP buffers + HTTPS OTA staging + flash-driver guard buffers. Do not add nominal maxima without proving overlapping lifetimes.

## 2. TLS buffer contracts (ESP-IDF v6.1.1)

Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/config/mbedtls_preset_default.conf
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/port/esp_mem.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/protocols/mbedtls.rst

The default preset has:
- CONFIG_MBEDTLS_ASYMMETRIC_CONTENT_LEN=y
- CONFIG_MBEDTLS_SSL_IN_CONTENT_LEN=16384
- CONFIG_MBEDTLS_SSL_OUT_CONTENT_LEN=4096
- CONFIG_MBEDTLS_DYNAMIC_BUFFER=n
- CONFIG_MBEDTLS_SSL_VARIABLE_BUFFER_LENGTH=n

Kconfig states that the asymmetric 16 KB/4 KB combination saves approximately 12 KB dynamic memory per TLS connection versus symmetric content buffers. This is baseline behavior, not a new THERMION saving.

CONFIG_MBEDTLS_DYNAMIC_BUFFER:
- allocates TX buffer when data must be sent and frees it after sending;
- allocates RX buffer when data arrives and frees it after upper-layer consumption;
- otherwise, SSL initialization allocates both configured TX/RX buffers;
- is unsupported with DTLS and constrained against SSL variable-buffer-length mode.

Acceptance for dynamic-buffer A/B:
- keep protocol versions, ciphers, certificate validation and server identity policy identical;
- compare fixed asymmetric vs dynamic asymmetric;
- record internal free heap and largest block before handshake, during handshake, after certificate verification, during full-size RX/TX, after close and reconnect;
- include TLS 1.2/1.3 as applicable, long certificate chains, invalid certificate, session resumption, alerts and abrupt close;
- track fragmentation and allocation failures, not only idle heap.

The memory wrapper can use internal 8-bit, external SPIRAM, default libc or target-specific IRAM 8-bit memory. The IRAM allocator option has a target capability dependency and warns that unaligned byte/halfword accesses can fault or incur penalties. Do not infer memory suitability from aggregate free bytes.

## 3. HTTPS OTA buffer composition

Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/src/esp_https_ota.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/include/esp_https_ota.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/esp_https_ota.rst

The source defines IMAGE_HEADER_SIZE and DEFAULT_OTA_BUF_SIZE as 1024 bytes. OTA staging allocation size is max(http_config.buffer_size, 1024). It uses malloc by default or heap_caps_malloc when buffer_caps is provided. This buffer exists separately from mbedTLS records and the HTTP client's own buffer.

Partial download requires:
- CONFIG_ESP_HTTPS_OTA_ENABLE_PARTIAL_DOWNLOAD=y;
- partial_http_download=true;
- max_http_request_size set to the chosen range size.

Official documented example:
- mbedTLS RX default: 16 KB;
- partial range request: 4 KB;
- RX buffer can be reduced to 4 KB;
- expected saving around 12 KB.

Limits:
- chunked-transfer responses cannot use partial download because total content length is unknown;
- server must support Range and compatible response semantics;
- HTTP client buffer_size and OTA staging buffer size are separate controls;
- HEAD/ranged GET fallback, redirects and partial response status require testing.

OTA begin allocates the OTA context and staging buffer. OTA perform streams data, and _ota_write passes it to esp_ota_write. Thus the staging buffer remains allocated while flash write operations execute. Peak may include TLS RX + HTTP receive/header + OTA staging + flash-driver state + Wi-Fi/LwIP + MQTT.

OTA resumption uses HTTP Range requests. Application supplies ota_image_bytes_written; the example persists intermediate progress in NVS. Test resets/power loss, ignored Range, 200/206/416, redirects, HEAD unsupported, incorrect range offsets, duplicate/skipped bytes, image validation and rollback. Never weaken server-certificate or image-signature verification to save RAM.

## 4. MQTT outbox lifetime and memory contract

### 4.1 Provenance boundary

MQTT source was read from public espressif/esp-mqtt master at commit:
https://github.com/espressif/esp-mqtt/commit/a121793a7bad09b6008167ffbfaa0b11ab91f32e

This upstream master snapshot is not asserted to be the exact MQTT component revision selected by a particular THERMION ESP-IDF build. Reconcile the actual product component version/commit before applying line-level conclusions.

### 4.2 Allocation and retention

Sources:
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/lib/mqtt_outbox.c
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/lib/mqtt_msg/mqtt_msg.c
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/mqtt_client.c

mqtt_msg_create(buffer_size):
- allocates the mqtt_message_t structure using heap_caps_calloc with MQTT_OUTBOX_MEMORY;
- allocates the encoded packet buffer using the same capability;
- returns an owned message to the outbox path.

outbox_enqueue separately allocates an outbox_item_t node and retains the message pointer. The item has a timestamp and pending state. The message is destroyed when the item is deleted.

The message records encoded length, backing buffer, allocated buffer length, message ID, packet type, QoS and fragmented-message fields. The encoded buffer includes fixed header and topic/variable-header/properties, not payload alone.

### 4.3 Offline publish and expiration

MQTT Kconfig:
https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/Kconfig

- CONFIG_MQTT_SKIP_PUBLISH_IF_DISCONNECTED defaults n.
- When off, disconnected publishes can be queued in the internal outbox for later send; QoS 1/2 packets are retained.
- When enabled, disconnected publish attempts are skipped/rejected rather than enqueued.
- CONFIG_MQTT_OUTBOX_EXPIRED_TIMEOUT_MS defaults to 30,000 ms in the inspected component.
- MQTT_EVENT_DELETED can optionally notify the application about items removed before successful send/acknowledgement.
- Expiration is processed by the MQTT client task; it is not a hard byte cap if the task is blocked or not running.

A broker outage plus ongoing telemetry can grow the outbox. The expiration timeout must not be mistaken for a hard capacity limit.

### 4.4 Outbox admission limit and size accounting

The admission function compares configured config.outbox.limit with current outbox_get_size and incoming message.buffer_length. A zero limit is treated as unlimited.

The inspected lib/include/mqtt_config.h defines OUTBOX_MAX_SIZE as 4 KB, but source search finds no use of that macro in the actual admission path. Do not assume that macro supplies a default hard cap. Verify the application's configured outbox.limit.

outbox_get_size sums message.buffer_length. It excludes outbox item metadata, message struct size, allocator overhead/rounding and unrelated client/transport buffers. It is a logical admission counter, not total allocated heap.

### 4.5 QoS release semantics

The outbox retains QoS 1/2 messages across offline waiting, initial write, acknowledgement wait, retransmission, reconnect and protocol completion/expiration. A successful socket write is not proof of broker acknowledgement and is not a safe deletion condition.

The inspected config documents a default retransmit timeout of 1000 ms. Confirm actual protocol state transitions for the exact component revision and QoS version.

### 4.6 Memory placement

MQTT_OUTBOX_MEMORY is MALLOC_CAP_SPIRAM if CONFIG_MQTT_OUTBOX_DATA_ON_EXTERNAL_MEMORY is enabled; otherwise MALLOC_CAP_DEFAULT. The option is conditional on custom MQTT configuration and defaults off. Do not assume external memory is available/usable on C3. Keep buffers in a memory region compatible with the Wi-Fi/TLS/flash/cache ownership requirements.

## 5. Combined peak-memory model

H_peak = Wi-Fi DMA pools + LwIP retained/custom pbufs + MQTT outbox + MQTT working buffers + TLS handshake buffers + TLS record buffers + HTTP client buffers + HTTPS OTA upgrade buffer + flash guard/driver memory + application allocations + allocator overhead.

This is a lifetime model, not a Kconfig-maxima sum. Track each owner, capability class and lifetime; some values share backing storage or aliases.

| Phase | Concurrent owners to measure |
|---|---|
| Idle connected | Wi-Fi pools, LwIP sockets, TLS context/record policy, MQTT client buffers |
| MQTT burst | encoded QoS messages, outbox nodes, TCP send pbufs |
| Broker outage | outbox queue, reconnect/TLS allocations |
| TLS handshake | certificate parse, key exchange, handshake scratch, RX/TX records |
| OTA begin | HTTPS/TLS connection, OTA context/staging allocation |
| OTA transfer | TLS RX, HTTP receive, OTA stage, flash guard, Wi-Fi/LwIP |
| OTA + MQTT outage | OTA allocations plus queued QoS outbox and reconnect state |
| Resume/reboot | NVS checkpoint, OTA journal/partition state, new TLS handshake |

## 6. Ranked experiment plan

| Rank | ID | Experiment | Candidate | Acceptance |
|---:|---|---|---|---|
| 1 | OTA-TLS-01 | Partial HTTP download + 4 KB request | TLS RX 16 KB -> 4 KB | Range supported; chunked transfer excluded; all OTA response paths pass |
| 2 | MQTT-OUTBOX-02 | Finite outbox limit | explicit nonzero byte cap | No unbounded outage growth; overflow visible to application |
| 3 | TLS-DYN-03 | Dynamic TLS TX/RX | fixed asymmetric vs dynamic asymmetric | Handshake/record peak, fragmentation and reconnect pass |
| 4 | MQTT-QOS-04 | Outbox lifetime trace | QoS 1/2 ACK/retransmit transitions | Release only after protocol completion or explicit expiry |
| 5 | OTA-BUF-05 | OTA staging buffer | configured HTTP buffer_size and buffer_caps | Throughput, flash write and capability heap remain valid |
| 6 | TLS-CERT-06 | Certificate-chain peak | longest required chain | No verification weakening; compatibility maintained |
| 7 | SYS-PEAK-07 | Combined interference | OTA + MQTT burst/outage + Wi-Fi congestion | Worst internal/DMA largest block and thermal deadlines pass |

## 7. Measurement and regression contract

Record exact ESP-IDF commit, esp-mqtt commit, compiler, sdkconfig and build hash; TLS in/out lengths/dynamic mode; OTA partial-download/range size/HTTP buffer/buffer_caps; MQTT QoS/outbox limit/expiry/retransmit/offline behavior; per-owner allocation/free sizes, capability, lifetime and largest-fit; TLS handshake phases; Wi-Fi DMA/LwIP pbuf lifetime; flash cache-disabled windows and OTA write rate; NVS resume offset and actual committed partition bytes.

Run:
1. TLS handshake/receive/close and invalid certificate.
2. MQTT QoS 0/1/2 with delayed/missing PUBACK/PUBREC/PUBCOMP.
3. Connected/disconnected publish, expiry, finite-limit reached and backpressure.
4. Maximum message/topic/properties and many small messages.
5. OTA partial download with Range supported, unsupported, chunked response and server fallback.
6. OTA resume across power loss at varied offsets.
7. OTA concurrent with MQTT telemetry burst and broker outage.
8. AP congestion, TCP reordering, reconnect and flash write.
9. Repeated cycles for fragmentation and leaks.

Report minimum internal free heap, DMA-capable largest block, outbox logical/actual allocation, TLS peak, OTA staging allocation, failures, p50/p95/p99/max latency and control jitter. Pair instrumented and minimally instrumented runs.

## 8. Clean-room, security and correctness boundaries

- ESP-IDF claims are pinned to v6.1.1.
- MQTT observations are from public upstream commit a121793a7bad09b6008167ffbfaa0b11ab91f32e and require reconciliation with THERMION's pinned component source.
- No OEM source, credentials, private certificates or firmware are copied.
- Do not weaken certificate validation, TLS protocol/ciphers, OTA signature verification, image validation, flash encryption or rollback.
- Do not treat successful socket write as QoS acknowledgement.
- No production Kconfig, outbox limit, TLS buffer or OTA buffer setting is changed.
- No THERMION hardware peak or measured numeric saving is claimed.
- Clean-room staffing/review attestation and applicable thermal P0 gates remain open.

## 9. References

ESP-IDF v6.1.1:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/config/mbedtls_preset_default.conf
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/port/esp_mem.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/protocols/mbedtls.rst
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/include/esp_https_ota.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/src/esp_https_ota.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/esp_https_ota.rst

ESP-MQTT snapshot a121793a7bad09b6008167ffbfaa0b11ab91f32e:
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/lib/mqtt_outbox.c
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/lib/mqtt_msg/mqtt_msg.c
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/mqtt_client.c
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/Kconfig
- https://github.com/espressif/esp-mqtt/blob/a121793a7bad09b6008167ffbfaa0b11ab91f32e/lib/include/mqtt_config.h

## 10. Conclusion

The best combined-memory path is to use partial-range OTA to reduce TLS RX requirement where the server supports Range, enforce a finite MQTT QoS outbox limit with explicit application backpressure, and separately A/B dynamic TLS record allocation. Acceptance is the measured simultaneous peak during OTA plus MQTT burst/outage and Wi-Fi/flash contention—not an addition of isolated nominal buffer sizes.
