# Agent 98 — ESP32-C3 ROM Services, CRC and Crypto Boundary Audit 08
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: public SDK API, target ROM linker aliases, ROM capability flags, component callsites and CMake selection logic
Status: API/alias integration contracts verified; actual THERMION use and byte deltas require final ELF/map

## 1. Executive findings

This audit separates three cases that must not be conflated.

1. CRC is an established C3 ROM service. The ESP32-C3 ROM API linker file aliases all six public CRC APIs (CRC-8/16/32, little- and big-endian) to ROM symbols. The C3 ROM capability header advertises both CRC_LE and CRC_BE. The generic ESP-ROM CRC fallback source compiles implementations only when the corresponding ROM capability is absent. ESP-IDF NVS and wear-levelling already use the public ROM CRC32 API. THERMION must not add a duplicate custom CRC table or wrapper merely in the name of optimization if its CRC semantics already match this API.
2. ROM MD5 is present as a compatibility service, not a modern security primitive. The C3 ROM API linker file aliases ESP-ROM MD5 entry points to ROM MD5Init/Update/Final. ESP-IDF HTTP Digest authentication calls these functions for the legacy MD5 Digest algorithm. This is not evidence that MD5 is appropriate for firmware authenticity, secure boot, update integrity or secret storage.
3. Do not assume the mbedTLS ROM crypto optimization applies to C3. The generic ESP-IDF CMake branch supports a ROM mbedTLS linker script where a matching target/revision exposes it; C3-specific esp_rom_caps.h does not advertise ESP_ROM_HAS_MBEDTLS_CRYPTO_LIB, and the v6.1.1 C3 ROM API linker file has CRC/MD5 aliases but no mbedTLS ROM table. A generic Kconfig option is not proof of C3 availability.

The central optimization rule: use the platform contract where it is genuinely supported, but do not invent byte savings from aliases. A ROM API reference only removes application code if a local implementation was otherwise linked and the final map proves it was discarded.

## 2. ESP32-C3 CRC capability and ROM aliases

### 2.1 Target capability flags

Pinned ESP-IDF v6.1.1 source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/esp_rom_caps.h

The C3 capability header sets ESP_ROM_HAS_CRC_LE = 1 and ESP_ROM_HAS_CRC_BE = 1. The target ROM supports both reflected/little-endian and big-endian CRC helper families used by the ESP-IDF API.

### 2.2 Public CRC function contract

Pinned public header:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/include/esp_rom_crc.h

Declared APIs:
- esp_rom_crc8_le / esp_rom_crc8_be
- esp_rom_crc16_le / esp_rom_crc16_be
- esp_rom_crc32_le / esp_rom_crc32_be

Each takes an initial CRC, a byte buffer and length. Initial/final inversion behavior and polynomial/reflection semantics must match the callsite's CRC flavor. "CRC32" alone is not a sufficient compatibility specification.

### 2.3 C3 ROM linker aliases

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.api.ld

The target linker interface defines:
- esp_rom_crc32_le = crc32_le
- esp_rom_crc16_le = crc16_le
- esp_rom_crc8_le = crc8_le
- esp_rom_crc32_be = crc32_be
- esp_rom_crc16_be = crc16_be
- esp_rom_crc8_be = crc8_be

These are linker aliases to mask-ROM functions, not six application routines.

### 2.4 Why the fallback implementation is absent on C3

Pinned implementation:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/patches/esp_rom_crc.c

The source uses capability guards. Big-endian fallback code is compiled only under !ESP_ROM_HAS_CRC_BE; little-endian fallback code only under !ESP_ROM_HAS_CRC_LE. Since ESP32-C3 advertises both flags, these fallback table implementations are excluded for the C3 build.

The source file can still be part of the component build; that does not mean its CRC lookup tables/functions are emitted into the C3 image. Do not count generic fallback tables as C3 flash usage.

## 3. Existing ESP-IDF consumers prove the intended API path

### 3.1 NVS CRC32

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_types.cpp

NVS item/header/value CRC computation calls esp_rom_crc32_le() across item fields and data. This demonstrates that the API is a core platform CRC contract.

The exact CRC initialization and chained calls must be preserved when comparing any independent THERMION record/checksum format. A different initial value, byte range, field ordering or CRC flavor changes the on-flash format and can break backward compatibility.

### 3.2 Wear levelling

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/wear_levelling/crc32.cpp

The wear-levelling CRC32 wrapper delegates directly to esp_rom_crc32_le(). A second custom table is unnecessary if the same CRC flavor/API contract is needed.

### 3.3 THERMION engineering consequence

Before adding THERMION CRC code:
1. Identify exact CRC width, polynomial, reflected/non-reflected direction, initial value, final XOR and byte order.
2. Determine whether the checksum is a persistent/wire compatibility field.
3. Reuse esp_rom_crc*_le/be only after bit-exact compatibility tests against existing data.
4. If a different checksum is required, keep it separate and name the variant explicitly.
5. Never change stored checksum format merely to save flash.

## 4. ROM MD5 API: availability versus safe use

### 4.1 Public header and C3 linkage

Pinned public header:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/include/esp_rom_md5.h

Pinned C3 ROM API linker file:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.api.ld

The header exposes the ROM MD5 init/update/final API for the non-C2 layout, and the C3 linker file aliases:
- esp_rom_md5_init -> MD5Init
- esp_rom_md5_update -> MD5Update
- esp_rom_md5_final -> MD5Final

The ROM MD5 context ABI differs for ESP32-C2 versus the other target branch. Do not copy a context structure definition across targets or toolchain versions without using the target header and compile-time layout.

### 4.2 Known ESP-IDF consumer: HTTP Digest

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_http_client/lib/http_auth.c

The HTTP Digest implementation uses the ROM MD5 init/update/final API for the MD5 Digest algorithm. This is compatibility use for a legacy protocol. The source also offers SHA-256 Digest paths.

This use does not establish MD5 as a suitable modern cryptographic primitive. Keep MD5 limited to unavoidable legacy protocol compatibility.

Do not replace SHA-256, HMAC, Secure Boot signature verification, signed OTA image validation or key derivation with MD5. Do not treat CRC32 as a security/authentication checksum.

## 5. mbedTLS ROM crypto: generic option versus C3 support

ESP-IDF size guidance describes CONFIG_MBEDTLS_USE_CRYPTO_ROM_IMPL as using cryptographic algorithms present in chip ROM where the selected target and minimum chip revision support the ROM mbedTLS crypto library:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html

The C3 capability header does not define ESP_ROM_HAS_MBEDTLS_CRYPTO_LIB. The C3 ROM API linker file exposes CRC, GPIO, eFuse, UART, reset and MD5 aliases, but no mbedTLS ROM function-table import. The generic CMake source includes an mbedTLS ROM linker-script branch, with comments specifically describing the C2 ECO4 ROM mbedTLS update; no ESP32-C3 target branch exposes a C3 mbedTLS ROM linker file in this source set.

Conclusion for C3/v6.1.1: do not enable or claim an mbedTLS ROM flash saving. Keep the normal mbedTLS component implementation and security configuration unless an exact target-specific capability, compatible ABI/table and test evidence are found.

## 6. SPI flash ROM API caution

ESP-IDF v6.1.1 includes a conditional CONFIG_SPI_FLASH_ROM_IMPL linker-script path. Its CMake logic explicitly skips adding the generic spiflash linker script for ESP32-C3, ESP32-S3 and ESP32-C2 because these targets use different target-specific ROM arrangements.

Do not infer that all SPI flash operations are automatically redirected to ROM on C3, that enabling the generic option adds a C3 ROM implementation, or that raw ROM calls preserve the current driver’s cache, encryption, chip-support, concurrency and error-handling semantics.

For THERMION, use the ESP-IDF flash driver/API and its supported target path. Any attempt to replace driver code with raw ROM calls requires full chip compatibility, flash encryption, cache/MMU, suspend/resume, concurrency/guard, error handling and power-loss recovery validation. No such replacement is proposed here.

## 7. Prioritized independent THERMION actions

| Rank | Candidate | Evidence gate | Decision |
|---:|---|---|---|
| 1 | Audit any independent custom CRC tables/functions | Identify flavor and final map; compare to ESP-ROM CRC semantics | Reuse ROM API only when bit-exact |
| 2 | Audit duplicate CRC wrappers around ESP-IDF API | Call graph and LTO/map prove wrapper overhead/code duplication | Remove only trivial redundant layers; no persistent-format change |
| 3 | Audit MD5 use | Protocol compatibility classification | Keep only legacy HTTP Digest compatibility; never for authenticity |
| 4 | mbedTLS ROM optimization | Target capability and target ROM API table | Not available on inspected C3 v6.1.1 path |
| 5 | SPI flash ROM direct-call optimization | Exact C3 flash ROM contract and security/power-failure tests | Do not bypass supported driver path |
| 6 | CRC performance A/B | Exact hardware timing and large/small buffer cases | ROM availability does not prove it is faster than a target-specific optimized alternative |

## 8. Required correctness and benchmark tests

For any CRC reuse/refactor:
- Known-answer vectors for each required CRC flavor.
- Zero-length buffer behavior.
- One-byte and block-boundary lengths.
- Unaligned buffer start/end and maximum legal range.
- Incremental chained calls versus one-shot call.
- Persistent records from prior firmware versions.
- Power-loss/truncated-record recovery and corruption detection.
- Bit-for-bit equality across supported firmware/compiler versions.

For any MD5 compatibility path:
- HTTP Digest MD5 and MD5-sess interoperability against known protocol vectors.
- SHA-256 Digest path regression.
- Credential buffers and formatted temporary message lifetime/zeroization review.
- Do not expand MD5 to new security-sensitive formats.

For any size/performance claim:
- Same app features, exact C3 revision, ESP-IDF commit and compiler.
- ELF/map and idf.py size outputs.
- Verify fallback CRC tables are absent and identify any local duplicate implementation.
- Record runtime cycles and throughput over small and large buffers.
- Include stack, heap, IRAM/DRAM, and fault-path effects.

## 9. Clean-room and safety boundary

- Uses public ESP-IDF v6.1.1 headers, ROM linker aliases, capability flags, CMake conditions and public component callsites.
- No vendor implementation source, private ROM disassembly, binary bytes, key material or calibration data is copied.
- No custom checksum format or security primitive is changed.
- No ROM flash direct call, crypto algorithm substitution or Kconfig production change is proposed.
- No measured size/time saving is claimed without THERMION's final independent ELF/map and target measurement.
- Clean-room staffing/review attestation and applicable P0 physical safety gates remain open.

## 10. Public references

1. ESP32-C3 ROM API aliases:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.api.ld
2. ESP32-C3 ROM capabilities:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/esp_rom_caps.h
3. Public CRC API:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/include/esp_rom_crc.h
4. Capability-guarded CRC fallback:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/patches/esp_rom_crc.c
5. NVS CRC consumer:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_types.cpp
6. Wear-levelling CRC consumer:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/wear_levelling/crc32.cpp
7. ROM MD5 API:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/include/esp_rom_md5.h
8. HTTP Digest MD5/SHA-256 consumer:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_http_client/lib/http_auth.c
9. ROM CMake/linker selection:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/CMakeLists.txt
10. Binary-size/conditional ROM crypto guidance:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/size.html

## 11. Conclusion

The C3 ROM CRC interface is a genuine built-in service and the SDK already uses it. The optimization opportunity is not to implement CRC again; it is to avoid duplicate project-local CRC tables only when their on-disk/wire checksum semantics are identical. ROM MD5 is compatibility-only and must not be confused with secure hashing. The inspected ESP-IDF v6.1.1 C3 path does not expose the generic mbedTLS ROM crypto optimization. Keep flash operations on the supported IDF driver path until a target-specific ROM contract and full validation exist.
