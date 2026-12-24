# Agent 98 — ESP32-C3 Mbed TLS, HTTPS and OTA Peak-Memory/Security Budget 37
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned mbedTLS Kconfig/config generation, ESP-TLS lifecycle, certificate-bundle implementation, HTTP client buffer defaults and HTTPS OTA allocation path.
Status: SDK-level defaults and transient allocation paths verified; generated THERMION sdkconfig, endpoint/cipher requirements, runtime handshake peak and OTA heap trace remain open.

## 1. Executive findings
1. ESP-IDF v6.1.1 enables asymmetric TLS fragment lengths by default: incoming content length 16,384 bytes and outgoing content length 4,096 bytes. Its Kconfig explicitly documents approximately 12 KB less dynamic memory per TLS connection than symmetric 16 KB input/output buffers. This is a source-documented delta, not a THERMION heap measurement.
2. `CONFIG_MBEDTLS_DYNAMIC_BUFFER` defaults off. When enabled, TLS TX/RX buffers are allocated only when sending/receiving and freed after their pending data is consumed. This can reduce idle/steady connection memory, but shifts allocation into protocol operations and may increase transient fragmentation/failure risk under concurrent Wi-Fi/TCP traffic. It is not an unconditional win.
3. The dynamic-buffer option is incompatible with DTLS and variable SSL buffer length in this Kconfig, and selects asymmetric content lengths. The post-handshake code restores the dynamic RX buffer to its static state when the handshake completes. Test both handshake and post-handshake read/write phases; a handshake-only heap snapshot is insufficient.
4. `CONFIG_MBEDTLS_SSL_KEEP_PEER_CERTIFICATE` defaults off. Espressif documents roughly 4 KB heap and some code savings when peer certificates are not retained after handshake. Keep it off unless application code needs peer-certificate inspection after the handshake; do not disable certificate verification itself.
5. The default certificate bundle is enabled and defaults to the full root set. The 'most common' set reduces bundle size by 50% while Espressif documents around 99% coverage, but this is a trust-store coverage trade, not an automatic safe substitution. Validate every required server chain, private PKI and update endpoint before choosing it.
6. Cross-signed certificate verification is enabled by default and costs approximately 1 KB of transient peak heap during handshake, scaling with maximum RSA key size. This allocation is freed after verification. Disabling it solely for RAM can reject valid cross-signed chains; retain unless the endpoint trust-chain policy proves it unnecessary.
7. The certificate bundle is stored in compressed form in the firmware image; the implementation references subject/key bytes directly from the persistent bundle and constructs candidate certificate objects during verification. The whole root bundle is not expanded into a permanently resident heap list for every TLS connection.
8. TLS role defaults to client and server. Kconfig explicitly says reducing roles saves code size. A C3 product that only makes HTTPS client connections can test a client-only mbedTLS profile, but must inventory every local TLS server, provisioning/AP portal, HTTPS server, mutual-TLS and test endpoint first.
9. `MBEDTLS_SSL_CACHE_C` defaults enabled; client session tickets are also enabled in mbedTLS Kconfig. ESP-TLS client session-ticket support is separately gated and is not automatically enabled merely because the underlying mbedTLS feature exists. Session resumption can reduce subsequent handshake time/resources but retains a session object/ticket in application memory and introduces secure-lifecycle requirements.
10. The default HTTP client RX and TX buffers are each 512 bytes when configuration values are zero. These are separate from TLS record buffers and the HTTPS OTA upgrade buffer; peak network memory must account for their overlap with TLS, TCP windows, pbufs and Wi-Fi RX ownership.
11. HTTPS OTA allocates an OTA handle and an upgrade buffer of `max(http_config.buffer_size, 1024)` bytes. With the default HTTP RX size 512, the OTA buffer is therefore at least 1 KB. The default OTA header/chunk buffer is explicitly 1 KB.
12. OTA partial-download `DEFAULT_REQUEST_SIZE` is 64 KB. This is an HTTP Range request chunk limit, not a 64 KB RAM buffer allocation. The actual staging RAM buffer remains governed by the `max(http buffer size, 1 KB)` allocation. Confusing the range size with RAM buffer size overstates OTA's fixed memory cost.
13. `esp_https_ota` accepts `buffer_caps`; when nonzero it allocates the OTA buffer from that capability set. This can be used to make the buffer's RAM domain explicit, but moving it out of internal memory must be qualified against flash-write/cache-off, DMA and application access constraints. Default `malloc()` uses the default heap capability.
14. TLS server verification is required by default in ESP-TLS unless a supported verification method is supplied. ESP-TLS rejects a client setup without CA certificate buffer, global CA store, certificate-bundle attach or PSK verification (unless insecure test options are enabled). Keep hostname verification and server authentication intact while optimizing trust-store representation.
15. `CONFIG_MBEDTLS_ALLOW_WEAK_CERTIFICATE_VERIFICATION` defaults off; Kconfig warns that it skips hostname verification and is not recommended. `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY` is hidden behind explicitly insecure options and warns that it can establish a TLS connection to an attacker-controlled identity. Neither is an acceptable RAM/CPU optimization.
16. The v6.1.1 Kconfig documents an approximately 2.5 KB flash cost for `MBEDTLS_GCM_SUPPORT_NON_AES_CIPHER` when hardware AES is enabled. Disable only if the complete supported cipher/protocol configuration proves no non-AES GCM use; otherwise disabling can cause certificate-validation/handshake failure for affected suites.
17. `MBEDTLS_HARDWARE_AES` defaults enabled when the SoC supports it, and `MBEDTLS_HARDWARE_GCM` defaults enabled when the SoC supports GCM. Confirm actual ESP32-C3 capability and generated config; hardware acceleration is a CPU/latency lever, not necessarily a lower peak-heap lever.
18. For TLS/OTA, the key acceptance point is the maximum simultaneous overlap: TCP send/receive windows and pbufs, Wi-Fi RX retention, HTTP buffers, TLS handshake/certificate parsing, OTA buffer, and flash-cache blackout. A sequence of individually successful allocations can still fail when the peaks overlap.

## 2. TLS record-buffer geometry
ESP-IDF v6.1.1 Kconfig defaults:
| Option | Default |
|---|---:|
| Asymmetric content lengths | Enabled |
| Incoming TLS fragment | 16,384 B |
| Outgoing TLS fragment | 4,096 B |
| Dynamic TX/RX buffers | Disabled |
| Maximum symmetric content length (if asymmetric disabled) | 16,384 B |

The asymmetric default saves approximately 12 KB of dynamic memory per TLS connection compared with 16 KB in both directions. Do not lower the incoming limit without checking the remote server's maximum-fragment behavior or negotiating Maximum Fragment Length / Record Size Limit as applicable. Too small a receive limit can cause handshake failure or `MBEDTLS_ERR_SSL_INVALID_RECORD`.

Dynamic-buffer mode creates a different lifetime pattern:
- Allocate TX buffer when data needs to be sent; free when pending data has been sent.
- Allocate RX buffer when data needs to be received; free after data is consumed/read by upper layers.
- The ESP-TLS handshake completion path calls `esp_mbedtls_dynamic_set_rx_buf_static()` when the configured dynamic strategy is nonzero.
- Thus the heap peak may occur during handshake or a later large record, not necessarily during connection setup.

Recommended experiment: compare static asymmetric default against dynamic buffers using full handshake, certificate verification, first HTTP request, large response, multiple reads, OTA write and reconnect. Record capability-specific free/largest blocks before, during and after each phase.

## 3. Certificate trust store and handshake peak
Defaults:
- Trusted certificate bundle enabled.
- Full default bundle selected.
- Bundle maximum certificate count: 200.
- Cross-signed verification enabled.
- Cross-signed verification documented transient heap overhead: approximately 1 KB.
- Peer certificate retention disabled; documented savings: approximately 4 KB heap and some code.
- Weak certificate verification disabled.

Trust-store options:
- Full default bundle: maximum default trust coverage, larger image bundle.
- Common-certificate bundle: 50% smaller bundle with approximately 99% coverage according to Espressif; validate actual endpoint chains and private roots.
- No default bundle: smallest default bundle, but all required trust roots must be provided through a managed custom CA/global store or another supported verification mechanism.

Bundle implementation note: the compressed bundle stores indexed offsets followed by certificate metadata/key material. Verification locates the issuer certificate and creates a temporary candidate certificate object. Cross-signed mode also allocates ASN.1/certificate objects during verification; the Kconfig documents a roughly 1 KB peak addition, released when handshake verification finishes.

Do not optimize by skipping peer verification, hostname verification, CA validation, expiry checking or SNI correctness. A smaller trust bundle is acceptable only when every deployed server chain is known and can be rotated without firmware bricking.

## 4. TLS role, session resumption and cryptographic code footprint
TLS role defaults to server + client. Reducing to client-only can remove server-side code if the product never hosts TLS. This is a firmware-size experiment, not a runtime switch; check provisioning AP, local management server, test endpoints and future recovery paths.

Session handling:
- mbedTLS SSL cache support defaults enabled.
- Client session ticket support defaults enabled in mbedTLS Kconfig.
- ESP-TLS client session ticket support is separately gated by `CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS`.
- ESP-TLS exposes get/free client session APIs; the session must be freed/replaced deliberately.
- TLS 1.2 session resumption uses session IDs/tickets; TLS 1.3 uses NewSessionTicket received after handshake and can issue updated tickets later.

Session resumption can reduce subsequent handshake work and latency, but it is not free RAM: saved session context remains resident until replaced/freed. Store tickets securely, bind them to the intended server identity and invalidate on endpoint/credential/firmware trust changes.

Cryptographic Kconfig opportunities:
- Hardware AES is selected when supported; hardware GCM is selected when supported.
- Non-AES GCM compatibility under hardware AES costs approximately 2.5 KB binary according to Kconfig; disable only after a complete cipher-suite audit.
- Client/server roles, unused key exchanges, ALPN, renegotiation and session-ticket support can affect code size. Remove only features not used by the deployed protocol matrix.
- Do not reduce algorithm/key sizes or enable weak verification as a performance workaround.

## 5. HTTP client and HTTPS OTA RAM accounting
Default HTTP client receive and transmit buffer size: 512 bytes each when no custom size is provided.

HTTPS OTA constants and allocation:
- `IMAGE_HEADER_SIZE = 1024` bytes.
- `DEFAULT_OTA_BUF_SIZE = IMAGE_HEADER_SIZE`.
- `DEFAULT_REQUEST_SIZE = 64 * 1024` bytes for partial-download request range.
- OTA upgrade buffer allocation: `max(http_config.buffer_size, DEFAULT_OTA_BUF_SIZE)`.
- If `buffer_caps != 0`, allocation uses `heap_caps_malloc(alloc_size, buffer_caps)`; otherwise `malloc(alloc_size)`.

Therefore, with default HTTP buffer size 512 bytes, the OTA working buffer is 1,024 bytes, not 64 KB. Increasing `http_config.buffer_size` above 1 KB increases OTA buffer allocation to that configured size. HTTP client's own RX/TX buffers are separate allocations and remain live with the client.

Partial download divides the image into multiple HTTP Range requests, default maximum range 64 KB. It can reduce server/request-side transfer granularity and allow controlled flash writes between requests, but it does not automatically reduce the OTA working buffer below the 1 KB floor. Range handling also creates small temporary header strings (`asprintf`) that are freed after setting the header.

Budget overlap for HTTPS OTA:
`Wi-Fi internal DMA/RX buffers + TCP windows/pbufs/mailboxes + HTTP RX/TX buffers + TLS buffers/handshake temporaries + certificate verification peak + OTA 1 KB-or-configured buffer + flash/OTA metadata`.

Measure actual peaks by phase: Wi-Fi connect; TCP connect; TLS handshake/certificate verification; HTTP headers; OTA transfer; flash erase/write; reconnect/resume; TLS close. Use capability-specific largest-block telemetry as well as total free heap.

## 6. Security and operational constraints
- ESP-TLS verification defaults to required; preserve authenticated server identity and hostname verification.
- Do not enable `MBEDTLS_ALLOW_WEAK_CERTIFICATE_VERIFICATION` or `ESP_TLS_SKIP_SERVER_CERT_VERIFY` to save code/heap.
- Do not reduce TLS input fragment length without proving interoperability with every OTA/API endpoint.
- Use common-root bundle only after measuring fleet endpoint coverage, private CA use and certificate rotation behavior.
- Do not free CA/config material dynamically if the same SSL config will be reused for another handshake without re-registering it; Kconfig explicitly warns config data may need to be registered again.
- Dynamic TLS buffers and session resumption should be tested under concurrent TCP/Wi-Fi pressure and repeated handshake failure paths.
- Preserve OTA image signature/secure boot, anti-rollback and partition verification; TLS protects transport but does not replace image authenticity.

## 7. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| TLS-37-01 | Asymmetric baseline | Confirm generated 16 KB RX / 4 KB TX | No accidental symmetric 32 KB buffer assumption |
| TLS-37-02 | Dynamic buffers | Compare dynamic off/on through handshake and data phase | Lower peak or steady heap without allocation failure/fragmentation regression |
| TLS-37-03 | Peer-certificate retention | Keep disabled unless post-handshake peer-cert APIs are required | Required application inspection still works |
| TLS-37-04 | Trust-bundle selection | Full vs common bundle vs managed custom roots | All production endpoints and rotation chains validate |
| TLS-37-05 | Cross-signed verification | Keep enabled; inspect ~1 KB transient peak | Valid cross-signed chains still verify |
| TLS-37-06 | TLS client-only profile | Remove server role only after endpoint audit | All intended client flows work; no local TLS server removed |
| TLS-37-07 | Session tickets | Full handshake vs resumed session | Lower handshake latency/CPU with bounded secure ticket storage |
| TLS-37-08 | HTTP buffer A/B | 512 B default vs justified larger size | No header truncation/throughput failure; OTA buffer delta quantified |
| TLS-37-09 | OTA chunk/range A/B | Partial download range sizes and 1 KB+ working buffer | Peak RAM and recovery behavior understood; no 64 KB RAM misconception |
| TLS-37-10 | Crypto footprint | Audit unused suites/ALPN/renegotiation/non-AES GCM | Binary reduced only with complete interoperability proof |

## 8. Measurement contract
Record exact IDF/mbedTLS commits, generated sdkconfig and presets; TLS version/cipher/key-exchange/curve; RX/TX content lengths; dynamic buffer strategy; client/server role; CA bundle mode/count/hash; cross-signed verify; peer-cert retention; session ticket state; hardware AES/GCM capabilities; HTTP RX/TX sizes; OTA buffer size/caps; partial request size; active TCP connections and window state.

Capture internal 8-bit, DMA+internal+8-bit and largest-block readings at each phase; certificate/handshake peak; allocation failures; TLS handshake duration and CPU cycles; session-resumption success; HTTP throughput and buffer occupancy; OTA receive/write chunk sizes; flash cache-off time; Wi-Fi retry/drop counts; thermal control p50/p95/p99/max jitter.

Run normal HTTPS API, full TLS handshake, resumed handshake, invalid/expired/wrong-host certificate, cross-signed chain, private CA, large certificate chain, large HTTP response, OTA transfer, range resume, weak-RF reconnect, concurrent Wi-Fi/TCP and flash erase/write. Compare clean production builds separately from heap-trace diagnostic builds.

## 9. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 Mbed TLS Kconfig/config mapping, ESP-TLS, certificate-bundle, HTTP client and HTTPS OTA implementation only.
- No proprietary server keys, client credentials, private binaries or traffic captures copied.
- No TLS fragment, cipher, verification, bundle, HTTP buffer or OTA setting changed.
- SDK-documented 12 KB/4 KB/1 KB/2.5 KB figures are not measured THERMION savings.
- Actual generated sdkconfig, endpoint trust matrix, runtime handshake peak and OTA capability-heap trace remain open.
- TLS server authentication, hostname verification, signed OTA image, secure boot and rollback protections remain mandatory.

## 10. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/port/include/mbedtls/esp_config.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/esp_tls_mbedtls.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/esp_tls.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp-tls/Kconfig
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/esp_crt_bundle/esp_crt_bundle.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/mbedtls/esp_crt_bundle/include/esp_crt_bundle.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_http_client/include/esp_http_client.h
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_http_client/esp_http_client.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/src/esp_https_ota.c
11. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_https_ota/include/esp_https_ota.h
12. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/protocols/mbedtls.rst
13. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/protocols/esp_tls.rst

## 11. Conclusion
The highest-confidence TLS memory lever is already present in the SDK baseline: asymmetric 16 KB RX / 4 KB TX fragments save approximately 12 KB per connection versus symmetric 16 KB buffers. The next candidate is dynamic TX/RX allocation, but its benefit must be measured across the full handshake and data lifecycle. HTTPS OTA's fixed working buffer is 1 KB by default; its 64 KB partial-download range is not a 64 KB RAM allocation. Preserve authenticated certificate verification and signed-image trust while measuring peak overlap with TCP and Wi-Fi.