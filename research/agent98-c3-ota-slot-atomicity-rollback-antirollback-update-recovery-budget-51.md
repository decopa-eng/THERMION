# Agent 98 — ESP32-C3 OTA Slot Atomicity, Rollback, Anti-Rollback and Update-Recovery Budget 51
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned `esp_ota_ops.c`, bootloader OTA selection/validation implementation, OTA/partition/bootloader documentation, C3 eFuse capability/field declarations and public OTA API.
Status: application-update and bootloader state machines verified from source; product partition table, rollback Kconfig, Secure Boot/eFuse provisioning, transport implementation and power-cut testing remain open.

## 1. Executive findings
1. ESP-IDF OTA is a two-phase process: write/validate an inactive application image, then change the boot selector in the separate `otadata` partition. A completed `esp_ota_write()` is not a boot-slot switch; `esp_ota_end()` validates the staged image; `esp_ota_set_boot_partition()` performs the selector update.
2. The standard OTA partition layout requires at least two app slots (`ota_0` and `ota_1`) plus an `otadata` data partition of 0x2000 bytes. Bootloader code reads two selector entries from separate 4 KiB sectors, one at offset zero and the other at the next sector. The selector entry carries `ota_seq`, `ota_state` and a CRC32 over `ota_seq`.
3. The selector is redundant by design. `esp_ota_set_boot_partition()` writes the inactive `otadata` sector: it erases that sector, prepares the new sequence/state/CRC, then writes the selector entry. The currently active selector in the other sector remains intact during that update. Bootloader validity checks reject erased, invalid/aborted or CRC-mismatched entries and choose the highest valid sequence.
4. This sector alternation protects boot selection against a power cut during the `otadata` rewrite, but it does not make application-image writing atomic. The inactive image slot is erased/written separately; until its image is complete and verified, `otadata` continues selecting the prior app.
5. `esp_ota_begin()` rejects targeting the currently running app partition and rejects a factory partition as the staging target. It checks for conflicting OTA operations, creates an OTA operation handle, and erases either the whole selected partition for unknown/zero image size or the image-size-rounded erase range. Use the exact partition size and image length; `OTA_SIZE_UNKNOWN` can erase the entire slot.
6. With app rollback enabled, `esp_ota_begin()` and `esp_ota_resume()` refuse to overwrite an app slot while the currently running image remains `ESP_OTA_IMG_PENDING_VERIFY`. This prevents a newly booted but unconfirmed image from overwriting the only rollback target.
7. With rollback enabled, `esp_ota_begin()` also invalidates the inactive `otadata` selector sector before download proceeds. The implementation erases the inactive selector slot, ensuring that an old sequence record cannot accidentally select the image slot currently being rewritten.
8. `esp_ota_write()` validates the first application-image byte against `ESP_IMAGE_HEADER_MAGIC` (0xE9), then writes sequential chunks. When flash encryption is enabled, writes are aligned to 16 bytes: partial bytes are buffered and padded/flushed in a full 16-byte unit. Callers must use `esp_ota_end()` to flush any final partial buffer.
9. `esp_ota_end()` requires at least one byte written, flushes a pending 16-byte partial block when needed, verifies the complete image through `esp_image_verify(ESP_IMAGE_VERIFY, ...)`, and only then returns success. A valid image is not automatically selected for boot; the caller must explicitly call `esp_ota_set_boot_partition()` after successful end.
10. Image verification is broader than the first-byte magic check. The image verifier checks image/segment structure and checksum/hash; when Secure Boot/signature validation is configured it also validates the signature. Product policy must distinguish structural image validity from cryptographic authenticity.
11. The `otadata` state machine has six meaningful values: `UNDEFINED`, `NEW`, `PENDING_VERIFY`, `VALID`, `INVALID` and `ABORTED`. Without `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`, the `NEW`/`PENDING_VERIFY` confirmation workflow is not active by default; the API documentation explicitly says the rollback option is disabled by default and confirmation functions are optional in that mode.
12. With rollback enabled, `esp_ota_set_boot_partition()` writes `NEW` for the new app. On the first boot, the bootloader changes `NEW` to `PENDING_VERIFY` in `otadata` before handing control to the application. The application must run diagnostics and call `esp_ota_mark_app_valid_cancel_rollback()` to move to `VALID`.
13. If the pending image resets, crashes, loses power or otherwise reboots before confirmation, the next bootloader pass changes `PENDING_VERIFY` to `ABORTED`. `ABORTED` is not bootable, so the prior valid OTA slot is selected. This gives the new image one unconfirmed boot attempt; a reboot during a long self-test is a rollback event.
14. The application should confirm only after critical functionality is demonstrably operational. Confirmation too early removes the automatic rollback protection before sensors, control loop, storage, watchdog, network recovery and output-safe behavior have passed their minimum acceptance checks.
15. `esp_ota_mark_app_invalid_rollback()` marks the active slot invalid only if another suitable rollback image exists. If no eligible older app remains, it returns `ESP_ERR_OTA_ROLLBACK_FAILED`; do not assume the API can always recover to a factory image.
16. The rollback API's `mark_app_invalid_rollback_and_reboot()` restarts only after the invalid-state write succeeds. If the write fails, the function returns the error rather than claiming a completed rollback. The caller must keep actuator outputs safe while handling the error.
17. OTA anti-rollback is separate from application rollback. `CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK` makes bootloader selection compare each image's `secure_version` with the eFuse secure-version floor. A candidate below the eFuse floor is excluded even if its `otadata` sequence is newest and its image is otherwise valid.
18. Anti-rollback updates the irreversible eFuse secure-version floor only after the running app is marked `VALID` (or the bootloader sees a valid image in the relevant boot-selection path). This ordering preserves a window for fallback before confirmation, but after the floor advances, an older image with a lower security version is no longer eligible.
19. Rollback and anti-rollback can coexist only when the fallback image's security version is equal to or greater than the eFuse floor. Anti-rollback deliberately prevents reverting to a vulnerable lower-security-version image; it may therefore remove the previous slot as a fallback after a security-version increase.
20. C3's eFuse table defines a 16-bit `SECURE_VERSION` field. The OTA guide states anti-rollback update opportunities are limited by the number of bits in the target's secure-version field; plan security-version increments as a finite lifecycle resource, not an unlimited software counter.
21. `esp_ota_set_boot_partition()` checks anti-rollback before switching. If the target image has a `secure_version` below the eFuse floor, the implementation erases that candidate partition and returns `ESP_ERR_OTA_SMALL_SEC_VER`. The candidate is not merely left unselected; this destructive behavior must be understood by update orchestration.
22. OTA image signature verification and Secure Boot are separable configurations. ESP-IDF supports signed OTA verification without hardware Secure Boot through the signed-app-on-update options, but this is not equivalent to authenticating every boot path with hardware Secure Boot. Product threat model must specify both update-time verification and boot-time enforcement.
23. OTA can also stage a partition-table image or bootloader image through the generalized OTA operations. These are materially higher-risk than app-slot OTA: the code temporarily disables dangerous-write protection for bootloader/partition-table writes and restores bootloader offset bookkeeping later. Production application updates should normally target only the inactive app slot, not bootloader/partition table.
24. The `otadata` partition itself must be at least 0x2000 bytes. The bootloader explicitly rejects a smaller partition because it cannot read the two selector sectors. A 4 KiB `otadata` partition is not a valid redundancy configuration.
25. The bootloader watchdog is enabled by default and RTC WDT is re-enabled during bootloader execution. The documented default timeout is 9 seconds from bootloader enable until the user's main function starts. Secure image verification, flash activity or a slow boot path must be tested against the actual configured bootloader WDT timeout.
26. The default bootloader maximum size for C3 is 64 KiB, with a partition-table offset constraint. Secure Boot adds a fixed verification buffer/signature sector requirement; logging and enabled bootloader features can push the image over the reserved boundary and prevent boot. Monitor the bootloader binary size after enabling rollback, anti-rollback and security options.
27. The bootloader's factory fallback is not universally available. Anti-rollback mode documentation explicitly excludes factory and test partitions and expects two OTA app partitions. Do not assume a factory partition can rescue an anti-rollback configuration.
28. `esp_ota_resume()` restores an OTA operation context at a caller-specified offset, but this is not a complete network-download resume protocol. The caller must verify the already-written prefix, server object identity/version, byte range, total image size, erase progress and integrity before resuming. A stale or mismatched HTTP range must never be appended to an existing image.
29. A secure update client should inspect the candidate's `esp_app_desc.secure_version` as early as possible and reject a downgrade before erasing/downloading the full image. ESP-IDF's OTA guide recommends reading the first package metadata and checking `esp_efuse_check_secure_version()` to avoid unnecessary erase/download.
30. The recommended THERMION deployment path is: authenticate the update source and signed image; validate target chip/revision and secure_version; write only inactive OTA app slot; verify complete image; update redundant `otadata`; boot candidate once in `PENDING_VERIFY`; run bounded non-actuating diagnostics; confirm `VALID`; then enable actuator control only after fresh sensor/independent safety checks. Do not mark the image valid merely because `app_main()` started.

## 2. OTA partition and metadata layout
| Partition | Required role |
|---|---|
| `ota_0` | App slot A |
| `ota_1` | App slot B |
| `otadata` | Two redundant 4 KiB boot-selection sectors; total 0x2000 bytes |
| Optional `factory` | Factory app only when compatible with selected anti-rollback scheme |

`esp_ota_select_entry_t` contains:
- `ota_seq`: monotonic selector sequence used to map to an OTA slot.
- `ota_state`: bootability/rollback state.
- `crc`: CRC32 of `ota_seq` only.

Boot slot mapping: `slot = (ota_seq - 1) % ota_app_count`. When two selector records are valid, bootloader selects the one with the newer sequence, subject to state validity and anti-rollback validation.

## 3. OTA state machine
| State | Bootloader selection behavior |
|---|---|
| `UNDEFINED` | Bootable; legacy/non-rollback state |
| `NEW` | Bootable once when rollback enabled; bootloader converts it to `PENDING_VERIFY` |
| `PENDING_VERIFY` | On next boot after an unconfirmed run, converted to `ABORTED` |
| `VALID` | Bootable without confirmation restriction |
| `INVALID` | Not bootable |
| `ABORTED` | Not bootable |

Required first-boot control sequence when rollback is enabled:
1. Read running partition state using `esp_ota_get_state_partition()`.
2. If state is `PENDING_VERIFY`, do not start another OTA operation or overwrite the rollback target.
3. Run a bounded self-test without enabling the heater/power stage.
4. Verify sensor communications, fresh measurements, persistent config schema/CRC, control task/timer startup, watchdog progress and output-off state.
5. Call `esp_ota_mark_app_valid_cancel_rollback()` only after all mandatory checks pass.
6. If a mandatory test fails, call `esp_ota_mark_app_invalid_rollback_and_reboot()` and confirm the return value.
7. If rollback cannot be performed, remain in a safe output-disabled recovery mode and report the fault.

## 4. Power-loss and reset boundary matrix
| Failure point | Expected boot selection |
|---|---|
| Power loss while erasing/writing inactive app slot | Prior active selector still points to the previous app |
| Candidate image partially written | Candidate fails image verification and is never selected by a correct update flow |
| Power loss after `esp_ota_end()` but before boot selector update | Previous app remains selected |
| Power loss while inactive `otadata` sector is erased/written | Other valid selector sector remains available |
| Candidate booted as `PENDING_VERIFY`, then reset before confirmation | Bootloader marks candidate `ABORTED`; falls back to prior eligible image |
| Candidate self-test fails and invalid marker write succeeds | Candidate excluded; previous eligible image booted |
| Candidate marked `VALID`, then later reset | Candidate remains selected; automatic rollback window is closed |
| Anti-rollback floor advances above previous image secure_version | Previous image is no longer eligible, even if its selector record is valid |

The OTA data sector redundancy protects selection metadata, not arbitrary application-level state migration. If a new firmware changes NVS schema, persist a backward-compatible migration plan before committing the new image as VALID.

## 5. Security verification layers
| Layer | Question it answers |
|---|---|
| Image structure/checksum | Is the image structurally complete and internally consistent? |
| Secure Boot signature | Is the image signed by a trusted signing key for boot-time enforcement? |
| Signed-on-update validation | Is the downloaded image signed correctly at update time, even without hardware Secure Boot? |
| `secure_version` anti-rollback | Is the candidate at or above the device's irreversible minimum security version? |
| OTA rollback state | Has the new application completed its first-boot health confirmation? |
| Transport authentication | Did the update bytes come from the intended authenticated endpoint? |

These layers are complementary. TLS alone does not replace image signature validation; image signature does not replace anti-rollback; anti-rollback does not prove the new control software has passed its self-test.

## 6. C3 bootloader constraints
- Bootloader watchdog default: RTC WDT enabled with 9,000 ms timeout.
- Bootloader binary maximum: 64 KiB (0x10000) for C3 per the ESP-IDF bootloader guide.
- OTA metadata: 8 KiB total, two 4 KiB sectors.
- C3 eFuse secure-version field: 16 bits.
- Secure Boot V2 RSA support is declared by the C3 SoC capability header.
- Anti-rollback mode disallows factory and test app partitions per the OTA guide.

Security-version advancement is irreversible. Reserve a finite version budget and group multiple app changes into one security-version increment only according to a documented vulnerability policy. Never increment for ordinary feature releases merely to create a monotonic build number.

## 7. Resumable download and staging policy
`esp_ota_resume()` is an OTA storage API, not a transport protocol. A safe resume journal must bind at least:
- Firmware version/build ID and signed image digest.
- Total image length and target partition identity.
- Last fully persisted offset and erase-sector progress.
- Server object identity (ETag or signed manifest identity).
- Verified prefix hash/checkpoint state.
- Firmware secure_version and chip target/revision constraints.

On resume, revalidate the manifest and server object identity, confirm the target slot is still inactive, then re-establish the exact expected offset. If any mismatch exists, abort and restart from a clean inactive slot; do not concatenate potentially different image versions.

## 8. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| OTA-51-01 | Partition geometry | Inspect final CSV and bootloader parser | Two OTA apps + 0x2000 `otadata`; no overlaps |
| OTA-51-02 | Selector power-cut matrix | Cut power during inactive `otadata` erase/write | At least one valid old/new selector remains and bootloader chooses a valid app |
| OTA-51-03 | Image write interruption | Cut power at erase, chunk write, final partial 16-byte flush | Old app remains bootable; incomplete candidate never selected |
| OTA-51-04 | Image validation | Corrupt header, segment, checksum/hash and signature separately | `esp_ota_end()` rejects malformed/unauthenticated image per configured security profile |
| OTA-51-05 | Pending first boot reset | Reset at several points before confirmation | Bootloader marks candidate ABORTED and returns to prior eligible image |
| OTA-51-06 | Self-test gating | Fault inject sensor, storage, timer, watchdog and control initialization | Candidate never marked VALID on failed mandatory checks |
| OTA-51-07 | Rollback-target protection | Attempt new OTA while running PENDING_VERIFY | `ESP_ERR_OTA_ROLLBACK_INVALID_STATE`; rollback slot preserved |
| OTA-51-08 | Anti-rollback downgrade | Candidate secure_version below/equal/above eFuse floor | Below-floor image is rejected before full download where possible and cannot boot |
| OTA-51-09 | Anti-rollback compatibility | Advance floor and inspect prior slot eligibility | Fallback only to image at or above new eFuse floor |
| OTA-51-10 | Resume mismatch | Change ETag/image identity/offset between sessions | Resume rejected or full download restarted; no mixed image |
| OTA-51-11 | Bootloader WDT/size | Enable rollback, anti-rollback and signature checks; stress boot | Bootloader remains under watchdog deadline and within 64 KiB size limit |
| OTA-51-12 | NVS schema migration | Power cut before/after migration and before VALID confirmation | Previous firmware can still read or safely ignore migrated state |

## 9. Measurement contract
Record exact C3 silicon revision, ESP-IDF commit, generated `sdkconfig`, partition CSV/table hash, OTA app count, `otadata` size/offset, rollback/anti-rollback settings, Secure Boot and flash encryption state, signing-key digest slots/revocation state, secure_version eFuse value, bootloader binary size, bootloader WDT timeout and image build ID.

Measure erase/write throughput, image verification duration, SHA/signature verification cost, `otadata` rewrite duration, reset-to-image-entry time, first-boot self-test duration, time to VALID confirmation, rollback success rate, watchdog reset reasons, flash bytes erased/written, cache-off intervals, RAM high-water and post-migration NVS compatibility.

Run fault injection across every update phase, including weak supply, Wi-Fi loss, server range mismatch, NVS full/CRC failure, sensor disconnected, watchdog expiry and repeated reboot loops. Capture only synthetic/redacted firmware metadata in public CI evidence; never publish device secrets, keys or full-RAM dumps.

## 10. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 OTA API, bootloader selector/anti-rollback implementation, C3 eFuse capability table and official OTA/bootloader/partition documentation only.
- No proprietary firmware, signing private key, raw eFuse secret, customer credentials or device dump copied.
- No OTA, rollback, anti-rollback, Secure Boot, partition or watchdog configuration changed.
- No THERMION OTA recovery, update timing, signature validation or rollback result claimed as tested.
- Actual final partition table, generated sdkconfig, Secure Boot/eFuse state and power-cut tests remain open.
- Do not automatically erase the only valid application or NVS data partition after an update/key mismatch; preserve recovery paths and fail with outputs disabled.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/esp_ota_ops.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/app_update/include/esp_ota_ops.h
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/bootloader_utility.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/bootloader_common_loader.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/src/esp_image_format.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/bootloader_support/include/esp_flash_partitions.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/efuse/esp32c3/esp_efuse_table.csv
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/ota.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/partition-tables.rst
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/bootloader.rst

## 12. Conclusion
ESP-IDF OTA separates app-image staging from boot selection. The inactive image is erased/written and completely verified before the redundant two-sector `otadata` selector is rewritten. With rollback enabled, the new image is booted once as PENDING_VERIFY and must pass bounded diagnostics before VALID confirmation; a reset before confirmation makes it ABORTED and restores the previous eligible image. Anti-rollback is an independent irreversible eFuse floor: once raised, lower-security-version fallback images are no longer bootable. For THERMION, the essential unresolved evidence is the actual partition table/configuration and power-cut/first-boot fault matrix; never equate a successful download with a safe, confirmed firmware deployment.