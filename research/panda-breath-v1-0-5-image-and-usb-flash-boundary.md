# Stage 142 — Panda Breath V1.0.5 application-image format and USB-flash address boundary

Agent 00 / 2026-12-24. Official source repository: `bigtreetech/Panda_Breath`, pinned repository commit `2b9596864c24d57048f6ae2f8554dceb617c3241`.

## 1. Official V1.0.5 artifact inventory

The official directory `Firmware/1.0.5/` contains exactly:
- `panda_breath_v1.0.5.bin` — 1,176,464 bytes; Git blob SHA-1 `80483ad1f35841b8c7c95ceea85f2ceb532d6612`.
- `readme.txt` — 73 bytes; text: `1.0.5\n\nAdded binding support for P3C based on version 1.0.4 functionality`.

The official GitHub Releases endpoint for this repository returns an empty release list. The V1.0.5 distribution is therefore a repository-hosted single BIN plus short version note in the inspected official tree, not a published multi-file factory-flash package. This statement is scoped to the inspected official repository tree and its Releases endpoint.

## 2. The BIN is an ESP application image, not an opaque arbitrary blob

The first bytes are:

`e9 06 02 2f 38 04 38 40 ee 00 00 00 05 00 03 03 ...`

Decoded fields:
- Image magic: `0xE9`.
- Segment count: `6`.
- SPI mode byte: `0x02` (DIO per ESP image header definition).
- Entry point: `0x40380438`.
- Chip ID field at offset 12: `0x0005`.
- Six segment headers and their data ranges parse cleanly to the end of the image payload.

The six segment load addresses / data lengths are:
| Segment | Load address | Data length |
|---:|---:|---:|
| 0 | `0x3c0e0020` | 222,632 |
| 1 | `0x3fc8da00` | 11,204 |
| 2 | `0x40380000` | 28,284 |
| 3 | `0x42000020` | 886,748 |
| 4 | `0x40386e7c` | 27,472 |
| 5 | `0x50000010` | 4 |

This matches the ESP32-C3 application-image structure documented by Espressif: image header, extended header, segment headers/data and footer. In particular, Espressif documents `0xE9` as the image magic and `esptool --chip esp32c3 image-info build/app.bin` as the supported inspection command. See [ESP32-C3 application image format](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/app_image_format.html) and [ESP32-C3 esptool image format](https://docs.espressif.com/projects/esptool/en/latest/esp32c3/advanced-topics/firmware-image-format.html).

## 3. Correct interpretation of the Copilot 0x8000 observation

There are two different address spaces:
1. A byte offset inside the standalone application BIN.
2. An absolute offset in the ESP32-C3 flash address space.

The BIN's file offset `0x8000` is inside the application-image payload. It is not required to contain an ESP-IDF partition table. Espressif documents the partition table as a separate flash-layout artifact, at default flash offset `0x8000`; its entries describe the offsets of the app and data partitions. See [ESP-IDF partition tables](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/partition-tables.html).

Therefore, seeing application data or strings at file offset `0x8000` is not evidence that the application BIN is malformed or that the partition table is missing from the installed device. Conversely, this application BIN does not supply the separate partition table required to reconstruct the device's complete flash layout.

## 4. Officially documented update method

The official BIGTREETECH Panda Breath guide describes the V1.0.x update path:
- Open the device web UI.
- Open Settings.
- Select Firmware OTA Update.
- Select the `.bin` file.
- Wait for completion; the device restarts automatically.

The same guide lists Restore Factory Settings as a separate action. The repository's V1.0.5 note describes the P3C binding addition; it does not provide a USB flashing command or an absolute flash offset.

This is positive evidence for the supported documented OTA path. It is not proof that USB flashing is impossible; it means the inspected official sources do not publish the required USB flash map.

## 5. Safe conclusion: USB address remains unresolved

Do **not** infer an address from the application image header, its file offset `0x8000`, the ESP32-C3 chip identity, or the common ESP-IDF default layout. A standalone app image must be placed at the active app partition offset from the device's actual partition table. That offset can differ between factory / OTA slots and product build configurations. The official V1.0.5 directory inspected here contains no `bootloader.bin`, `partitions.bin`, merged factory image, or USB-flash manifest.

Accordingly:
- **Supported documented route:** the device's V1.0.x web-UI OTA updater with the official V1.0.5 BIN, after confirming the unit is actually on the V1.0.x firmware family and the UI recognizes the update.
- **USB serial flashing:** no safe absolute address can be declared from the present official evidence. Do not write this application BIN at `0x0000`; that is the bootloader region on a normal ESP-IDF layout and could destroy recovery. Do not substitute `0x10000` or any other conventional address without the device's partition map or explicit vendor instruction.
- **Factory image/recovery:** request the exact V1.0.5 USB/factory package and flash manifest from BIGTREETECH support if web-UI OTA is unavailable.

## 6. Settings preservation

The official guide presents OTA update and factory reset as separate operations. It does not instruct users to erase all flash or wipe NVS during an ordinary OTA update. The conservative default is therefore **preserve existing settings** and do not issue a global erase. However, the public guide does not guarantee every V1.0.5 upgrade path preserves every NVS key or schema; no stronger guarantee is inferred.

Before a change, preserve a recoverable configuration backup where the device UI permits it. Do not select Restore Factory Settings unless a reset is deliberately required. If a clean factory state is desired, use the explicit factory-reset control after a verified successful firmware update rather than guessing a USB erase range.

## 7. Still-open evidence required for direct USB

A direct USB procedure requires at least one of:
- a vendor-provided V1.0.5 USB flashing manifest listing every image and absolute offset;
- a complete matching factory image containing bootloader, partition table and application(s), with a manifest;
- a read-only dump of the device's actual flash partition table and enough bootloader metadata to establish the active app/OTA layout, plus a safe recovery plan.

Until then, USB flashing is **not authorized by evidence**. This is an address/provenance gap, not a reason to reject the official BIN as corrupt.

Independent Clean-Room Firmware remains mandatory for THERMION; this record is deployment-format research, not permission to copy vendor implementation.
