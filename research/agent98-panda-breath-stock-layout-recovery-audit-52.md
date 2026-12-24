# Agent 98 — Panda Breath ESP32-C3 Flash Corruption and Stock-Layout Recovery Audit 52

Date: 2026-12-24  
Target: BIGTREETECH Panda Breath / ESP32-C3 AZ QFN32 rev 1.1 / 4 MiB XMC flash  
Scope: Read-only forensic analysis of the supplied full-flash dump and recovery-artifact feasibility review. No device writes or erase operations were performed.

## 1. Executive result

The user's flash history is confirmed as:

1. Official Panda Breath 1.0.5 application image was written at offset `0x0` using the web flasher (incorrect for an app-only image).
2. EmberCore 0.1.96 application image (explicitly named `NOT-FOR-INSTALLATION`) was written at `0x0`.
3. Official Panda Breath 1.0.5 application image was subsequently written at `0x10000` using THERMION USB Flasher 1.1.0.

The current 4 MiB dump was parsed locally. Its SHA-256 is `8ec48436299eb57da34083f54b85e931fd39a89cff91fbb26f4e12d5d5b15b2f`.

## 2. Exact flash evidence

| Region | Current content | Evidence |
|---|---|---|
| `0x000000–0x00FFFF` | EmberCore image prefix | Exact match to EmberCore BIN at same offsets |
| `0x008000` | EmberCore strings, not a partition table | No valid ESP-IDF `0x50AA` partition entries found in the 64 KiB table/boot area scan |
| `0x009000–0x00DFFF` | EmberCore strings / overwritten NVS | Not a valid original NVS image |
| `0x00E000–0x00FFFF` | EmberCore strings / overwritten OTA metadata | Not valid original OTA selector metadata |
| `0x010000–0x12F38F` | Panda Breath 1.0.5 app image | Exact SHA-256 match to official image |
| `0x12F390–0x12FFFF` | Erased bytes | `0xFF` tail within final write's rounded erase sector |
| `0x130000–0x1683EF` | EmberCore image tail | Exact match to original EmberCore BIN at same absolute offsets |
| `0x1F0000` | Panda Breath 1.0.4 app image | Exact SHA-256 match to official 1.0.4 image |
| `0x3D0000–0x3FFFFF` | Unmodified by the three observed application writes | Dump currently reads erased in sampled SPIFFS/coredump ranges |

Original image hashes:
- EmberCore 0.1.96 BIN: 1,475,568 bytes; SHA-256 `05aef9ff49ac4289dbcc17d456f4ed4f8ef31d7da01fbc927463bdda95b17bd1`.
- Panda Breath 1.0.5: 1,176,464 bytes; SHA-256 `b9c71703f8033c1eff487cfb95606bad5319d69978fb5fc8e6266d599c137f9a`.
- Panda Breath 1.0.4: 1,347,680 bytes; SHA-256 `8123e670122723dd5b9596526923dcaa22b881553d1212be8f6d018f692fd694`.

The exact 1.0.4 image at `0x1F0000` is independent device evidence that this unit previously used the stock Panda OTA app1 offset. The 1.0.5 image at `0x10000` is now intact and should not be rewritten during boot-layout recovery.

## 3. External repository research

### 3.1 BIGTREETECH Panda_Breath

- Official repository commit inspected: `2b9596864c24d57048f6ae2f8554dceb617c3241`.
- Official 1.0.5 image is an app image, 1,176,464 bytes, SHA-256 above.
- 1.0.5 release note: “Added binding support for P3C based on version 1.0.4 functionality”.
- Public repository contains the app images and version notes, but no OEM bootloader or stock partition-table binary was found.
- The official app image therefore does not provide the missing first-stage/second-stage boot infrastructure.

### 3.2 plastikman/DragonBreath

- Repository: `plastikman/DragonBreath`.
- Current `partitions.csv` documents the stock Panda layout and says it matches stock firmware 1.0.3 and 1.0.4 byte-for-byte.
- Partition geometry:
  - NVS `0x9000 / 0x5000`
  - OTA data `0xE000 / 0x2000`
  - app0 `0x10000 / 0x1E0000`
  - app1 `0x1F0000 / 0x1E0000`
  - SPIFFS `0x3D0000 / 0x2F000`
  - coredump `0x3FF000 / 0x1000`
- The repo's recovery flasher writes bootloader `0x0`, partition table `0x8000`, OTA data `0xE000`, and app `0x10000`; its readme distinguishes app-only updates from full recovery.
- Hardware notes identify V1.0.1 (82 kΩ Rref) and V1.0 (33 kΩ Rref) as tested/field-confirmed board revisions. Other revisions are explicitly untested.
- Current readme warns that Panda firmware 4.x requires a full backup from an older 1.0.4 unit to restore the older stock environment; that warning is not evidence that this 1.0.5 user's board is firmware 4.x.
- DragonBreath's current partition file and key build inputs at source commit `0cbd6748c81d3bab80b8db3b296cb67dc2d6b032` were compared with current main; `partitions.csv`, `sdkconfig.defaults`, `tools/flash.py`, `main/idf_component.yml`, and `firmware-build.yml` blob hashes are unchanged.

A successful public CI run was located:
- Run ID `51385763495`, run number 338, source commit `0cbd6748c81d3bab80b8db3b296cb67dc2d6b032`.
- Artifact ID `17686036619`, artifact `dragonbreath-firmware`.
- Artifact contains `bootloader/bootloader.bin` (21,536 bytes, ESP-IDF v5.3.5, SHA-256 `d8a2a5d95766ddccdf0ea42d02dc11ab90c5f4cd557ce3d8fbc94e7d03e8acea`) and `partition_table/partition-table.bin` (3,072 bytes, SHA-256 `44a9e7571711282ceae73a5210ca53483080bab41e0229ad3b0c467e93254a92`).
- The partition table binary's entries were parsed and validated. Its ESP-IDF partition-table MD5 is valid: `c4c313adde5e6a1d2165afb6ffc63591`.
- The bootloader is DragonBreath-built and compatible with the Panda stock layout; it is NOT the original BIGTREETECH OEM bootloader. It must not be treated as BTT-authenticated.

### 3.3 justinh-rahb/dragon-core

- `dragon-core` is a board-neutral ESP-IDF service-component repository (Wi-Fi, event log, MQTT, UI, portal, Moonraker, etc.).
- It does not own the Panda board GPIO map, product partition table, bootloader, or recovery image.
- Its OTA portal delegates to ESP-IDF OTA APIs; it is not a source of OEM boot infrastructure.

## 4. ESP-IDF empty-OTA-data behavior

ESP-IDF v5.3.5 `components/bootloader_support/src/bootloader_utility.c` was inspected:
- If both OTA selector records are initial/invalid and no factory partition exists, the bootloader chooses OTA0 first.
- With initial OTA data, after successfully loading an OTA app it writes an actual OTA sequence record in the OTA data partition.
- If OTA0 cannot be loaded as a valid application image, the loader can try subsequent OTA slots.
This supports a recovery plan that erases OTA metadata to its initial all-`0xFF` state instead of inventing an `ota_data_initial.bin`. This behavior applies to the inspected ESP-IDF v5.3.5 bootloader build and must be tested on the actual device.

## 5. Candidate recovery plan — not executed

1. Preserve the supplied 4 MiB backup in at least two safe locations.
2. Read eFuse security state before any write. Secure Boot and flash encryption must be disabled for the unsigned DragonBreath-built bootloader/partition candidate; otherwise stop.
3. Confirm Panda board revision (V1.0 or V1.0.1; other revisions require separate validation).
4. Take a fresh 4 MiB readback and ensure it matches the known backup hash; abort if changed.
5. Write only the candidate bootloader at `0x0` and validated stock-layout partition table at `0x8000`.
6. Erase only NVS plus OTA metadata: `0x9000` length `0x7000`. This intentionally clears configuration and OTA selector state.
7. Leave app0 `0x10000` and app1 `0x1F0000` untouched. Both currently contain official, hash-verified Panda app images.
8. Verify bootloader and partition-table writes, then reset and inspect boot logs. Do not perform heater tests until board/sensor/safety checks are confirmed.

No device write, erase, or reset was executed during this audit. No assumption is made that a successful boot implies safe heater operation.

## 6. Provenance and references

- BIGTREETECH Panda_Breath: https://github.com/bigtreetech/Panda_Breath
- BIGTREETECH official 1.0.5 image: https://github.com/bigtreetech/Panda_Breath/blob/2b9596864c24d57048f6ae2f8554dceb617c3241/Firmware/1.0.5/panda_breath_v1.0.5.bin
- DragonBreath: https://github.com/plastikman/DragonBreath
- DragonBreath partition table: https://github.com/plastikman/DragonBreath/blob/main/partitions.csv
- DragonBreath recovery flasher: https://github.com/plastikman/DragonBreath/blob/main/tools/flash.py
- DragonBreath CI artifact run: https://github.com/plastikman/DragonBreath/actions/runs/51385763495
- dragon-core: https://github.com/justinh-rahb/dragon-core
- ESP-IDF v5.3.5 bootloader OTA selection: https://github.com/espressif/esp-idf/blob/v5.3.5/components/bootloader_support/src/bootloader_utility.c


## 7. Follow-up: owner-confirmed V1.0 board and eFuse preflight

The owner confirmed the physical Panda PCB revision is **V1.0**. The user's read-only `espefuse v5.7.0 summary` reports `SECURE_BOOT_EN=False`, `SPI_BOOT_CRYPT_CNT=Disable (0b000)`, `DIS_DOWNLOAD_MODE=False` (download mode is not disabled), `FLASH_CAP=4M`, and `FLASH_VENDOR=XMC`. The MAC address is intentionally omitted from this public research record.

DragonBreath `docs/HARDWARE.md` explicitly covers Panda PCB V1.0 and V1.0.1. It states that V1.0 differs by its 33 kΩ thermistor reference resistor versus 82 kΩ on V1.0.1, auto-detected via GPIO19. It warns that front-panel Power/Auto/Dry buttons are strap pins during reset; do not hold them during normal power-up.

The supplied 4 MiB backup and both Panda app slots were re-verified locally:
- Backup: 4,194,304 bytes; SHA-256 unchanged.
- App0 at `0x10000`: exact official Panda 1.0.5 hash.
- App1 at `0x1F0000`: exact official Panda 1.0.4 hash.
- Recovery bootloader and partition table hashes unchanged.

A guarded, resumable PowerShell recovery script was assembled in the local recovery kit. It validates the original backup and artifacts, repeats chip/eFuse checks, takes a fresh 4 MiB readback at 115200 baud, requires both app slots to remain byte-identical, writes only bootloader at `0x0` and partition table at `0x8000`, erases only NVS + OTA selector at `0x9000` length `0x7000`, and verifies each changed region. It does not invoke full-chip erase or rewrite either app slot.

Local recovery kit: `Panda_Breath_V1.0_Recovery_Kit.zip` (SHA-256 `602e8432dfd0c94940a3e32cc4553814078aef025c97bcb447764e5925945224`); PowerShell script SHA-256 `e1b015a009ad93f6bb43e37b691eb40dcf2b3e0bfa08d95587ae8f0f63b6aad7`.

**Execution status:** script passed static invariant checks but has not been run on the physical board. No flash write, erase, or reset action was performed by the assistant. The recovery bootloader is a DragonBreath-built ESP-IDF 5.3.5 candidate, not an OEM BTT bootloader. V1.0 and eFuse preflight facts are now confirmed; the script still requires a fresh readback and explicit local confirmation before any write.


## 8. Follow-up: Windows PowerShell 5.1 stderr handling patch

The owner attempted the guarded recovery script on Windows PowerShell 5.1. The first read-only `esptool chip-id` call emitted the benign esptool warning that ESP32-C3 has no chip ID and the MAC address is read instead. Windows PowerShell 5.1 surfaced the native stderr line as `NativeCommandError` while the script had `$ErrorActionPreference = 'Stop'`, aborting before it checked the process exit code. The chip remained on COM5; no write/erase command was reached.

Recovery kit revision 1.0.1 fixes `Invoke-Native` by temporarily using `$ErrorActionPreference='Continue'`, capturing merged stdout/stderr, restoring the caller's preference, and deciding success from `$LASTEXITCODE`. PowerShell script and Turkish guide are now UTF-8 with BOM to avoid Windows PowerShell 5.1 mojibake.

Updated package SHA-256: `da247b0a40d0787ea20150467a5bc37e3e8959a4989eb3118839388268bf0776`.  
Updated script SHA-256 (UTF-8 BOM included): `dc4746f0447806b1b50cb927efc890ee798f77aafdbd5601511512ab77593380`.

Static checks confirmed the guarded offsets remain unchanged, both application slots are preservation-only, and no full-chip erase command is present. Package ZIP integrity and manifest/script SHA-256 agreement passed. This patch has not yet been executed on Windows or on the physical device; no flash write/erase was performed during this correction.
