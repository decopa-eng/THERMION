# Agent 98 — ESP32-C3 Wi-Fi Feature-Pruning, Security and Binary-Size Admission Matrix 14
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: pinned Wi-Fi Kconfig, init-feature capability construction, Wi-Fi task-stack macro and official size/security guidance
Status: public source analysis complete; THERMION network-role requirements, sdkconfig and per-feature binary deltas remain unverified

## 1. Executive findings

This pass turns the generic “disable unused features” advice into an explicit admission matrix and separates flash-size candidates from stack/RAM effects.

1. ESP-IDF v6.1.1 defaults ESP_WIFI_SOFTAP_SUPPORT=y. The Kconfig itself says Wi-Fi can be compiled without SoftAP to save code size. Espressif's size guide independently lists disabling SoftAP when the product does not need it.
2. ESP_WIFI_ENTERPRISE_SUPPORT=y by default. Its Kconfig explicitly says disabling it reduces binary size and makes esp_wifi_sta_wpa2_ent_* APIs unavailable/meaningless. It is a clean candidate only if no WPA2/WPA3 Enterprise, EAP-TLS/PEAP/TTLS/FAST or enterprise provisioning requirement exists.
3. WPA3-SAE, SAE-H2E, SAE-PK and OWE-STA are enabled by default in this pinned Kconfig. WPA3-SAE and OWE-STA each select the Wi-Fi mbedTLS crypto integration. These are not interchangeable extras: WPA3-Personal/PMF and OWE/open-network privacy have separate security roles.
4. Espressif's size guide says disabling WPA3-SAE can reduce binary size only if WPA3 is not required, and warns WPA3 is mandatory for new Wi-Fi device certifications. Do not disable it as a generic size or RAM optimization.
5. Espressif explicitly describes SAE-H2E as faster, more secure and resistant to side-channel attacks compared with the default hunting-and-pecking method. Although the size guide mentions a binary-size opportunity from disabling H2E, that is a security-versus-size trade. Preserve H2E unless a documented interoperability/security decision establishes otherwise.
6. ESP_WIFI_SOFTAP_SAE_SUPPORT and ESP_WIFI_ENABLE_WPA3_OWE_SOFTAP default enabled but depend on SoftAP support. They are SoftAP-only child capabilities. If SoftAP is not a product role, establish and disable the parent SoftAP feature; do not independently reason about child flags as if they were independent product modes.
7. ESP_WIFI_ENABLE_WPA3_COMPATIBLE_SUPPORT=y depends on SAE-H2E. Its role is WPA3-compatible mode for station and AP. Removing it must be an interoperability decision supported by the actual AP fleet.
8. The Wi-Fi WIFI_TASK_STACK_SIZE_BASE formula from Stage 13 remains separate: 6144 bytes if WPA3-SAE OR OWE-STA is enabled, otherwise 3072 bytes, plus 512 bytes when Newlib Nano is disabled. Disabling SoftAP or Enterprise does not satisfy that OR condition and does not lower this stack branch.
9. ESP_WIFI_MBEDTLS_CRYPTO is itself default enabled and selects mbedTLS AES, ECP, ECDH, ECDSA, CMAC and P-256 support. WPA3/OWE select it as well. Do not remove crypto dependencies by disabling one Wi-Fi role without checking every remaining consumer and generated Kconfig dependency.
10. No byte savings are claimed. A Kconfig entry or WIFI_FEATURE_CAPS bit does not reveal how many bytes survive in the final image. Actual deltas require matched ELF/map A/B builds with equivalent product requirements and tests.

## 2. Exact default feature graph

Pinned ESP-IDF v6.1.1 Wi-Fi Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

| Kconfig option | Default | Dependency / effect | Admission status |
|---|---:|---|---|
| ESP_WIFI_SOFTAP_SUPPORT | y | Enables SoftAP; parent of SoftAP SAE/OWE | Candidate only if no AP/provisioning/recovery role |
| ESP_WIFI_SOFTAP_SAE_SUPPORT | y | WPA3-SAE in SoftAP; depends on WPA3-SAE and SoftAP | Conditional child |
| ESP_WIFI_ENABLE_WPA3_OWE_SOFTAP | y | OWE-only SoftAP; selects Wi-Fi mbedTLS crypto; depends on SoftAP | Conditional child |
| ESP_WIFI_ENABLE_WPA3_SAE | y | WPA3-Personal station; selects Wi-Fi mbedTLS crypto | Security/certification baseline |
| ESP_WIFI_ENABLE_SAE_H2E | y | SAE H2E; depends on WPA3-SAE | Preserve stronger/faster SAE PWE absent explicit policy |
| ESP_WIFI_ENABLE_SAE_PK | y | SAE-PK; depends on H2E | AP/product requirement decision |
| ESP_WIFI_WPA3_COMPATIBLE_SUPPORT | y | WPA3-compatible mode; depends on H2E | Test supported AP fleet |
| ESP_WIFI_ENABLE_WPA3_OWE_STA | y | OWE station; selects Wi-Fi mbedTLS crypto | Needed for Enhanced Open networks |
| ESP_WIFI_ENTERPRISE_SUPPORT | y | WPA2/WPA3 Enterprise APIs and EAP paths | Candidate if enterprise WLANs are out of scope |
| ESP_WIFI_MBEDTLS_CRYPTO | y | Selects AES, ECP, ECDH, ECDSA, CMAC and P-256 | Keep unless all consumers are proven absent |

## 3. mbedTLS dependency is a graph, not a single toggle

Pinned Kconfig shows ESP_WIFI_MBEDTLS_CRYPTO selects:
- MBEDTLS_AES_C
- MBEDTLS_ECP_C
- MBEDTLS_ECDH_C
- MBEDTLS_ECDSA_C
- MBEDTLS_CMAC_C
- MBEDTLS_ECP_DP_SECP256R1_ENABLED

WPA3-SAE, OWE-STA and OWE-SoftAP select the Wi-Fi crypto integration. The Kconfig help says internal supplicant crypto is limited and may not suffice for newer security features such as WPA3; mbedTLS can use hardware acceleration where available.

Therefore:
- Do not set underlying mbedTLS symbols off manually while a selected feature requires them.
- Do not equate ESP_WIFI_ENTERPRISE_SUPPORT=n with ESP_WIFI_MBEDTLS_CRYPTO=n; the latter has its own default and may be required elsewhere.
- Inspect generated sdkconfig, sdkconfig.h, Kconfig dependency graph and final linker map after each isolated feature change.
- Keep application TLS, secure boot, signed OTA and other mbedTLS consumers independent from supplicant feature selection.

## 4. What the official size guide actually recommends

Pinned ESP-IDF v6.1.1 size guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

Under Wi-Fi targeted optimizations, Espressif explicitly lists:
- disable CONFIG_ESP_WIFI_ENABLE_WPA3_SAE only if WPA3 support is not needed; note the new Wi-Fi certification requirement;
- disable CONFIG_ESP_WIFI_SOFTAP_SUPPORT if SoftAP is not needed;
- disable CONFIG_ESP_WIFI_ENTERPRISE_SUPPORT if enterprise support is not needed;
- disable CONFIG_ESP_WIFI_ENABLE_SAE_H2E if H2E is not needed, while warning H2E is faster, more secure and immune to side-channel attacks compared with hunting-and-pecking.

These are conditional build-size options, not blanket recommendations. The official guide does not provide a C3-specific byte delta for each option. Precise savings require a matched C3 build and map diff.

## 5. Security and product-role decision matrix

### 5.1 Station-only versus SoftAP product role

If THERMION's supported architecture is station-only and has no captive portal/phone provisioning AP, temporary setup/recovery AP, local service/maintenance AP or device hotspot function, SoftAP support can be tested as a removable build feature.

Before accepting ESP_WIFI_SOFTAP_SUPPORT=n, prove:
1. All product and factory provisioning paths use a supported alternative.
2. No recovery or field-service workflow depends on AP startup.
3. No manufacturing fixture assumes the device exposes an AP.
4. OTA rollback/recovery does not assume AP reachability.
5. The feature capability mask and all SoftAP API consumers compile cleanly.
6. The final link map shows a real flash change and station tests still pass.

Do not infer station-only from the most common runtime path.

### 5.2 Enterprise support

Enterprise is a higher-confidence binary-pruning candidate if THERMION only joins pre-shared-key WLANs and does not support IEEE 802.1X/EAP networks.

Before disabling:
- search all source/config/manufacturing/cloud profiles for esp_wifi_sta_wpa2_ent_* API use;
- inspect EAP method and certificate provisioning code;
- verify enterprise mode is not required by deployment customers;
- confirm no other feature depends on the removed code;
- test WPA2-Personal and WPA3-Personal after the isolated change.

Kconfig explicitly says the Enterprise APIs become meaningless if support is disabled. Do not leave dead calls or promise Enterprise functionality in product documentation.

### 5.3 WPA3, SAE-H2E and OWE are distinct

- WPA3-SAE: modern personal WLAN authentication and certification relevance.
- SAE-H2E: stronger/faster SAE password-element method; pruning has a security side-channel trade.
- SAE-PK: protects against evil-twin scenarios in shared-password environments when configured and supported by AP.
- OWE-STA: privacy for open/public networks without user authentication.
- OWE-SoftAP: separate role for an open-but-encrypted SoftAP.

A requirement to connect to WPA2/WPA3 home APs does not automatically imply OWE, Enterprise, SAE-PK or SoftAP. Conversely, WPA3-SAE does not provide OWE privacy or Enterprise authentication. Map each feature to an explicit supported network profile.

### 5.4 Task stack effect is not code size

Stage 13 established:
- WPA3-SAE OR OWE-STA enabled -> 6144-byte Wi-Fi task stack base.
- Both disabled -> 3072-byte base.
- Add 512 bytes if Newlib Nano formatting is disabled.

Consequences:
- Disabling SoftAP alone does not lower the Wi-Fi task stack base.
- Disabling Enterprise alone does not lower the Wi-Fi task stack base.
- Disabling only OWE-STA while SAE remains enabled does not lower the stack base.
- Only disabling both WPA3-SAE and OWE-STA selects 3072 bytes, which conflicts with the security/certification constraints above.

The stack field is part of WIFI_INIT_CONFIG_DEFAULT() and can be overridden by application code. Actual esp_wifi_init() input and runtime high-water are authoritative.

## 6. Wi-Fi feature capability-mask construction

Pinned public header:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h

The default macro derives WIFI_FEATURE_CAPS from individual flags, including WPA3-SAE, cache TX buffers, FTM initiator/responder, GCMP/GMAC, 802.11r, Enterprise, BSS Max Idle, passive hidden-AP support, OWE SoftAP and OWE station. This mask is passed in wifi_init_config_t.feature_caps.

A bit being set does not prove a measurable flash/RAM amount. Shared routines, ROM functions and cross-feature dependencies make source-level attribution nontrivial. Use nm, objdump, linker maps and component size outputs.

## 7. Independent A/B profile design

Do not disable a feature set simultaneously. Create matched, non-deployable builds with same source, toolchain, target revision, compiler flags, TLS/OTA configuration and partition table.

| Profile | One change | Purpose | Acceptance |
|---|---|---|---|
| BASE | Current defaults | Reference | Full build/test evidence |
| AP-OFF | ESP_WIFI_SOFTAP_SUPPORT=n only | Test SoftAP code removal | Provisioning/recovery alternatives verified; no SoftAP API dependencies |
| ENTERPRISE-OFF | ESP_WIFI_ENTERPRISE_SUPPORT=n only | Test EAP/Enterprise code removal | No EAP API use or supported enterprise WLAN |
| OWE-STA-OFF | ESP_WIFI_ENABLE_WPA3_OWE_STA=n only | Test Enhanced Open station removal | Open-network privacy outside supported profiles; WPA3-SAE still works |
| OWE-AP-OFF | ESP_WIFI_ENABLE_WPA3_OWE_SOFTAP=n only | Test OWE SoftAP child feature | Only meaningful while SoftAP remains enabled |
| SAE-PK-OFF | ESP_WIFI_ENABLE_SAE_PK=n only | Test SAE-PK footprint | No supported AP/customer profile requires SAE-PK |
| H2E-OFF | ESP_WIFI_ENABLE_SAE_H2E=n only | Diagnostic security/size comparison | Not product default; explicit side-channel/security regression review |
| WPA3-OFF | ESP_WIFI_ENABLE_WPA3_SAE=n only | Boundary comparison, not presumed acceptable | Explicit certification/security approval required |

For every profile record:
- exact sdkconfig diff and generated Kconfig values;
- build command, compiler/toolchain and IDF commit;
- ELF, map, idf.py size, size-components and size-files;
- section-level flash/IRAM/DRAM/BSS changes;
- linked mbedTLS modules and crypto references;
- WIFI_FEATURE_CAPS and actual init-structure fields;
- station association matrix, PMF, WPA2/WPA3, OWE, roaming and reconnect;
- AP provisioning/recovery and factory tests;
- Wi-Fi task stack high-water and watchdog;
- OTA, TLS and thermal-control timing under traffic;
- rollback and recovery image compatibility.

Accept only if all explicitly supported product roles remain functional and security constraints are unchanged or deliberately approved.

## 8. THERMION source audit checklist

Search the independent product source for:
- every esp_wifi_init() call and wifi_init_config_t construction/override;
- esp_wifi_set_mode() uses of WIFI_MODE_AP and WIFI_MODE_APSTA;
- esp_wifi_set_config() and SoftAP paths;
- esp_wifi_sta_wpa2_ent_* APIs and EAP credential/certificate setup;
- owe_enabled, sae_pwe_h2e, sae_pk_mode, PMF and transition-disable fields;
- feature-specific compile definitions and WIFI_FEATURE_CAPS;
- provisioning transport, recovery AP and factory diagnostics;
- Newlib Nano config and actual Wi-Fi task stack field;
- generated link map and Wi-Fi/mbedTLS archive members.

Treat absence from one file as bounded search evidence, not proof that no generated code, manufacturing tooling or deployed provisioning flow needs a feature.

## 9. Clean-room and safety boundary

- Uses public ESP-IDF v6.1.1 Kconfig, public headers and official performance/security guides.
- No Espressif proprietary Wi-Fi implementation, private firmware, credentials or binary is copied.
- No production feature is disabled and no Kconfig is changed.
- No numerical flash saving or task-stack saving is claimed for THERMION.
- Actual product station/SoftAP/Enterprise requirements, source callsites, target sdkconfig and final map remain open.
- Independent clean-room review and applicable thermal P0 safety gates remain open.

## 10. References

1. ESP-IDF v6.1.1 Wi-Fi Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
2. ESP-IDF v6.1.1 Wi-Fi initialization/feature mask:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
3. ESP-IDF v6.1.1 Wi-Fi security:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-security.rst
4. ESP-IDF v6.1.1 size optimization guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

## 11. Conclusion

The cleanest Wi-Fi binary-size candidates are SoftAP and Enterprise only if THERMION's product role is proven not to need them. WPA3, SAE-H2E, OWE and Enterprise are distinct security/network capabilities and must be pruned independently. The 6144-byte Wi-Fi task-stack branch is tied only to WPA3-SAE OR OWE-STA; disabling SoftAP or Enterprise cannot reclaim it. Next inspect THERMION's actual initialization callsites and provisioning/network-role requirements, then run one-feature-at-a-time matched C3 size builds before accepting any removal.
