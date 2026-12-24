# Stage 41 — Elliptic-curve metadata and lookup boundary

Ajan 00 / 2026-12-24. All six official application BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](ecc-curve-resource-evidence.json). Public matching MbedTLS submodules [legacy](https://github.com/espressif/mbedtls/tree/09bba150d0d822aad2e58d71723f5407da5c21e0) and [04.x](https://github.com/espressif/mbedtls/tree/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8). Behavioral facts only; no vendor implementation, cryptographic keys, disassembly or executable bytes published.

## THM-RES-037 — six-image curve metadata inventory

The aligned data screen checks the public mbedtls_ecp_curve_info RV32 layout (4-byte group identifier, 2-byte TLS identifier, 2-byte bit size and 4-byte name pointer), dereferences each name and requires the exact public tuple. Adjacent valid entries and all-zero termination identify one maximal matching table per BIN. All six have 12 valid entries with identical order and 12-byte stride; total table length including terminator is 156 bytes. Each table has at least one bounded executable address materialization.

| Curve | Group | TLS ID | SDK bit-size field |
|---|---:|---:|---:|
| secp521r1 | 5 | 25 | 521 |
| brainpoolP512r1 | 8 | 28 | 512 |
| secp384r1 | 4 | 24 | 384 |
| brainpoolP384r1 | 7 | 27 | 384 |
| secp256r1 | 3 | 23 | 256 |
| secp256k1 | 12 | 22 | 256 |
| brainpoolP256r1 | 6 | 26 | 256 |
| secp224r1 | 2 | 21 | 224 |
| secp224k1 | 11 | 20 | 224 |
| secp192r1 | 1 | 19 | 192 |
| secp192k1 | 10 | 18 | 192 |
| x25519 | 9 | 29 | 256 |

Sources: [legacy table](https://github.com/espressif/mbedtls/blob/09bba150d0d822aad2e58d71723f5407da5c21e0/library/ecp.c) and [new table](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ecp.c#L344-L386), [public structure](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/include/mbedtls/ecp.h). X25519 uses the SDK's metadata bit-size field 256; this is not a security-bit claim. X448 is not listed in these selected tables. Do not infer absent implementation throughout the image, active TLS offers, accepted peer certificates, negotiated group or production security policy.

## THM-RES-038 — 04.x lookup and group-list materialization

The table base 0x3c1161ec has three bounded executable references. The selected list-building path copies 32-bit group IDs into RAM at 0x3fc9b0c8, walking the source by 12 and destination by four bytes; it writes a zero terminator and sets an initialization flag. 12 group IDs plus the sentinel imply 52 bytes of selected destination span, not total ECP memory. Two further helpers traverse the same record stride, stop at a zero group and return null if no match. The first compares the group word; the second reads a halfword at offset +4 and compares the requested TLS ID. This structurally matches public [group list and lookup functions](https://github.com/espressif/mbedtls/blob/98fcfd6d2cea90d306e8fde8e5bffd6087c9cda8/library/ecp.c#L396-L459). Legacy executable references found but corresponding function flows not separately reconstructed. ECDSA sign/verify and scalar multiplication call graphs remain untraced.

## THM-RES-039 — dedicated ECC versus MPI hardware distinction

The pinned [ESP32-C3 capability header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/soc/esp32c3/include/soc/soc_caps.h) identifies MPI support and RSA maximum bit length 3072, but does not define dedicated SOC_ECC_SUPPORTED or SOC_ECDSA_SUPPORTED. The [MbedTLS Kconfig](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/Kconfig) distinguishes hardware MPI, dedicated ECC and ECDSA options and their dependencies. This establishes the public SDK target distinction, not the binary's compiled configuration or proof that all curve arithmetic executes purely in software. General bignum acceleration, optional external crypto hardware, actual scalar multiplication path and operation timings remain unverified. No curve removal, cryptographic downgrade or production optimization adopted.

## THM-RES-040 — bounded GDMA release follow-up

Stage 40's RX-allocation-failure branch is the only resolved direct call to the selected delete target 0x420e5694 in a linear IROM/IRAM JAL, C.J/C.JAL and adjacent AUIPC/JALR scan. A complementary exact 32-bit word-store immediate screen for offsets 528 and 532 found 22 candidates across the executable regions; only the two previously confirmed failure cleanup zero stores at 0x42089fd6/da were attributed to the crypto channel slots in the selected windows. Other offsets, computed pointers, aliases, indirect calls and alternate instruction sequences are outside the screen. Public [shared GDMA source](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/port/crypto_shared_gdma/esp_crypto_shared_gdma.c) defines normal release semantics; the corresponding vendor binary entry has not been resolved. No absence proof or resource-leak claim.

Independent acceptance: retain peer authentication and interoperability; measure negotiated groups, handshake CPU/heap, MPI use and resource lifecycle under reconnect/OTA contention. Do not choose curve restrictions without independent compatibility and security requirements. No physical execution, build, flash or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.
