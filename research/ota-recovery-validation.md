# OTA journal validation and first-boot state confirmation

Date: 2026-12-24. Pinned official Panda_Breath source 2b9596864c24d57048f6ae2f8554dceb617c3241; 04.00.00.02 only in this detailed pass. [Structured evidence](ota-recovery-validation-evidence.json). Refines THM-OTA-005 and THM-OTA-006; does not erase earlier observations. No vendor implementation, disassembly, binary, private data or credentials distributed.

## THM-OTA-007 — read-side header and CRC validation

The previously unresolved CRC read path is now identified. A successful exact-size NVS read reaches 0x42011e62, compares numeric magic 0x4f544131 at 0x42011e6c and version 2 at 0x42011e74. It loads the stored 32-bit CRC at blob offset 2280, passes initial zero, blob pointer and 2280 bytes to ROM crc32_le (0x42011e8e, target 0x40000628), compares result at 0x42011e92. Header/version/CRC mismatch and selected read errors converge on 0x42011e40, where memset clears 2288 bytes in RAM and the readiness-related flag is cleared. A distinct NVS not-found path initializes an empty RAM record; subsequent logic handles record and sequence validity. This is not evidence of immediate flash erase. The observed invalidation is software behavior, not a demonstrated safe recovery on physical hardware.

The four-iteration loop span is 2272, stride 568. Together with the two 32-bit header fields and CRC write/read offsets, the inferred contiguous layout is header 8 bytes, record area 2272 bytes, CRC 4 bytes, unresolved tail 4 bytes. The loop base is the blob base, not the first record start; accesses at iteration offset 8 correspond to inferred record offset 0. No field type assumed beyond observed load/store widths.

## THM-OTA-008 — bounded record checks and history consistency

For each nonzero record state, checks include state <= 7, following byte <= 100, and NUL presence within four bounded spans (129, 12, 64, 256 bytes) via ROM memchr. Selected non-state-7 path compares 13 bytes of device identity to the product string, calls additional validators and checks nonzero word pairs and a numerical bound. Do not treat the state-7 bypass of that local comparison as an authentication vulnerability: semantics and all admission paths are not proven. A counter path counts selected nonzero records outside states 6/7; if greater than 1 it clears the readiness-related flag. This supports a history consistency check but does not assign exact labels to every state. No malformed record was injected into the device. See JSON for every local check anchor and unresolved field.

The selected completion path increments a two-word sequence at 0x42012220/24/28 with unsigned carry, stores low/high at 0x4201222c/2e and calls journal writer 0x4201224e. This is stronger evidence of 64-bit sequencing than the earlier size alone; no claim of global monotonicity, anti-replay protection, wrap handling or atomicity with the separately persisted sequence.

## THM-OTA-009 — OTA state query and mark-valid call resolved

At 0x42011cba, a two-argument partition-state query candidate 0x4204881c validates input pointers, uses two OTA metadata candidates and writes a 32-bit result through output pointer at 0x4204889a. Its shape matches public esp_ota_get_state_partition in ESP-IDF v5.3.3. Caller checks successful return and compares states 1 and 2, setting separate flags. The public enum identifies those as PENDING_VERIFY and VALID respectively. Recovery may request the secondary thermal guard at 0x42011e02. This corroborates actual app-level inspection of OTA state, not simply error strings.

Previously unresolved mark-valid call is now located at 0x42012448 -> 0x42048810. This wrapper passes literal true (1) to shared target 0x4204875c; adjacent wrapper 0x42048816 passes false (0). Shared function writes state 2 in one path at 0x420487b2 and state 3 in another at 0x420487e6, with OTA metadata-related helper calls. This matches SDK esp_ota_mark_app_valid_cancel_rollback / esp_ota_mark_app_invalid_rollback_and_reboot wrappers around esp_ota_current_ota_is_workable. The inspected application call checks result at 0x42012450 and stores nonzero error at 0x42012456. Adjacent false wrapper existence does not prove application invokes it. Local first-boot path includes a version comparison and a readiness gate; 2999 comparison constants are present in timing paths, but no guaranteed first-boot deadline or full self-test inventory established.

Sources: [ESP-IDF v5.3.3 OTA operations](https://github.com/espressif/esp-idf/blob/v5.3.3/components/app_update/esp_ota_ops.c), [OTA image state enum](https://github.com/espressif/esp-idf/blob/v5.3.3/components/bootloader_support/include/esp_flash_partitions.h), [ROM symbols](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.ld), [ROM libc symbols](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld). API identity is a strong static inference, not symbol recovery from ELF.

## Independent THERMION acceptance
Propose an independently specified versioned bounded journal, corruption rejection and safe initialization, with explicit interruption tests before and after persistence, boot selection and app confirmation. Require verified physical thermal safety, authenticated firmware and metadata, actual partition layout, bootloader/eFuse configuration and isolated recovery tests. No vendor schema or numeric limits approved as production settings. No physical P0 gate closed. No target operation. GNU C++23/ESP-IDF 6.1.1 unchanged.

**Stage 27 follow-up:** [THM-OTA-010](reset-recovery.md) now locates the selected false-wrapper application call at 0x420123ae. Physical fallback/rollback success remains unproven.

**Stage 116 follow-up:** [OTA journal write order](ota-journal-write-order.md) refines sequence-vs-journal ordering and identifies remaining persistent-commit boundary; no flash operation or atomicity claim.
