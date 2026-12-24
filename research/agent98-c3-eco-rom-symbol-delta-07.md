# Agent 98 — ESP32-C3 ECO ROM Symbol Delta and Linker Admission 07
Date: 2026-12-24
Framework: ESP-IDF v6.1.1 (pinned tag)
Target: ESP32-C3
Method: parse and compare official ROM linker symbol tables and the ESP-IDF component's revision-selection logic
Status: symbol inventories reconciled; actual application byte savings and silicon inventory remain unmeasured/open

## 1. Executive result

This pass moves the prior ECO3 size observation from generic documentation to exact linker-table evidence.

The ESP-IDF v6.1.1 base ESP32-C3 ROM linker table has 864 active parsed symbol assignments. The additional ECO3 table contains 59 active assignments:
- 16 in the ROM PHY group.
- 3 in the ECO3 Wi-Fi group.
- 36 in the ECO3 PHY group.
- 3 in the ECO3 SPI-flash group.
- 1 additional ungrouped assignment.

The separate ECO3 Bluetooth function table contains 29 active assignments.

The ECO7 overlay contains 74 active assignments:
- 1 UART symbol.
- 15 ECO7 PHY symbols.
- 58 ungrouped assignments, primarily Wi-Fi/MAC/PHY runtime names.

The separate ECO7 Bluetooth table contains 109 active assignments.

The ECO7 table shares 14 symbol names with the ECO3 table; in every overlapping case the parsed address is identical. The rest of the ECO7 entries are additional names. This is an overlay/compatibility extension, not evidence of a 14-symbol address relocation.

Most important: symbol counts are not bytes saved. The linker scripts supply address aliases for ROM-resident functions/data. A given symbol saves application flash only if the build selects the correct silicon revision script, the relevant component calls that external symbol, the local implementation would otherwise be linked, and the final linker map proves that the local section is no longer retained.

## 2. Pinned source set and integrity

All sources are from the ESP-IDF v6.1.1 tag.

| Source | Blob SHA-1 | Parsed active assignments |
|---|---|---:|
| components/esp_rom/esp32c3/ld/esp32c3.rom.ld | f615f3ac3a5125837c74636463bec92b6db2465b | 864 |
| components/esp_rom/esp32c3/ld/esp32c3.rom.eco3.ld | edad2237dc73b143e81ec34adb74446419916a81 | 59 |
| components/esp_rom/esp32c3/ld/esp32c3.rom.eco3_bt_funcs.ld | 15f347f2dab1b6a60e0415da4be259805a6ebe46 | 29 |
| components/esp_rom/esp32c3/ld/esp32c3.rom.eco7.ld | e49badf07e08522066679d04793c252bc5ed5962 | 74 |
| components/esp_rom/esp32c3/ld/esp32c3.rom.eco7_bt_funcs.ld | d746b0846bdc9846e849bb16a4757f5fd429dace | 109 |
| components/esp_rom/CMakeLists.txt | eed0702b9fb0c2bc993599532c0c0104e08fe10d | selection logic |

"Active assignment" here means a parsed, non-commented symbol/address definition. It includes function and data assignments and is not a count of executable routines, unique code blocks or bytes.

## 3. Exact ECO3 additions

The ECO3 table contributes these grouped counts:

| Group | Active assignments | Relevance |
|---|---:|---|
| rom_phy | 16 | Existing ROM PHY entry points |
| eco3_wifi | 3 | Wi-Fi/MAC functions newly exposed in this overlay |
| eco3_phy | 36 | ECO3 PHY and radio-calibration functions/data |
| eco3_esp_flash | 3 | SPI-flash functions |
| ungrouped | 1 | wDevCheckBlockError |
| Total | 59 | Mixed function/data linker assignments |

Three exact Wi-Fi group names:
- wdev_is_data_in_rxlist
- ppProcTxCallback
- ieee80211_gettid

Three exact ESP-flash group names:
- esp_flash_read_chip_id
- detect_spi_flash_chip
- esp_rom_spiflash_write_disable

ECO3 PHY includes Wi-Fi/BT gain and tracking paths, PHY register and wakeup initialization, temperature-sensor and PLL-related functions, and the phy_param_rom data address. The table's 36 active assignments must not be interpreted as 36 independently removable THERMION application functions.

The standard base table remains present. ECO3 is an additional linker script, not a replacement for the entire base ROM interface.

## 4. Exact ECO3 Bluetooth additions

The separate ECO3 Bluetooth linker table contains 29 active symbol assignments in the eco3_bluetooth group. They include Bluetooth low-energy advertising scheduling, extended advertising/scan helpers, connection transmission scheduling and scheduler push operations.

This table is not unconditionally linked for every C3 build. ESP-IDF's component logic checks the Bluetooth controller's flash-only mode before adding the ECO3 Bluetooth function table.

No Bluetooth application or controller requirement is removed by this research. The table only establishes which additional ROM symbol aliases are available for eligible ECO3 builds.

## 5. ECO7 overlay and overlap

ECO7 adds 74 general/PHY/UART linker assignments and a separate 109-symbol Bluetooth function table.

The ECO7 general table includes additional exposed MAC/Wi-Fi operations and revised PHY entry point names. The 14 same-name symbols shared between ECO3 and ECO7 resolve to identical addresses in both tables:
- wDevCheckBlockError
- rom_index_to_txbbgain
- rom_pbus_xpd_tx_on
- rom_set_tx_dig_gain
- rom_set_txcap_reg
- rom_txbbgain_to_index
- rom_agc_reg_init
- rom_bb_reg_init
- rom_phy_xpd_rf
- rom_write_txrate_power_offset
- rom_open_i2c_xpd
- rom_tsens_code_read
- rom_tsens_dac_cal
- rom_pll_vol_cal

This identity only establishes the linker table address equality. It does not prove the underlying mask-ROM implementation bytes are identical across ECOs or that a consumer behaves identically on every revision.

## 6. Exact ESP-IDF linker-selection logic

Pinned source:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/CMakeLists.txt

For a regular ESP32-C3 application build, the component:
1. Always adds the base ESP32-C3 ROM interface and API linker scripts.
2. Adds the Bluetooth base function tables when Bluetooth controller mode is not HCI UART H4.
3. When CONFIG_ESP32C3_REV_MIN_FULL >= 3, adds the ECO3 ROM table.
4. Under that same ECO3 condition, adds ECO3 Bluetooth functions unless CONFIG_BT_CTRL_RUN_IN_FLASH_ONLY is set.
5. When CONFIG_ESP32C3_REV_MIN_FULL >= 101, also adds the ECO7 ROM table.
6. Under that ECO7 condition, adds ECO7 Bluetooth functions unless CONFIG_BT_CTRL_RUN_IN_FLASH_ONLY is set.

This produces an important build interpretation:
- Selecting minimum revision 3 causes the ECO3 linker aliases to be made available to the link.
- Selecting minimum revision 101 includes the ECO3 branch as well as the ECO7 branch, according to the source order.
- Bluetooth ROM aliases are independently conditional on controller configuration.
- The linker script being included does not prove every symbol is referenced or that a corresponding flash section is removed.

The ECO3 and ECO7 minimum-revision settings are therefore not merely chip metadata. They change the ROM symbol/linker interface available to the application.

## 7. Why the ROM symbol count is not a savings estimate

A symbol alias can affect the final application only if all the following are true:
1. The actual target silicon supports the selected ROM API/revision.
2. The minimum revision Kconfig is truthful for all supported production/replacement units.
3. The component's source/build variant is configured to use the ROM function rather than a local implementation.
4. The compiler emits a reference to the ROM symbol or the linker selects the ROM implementation.
5. The local implementation object/section becomes unreferenced and is discarded by linker garbage collection.
6. The final linker map and ELF show the expected local section disappeared and the ROM address is referenced.
7. No additional flash code/data is introduced elsewhere to wrap or adapt the ROM behavior.

Therefore:
- 59 ECO3 aliases do not imply 59 functions are removed from the application.
- 3 ECO3 Wi-Fi aliases do not imply an entire Wi-Fi stack is removed from flash.
- 109 ECO7 BT aliases do not imply 109 Bluetooth implementations can be deleted.
- A ROM alias may be present in a linker script but never referenced by the actual firmware.
- A local function may remain due to a different ABI, error path, patched implementation or component build choice.

## 8. Recommended empirical ECO comparison

Only after every supported device's revision is verified, create separate non-deployable comparison builds:
- C3 revision 1-compatible baseline.
- ECO3 minimum-revision build.
- ECO7 minimum-revision build only if every supported target is ECO7 or newer.

For each, keep all non-revision Kconfig options, features, compiler, linker, library versions, partition table and source commit identical.

Collect:
- verbose linker command and the complete set of included ROM linker scripts;
- ELF symbol table and relocation references to ROM addresses;
- linker map sections retained/discarded by archive member;
- .bin and partition occupancy;
- mapped flash, IRAM, DRAM and BSS;
- Wi-Fi and Bluetooth test coverage;
- cold boot, reconnect, RF throughput, coexistence and power tests;
- Secure Boot v2 boot/rollback validation where enabled.

Perform a normalized map comparison:
- new ROM symbol references;
- application archive members no longer included;
- local sections newly discarded;
- local sections still retained and why;
- new wrappers/data introduced;
- net flash delta per component.

Do not subtract the number of newly exposed ROM aliases from a firmware byte count.

## 9. Silicon and security acceptance

Before selecting ECO3 or ECO7:
- inventory read-only chip revision for every intended production module and all replacement-stock families;
- obtain a documented supplier/module revision guarantee;
- verify the oldest permitted silicon revision;
- verify required Secure Boot v2 and bootloader compatibility;
- test OTA rollback and recovery with the exact release configuration;
- keep eFuse programming out of the experiment.

ECO3 minimum may offer ROM size opportunities, but narrows compatible hardware and is related to Secure Boot v2's ECO3+ availability. ECO7 should not be used merely because its ROM table contains more symbols.

## 10. Sources

1. Base C3 ROM table:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.ld
2. ECO3 overlay:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.eco3.ld
3. ECO3 Bluetooth functions:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.eco3_bt_funcs.ld
4. ECO7 overlay:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.eco7.ld
5. ECO7 Bluetooth functions:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/esp32c3/ld/esp32c3.rom.eco7_bt_funcs.ld
6. Revision and Bluetooth linker selection:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_rom/CMakeLists.txt
7. ESP32-C3 Secure Boot v2 revision requirement:
https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/security/secure-boot-v2.html

## 11. Conclusion

The C3 revision-based flash-size opportunity is now grounded in exact linker tables and exact component-selection conditions. ECO3 exposes a modest, well-scoped set of additional Wi-Fi/PHY/flash aliases plus separate Bluetooth aliases; ECO7 adds a larger overlay and BT function table. The next valid step is an identical-feature linker-map A/B on verified revision-compatible hardware. Until then, no numeric firmware-size gain is claimed and no minimum-revision setting is changed.
