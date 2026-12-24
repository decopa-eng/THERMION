# Stage 39 — Hardware crypto paths and initial TLS allocator binding

Ajan 00 / 2026-12-24. Official six Panda_Breath BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](crypto-allocator-resource-evidence.json). Direct local binary observations and public ESP-IDF comparison; no vendor implementation, executable bytes, keys or disassembly distributed.

## THM-RES-029 — six-image hardware-region reference screen

Linear mixed-width executable sweep counted exact 32-bit LUI materializations of AES, SHA, RSA and adjacent digital-signature region bases, defined by the public [ESP32-C3 register base header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/soc/esp32c3/include/soc/reg_base.h).

| Image | AES base | SHA base | RSA base | Adjacent DS base |
|---|---:|---:|---:|---:|
| 1.0.1 | 8 | 7 | 5 | 10 |
| 1.0.2 | 8 | 7 | 5 | 10 |
| 1.0.3 | 8 | 7 | 0 | 0 |
| 1.0.4 | 8 | 7 | 0 | 0 |
| 1.0.5 | 8 | 7 | 0 | 0 |
| 04.00.00.02 | 15 | 8 | 0 | 4 |

These are literal construction counts, not memory access counts, call counts, utilization or complete presence/absence proof. Signed offsets from the adjacent base can reach RSA registers, as demonstrated below. In 04.x a selected group at 0x420c3210/1c/28/34 writes four successive words within the digital-signature region; complete operation semantics not assigned. Do not equate this with an RSA operation or infer key contents.

## THM-RES-030 — 04.x AES DMA and SHA block/DMA paths

The selected AES path at 0x420b47d2 writes enable=1, block count and trigger=1 into corresponding AES registers, followed by a distinct state polling helper expecting state 2 and a finish helper writing DMA exit and clearing enable. The adjacent mode helper writes mode and handles value 3 with an increment-selection write. A selected upstream direct sequence at 0x42089caa/cae/cb8 calls start, wait and finish respectively. This matches public [AES HAL](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/aes_hal.c) and [AES LL](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/esp32c3/include/hal/aes_ll.h).

The SHA busy-read loop at 0x420b462c polls until zero. Selected block helper writes text words, mode and first/continue trigger; DMA helper writes block count, mode and first/continue DMA trigger. Direct call anchors corroborate both paths, including DMA followed by busy wait at 0x42089f24/28. Public [SHA HAL](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/sha_hal.c), [SHA LL](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/esp32c3/include/hal/sha_ll.h) and [crypto register definitions](https://github.com/espressif/esp-idf/blob/v5.3.3/components/soc/esp32c3/include/soc/hwcrypto_reg.h) corroborate selected meanings. This establishes linked hardware-facing routines with direct callers, not measured execution, DMA contention, bounded polling latency or a negotiated TLS cipher.

## THM-RES-031 — legacy RSA evidence and negative-screen limits

In 1.0.1, selected reads/writes using upper immediate 0x6003d000 with negative offsets resolve to RSA clean status, interrupt control, length, modular-exponentiation start and completion status registers. The selected result helper materializes RSA result region 0x6003c200. Public [legacy register definitions](https://github.com/espressif/esp-idf/blob/v5.1.4/components/soc/esp32c3/include/soc/hwcrypto_reg.h) corroborate the resolved addresses. 1.0.2 has the same selected literal counts; its full operand flow was not independently reconstructed in this pass. The later RSA-base five-versus-zero RSA-base count change is not proof of disabled RSA hardware or absence of software RSA. ECC implementation/acceleration and actual cryptographic operation mix remain open.

## THM-RES-032 — TLS initial allocator dispatch resolution

Stage 38 identified gp-relative TLS calloc/free wrappers but not their destinations. With the verified 04.x gp base 0x3fc90a00, the slots are 0x3fc9045c and 0x3fc90458. Both are within initialized file-backed DRAM; their initial words resolve to 0x420841ae and 0x420841bc. The first materializes capability argument 2052 (4096 minus 2044) and tail-dispatches to 0x40380940; the second tail-dispatches to 0x403809d4. The argument is exactly MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT in the pinned [heap header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/include/esp_heap_caps.h), and the two routines structurally match the corresponding [MbedTLS memory port](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/port/esp_mem.c). This resolves the initial file-backed binding and selected capability request, not actual runtime allocator dispatch. A bounded register-propagation screen resolved no explicit stores to these two slots; it is not exhaustive alias/control-flow analysis and cannot exclude rebinding.

Independent acceptance: measure cipher/handshake workload, AES/SHA DMA residency, lock/poll latency, allocation capability, min-ever/largest-free heap and simultaneous reconnect/OTA load on a separately qualified test target. Preserve authentication, cryptographic security and thermal timing; no production configuration chosen. No firmware build, flash or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.
