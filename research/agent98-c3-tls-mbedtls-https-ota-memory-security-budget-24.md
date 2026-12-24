# Agent 98 — ESP32-C3 TLS/mbedTLS and HTTPS OTA RAM, Flash and Security Budget 24
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Status: SDK defaults and contracts verified; THERMION callers, effective sdkconfig, endpoint trust roots, concurrency and runtime heap traces remain open.

## 1. Executive findings
1. Asymmetric TLS record buffers default enabled. Incoming fragment size is 16,384 B; outgoing is 4,096 B. Espressif explicitly documents 12 KB dynamic-memory savings per TLS connection versus equal full-size buffers. This is a material per-connection RAM term.
2. Dynamic TX/RX buffers default off. When enabled, mbedTLS allocates buffers when data is sent/received and frees them after data is sent/consumed. This can lower steady-state heap but adds allocation/free activity and variable latency; peak handshake heap must still be measured.
3. KEEP_PEER_CERTIFICATE defaults off; Kconfig says disabling saves about 4 KB heap and some code. TLS 1.3 automatically selects it. TLS 1.3 itself defaults off while TLS 1.2 defaults on, so protocol selection changes the memory baseline.
4. HTTPS OTA partial downloads with 4 KB request ranges permit the TLS RX buffer to be reduced from 16 KB to 4 KB; Espressif documents approximately 12 KB additional memory saving. This needs HTTP Range/Content-Range support and a known response length; chunked transfer encoding is incompatible.
5. Partial OTA download defaults off. Passing max_http_request_size=0 selects a 64 KB request size. This HTTP range size is distinct from TLS record buffers and the OTA upgrade buffer.
6. ESP HTTPS OTA allocates a separate upgrade buffer of max(http_config.buffer_size, 1024 B). The 1 KB minimum is not the TLS RX buffer. buffer_caps controls this OTA buffer, not mbedTLS internal buffers.
7. The trusted-root certificate bundle defaults enabled and FULL. The COMMON set reduces bundle size by 50% while retaining around 99% coverage according to Kconfig. It is a flash-size candidate only after every THERMION server chain is verified; it is not equivalent to FULL trust coverage.
8. The certificate bundle is built into the firmware image. CMake selects the bundle source, generates the binary trust bundle and embeds it. Bundle selection therefore changes firmware flash footprint.
9. ESP-TLS supports per-connection CA PEM, a global CA store and certificate-bundle attachment. Reuse a shared trust store where appropriate rather than duplicating certificate PEM data across application contexts; actual RAM savings depend on API/lifetime.
10. skip_common_name=true disables both CN/SAN hostname matching and SNI. The public header restricts it to loopback/debug clients. It is not an optimization option for production endpoints.
11. Skipping server-certificate verification is explicitly insecure/testing-only. HTTPS OTA requires server verification unless insecure HTTP OTA is compiled in. Preserve HTTPS, certificate validation and hostname validation.
12. esp_tls_conn_new_sync repeatedly invokes the lower-level connection flow until success/failure/timeout; esp_tls_conn_new_async supports non-blocking progression. A TLS handshake must not run in the thermal-control task, timer callback or serialized system event callback.
13. OTA resumption uses HTTP partial range requests and an application-supplied ota_image_bytes_written offset. The official example persists intermediate state in NVS. Checkpoints must be coalesced rather than stored for every received chunk.

## 2. TLS record-buffer baseline
Source: components/mbedtls/Kconfig, ESP-IDF v6.1.1.
Defaults:
- MBEDTLS_ASYMMETRIC_CONTENT_LEN=y.
- MBEDTLS_SSL_IN_CONTENT_LEN=16384 bytes.
- MBEDTLS_SSL_OUT_CONTENT_LEN=4096 bytes.
- MBEDTLS_DYNAMIC_BUFFER=n.
- MBEDTLS_SSL_MAX_CONTENT_LEN=16384 applies when asymmetric lengths are disabled.
Kconfig explicitly states the asymmetric defaults save 12 KB of dynamic memory per TLS connection. This is a documented SDK value, not a measured THERMION saving.

### 2.1 Dynamic buffers
MBEDTLS_DYNAMIC_BUFFER defaults off. When enabled, TX buffers are allocated when needed and freed after sending; RX buffers are allocated when needed and freed when consumed by the upper layer. This can reduce retained connection memory but increases allocation churn.
Measure peak handshake heap, idle/post-handshake heap, heap during read/write, free/largest-fit memory after buffer release, allocation failures, p95/p99 I/O latency and fragmentation. Check generated Kconfig dependencies; this option is not supported with DTLS or variable buffer length.

### 2.2 Free handshake configuration data
MBEDTLS_DYNAMIC_FREE_CONFIG_DATA defaults off and depends on dynamic buffers. It can free private-key, certificate and DHM configuration data after handshake, but Kconfig warns the application must register certificate/key material again if the SSL object performs another handshake. MBEDTLS_DYNAMIC_FREE_CA_CERT defaults enabled only under this parent option, so it is inactive in the default profile. Test reconnect/renegotiation and key re-registration before enabling.

### 2.3 Peer-certificate retention and protocol selection
MBEDTLS_SSL_KEEP_PEER_CERTIFICATE defaults off; disabling saves about 4 KB heap and some code according to Kconfig. TLS 1.3 selects this option. TLS 1.2 defaults on; TLS 1.3 defaults off. Do not remove peer-certificate inspection or alter protocol support without an endpoint compatibility/security matrix.

## 3. TLS code-size feature boundaries
ALPN defaults enabled; Kconfig says disabling saves code if it is not needed. SSL session cache defaults enabled. TLS maximum fragment-length extension defaults enabled. TLS 1.3 record-size-limit defaults off.
Prune only features with no product consumer. ALPN may be needed by HTTP/2, MQTT or negotiated application protocols. Compare each isolated change using generated sdkconfig, component build graph, ELF/map and size-components. Do not disable required protocol/cipher/curve or any identity-validation feature for size.

## 4. Trust bundle flash footprint
MBEDTLS_CERTIFICATE_BUNDLE defaults enabled and the default bundle choice is FULL. The COMMON option filters roots using the common-authority list; Kconfig says this reduces bundle size by 50% while retaining around 99% coverage.
CMake selects the roots, runs the bundle generator and embeds the generated binary. esp_crt_bundle_attach attaches the embedded bundle to the mbedTLS config.
Before selecting COMMON: inventory OTA/CDN, API, MQTT, time, manufacturing, recovery and failover endpoints; capture their chains; verify all chains against the proposed bundle plus custom roots; test certificate rotation, cross-signed chains and expiry; then measure bundle bytes in ELF/map.
The 99% figure is generic bundle coverage, not a guarantee for THERMION endpoints. Retain FULL or add required custom roots if any deployed chain is outside the subset.

## 5. Certificate identity and hostname checks
ESP-TLS supports CA PEM, global CA store, certificate bundle attachment and explicit PSK verification. SNI is enabled by default for HTTPS. The esp_tls.h contract says skip_common_name disables both hostname matching against CN/SAN and SNI.
ESP_TLS_SKIP_SERVER_CERT_VERIFY is marked insecure/testing-only. ESP HTTPS OTA refuses to begin without a server-verification option unless insecure HTTP OTA is enabled. Do not skip certificate verification, hostname matching, SNI or HTTPS transport to save CPU/RAM/flash.

## 6. HTTPS OTA buffer architecture
ESP HTTPS OTA allocates the OTA upgrade buffer as max(http_config.buffer_size, DEFAULT_OTA_BUF_SIZE); DEFAULT_OTA_BUF_SIZE is 1024 bytes. This is separate from HTTP client receive buffers, mbedTLS RX/TX record buffers, partial request size, flash write chunk and erase sector.
esp_https_ota_config_t.buffer_caps selects memory capabilities for the OTA upgrade buffer (default MALLOC_CAP_DEFAULT). It does not relocate mbedTLS's internal buffers. Budget TLS state, HTTP buffers, OTA buffer, decrypt/image staging, flash bounce/alignment buffers and concurrent application state separately.

## 7. Partial HTTP download: documented OTA RAM trade
ESP_HTTPS_OTA_ENABLE_PARTIAL_DOWNLOAD defaults off and selects HTTP Content-Range support. The application enables partial_http_download and sets max_http_request_size. If zero, the implementation uses a 64 KB default request size.
The official guide states that partial HTTP requests of 4 KB allow MBEDTLS_SSL_IN_CONTENT_LEN to be reduced from 16 KB to 4 KB, with approximately 12 KB memory savings. Chunked transfer encoding is not feasible because total content length is unknown.
Diagnostic A/B: full response/16 KB RX versus 4 KB HTTP range chunks/4 KB RX. Measure total peak memory, request count, server compatibility, transfer duration, reconnect behavior, flash blackout and control-loop timing. More requests can add protocol overhead; do not assume the memory reduction is free.

## 8. OTA resumption and NVS checkpoints
OTA resumption uses HTTP range requests and ota_image_bytes_written. The advanced example persists intermediate state in NVS.
Checkpoint only after data has been successfully written. Coalesce checkpoints at bounded intervals or sector boundaries; never persist every incoming network buffer. On reboot, validate partition, image identity, header and offset before resuming. Preserve the previous bootable image until image validation and boot metadata update succeed. Align offsets for flash-encryption write requirements.

## 9. TLS CPU and scheduling
ESP-TLS offers blocking esp_tls_conn_new_sync and non-blocking esp_tls_conn_new_async. Handshake performs certificate parsing/verification and cryptographic work.
Recommended architecture: a dedicated network worker owns DNS, TCP connect, TLS handshake and HTTP/MQTT transactions; callbacks publish small state notifications; the control loop never waits for TLS; simultaneous handshakes and reconnects are bounded; persistent connections are reused when protocol/security permits.

## 10. Ranked experiment matrix
| ID | Experiment | Candidate | Acceptance |
|---|---|---|---|
| TLS-BUFFER-01 | Asymmetric buffers | Preserve 16 KB RX / 4 KB TX baseline | Generated config and measured peak heap agree |
| TLS-DYNAMIC-02 | Dynamic buffers | Diagnostic enable | Lower steady-state heap without allocation-jitter/failure regression |
| TLS-FREE-03 | Free handshake data | Dynamic free config/CA | Re-handshake works with explicit key/cert re-registration |
| TLS-PEER-04 | Peer certificate | Keep disabled if no consumer | Required certificate APIs remain valid |
| TLS-VERSION-05 | Protocol features | Preserve endpoint-required TLS | All servers pass protocol/cipher/cert matrix |
| TLS-BUNDLE-06 | Trust roots | COMMON/custom only after chain inventory | All production chains validate over rotation |
| TLS-ALPN-07 | ALPN | Disable only if no consumer | HTTP/MQTT/application negotiation passes |
| OTA-PARTIAL-08 | Partial HTTP | 4 KB ranges + 4 KB RX | Approx. 12 KB reduction confirmed; non-chunked endpoint works |
| OTA-BUFFER-09 | OTA buffer | Capability-specific placement | No allocation or throughput/control regression |
| OTA-RESUME-10 | Resume checkpoints | Coalesced durable offsets | Correct recovery without excessive NVS writes |
| TLS-SCHED-11 | Handshake scheduling | Dedicated worker/async state machine | No thermal deadline or event-loop blocking |
| TLS-VERIFY-12 | Identity verification | Keep CA, hostname, SNI checks | All endpoint identity tests pass |

## 11. Measurement contract
Capture IDF/toolchain/sdkconfig and bundle-generator inputs; active TLS and concurrent-handshake counts; configured RX/TX lengths; dynamic-buffer/free-config options; peak internal heap and largest block during handshake; post-handshake heap; allocation churn; CA bundle bytes in ELF/map; endpoint trust chains; handshake duration/CPU; HTTP/OTA buffer sizes/capabilities; partial request size/count; OTA throughput; NVS checkpoint rate; flash blackout and control jitter.
Test telemetry/MQTT, one and multiple TLS connections, expired/rotated certs, unknown CA, hostname mismatch, SNI multi-host endpoints, HTTP Range, chunked server response, OTA reconnect/resumption, low heap and simultaneous control load.

## 12. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 mbedTLS Kconfig, ESP-TLS source/header/docs, certificate-bundle CMake/implementation and HTTPS OTA source/docs only.
- No private server keys, credentials, proprietary firmware or binary implementation copied.
- No certificate verification, hostname validation, SNI or HTTPS OTA security setting disabled.
- 12 KB/connection and 50% bundle figures are Espressif documented estimates, not THERMION measurements.
- THERMION endpoints, TLS callers, generated sdkconfig, bundle bytes, connection count and runtime memory remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/esp_tls.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/esp_tls_mbedtls.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/esp_tls.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/protocols/esp_tls.rst
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/CMakeLists.txt
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/esp_crt_bundle/esp_crt_bundle.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/Kconfig
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/src/esp_https_ota.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/include/esp_https_ota.h
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/esp_https_ota.rst

## 14. Conclusion
TLS RAM is per active connection. ESP-IDF already uses asymmetric 16 KB RX/4 KB TX buffers by default (documented 12 KB saving per connection); partial 4 KB HTTPS OTA requests can permit a further approximately 12 KB RX reduction. Dynamic buffers can reduce steady-state memory but introduce allocation jitter. A common CA bundle may halve embedded bundle size, but only after endpoint-by-endpoint chain validation. Preserve TLS certificate/hostname checks and run handshakes outside control/event tasks.