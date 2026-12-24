# Agent 98 — ESP32-C3 Secure Boot v2, Image Verification, OTA Rollback and Anti-Rollback Budget 39
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned C3 SoC capabilities, bootloader Kconfig and selection algorithm, Secure Boot v2 implementation, RSA verifier, OTA lifecycle/API and official security/OTA documentation.
Status: SDK security state machine and physical constraints verified; actual module ECO revision, eFuse provisioning state, partition table, signing-key custody and runtime boot/OTA measurements remain open.

## 1. Executive findings
1. ESP32-C3 Secure Boot v2 is supported only from silicon revision v0.3 (ECO3). The bootloader Kconfig explicitly prevents enabling Secure Boot on C3 when the configured minimum revision is below ECO3. `SOC_SECURE_BOOT_V2_RSA=1` and `SOC_EFUSE_SECURE_BOOT_KEY_DIGESTS=3` are present in the C3 SoC capability header.
2. The production Secure Boot v2 scheme for C3 is RSA-3072 / RSA-PSS with SHA-256. The C3 Kconfig warns that ECDSA-based Secure Boot v2 is not functional for certain input vectors on this SoC and is not offered by default; force-enabling it requires the explicitly insecure configuration and is not recommended. Do not select ECDSA as a code-size or speed experiment.
3. C3 has three secure-boot public-key digest slots and hardware key-revocation support. This enables a controlled signing-key rotation, but each eFuse digest/revocation change is a one-way provisioning decision. The image can carry multiple signature blocks; the verifier accepts a trusted block only when its public-key digest matches an eFuse trust digest and its signature validates.
4. Secure Boot v2 authenticates the second-stage bootloader and each application image. The ROM verifies the signed second-stage bootloader before executing it; the bootloader verifies the selected application before loading it. The official guide also states that application images are verified on OTA update and that an invalid selected OTA image causes the bootloader to search for another correctly signed app.
5. Secure Boot v2 signature blocks consume a dedicated 4 KiB flash sector and are appended to images. The signed application is secure-padded to the flash MMU page boundary before signing; the default MMU page size is 64 KiB. With normal settings, an app partition must be 64 KiB-aligned and trailing bytes before the next mapped page must remain erased. This can create nearly one 64 KiB page of padding plus the 4 KiB signature block on top of the unsigned image length.
6. This image-footprint overhead is not dead weight: secure padding ensures that only verified image contents are mapped into the internal address space. Disabling it via `SECURE_BOOT_ALLOW_SHORT_APP_PARTITION` is an insecure/legacy compatibility option that relaxes the anti-appended-data boundary; do not use it for a size optimization.
7. `SECURE_BOOT` defaults off. `BOOTLOADER_APP_ROLLBACK_ENABLE` defaults off and `BOOTLOADER_APP_ANTI_ROLLBACK` defaults off. When a production build enables Secure Boot, signed app binaries are enabled by default in the build flow unless signing is deliberately delegated to an external signing process. A source-tree build without the required signing/provisioning plan is not a deployable Secure Boot product.
8. Application rollback is a boot-state machine, not an automatic recovery guarantee. The first boot of a newly selected OTA app changes `NEW` to `PENDING_VERIFY`. The application must run self-tests and call `esp_ota_mark_app_valid_cancel_rollback()` only after success. On an unexpected reboot before confirmation, the bootloader changes `PENDING_VERIFY` to `ABORTED` and selects another bootable image. A watchdog reset or power loss during first boot therefore intentionally causes rollback.
9. `esp_ota_mark_app_invalid_rollback_and_reboot()` marks the candidate invalid and restarts only if a valid fallback exists. `esp_ota_check_rollback_is_possible()` checks the alternate OTA slot and, when applicable, its image validity and secure-version eligibility. If there is no suitable fallback, the API returns `ESP_ERR_OTA_ROLLBACK_FAILED`; it does not magically restore an image.
10. Anti-rollback is enabled only together with application rollback. On C3 the secure-version eFuse field defaults to 16 bits. It is a monotonic unary counter encoded as the number of set eFuse bits; each increase consumes irreversible eFuse capacity. There are at most 16 secure-version increments with the default field size, not an unlimited firmware release counter.
11. Anti-rollback imposes a partition-table restriction: only `ota_0` and `ota_1` app slots are supported; factory and test app partitions are not supported by this scheme. The bootloader Kconfig explicitly requires an `ota_0 + ota_1` layout without a factory partition. Any existing factory fallback plan must be redesigned before enabling anti-rollback.
12. Rollback is possible only between images with the same secure version. After a candidate is confirmed, `esp_ota_mark_app_valid_cancel_rollback()` writes `VALID` to otadata and then advances the eFuse secure version to the running app's version. A previously working image with a lower secure version is then no longer bootable. This is the critical coupling between rollback policy and security-version policy.
13. Therefore ordinary bug-fix releases should normally retain the same `secure_version`; raise it only when the prior security generation must be permanently excluded. Before raising it, ensure the fallback OTA slot contains an image at least as new in security version, or accept that rollback to that slot will be unavailable after confirmation.
14. With anti-rollback enabled, `esp_ota_set_boot_partition()` reads the candidate app descriptor and checks its `secure_version` before setting it bootable. If the candidate is below the eFuse floor, the source erases the entire candidate partition and returns `ESP_ERR_OTA_SMALL_SEC_VER`. A pre-download header check is therefore important to avoid wasting bandwidth and then erasing the downloaded candidate.
15. The bootloader performs the same anti-rollback check during slot selection by reading each OTA image descriptor and comparing its secure version against eFuse. If the active otadata slot points to a lower version, it is not selected. Anti-rollback is not a substitute for signature verification: both image authenticity and version floor must pass.
16. `esp_ota_end()` validates an app/bootloader staging image through `esp_image_verify(ESP_IMAGE_VERIFY, ...)` before it can be finalized. `esp_ota_set_boot_partition()` separately calls `image_validate()` before writing otadata. These are separate validation boundaries; a successful write or `esp_ota_end()` return must not be conflated with boot-slot activation.
17. The C3 RSA OTA verification path computes a digest over the padded image, checks signature-block structure, matches embedded public-key digest to trusted eFuse digest, converts key/signature representations, imports the RSA public key through PSA and executes RSA-PSS verification. The RSA helper dynamically allocates a signature buffer, DER public-key buffer and modulus conversion buffer. This makes OTA final verification a measurable transient RAM/CPU event, not merely a constant-time metadata check.
18. Secure Boot v2 key slots support rotation, but unused digest slots are revoked by default unless `SECURE_BOOT_ALLOW_UNUSED_DIGEST_SLOTS` is deliberately selected in the insecure options menu. The docs recommend revoking unused slots to prevent an attacker adding a future trust key. Plan rotation before manufacturing; never assume an unused slot remains available after first startup.
19. Aggressive key revocation is separately configurable and can revoke a key as soon as verification with it fails. A revoked slot can never be reused; if all keys are revoked, the device can be permanently bricked. Conservative rotation—keep the old key until bootloader and app have migrated successfully—is the safer operational sequence.
20. Secure Boot/flash-encryption provisioning permanently changes eFuses and can disable JTAG and ROM BASIC by default. Release-mode flash encryption further restricts plaintext serial reflashing and leaves OTA as the normal update path. Treat first-boot provisioning and key custody as a manufacturing security ceremony with recorded evidence, not a routine developer flash command.
21. Secure Boot increases bootloader size and signed image footprint. The bootloader/partition-table offset and OTA slot sizes must be recalculated from the final signed bootloader and app images. An unsigned `.bin` size is not a valid flash-capacity estimate for the production image.
22. For THERMION firmware-size/RAM/CPU optimization, retain all signature verification, secure padding, trust checks and fallback validation. If the cryptographic verification overhead is material, benchmark the actual C3 boot and OTA verification path and optimize unrelated work; do not weaken the signature scheme, remove signed padding or bypass `ESP_IMAGE_VERIFY`.

## 2. ESP32-C3 Secure Boot v2 capability and scheme
Sources:
- `components/soc/esp32c3/include/soc/soc_caps.h`
- `components/bootloader/Kconfig.projbuild`
- `docs/en/security/secure-boot-v2.rst`

Verified C3 capabilities:
- Secure Boot supported from ECO3 / revision 0.3 onward.
- `SOC_SECURE_BOOT_V2_RSA=1`.
- `SOC_EFUSE_SECURE_BOOT_KEY_DIGESTS=3`.
- `SOC_EFUSE_REVOKE_BOOT_KEY_DIGESTS=1`.
- RSA-3072 is the documented C3 Secure Boot v2 scheme.
- ECDSA v2 has a C3-specific hardware limitation and is not offered by default; Kconfig says force-enabling it requires insecure configuration and is not recommended.

The minimum revision is a fleet compatibility promise. Read the actual silicon revision on every deployed/manufacturing/repair unit before raising `CONFIG_ESP32C3_REV_MIN` to ECO3. Do not build an ECO3-only secure bootloader if ECO2 or earlier C3 devices remain in the supported fleet.

## 3. Secure Boot v2 image format and flash-size cost
Signed app image layout:
1. Unsigned image body.
2. Secure padding to the next flash MMU page boundary (64 KiB default).
3. One 4 KiB signature sector containing signature block(s).
4. Remaining bytes up to the next mapped page boundary remain erased under the default anti-appended-data rule.

Secure padding is included in the signed digest. The signature block contains the image signature and public key material; the public-key digest is compared against digest slots stored in eFuse.

Capacity model (default 64 KiB MMU page):
`signed_flash_footprint ≈ align_up(unsigned_image_size, 64 KiB) + 4 KiB signature sector`.

This is a planning formula, not an exact esptool binary-length substitute. Confirm the final signed `.bin`, partition offset/alignment and erased trailing space with the actual build artifact. `SECURE_BOOT_ALLOW_SHORT_APP_PARTITION` relaxes the normal 64 KiB alignment/padding protection and is not accepted as a production size optimization.

## 4. Signature verification and transient resource path
OTA app verification path:
1. `esp_ota_end()` flushes any pending encrypted 16-byte tail.
2. `ota_verify_partition()` calls `esp_image_verify(ESP_IMAGE_VERIFY, ...)` for application and bootloader images.
3. The Secure Boot v2 verification code hashes the padded image contents (SHA-256 for C3 RSA) and maps/reads the appended signature block.
4. The verifier checks signature block magic/CRC and hashes the embedded public key.
5. It compares the key digest against trusted eFuse digest slots.
6. The RSA implementation constructs a DER public key, imports it through PSA and verifies RSA-PSS over the image digest.
7. Only after image validation succeeds can the OTA flow complete; `esp_ota_set_boot_partition()` performs its own image validation again before updating otadata.

RAM implications:
- The RSA helper allocates signature bytes, a maximum DER public-key buffer and a modulus conversion buffer dynamically.
- PSA key import and cryptographic implementation have additional transient internal allocations not fully quantified by the source excerpt.
- Image hashing reads the entire padded image; flash read/cache activity and watchdog/boot-time budget must be measured separately from the RSA primitive itself.
- Do not assume the TLS handshake peak and OTA signature peak are concurrent unless the application runs them concurrently; measure the actual phase overlap.

Required diagnostic capture: total free heap, internal 8-bit largest block, DMA/internal largest block, task stack high-water, time for image hash, time for RSA verification, number of candidate keys examined, and full `esp_ota_end()`/`esp_ota_set_boot_partition()` duration. Use diagnostic instrumentation only in a separate build.

## 5. Rollback state machine
With `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`:
| State | Meaning / transition |
|---|---|
| `NEW` | `esp_ota_set_boot_partition()` marks the candidate as new and bootable |
| `PENDING_VERIFY` | Bootloader selects it for first boot and writes this state to otadata |
| `VALID` | Application confirms successful self-test using `esp_ota_mark_app_valid_cancel_rollback()` |
| `INVALID` | Application explicitly rejects the candidate |
| `ABORTED` | Reboot/power loss/watchdog before confirmation; bootloader refuses another attempt |

Required app behavior:
- At startup, query `esp_ota_get_state_partition()` for the running OTA slot.
- If `PENDING_VERIFY`, run a bounded self-test before declaring the image valid.
- Test essential configuration load, sensor readings, control-loop startup, output inhibit/safe default, watchdog operation, storage access, network/update recovery and any required independent safety monitor.
- Only then call `esp_ota_mark_app_valid_cancel_rollback()`.
- On failure, call `esp_ota_mark_app_invalid_rollback_and_reboot()` and handle `ESP_ERR_OTA_ROLLBACK_FAILED` as a recovery condition; do not feed a false success signal.

Keep the first-boot self-test short and bounded. A power loss or watchdog reset before confirmation intentionally aborts the candidate, so lengthy first-boot migration or network-only health checks increase rollback probability.

## 6. Anti-rollback and the C3 16-bit eFuse budget
With `CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK=y`:
- It depends on `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`.
- C3 uses the default 16-bit secure-version eFuse field unless configured smaller.
- The eFuse stores a monotonic unary count (number of set bits). Updates cannot decrement it.
- At most 16 security-version advances are available with a 16-bit field.
- Factory and test app partitions are unsupported; the table must use only `ota_0` and `ota_1`.
- Bootloader slot selection rejects apps whose `esp_app_desc.secure_version` is lower than the eFuse floor.

Rollback interaction:
- An OTA fallback slot with a lower secure version can be used before the eFuse floor advances.
- Confirmation of a higher secure-version image advances eFuse; the lower-version fallback is then no longer bootable.
- Thus rollback and anti-rollback are not independent toggles. Preserve same `secure_version` for routine releases and advance it only when intentionally revoking the old security generation.

Before enabling anti-rollback, construct a release matrix containing current image, candidate image, fallback image, their `secure_version` values, current eFuse count and expected post-confirmation eFuse count. Include all interrupted OTA and power-loss cases.

## 7. Candidate admission and download policy
`esp_ota_set_boot_partition()` first validates the image, then checks anti-rollback secure version. If the candidate version is below the eFuse floor, the source erases the candidate partition and returns `ESP_ERR_OTA_SMALL_SEC_VER`.

The OTA guide recommends reading `esp_app_desc.secure_version` from the first downloaded package data and checking it against `esp_efuse_check_secure_version()` before starting a full download/erase. Implement this as an admission check, not a replacement for the final image/signature verification.

Do not allow remote metadata to override the secure version embedded in the signed image. The trusted descriptor must come from the signed candidate image bytes and the final `esp_image_verify()` must still be performed.

## 8. Secure key provisioning, rotation and revocation
C3 supports three public-key digest slots and revocation bits. Safe rotation plan:
1. Generate and protect the production RSA signing private key offline; never store it in the firmware repository or device.
2. Provision the initial trusted digest and record its eFuse/key-purpose/read/write-protection state.
3. Keep at least one tested recovery signing path until both bootloader and app have migrated.
4. Add the next trusted key only through a planned signed bootloader/app migration.
5. Verify successful boot and OTA acceptance with the new key before revoking the old key.
6. Revoke unused slots unless a documented future key-rotation plan requires retaining them.
7. Never enable aggressive revocation without a failure-mode analysis and multi-key recovery test.

Key revocation is permanent. Aggressive revocation can revoke a key after verification failure; if all trusted keys are revoked, the product may be permanently unable to boot. Record all eFuse programming operations and verify read-back before final release.

## 9. Secure boot, flash encryption and recovery boundaries
- Secure Boot authenticates executable bootloader/app images; flash encryption protects confidentiality of flash contents. They solve different threats.
- Signed OTA is still required after Secure Boot is enabled; new images must be signed by a key whose digest is trusted in eFuse.
- Release-mode flash encryption restricts plaintext serial reflashing; OTA becomes the normal app update path.
- Secure Boot/flash-encryption activation can permanently disable JTAG and ROM BASIC by default; debug and recovery policy must be decided before first provisioning.
- Do not expose a hidden unsigned recovery image, insecure bootloader, plaintext app partition or writable trust-root mechanism as a recovery shortcut.
- Preserve OTA data partition redundancy and verify boot-selection metadata update behavior across power failure.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| SEC-39-01 | C3 revision admission | Read eFuse silicon revision across all boards and stock | All supported devices meet ECO3 minimum before Secure Boot v2 |
| SEC-39-02 | Signed image capacity | Build final RSA-signed app and bootloader; inspect map/bin/partition table | Slots cover secure padding + signature + future growth |
| SEC-39-03 | Signature verification timing | GPIO/cycle trace boot hash + RSA verify + OTA verify | p50/p95/p99/max measured; watchdog and boot-time margins pass |
| SEC-39-04 | OTA candidate validation | Corrupt signature, key digest, image body, CRC and padding | No invalid image becomes bootable |
| SEC-39-05 | Key rotation | Test current + next key signature blocks and eFuse slot mapping | Both staged images boot; planned old-key revoke remains recoverable |
| SEC-39-06 | Rollback power failure | Cut/reset during first boot before valid confirmation | Candidate becomes ABORTED and valid fallback boots |
| SEC-39-07 | Rollback explicit failure | Fail self-test and mark invalid | Fallback boots; missing fallback returns explicit failure |
| SEC-39-08 | Anti-rollback release matrix | Test same and lower/higher secure_version candidates | Lower version rejected; intended same-version fallback remains bootable |
| SEC-39-09 | eFuse budget accounting | Simulate then verify real unary counter plan | No accidental counter consumption; remaining increments documented |
| SEC-39-10 | Partition layout admission | Build ota_0/ota_1 only layout under anti-rollback | No factory/test dependency; all recovery flows work |
| SEC-39-11 | First-boot self-test | Fault injection for sensor, storage, watchdog, config and output state | Only fully operable firmware marked VALID |
| SEC-39-12 | Power-fail otadata update | Interrupt each otadata redundant-sector write state | At least one valid boot-selection record remains |

## 11. Measurement and acceptance contract
Record C3 silicon revision, eFuse secure-boot enable, three key digest slots and revocation bits, read/write protection, flash-encryption mode/counter, ROM download/JTAG policy, bootloader hash/size, partition table hash, signed app size, MMU page size, signature block count, image secure_version, current eFuse secure-version count, otadata entries/CRC/state, fallback slot and its secure_version.

Measure boot ROM time, bootloader signature time, app image hashing time, RSA-PSS verification time, OTA `esp_image_verify` time, `esp_ota_end` duration, `esp_ota_set_boot_partition` duration, transient internal heap/largest block, stack high-water, number of signature blocks checked, boot fallback time, reset reason and recovery result.

Validate with valid/invalid signature, wrong key, revoked key, missing key digest, altered image data, appended data after padded region, wrong secure_version, corrupted otadata copy, reset at every OTA phase, power loss during first boot and OTA, watchdog reset, no viable fallback and key rotation.

## 12. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 C3 SoC capability, bootloader Kconfig/selection, Secure Boot v2/RSA verifier, OTA source and official documentation only.
- No private signing key, vendor binary, customer image or secret eFuse dump copied.
- No eFuse state, signing key, bootloader, OTA slot, partition layout or security configuration modified.
- No THERMION boot-time, RAM or verification performance gain claimed.
- Actual C3 ECO revision, key provisioning, signed binaries, partition layout and failure-injection results remain open.
- Secure Boot, flash encryption, rollback, anti-rollback, signed OTA and hardware thermal protection remain mandatory independent product gates.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader/Kconfig.projbuild
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader/Kconfig.app_rollback
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/bootloader_utility.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/bootloader_common.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/esp_image_format.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/secure_boot_v2/secure_boot.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/secure_boot_v2/secure_boot_signatures_app.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/secure_boot_v2/secure_boot_rsa_signature.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/esp_ota_ops.c
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/ota.rst
12. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/security/secure-boot-v2.rst
13. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/security/flash-encryption.rst

## 14. Conclusion
On ESP32-C3, Secure Boot v2 is an ECO3+ RSA-3072 feature with three eFuse trust slots, a 64 KiB secure-padding boundary and a 4 KiB signature sector. OTA rollback requires first-boot confirmation; anti-rollback consumes a finite 16-bit monotonic eFuse budget and removes factory/test partition support. The crucial policy is to keep routine releases at the same secure version and increment it only when intentionally making older security generations permanently unbootable. Measure the real RSA/hash peak and preserve all signature, padding, fallback and validation gates.