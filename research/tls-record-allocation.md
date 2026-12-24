# Stage 38 — Six-image TLS record allocation and selected handshake resources

Ajan 00 / 2026-12-24. Official Panda_Breath primary BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](tls-record-allocation-evidence.json). Matching SDK MbedTLS submodules [legacy](https://github.com/espressif/mbedtls/tree/09bba150d0d822aad2e58d71723f5407da5c21e0) and [new](https://github.com/espressif/mbedtls/tree/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8). Direct selected binary operands and public SDK comparison; no vendor implementation, firmware bytes, disassembly or credentials distributed.

## THM-RES-025 — actual selected TLS allocation arguments in all six images

Stage 35 left TLS buffer sizing unknown. A mixed-width scan for record-size materializations followed by local argument and pointer-store checks resolves the same two selected allocation requests in all six images. Each passes count 1, input size 16717 and output size 4429, to its common allocator candidate; the returned pointers are stored at context +96 and +156 respectively. Selected setup error paths free both pointer fields. The sequences strongly match the public [legacy setup](https://github.com/espressif/mbedtls/blob/09bba150d0d822aad2e58d71723f5407da5c21e0/library/ssl_tls.c#L1367) and [new setup](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ssl_tls.c#L1371-L1452).

| Version | Input request B | Output request B | Selected sum B |
|---|---:|---:|---:|
| 1.0.1 | 16717 | 4429 | 21146 |
| 1.0.2 | 16717 | 4429 | 21146 |
| 1.0.3 | 16717 | 4429 | 21146 |
| 1.0.4 | 16717 | 4429 | 21146 |
| 1.0.5 | 16717 | 4429 | 21146 |
| 04.00.00.02 | 16717 | 4429 | 21146 |

The two actual binary size arguments are no longer inferred solely from SDK defaults. The public [record length formula](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ssl_misc.h) is consistent with content capacities 16384/4096 and overhead 333 (for example header/counter 13, IV 16, MAC 48 and padding 256). The exact compiled macro set and negotiated ciphersuite remain unverified; the allocation argument is the primary evidence. No measured peak, number of active TLS contexts or runtime residency inferred.

## THM-RES-026 — selected error cleanup versus normal zeroize/free

Across all six images, selected error cleanup calls free for the two stored pointers. Separate normal teardown paths read those same fields, pass the matching 4429/16717 size arguments to a common two-argument helper and clear the respective fields. This strongly matches public [legacy free](https://github.com/espressif/mbedtls/blob/09bba150d0d822aad2e58d71723f5407da5c21e0/library/ssl_tls.c#L4823) and [new free](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ssl_tls.c#L5515-L5588). In 04.x the normal helper conditionally calls a zeroing candidate then tail-calls the free wrapper. The normal context cleanup passes 252 to the zeroing candidate. This is selected static evidence of normal zeroize/free and pointer reset, not proof every error path zeroizes, no secrets remain, or no allocation can leak. The fixed sizes in these paths do not establish every buffer resizing option.

## THM-RES-027 — 04.x handshake object sizing and conditional allocation

Selected handshake-init candidate 0x42072c7e reuses existing nonnull objects after cleanup helpers or requests 220, 152 and 592 bytes into offsets +80/+60/+64 respectively. This allocation order and subsequent null checks match [ssl_handshake_init](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ssl_tls.c#L1049-L1084) for negotiating transform, session and handshake parameters. Failure branch frees the three fields and clears them. Sum of these three requests is 964 B; the arithmetic sum of the two record requests plus these three objects is 22110 B. This is explicitly not total TLS heap, peak or even guaranteed simultaneous allocation: objects may be reused and other certificate/crypto/transport allocations are excluded.

## THM-RES-028 — allocator dispatch and independent measurement boundary

04.x allocation wrapper 0x42080d20 loads a function pointer at gp-1444 and tail-dispatches; free wrapper 0x42080d26 loads gp-1448 and tail-dispatches. Normal zeroize/free candidate 0x42080d4e calls the zeroing helper for nonnull input then reaches the same free wrapper. The public [ESP-IDF MbedTLS memory port](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/port/esp_mem.c) distinguishes configurable memory capabilities; actual runtime allocation dispatch destination and capability not established here. No assertion of internal/IRAM allocation or crypto acceleration from this evidence.

Independent optimization targets: instrument actual allocations by phase, simultaneous MQTT/OTA TLS contexts, certificate validation/handshake peaks, allocation failures, largest-free-block and CPU/latency under reconnect. Preserve peer authentication, protocol integrity and independent thermal safeguards. No vendor sizing values adopted, no build/flash/target execution or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 39 follow-up:** [THM-RES-032](crypto-allocator-resource.md) resolves 04.x initial file-backed calloc/free pointer bindings and the selected internal/8-bit allocation capability. Runtime rebinding and actual heap use remain unverified.
