# Agent 98 — ESP32-C3 NVS HMAC/eFuse Key Provisioning, Credential Protection and Rotation Budget 50
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned C3 SoC/efuse definitions, NVS security-provider implementation/Kconfig, XTS encrypted-partition wrapper, NVS API and official encryption documentation.
Status: C3 HMAC capability and key-derivation/provisioning flow verified from source; actual chip eFuse state, production provisioning procedure, flash-encryption/Secure-Boot configuration and credential threat model remain unverified.

## 1. Executive findings
1. ESP32-C3 advertises `SOC_HMAC_SUPPORTED=1`. The ESP-IDF NVS security-provider Kconfig therefore selects HMAC peripheral-based key protection by default when NVS encryption is enabled. This is a target capability, not proof that `CONFIG_NVS_ENCRYPTION` is enabled in a particular product build.
2. The default HMAC key ID is deliberately `-1`, a configuration sentinel. The security-provider implementation has a compile-time error when `CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID < 0`; HMAC-based NVS encryption therefore requires an explicit valid key slot (0–5) before building. A default ESP32-C3 build with NVS encryption enabled but no selected slot is not a complete provisioning configuration.
3. C3 has six dedicated eFuse key blocks, KEY0–KEY5, each 256 bits in the field table. The key-purpose field associates a selected block with `ESP_EFUSE_KEY_PURPOSE_HMAC_UP` (purpose value 8). The NVS provider accepts an existing key only when that exact purpose is present; a block assigned to a different purpose is rejected.
4. The HMAC scheme derives two separate 256-bit XTS keys at runtime: an encryption key (E-key) and tweak key (T-key). It calculates HMAC-SHA256 over two distinct fixed 32-byte seed values using the selected HMAC_UP key. The two results are used as the XTS-AES-256 key material; they are not stored in the NVS flash partition.
5. If the configured eFuse block has no HMAC_UP key, the provider enables the bootloader random source, generates 32 random bytes, and permanently writes them to the selected eFuse block with HMAC_UP purpose. It clears the temporary key buffer after a successful eFuse write. This is an irreversible provisioning event and must not be triggered casually on an already deployed device.
6. If an HMAC_UP key already exists, the provider reuses it and derives the same E/T keys. If the selected slot is occupied by another purpose or is otherwise unavailable for programming, key generation fails with a distinct error; the provider does not silently choose another slot.
7. HMAC-based NVS encryption does not require a separate `nvs_keys` flash partition and can protect NVS without enabling hardware flash encryption. This removes the at-rest XTS key material from ordinary flash, but does not automatically provide Secure Boot, firmware anti-rollback or physical flash erase protection.
8. The eFuse HMAC key is device-bound. Copying the NVS data partition to another C3 does not make it decryptable there unless the destination has the same HMAC key provisioned into the corresponding slot and the same NVS derivation configuration. This is useful against simple flash-chip transplant, but complicates RMA, board replacement and factory recovery.
9. HMAC key slot selection is part of the persistent cryptographic identity of the device. Changing `CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID` after provisioning selects a different root key and derives different XTS keys; the existing NVS ciphertext then fails to decrypt/validate. Firmware updates must preserve the selected slot or implement an explicit data migration before changing it.
10. eFuse key slots are one-time programmable resources with separate key-purpose and write/read-disable controls. Do not assume a burned HMAC key can be replaced in place. Rotation requires reserving another available key slot, deriving new NVS keys, migrating/rewriting records under a controlled scheme, and only then deciding whether the old slot can be disabled/revoked under the chip's supported eFuse policy.
11. The HMAC provider's key-purpose check is a purpose check, not a full application-level provisioning attestation. Before first boot, manufacturing must verify the selected slot is blank or contains the expected HMAC_UP key, verify the key-purpose field, and record a nonsecret provisioning state. Never read back or log raw HMAC key bytes.
12. NVS encryption is XTS-AES over each 32-byte NVS entry. The relative entry address within the NVS partition is used as the XTS data-unit number, allowing host-generated encrypted images and relocatable partitions. The page header and entry-state bitmap remain unencrypted; they are not confidential metadata.
13. The XTS wrapper requires reads/writes to be multiples of the encryption block size. On writes it allocates a temporary heap buffer equal to the complete write size, copies the source bytes, encrypts each 32-byte entry using its relative address as the data-unit value, writes the ciphertext, then frees the buffer. This adds transient heap demand and a copy/crypto cost proportional to write size.
14. The encrypted wrapper frees the mbedTLS XTS contexts in its destructor, and the source explicitly describes wiping AES round keys so they are not left in DRAM after partition destruction. However, the `nvs_sec_cfg_t` structure returned to the caller contains E-key and T-key arrays; callers should treat it as secret RAM and explicitly zero it after the encrypted NVS layer has copied the key material, subject to the API's lifetime requirements.
15. The default `nvs_flash_init()` with NVS encryption first attempts `nvs_flash_read_security_cfg_v2()`. If reading fails, it logs a warning and attempts key generation. Therefore an unexpected key-slot/provider error must be classified carefully: automatic generation is safe only when the selected eFuse state is genuinely unprovisioned, not when a deployed device has lost or mismatched provisioning metadata.
16. Custom encrypted NVS partitions use `nvs_flash_secure_init_partition()` with a populated `nvs_sec_cfg_t`. Those APIs do not generate keys automatically; provisioning must explicitly call the scheme's `nvs_flash_generate_keys_v2()` or read the existing configuration with `nvs_flash_read_security_cfg_v2()` and pass the resulting config to secure init.
17. There are two distinct HMAC key states: (a) no key exists and first-use provisioning must burn one into eFuse, or (b) a valid HMAC_UP key exists and runtime derivation is repeatable. A third state—slot occupied with another purpose—is a hard error. Recovery procedures must never treat state (c) as an invitation to erase NVS or burn another arbitrary slot.
18. Since HMAC-derived XTS keys are deterministic for a given eFuse key and fixed seed, the same device/slot regenerates the same XTS key pair across reboot. That is required to decrypt existing data; it also means losing the device's eFuse key or changing its purpose permanently loses access unless a separate migration/export was completed.
19. Key separation comes from independent fixed E-key and T-key derivation seeds. The provider asserts that the derived arrays are not identical. This is key separation for NVS XTS encryption, not a general-purpose application key-derivation API; do not reuse the output for Wi-Fi authentication, firmware signing or other subsystems.
20. The C3 eFuse table exposes write-disable controls for KEY0–KEY5 and key-purpose fields. Production provisioning should establish the desired read/write protections only after confirming the selected slot, key purpose, NVS initialization and recovery plan. Burning irreversible disable bits too early can make a provisioning mistake unrecoverable.
21. NVS HMAC/XTS encryption does not prevent erase-based denial of service, replay of an older valid ciphertext image, or malicious firmware from calling NVS APIs after boot. Anti-rollback and runtime authorization require separate Secure Boot/anti-rollback and application authorization controls.
22. If hardware flash encryption is also enabled, the NVS HMAC scheme remains a distinct storage-encryption layer. The product must follow the dedicated NVS scheme; do not mark the NVS data partition with the generic `encrypted` flag as a substitute. The NVS partition lookup explicitly rejects a generic encrypted partition in the normal NVS partition path.
23. Wi-Fi stores credentials such as SSID/passphrase in the default NVS partition. On C3, enabling NVS encryption with the HMAC scheme is a direct way to protect those credentials at rest without consuming a separate `nvs_keys` partition, provided the selected eFuse slot and NVS initialization are provisioned correctly.
24. The strongest product policy is a factory-controlled, deterministic eFuse slot assignment, HMAC key-purpose verification, no raw key export, explicit error handling before Wi-Fi starts, encrypted mutable NVS, and a recovery image that preserves the same eFuse slot. Board replacement needs an authenticated credential migration workflow because the HMAC root is device-bound.

## 2. C3 hardware and eFuse facts
| Item | Verified C3 fact |
|---|---|
| HMAC peripheral | `SOC_HMAC_SUPPORTED=1` |
| eFuse key slots | KEY0–KEY5 (six slots) |
| Key block width | 256 bits per block in C3 eFuse table |
| HMAC key purpose | `ESP_EFUSE_KEY_PURPOSE_HMAC_UP` = 8 |
| Default NVS HMAC key ID | `-1` (must be configured) |
| Valid HMAC key IDs | 0–5 |
| Default NVS protection choice when HMAC exists | HMAC peripheral |
| Separate `nvs_keys` partition required for HMAC scheme | No |

The key ID selects an eFuse key block; it is not the same as the HMAC engine's output or an NVS namespace. Reserve the chosen slot in the manufacturing eFuse allocation sheet so another security feature cannot consume it.

## 3. First-boot HMAC provisioning state machine
### State A — slot is blank / purpose not HMAC_UP
1. Validate the configured key ID is 0–5.
2. Confirm the block is available for key programming and not already assigned to another security purpose.
3. Enable the bootloader random source and generate a 32-byte secret.
4. Burn it into KEY0–KEY5 with purpose HMAC_UP.
5. Clear the temporary source buffer.
6. Derive the E-key and T-key from separate fixed seed inputs using the HMAC peripheral.
7. Initialize the encrypted NVS partition.

### State B — slot already contains HMAC_UP
1. Do not generate or burn a replacement key.
2. Derive the same E-key/T-key pair from the existing eFuse secret.
3. Initialize the NVS partition using the derived security configuration.

### State C — slot contains a different purpose or cannot be programmed
- Return a distinct provisioning error.
- Do not silently pick a different key slot.
- Do not erase the NVS partition as a recovery shortcut.
- Stop credential-dependent services and report a provisioning fault without exposing key material.

## 4. XTS-AES data-unit and RAM behavior
Encrypted NVS treats each 32-byte entry as one XTS data unit. The data-unit number begins with the relative address inside the NVS partition, not the absolute flash address. This makes the encryption image relocatable as long as the same data-unit-relative layout and key material are preserved.

Write path:
1. Validate the requested length is a multiple of the NVS encryption block size.
2. Allocate a temporary buffer equal to the complete write length.
3. Copy plaintext from the caller's buffer.
4. Encrypt each entry-sized block with an address-derived data-unit value.
5. Write ciphertext to the underlying partition.
6. Free the temporary buffer.

Budget transient memory as at least the write length plus allocator alignment/metadata, in addition to NVS page cache/hash lists, driver state and caller buffers. Large writes should be bounded; the NVS API is optimized for entries and small blobs, not bulk logging.

## 5. Secret lifecycle and zeroization review
Verified upstream behavior:
- HMAC key bytes are generated into a 32-byte local buffer and the source explicitly clears that buffer after successful eFuse programming.
- HMAC key bytes are not read into normal application RAM by the provider; the HMAC peripheral derives E/T outputs.
- XTS context destruction frees/wipes AES round-key context state.
- The caller-visible `nvs_sec_cfg_t` contains derived E-key/T-key arrays.

Hardening requirements for product integration:
- Keep `nvs_sec_cfg_t` local to the smallest initialization scope.
- Do not log, serialize or include the struct in crash telemetry.
- Explicitly zero the structure after secure init has consumed/copied its keys, after confirming no API retains the pointer.
- Avoid long-lived copies in global/static structures.
- Keep heap/core dumps and debug memory inspection restricted because they can expose derived keys.
- Never read back raw eFuse key blocks to verify provisioning; verify purpose/availability through supported metadata APIs and successful encrypted read/write validation.

## 6. Rotation, migration and device replacement
HMAC slot rotation is not a normal password rotation. Because the root key is in eFuse and is one-time programmable, changing the selected slot changes the derived XTS keys.

Safe planned migration concept:
1. Reserve a second, genuinely unused key slot with an approved HMAC_UP purpose.
2. Derive the new XTS key pair under controlled provisioning.
3. Read/decrypt the existing NVS records using the old security configuration.
4. Write a complete new NVS image under the new key scheme to a separate staging partition or other crash-safe migration target.
5. Validate all expected namespaces, keys, versions and CRCs under the new scheme.
6. Atomically switch the active partition/generation only after validation.
7. Preserve the old slot and old image until rollback/field recovery is no longer required.
8. Only then apply any irreversible eFuse read/write restrictions consistent with the product security lifecycle.

Do not attempt in-place key rotation by simply changing `CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID`; existing ciphertext becomes unreadable under the new derived keys.

For RMA/board replacement, decide whether credentials are re-provisioned from an authenticated service or whether a secure migration process transfers application-level plaintext after authorization. Do not clone raw eFuse secrets or publish them in service logs.

## 7. Failure and recovery matrix
| Failure | Expected interpretation | Safe response |
|---|---|---|
| key ID = -1 | Invalid build configuration for HMAC provider | Fail build/configuration review |
| key ID outside 0–5 | Invalid argument | Stop initialization |
| slot empty | First-time provisioning candidate | Burn only under controlled factory procedure |
| slot has HMAC_UP | Existing device root | Derive same keys and continue |
| slot has another purpose | Slot conflict | Stop; do not burn or switch automatically |
| HMAC peripheral calculation fails | Key derivation failure | Stop secure NVS/Wi-Fi initialization |
| NVS ciphertext invalid under derived keys | Wrong key/slot, corrupted data or incompatible image | Preserve evidence; do not auto-erase |
| different key slot selected after update | Derived E/T keys differ | Roll back firmware configuration or perform explicit migration |
| board replaced | eFuse root is device-bound | Authenticated credential re-provisioning/migration |

## 8. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| SEC-50-01 | C3 HMAC capability | Confirm target `SOC_HMAC_SUPPORTED` and key-purpose enum | Build selects intended HMAC scheme |
| SEC-50-02 | Slot config guard | Build with `-1`, out-of-range, and valid 0–5 IDs | Invalid configuration fails before manufacturing |
| SEC-50-03 | First-boot provision | Dedicated sacrificial C3 with blank selected slot | Key burns once, purpose is HMAC_UP, NVS initializes |
| SEC-50-04 | Reboot determinism | Reboot same device and decrypt known NVS test values | Identical derived key behavior across boots |
| SEC-50-05 | Wrong slot negative test | Point test image to a different unused HMAC slot | Existing ciphertext not misreported as valid; no auto-erase |
| SEC-50-06 | Purpose collision | Use a slot allocated for a non-HMAC purpose on sacrificial unit | Explicit conflict error; no destructive fallback |
| SEC-50-07 | NVS credential at-rest | Store test SSID/passphrase then inspect permitted flash image | Plaintext credential absent from encrypted NVS entry data |
| SEC-50-08 | XTS relative-address check | Generate encrypted image and relocate using same partition-relative layout | Image decrypts only with same key and relative layout |
| SEC-50-09 | Heap peak | Sweep encrypted write sizes and compare heap delta | Temporary allocation cost and max write size quantified |
| SEC-50-10 | Secret lifecycle | Review map/dumps and zeroize `nvs_sec_cfg_t` after init | No derived keys in logs, persistent state or public artifacts |
| SEC-50-11 | Rotation A/B | Migrate from slot A to slot B through staging partition | Old/new images remain recoverable through full power-cut matrix |
| SEC-50-12 | Board replacement | Re-provision credentials on a new C3 with distinct eFuse root | Service workflow is authenticated and does not clone secrets |

## 9. Measurement and manufacturing contract
Record chip revision, ESP-IDF commit, generated sdkconfig, `SOC_HMAC_SUPPORTED`, selected NVS protection scheme, selected eFuse key ID, slot purpose, write/read disable status, flash encryption and Secure Boot state, NVS partition label/offset/size, NVS initialization errors, HMAC peripheral status and the firmware build ID.

Never record raw HMAC key bytes, derived E/T keys, Wi-Fi passphrases or other credentials. Store only nonsecret slot ID, purpose, provisioned boolean, firmware/config schema version and a manufacturing audit reference. Keep per-device key provisioning state in access-controlled manufacturing records.

## 10. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 C3 SoC/eFuse definitions, NVS security-provider implementation, XTS partition wrapper and official NVS encryption documentation only.
- No raw eFuse contents, HMAC key, derived XTS keys, Wi-Fi credentials or user secrets accessed.
- No eFuse was burned, no key slot was selected for a live device and no encryption configuration was changed.
- No THERMION production key provisioning, credential confidentiality or RMA flow is claimed as tested.
- Actual chip eFuse purpose/state, selected key ID, NVS config and flash image remain unverified.
- Never place raw keys, flash dumps containing secrets or full-RAM core dumps in public GitHub. Publish only nonsecret schemas and synthetic test evidence.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/efuse/esp32c3/include/esp_efuse_chip.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/efuse/esp32c3/esp_efuse_table.csv
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_sec_provider/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_sec_provider/nvs_sec_provider.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_sec_provider/include/nvs_sec_provider.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_encrypted_partition.cpp
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_partition_lookup.cpp
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/src/nvs_api.cpp
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/nvs_flash/include/nvs_flash.h
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/storage/nvs_encryption.rst

## 12. Conclusion
ESP32-C3 has a hardware HMAC engine and six 256-bit eFuse key slots. ESP-IDF v6.1.1 defaults NVS key protection to HMAC on this target, but the HMAC key ID defaults to the invalid sentinel -1 and must be provisioned explicitly. A blank slot is burned once with HMAC_UP purpose; separate seed HMACs derive E/T XTS keys at runtime, eliminating a flash `nvs_keys` partition. This is device-bound at-rest protection, not firmware authenticity or erase/rollback protection. Key-slot changes invalidate old ciphertext; plan rotation as a staged data migration, not a configuration toggle. Preserve the selected slot across firmware updates, keep derived key structs out of logs/dumps and never erase NVS automatically after a key mismatch.