# Agent 98 — ESP32-C3 Wi-Fi Task-Stack Budget and Security-Feature Coupling 13
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Method: pinned Wi-Fi Kconfig, public initialization structure/default macro and Wi-Fi security documentation
Status: compile-time budget contract established; actual THERMION initialization callsite, task high-water and final stack allocation remain to be verified

## 1. Executive finding

The ESP-IDF v6.1.1 public Wi-Fi initialization macro couples the Wi-Fi task stack budget to two security-feature Kconfig options:

`WIFI_TASK_STACK_SIZE_BASE = 6144` when either:
- CONFIG_ESP_WIFI_ENABLE_WPA3_SAE is enabled, or
- CONFIG_ESP_WIFI_ENABLE_WPA3_OWE_STA is enabled.

Otherwise the macro selects 3072.

The Wi-Fi task stack size then adds 512 bytes when CONFIG_NEWLIB_NANO_FORMAT is disabled; when the Newlib nano format is enabled, no extra 512 bytes is added.

Both WPA3-SAE and OWE-STA default to enabled in ESP-IDF v6.1.1. Therefore, the default `WIFI_INIT_CONFIG_DEFAULT()` path selects a 6144-byte Wi-Fi task stack base, plus the conditional 512-byte non-Nano increment. The stack-size field is passed as `wifi_task_stack_size` in `wifi_init_config_t`.

This yields a 3072-byte configured stack-budget difference versus the no-SAE/no-OWE branch (before the identical Nano-format increment). It is not a claim that 3072 bytes can safely be reclaimed from a built product: the two disabled features change security compatibility, and actual application code may override the default initialization structure.

## 2. Exact source chain

### 2.1 Security features are enabled by default

Pinned ESP-IDF v6.1.1 Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig

The source declares:
- CONFIG_ESP_WIFI_ENABLE_WPA3_SAE: default y; selects ESP_WIFI_MBEDTLS_CRYPTO.
- CONFIG_ESP_WIFI_ENABLE_WPA3_OWE_STA: default y; selects ESP_WIFI_MBEDTLS_CRYPTO.
- CONFIG_ESP_WIFI_ENABLE_SAE_H2E: default y, depends on WPA3-SAE.
- CONFIG_ESP_WIFI_ENABLE_SAE_PK: default y, depends on SAE-H2E.

WPA3 and OWE are separate security capabilities:
- WPA3-Personal uses SAE and mandates PMF.
- OWE provides enhanced privacy for open/public networks without user authentication.
They must not be treated as redundant flags.

### 2.2 Stack-size selection

Pinned public header:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h

The header's compile-time logic is:

- if CONFIG_ESP_WIFI_ENABLE_WPA3_OWE_STA OR CONFIG_ESP_WIFI_ENABLE_WPA3_SAE: WIFI_TASK_STACK_SIZE_BASE = 6144;
- otherwise: WIFI_TASK_STACK_SIZE_BASE = 3072;
- if CONFIG_NEWLIB_NANO_FORMAT is false: WIFI_TASK_STACK_SIZE = WIFI_TASK_STACK_SIZE_BASE + 512;
- otherwise: WIFI_TASK_STACK_SIZE = WIFI_TASK_STACK_SIZE_BASE.

The same header defines the `wifi_task_stack_size` member of `wifi_init_config_t` as the Wi-Fi task stack size and passes `WIFI_TASK_STACK_SIZE` through `WIFI_INIT_CONFIG_DEFAULT()`.

Thus, this is not an inferred stack estimate from source complexity: it is an explicit SDK-provided configured field in the default initialization object.

### 2.3 Default initialization is configurable, not immutable

`WIFI_INIT_CONFIG_DEFAULT()` passes these Kconfig-derived values into the runtime init structure:
- static RX buffer count;
- dynamic RX buffer count;
- TX buffer mode and counts;
- AMPDU RX/TX enable flags;
- RX Block Ack window;
- Wi-Fi task stack size;
- feature capability bits;
- management buffer configuration and other feature switches.

The application may use the macro and then override fields, or may construct a custom init structure. The product's actual `esp_wifi_init()` argument is therefore authoritative. Kconfig defaults alone do not prove the actual target setting.

The public API documentation also says `esp_wifi_init()` allocates driver resources and starts the Wi-Fi task.

## 3. Security implications: do not trade away WPA3/OWE blindly

Pinned Wi-Fi security guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-security.rst

The guide states:
- WPA3-Personal uses Simultaneous Authentication of Equals (SAE), which resists offline dictionary attacks against captured handshakes.
- WPA3 mandates Protected Management Frames.
- OWE (Enhanced Open) improves privacy for open/public wireless networks without requiring user authentication.
- The v6.1.1 performance/size guide notes WPA3 is mandatory for new Wi-Fi device certifications.

Pinned size guidance:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

The size guide lists disabling WPA3-SAE as a possible binary-size reduction only if WPA3 is not required, and explicitly warns about new certification requirements.

Decision:
- Do not disable WPA3-SAE merely to reduce the task stack or Wi-Fi binary.
- Do not disable OWE-STA without confirming that open-network privacy compatibility is outside the supported product requirements.
- Disabling only OWE-STA while WPA3-SAE stays enabled does **not** move the stack formula to 3072 because the condition is an OR.
- The 3072-byte branch is available only if both WPA3-SAE and OWE-STA are disabled. That configuration is not recommended as a default product optimization.

## 4. What is and is not a RAM optimization

### Proven from the pinned SDK source
- The default init macro's task-stack field is 6144 bytes base when either security capability is enabled.
- The no-SAE/no-OWE branch is 3072 bytes base.
- A 512-byte increment is added when Newlib nano format is disabled.
- WPA3-SAE and OWE-STA are both enabled by default.
- The application can override the init structure after applying the macro.

### Not yet established for THERMION
- Whether the product uses `WIFI_INIT_CONFIG_DEFAULT()` without overrides.
- The exact effective CONFIG_NEWLIB_NANO_FORMAT value.
- Whether the selected SDK commit matches the actual THERMION build.
- Runtime Wi-Fi task stack high-water under WPA3 association, OWE association, PMF, roaming/reconnect and OTA.
- Whether the SDK stack configuration is the only relevant task stack allocation or whether product wrappers create additional tasks.

The configured stack size is a capacity, not an observed high-water mark. A lower high-water mark alone does not justify reducing configured stack without stress tests and margin.

## 5. Optimization options and admission boundaries

| Candidate | Possible effect | Security/compatibility impact | Decision |
|---|---|---|---|
| Disable only OWE-STA | May reduce selected Wi-Fi code/crypto footprint if open-network privacy is not needed | Loses OWE association capability; stack remains 6144 because WPA3-SAE remains enabled | Only with explicit product network profile; not a stack optimization |
| Disable only WPA3-SAE | May reduce code size and remove SAE feature path | Cannot connect WPA3-Personal; conflicts with WPA3 certification expectations | Do not use as generic RAM optimization |
| Disable both WPA3-SAE and OWE-STA | Changes stack base from 6144 to 3072 | Removes WPA3 and OWE capabilities; major security/interoperability loss | Not recommended for THERMION baseline |
| Keep both; measure task high-water | No immediate memory reduction | Preserves security | Preferred first step |
| Change stack size manually | Could reduce reserved stack only if proven safe | Stack overflow can corrupt control flow or crash the device | Not admissible until exact stress/high-water evidence and safety margin exist |
| Keep Newlib nano format | Avoids the conditional +512-byte stack increment in this macro | Separate libc format/API compatibility must be checked | Verify existing setting; do not change unrelated libc behavior blindly |

## 6. Required target verification

First inspect the exact application init callsite:
1. Find every `esp_wifi_init()` call.
2. Record whether it uses `WIFI_INIT_CONFIG_DEFAULT()`.
3. Record any post-macro field overrides, especially `wifi_task_stack_size`, RX/TX buffer counts, AMPDU and `rx_ba_win`.
4. Hash the effective generated sdkconfig and inspect the effective values for WPA3-SAE, OWE-STA and Newlib nano format.
5. Confirm the ESP-IDF commit and exact compiler/build configuration.

Then instrument runtime stack:
- Record the Wi-Fi task's actual stack high-water after cold start and association.
- Exercise WPA2, WPA3-SAE, OWE, PMF optional/required, AP roaming, reconnect storms, DHCP/DNS, MQTT/TLS, OTA, AP congestion and packet-reordering workloads.
- Measure the maximum observed high-water, not just idle.
- Use stack watchpoint/overflow checking in diagnostic builds.
- Keep an explicit safety margin; do not tune stack in the same build as unrelated Wi-Fi changes.
- Repeat on weak-RSSI/high-retry and simultaneous OTA+MQTT stress.

Acceptance requires no stack overflow/assertion, no regression in association/roaming/security behavior, and a predeclared margin over the worst observed high-water across the complete supported test matrix.

## 7. Relationship to the existing Agent 98 Wi-Fi memory budget

This finding is separate from the earlier persistent RX buffer estimate:
- Static RX default: 10 × approximately 1.6 KB ≈ 16 KB, retained from Wi-Fi init until deinit.
- RX BA window: default 6 with AMPDU RX enabled.
- Dynamic RX default: 32; zero means unlimited allocation.
- Wi-Fi task stack: 6144 bytes base under default WPA3-SAE/OWE-STA features, conditional +512 for non-Nano.

Do not combine these as though all are necessarily allocated from the same heap region or have identical lifetimes. The RX buffers are driver memory resources; the task stack is a task allocation. Measure internal-capability heap and stack separately.

## 8. Clean-room and safety boundaries

- Uses public ESP-IDF v6.1.1 Kconfig, public Wi-Fi header and public security documentation.
- No vendor firmware source, private binary, credentials or implementation is copied.
- No security feature, stack size or Kconfig setting is changed.
- No exact THERMION memory saving is claimed; the source establishes the configured stack-size branch only.
- Actual application init callsite, sdkconfig and runtime high-water remain open.
- Clean-room review and applicable thermal P0 gates remain open.

## 9. References

1. ESP-IDF v6.1.1 Wi-Fi Kconfig:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
2. ESP-IDF v6.1.1 Wi-Fi init structure/default macro:
https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
3. ESP-IDF v6.1.1 Wi-Fi security guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-security.rst
4. ESP-IDF v6.1.1 performance/size guide:
https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/size.rst

## 10. Conclusion

The default C3 Wi-Fi task stack budget is feature-coupled: WPA3-SAE or OWE-STA raises the stack base from 3072 to 6144 bytes. Both features are enabled by default. This is a useful RAM accounting correction, but not a license to disable security or shrink the task stack. The correct next action is to resolve THERMION's actual init structure and measure stack high-water under security, reconnect, congestion and OTA stress.
