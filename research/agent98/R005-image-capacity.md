# THERMION — Agent 98 R005 | Image footprint and update-slot capacity blind spots

**Date:** 2026-12-24  
**Baseline:** [6de7daa3d35aaf3ef17ca5160538eccab3a2049f](https://github.com/decopa-eng/THERMION/tree/6de7daa3d35aaf3ef17ca5160538eccab3a2049f)  
**Pinned SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** STATIC CAPACITY ARITHMETIC / REAL HOST EXPERIMENT / TARGET LAYOUT AND PRODUCT LINK OPEN

## 1. Scope and nonduplication

Agent 00 already inventories file-backed OEM segments and selected OTA integrity/recovery behavior; Agent 02 investigates partial SDK link evidence; Agent 99 covers provenance and linker isolation. R005 independently examines *measurement meaning* and *capacity implications* from the existing six-image manifest and the exact target SDK example tables. This is not a reconstruction of the OEM partition table, new OEM decompilation, or a THERMION partition proposal. No reference firmware or UI assets imported. Standards/certification research remains excluded.

## 2. Source register

- [docs/en/api-guides/partition-tables.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/partition-tables.rst) — blob `8b2f1e9a05ece7cb4880fafeee1e11983f1c6387`.
- [components/partition_table/partitions_two_ota.csv](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/partitions_two_ota.csv) — blob `7aee909cd1efcb5a37fac1125c32d118b22cbb09`.
- [components/partition_table/partitions_singleapp.csv](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/partitions_singleapp.csv) — blob `5156e827b4342ae4ca7bf3ee9e8a7e101e9ec45f`.
- [components/partition_table/partitions_two_ota_large.csv](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/partitions_two_ota_large.csv) — blob `0e6dacd1fe5cbaa483e08715e0f2846ddf1ceadd`.
- [components/partition_table/partitions_singleapp_large.csv](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/partitions_singleapp_large.csv) — blob `8bc7d7c8fe2e2550cd5fd9349de096047bffa33c`.
- [components/partition_table/partitions_two_ota_coredump.csv](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/partitions_two_ota_coredump.csv) — blob `2e1af0eca68f81050a325c1b43bf8533a4c8f188`.
- [components/partition_table/Kconfig.projbuild](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/partition_table/Kconfig.projbuild) — blob `54906ac944ae30ca5c014f5966af3e1ff24e7be7`.
- [docs/en/api-guides/tools/idf-size.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/tools/idf-size.rst) — blob `33145400f68c59da373e904ce5a20b0ff49a3f73`.
- [docs/en/api-reference/system/ota.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/ota.rst) — blob `60dcc04451ce36baade575b6787cc6c14dead20c`.
- [Existing six-image manifest](https://github.com/decopa-eng/THERMION/blob/6de7daa3d35aaf3ef17ca5160538eccab3a2049f/research/manifest.json), blob `d0927bd5ed78df922bf1bbc8a67e9d0d3d7ff713`, original upstream snapshot `2b9596864c24d57048f6ae2f8554dceb617c3241`. Existing integrity results reused as metadata, not independently rehashed this round.

## 3. Exact SDK contracts and constraints

| ID | Contract / interpretation |
|---|---|
| F01 | Application ELF file length, static memory map, application BIN length and full flash occupation are distinct. IDF Size estimates image size; actual BIN may have padding. |
| F02 | Initialized data occupies static RAM and initialization bytes in the image; zero-initialized BSS occupies RAM without equivalent payload bytes. IRAM code also has image storage cost. |
| F03 | Map-derived memory availability is not the runtime heap; startup allocations, metadata, reserved ranges and aliases matter. |
| F04 | Per-archive attribution can shift with linker constant/string merging and relaxation. Archive disk length or isolated relocatable object size does not establish final contribution. Compare matched final artifacts, then inspect actual symbols and map. |
| F05 | Standard SDK partition-table offset is 0x8000 and table consumes a 4 KiB sector. Ordinary app offsets align to 64 KiB; app sizes to 4 KiB. Explicit offsets and changed table offset require revalidation. |
| F06 | Default single-app example has no app OTA. Standard factory-plus-two-OTA example uses three 1 MiB app slots; larger dual-OTA example uses two 1700 KiB slots and no factory app. Examples are not product configurations. |
| F07 | SDK build size check can succeed with a warning when app fits only some app partitions. At-least-one-fit does not establish update eligibility for every required destination. Generated files may exist even after size-check failure. |
| F08 | OTA data requires its own two-sector region. App rollback behavior is conditional on bootloader configuration and available valid images. A raw length fit does not prove authentication, rollback, bootability or compatible partition identity. |
| F09 | Debug capture, configuration/key storage, assets, partition gaps, bootloader and table consume flash independently of application code. Example coredump table includes 64 KiB; actual capture needs separate sizing and privacy validation (R002). |
| F10 | Verify the exact final signed/distributed image and destination slot as separate evidence from unsigned BIN/map measurements; preserve all secure-boot, encryption, eFuse and physical gates. No changes to protections or device state proposed. |

## 4. Six-image metadata reconciliation

All six original file lengths re-read from the pinned manifest and reconciled with the recorded total (7321200 B). Existing image hashes are not recalculated here. Arithmetic compares raw length against example slot sizes only.

| Version | File bytes | Excess over 1 MiB | Headroom vs 1500 KiB | Headroom vs 1700 KiB |
|---|---:|---:|---:|---:|
| 1.0.1 | 1123136 | 74560 | 412864 | 617664 |
| 1.0.2 | 1122560 | 73984 | 413440 | 618240 |
| 1.0.3 | 1318176 | 269600 | 217824 | 422624 |
| 1.0.4 | 1347680 | 299104 | 188320 | 393120 |
| 1.0.5 | 1176464 | 127888 | 359536 | 564336 |
| 04.00.00.02 | 1233184 | 184608 | 302816 | 507616 |

None of the six raw lengths fit a 1 MiB slot; all fit numerically into either of the larger example sizes. Largest source file is 1347680 B (1.0.4), leaving 393120 B against 1700 KiB before any further packaging constraints. This is not actual OEM slot capacity, proof of a compatible update or a THERMION target. Existing header-declared 4 MiB flash is not measured physical capacity.

## 5. SDK example layout arithmetic

For the five pinned ordinary CSV examples, independently apply the documented default table offset, 4 KiB table sector, 4 KiB data alignment and 64 KiB app offset alignment. Use hypothetical 4 MiB capacity only. This is an original simple arithmetic replay of the public rows, not execution of the SDK partition generator or a proposed flash map. All resulting example app offsets and sizes meet the selected ordinary alignment rules; all example extents are within the assumed capacity.

| Example | App slot bytes | OTA slots | End byte (exclusive) | Internal alignment gap bytes | Tail bytes | Six raw lengths fit all app slots |
|---|---:|---:|---:|---:|---:|---:|
| partitions_singleapp.csv | 1048576 | 0 | 1114112 | 0 | 3080192 | 0/6 |
| partitions_singleapp_large.csv | 1536000 | 0 | 1601536 | 0 | 2592768 | 6/6 |
| partitions_two_ota.csv | 1048576 | 2 | 3211264 | 0 | 983040 | 0/6 |
| partitions_two_ota_large.csv | 1740800 | 2 | 3641344 | 86016 | 552960 | 6/6 |
| partitions_two_ota_coredump.csv | 1048576 | 2 | 3276800 | 0 | 917504 | 0/6 |

Tail is unassigned space after the final example partition, not available OTA capacity, permission to allocate or measured free flash. Reserved prefix not counted as free. The large dual-OTA example sacrifices the factory app compared with the ordinary factory-plus-two-OTA example; this is a documented configuration tradeoff, not an owner-approved choice. Adding a dump region or changing a bootloader/table boundary requires a new actual layout check, not simply subtracting a constant from app size. Details including original row-derived extents in evidence JSON.

An independent abstract asymmetric-slot check enumerates two slot capacities 1–4 and image sizes 1–5 in invented units: 80 tuples, 20 where a fit in at least one slot does not imply fit in both. This finite example illustrates the distinction between build-size acceptance and intended update destinations. It does not test SDK behavior.

## 6. Real GNU C++23 host experiment

Executed four original tiny x86_64 Linux C++23 programs with GCC 14.2.0 and GNU Binutils 2.44. A volatile byte array prevents simple removal; vary array length and zero vs nonzero initialization. Compile with -Os -g, non-PIE; inspect GNU size, readelf section listing, ELF file length, strip-debug output length and objcopy flat binary. Run each original executable; all four exited 0. No target SDK or firmware used. The exact original probe is preserved separately.

| Array bytes | Initial first byte | ELF file bytes | Debug-stripped ELF bytes | Host flat binary bytes | Text | Data | BSS |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 4096 | 0 | 18408 | 15480 | 15552 | 799 | 472 | 4128 |
| 4096 | 1 | 22520 | 19592 | 19664 | 799 | 4584 | 8 |
| 65536 | 0 | 18408 | 15480 | 15552 | 799 | 472 | 65568 |
| 65536 | 1 | 83960 | 81032 | 81104 | 799 | 66024 | 8 |

Zero-initialized array growth from 4096 to 65536 increases reported BSS by 61440 bytes while ELF, stripped ELF and flat file lengths remain unchanged. For the nonzero-initialized cases, reported data and flat file length increase by 61440 bytes. Removing debug information reduces each ELF by 2928 bytes; this is a file metadata difference, not measured target RAM savings. Equal file length also does not imply identical bytes: exact ELF SHA256 hashes differ for the two zero-initialized cases.

The host programs are generic examples. Host GNU size classifications include runtime/linker overhead; flat objcopy output can include load-address gaps and is not an ESP-format application image or actual flash budget. Debug section listing was queried but its raw text was not retained in the receipt. No claim of independent rebuild equivalence or target compiler optimization.

## 7. Proposed measurement and acceptance evidence

Record matched SDK/toolchain/configuration, feature parity, application and bootloader ELF/BIN hashes, actual linker map, static categories, final image and every applicable destination capacity, generated partition table, independent runtime heap and peak stack observations. Keep signing/padding and packaging evidence distinct. Use exact per-slot inequalities for intended destinations, not aggregate free flash. Treat failed size check and partial fit as separate outcomes; do not treat the existence of a binary as build success. Preserve disabled/rejected configurations and actual safety and rollback evidence. These are research objectives, not new project requirements or permission to resize/flash partitions.

[Original host probe](R005-host-footprint.py) and [machine-readable evidence](R005-evidence.json). Nine pinned SDK sources, five example layout comparisons and six existing OEM metadata rows reviewed. Actual THERMION full link, signed artifact, physical flash and partition identity, rollback and safety gates remain OPEN. No physical device, OEM extraction, target build, reference code transfer or policy changes.
