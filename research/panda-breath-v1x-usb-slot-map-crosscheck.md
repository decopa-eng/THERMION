# Stage 143 — Stock Panda Breath V1.x flash map cross-check and USB slot decision

Agent 00 / 2026-12-24. Target artifact: official BIGTREETECH V1.0.5 application BIN, 1,176,464 bytes, Git blob SHA-1 80483ad1f35841b8c7c95ceea85f2ceb532d6612.

## 1. Product-specific stock map evidence

The independent DragonBreath project publishes a stock-compatible partition table and explicitly states that it matches the stock Panda Breath layout byte-for-byte, confirmed on stock firmware 1.0.3 and 1.0.4:

| Partition | Offset | Size |
|---|---:|---:|
| NVS | 0x9000 | 0x5000 (20 KiB) |
| OTA data | 0xE000 | 0x2000 |
| app0 / ota_0 | 0x10000 | 0x1E0000 (1920 KiB) |
| app1 / ota_1 | 0x1F0000 | 0x1E0000 (1920 KiB) |
| SPIFFS | 0x3D0000 | 0x2F000 |
| coredump | 0x3FF000 | 0x1000 |

Its recovery script writes application code at 0x10000, bootloader at 0x0, partition table at 0x8000 and initial OTA data at 0xE000. This is product-family evidence, not a generic ESP32 address guess.

## 2. V1.0.5 continuity and fit

The official V1.0.5 release note says it adds P3C binding support based on V1.0.4 functionality. The V1.0.5 image is 1,176,464 bytes, smaller than either 1,966,080-byte app slot. This makes the stock V1.x OTA-slot geometry a strong candidate for V1.0.5.

Evidence boundary: byte-identical stock partition tables are documented for 1.0.3 and 1.0.4; no V1.0.5 device partition dump or factory package was found. Therefore this layout is not proven for every 1.0.5 unit or any 4.x unit.

## 3. USB flashing decision

For a device whose actual partition table confirms the stock V1.x layout:
- 0x10000 is app0 / ota_0.
- 0x1F0000 is app1 / ota_1.
- Both slots fit the official V1.0.5 application image.

Writing only app0 may not change the running firmware if OTA metadata currently selects app1. A slot-aware plan must either establish the active slot and write that slot, or deliberately write the same verified image to both app slots after a full verified backup. Do not alter OTA metadata simply to force a boot unless the selected partition and rollback state are understood.

Before writing, take and verify a full 4 MiB read-only flash backup. Read and parse the actual partition table at 0x8000 and OTA data at 0xE000. Preserve bootloader, partition table, OTA metadata and NVS. Do not globally erase flash or NVS for an ordinary application replacement.

## 4. 4.x is a separate branch

The official Panda Breath guide describes 04.00.00.02 as a distinct firmware line and says it does not support the web UI, Home Assistant or Klipper binding. The independent DragonBreath project warns that a 4.x device may require a full backup from an older 1.0.4 unit to restore the stock V1.x layout; it also reports that app-only app0/app1 flashing failed in one ESP32-C3 SuperMini test and is not confirmed. This is not OEM authority, but it is a relevant field-risk report.

If the target currently runs or was factory-installed with 04.00.00.02, do not flash the V1.0.5 app at either V1.x address based only on this map. First capture the actual 4 MiB flash and inspect its real partition table and boot metadata; cross-family migration may require a complete matching factory image, absent from the inspected official V1.0.5 folder.

## 5. Actionable conclusion

- Confirmed stock V1.x map: app0 0x10000; app1 0x1F0000.
- 0x8000 is the partition-table location, not the app location.
- 0x0 is the bootloader location, not the app location.
- Preserve NVS and existing bootloader/partition-table/OTA metadata.
- Do not proceed on a 4.x or unknown layout until a USB read establishes its actual map.
- No direct USB write was performed; no physical target device/COM port was available.

Sources:
- https://github.com/plastikman/DragonBreath/blob/main/partitions.csv
- https://github.com/plastikman/DragonBreath/blob/main/tools/flash.py
- https://github.com/plastikman/DragonBreath
- https://github.com/bigtreetech/Panda_Breath/tree/master/Firmware/1.0.5
- https://global.bttwiki.com/Panda_Breath.html

Independent Clean-Room Firmware remains mandatory; this is deployment-format research, not permission to reuse vendor or third-party firmware implementation.
