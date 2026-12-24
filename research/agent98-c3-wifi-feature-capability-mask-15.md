# Agent 98 — ESP32-C3 Effective Wi-Fi Feature-Capability Mask 15
Date: 2026-12-24 | Framework: ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pristine-default mask derived; product sdkconfig and runtime init overrides not inspected.

## 1. Executive result
This pass resolves the difference between what the ESP32-C3 silicon supports, what Wi-Fi Kconfig enables, and what the default initialization feature mask advertises.
Under pristine ESP-IDF v6.1.1 C3 defaults, the derived WIFI_FEATURE_CAPS mask is 0x0CA1 (decimal 3233), with enabled bits {0,5,7,10,11}. This is not asserted as THERMION's runtime mask.

| Bit | Capability | Default result | Reason |
|---:|---|---|---|
| 0 | WPA3-SAE | ON | ESP_WIFI_ENABLE_WPA3_SAE=y |
| 1 | Cache TX buffer | OFF | No cache-TX count; header fallback is 0 |
| 2 | FTM initiator | OFF | C3 supports FTM, but parent ESP_WIFI_FTM_ENABLE=n |
| 3 | FTM responder | OFF | Same parent FTM gate |
| 4 | GCMP | OFF | C3 supports GCMP, Kconfig default n |
| 5 | GMAC | ON | ESP_WIFI_GMAC_SUPPORT=y |
| 6 | 802.11r | OFF | Default n |
| 7 | Enterprise | ON | ESP_WIFI_ENTERPRISE_SUPPORT=y |
| 8 | BSS Max Idle | OFF | C3 HE absent and WNM parent 11k/v defaults off |
| 9 | Passive hidden-AP scan | OFF | Default n |
| 10 | OWE SoftAP | ON | Default y and SoftAP parent y |
| 11 | OWE STA | ON | Default y |

## 2. Hardware support is not feature enablement
Official C3 SoC capabilities advertise SOC_WIFI_FTM_SUPPORT, SOC_WIFI_GCMP_SUPPORT and SOC_WIFI_HW_TSF. These establish hardware capability, not enabled component behavior. FTM is gated by ESP_WIFI_FTM_ENABLE, which defaults n. Its initiator/responder children default y but depend on that parent. GCMP is hardware-supported but ESP_WIFI_GCMP_SUPPORT defaults n.

## 3. Exact Kconfig dependency resolution
ESP_WIFI_GMAC_SUPPORT defaults y; Kconfig states GMAC is compulsory for Wi-Fi 192-bit certification. ESP_WIFI_GCMP_SUPPORT defaults n and is compulsory for Suite-B. They are separate capabilities; GMAC presence does not imply Suite-B.
ESP_WIFI_11R_SUPPORT and ESP_WIFI_11KV_SUPPORT default n. RRM/WNM children depend on 11KV; BSS Max Idle defaults y only if HE or WNM is enabled. C3 soc_caps has no SOC_WIFI_HE_SUPPORT, while 11KV defaults off, so BSS Max Idle resolves off for pristine C3 defaults.
Enterprise defaults y. OWE SoftAP and OWE STA default y and select Wi-Fi mbedTLS crypto; OWE SoftAP additionally depends on SoftAP support. WPA3-SAE defaults y.

## 4. Feature-mask construction
ESP-IDF v6.1.1 esp_wifi.h converts the Kconfig results into bit masks and ORs them into WIFI_FEATURE_CAPS, which WIFI_INIT_CONFIG_DEFAULT passes in wifi_init_config_t.feature_caps. The mask does not replace compile-time feature inclusion, task stack, RX/TX buffer counts, AP configuration or application overrides.

## 5. Optimization interpretation
FTM and GCMP are hardware-capable but already default-disabled; do not claim savings from disabling them again. Enterprise, OWE SoftAP, OWE STA and GMAC are default-enabled review candidates only if the actual product's network roles/certification do not require them. WPA3-SAE should remain a security/certification baseline unless explicitly approved otherwise.
A bit being absent proves only the configured capability flag is omitted. It does not quantify flash savings: shared crypto may remain needed by other features/application TLS, code may be dead-stripped, and runtime init fields can be overridden. Only matched ELF/map A/B builds establish actual retained-section deltas.

## 6. THERMION verification
Inspect every esp_wifi_init call, WIFI_INIT_CONFIG_DEFAULT use, manual wifi_init_config_t.feature_caps assignment, Wi-Fi mode selection, FTM APIs, GCMP/GMAC/Suite-B profile, 802.11r/k/v, Enterprise/EAP, OWE/SAE/PMF settings and provisioning/recovery workflows.
The GitHub code-search pass returned no indexed results for esp_wifi_init, AP mode/config, Enterprise APIs or Wi-Fi power-save calls. This is bounded search evidence, not proof of absence from submodules, generated files, non-indexed paths or binaries. Inspect the complete repository tree, submodules, sdkconfig and final map before deleting a feature.

## 7. Matched A/B acceptance
Freeze IDF/toolchain, board revision, source and sdkconfig. Build one feature change at a time. Record generated Kconfig, preprocessor-expanded mask, actual init structure, ELF/map, idf.py size, size-components and size-files. Exercise every supported security/network role, provisioning/recovery, OTA, reconnect and task-stack stress. Reject changes that remove an advertised product capability or introduce an unexplained mask mismatch.

## 8. Clean-room and safety boundary
Uses public ESP-IDF v6.1.1 Kconfig, C3 SoC capability definitions and public feature-mask header. No vendor Wi-Fi implementation or private firmware is copied. No production feature, Kconfig or security policy is changed. No THERMION-specific runtime mask or byte saving is claimed. Product sdkconfig, init overrides and final ELF/map remain open.

## 9. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

## 10. Conclusion
The C3 hardware capability list is not the firmware feature mask. Under pristine v6.1.1 defaults, the derived mask is 0x0CA1; FTM and GCMP are supported by silicon but disabled by defaults, while Enterprise, GMAC, WPA3-SAE and OWE capabilities are enabled. The actual THERMION decision requires its sdkconfig, initialization structure and final link map.