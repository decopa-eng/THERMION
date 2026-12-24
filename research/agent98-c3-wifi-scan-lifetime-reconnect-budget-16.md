
# Agent 98 — ESP32-C3 Wi-Fi Scan Lifetime and Reconnect Starvation 16
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3

## Findings

1. The public wifi_scan_config_t.max_scan_ap_num field limits the number of AP records retained during a scan, sorted by RSSI. Zero means unlimited, not zero results. Memory-constrained applications should set a finite product-derived cap and test dense AP environments.
2. Scan results are driver-owned. After WIFI_EVENT_SCAN_DONE, the documented flow calls esp_wifi_scan_get_ap_num(), allocates caller storage, then calls esp_wifi_scan_get_ap_records(). The bulk getter frees the driver's internal scan-result memory. If the application never calls it, driver-allocated AP records are not freed. The bulk getter must be called only once per scan-done event.
3. esp_wifi_scan_get_ap_record() retrieves one AP record and frees that individual record. It is a lower-peak alternative where application logic can process candidates incrementally rather than allocate a full result array.
4. Concurrent scans are not adequately supported and should be avoided. A second task starting a scan, or a new start before the prior result event is consumed, can override/interfere with the active scan.
5. Scan start fails immediately while station connection is in progress because connection has higher priority. A reconnect loop that continuously restarts connection can starve an application scan indefinitely. The official station guide recommends a bounded consecutive-reconnect counter and delayed/backoff retries.
6. A scan caused by esp_wifi_connect() does not generate WIFI_EVENT_SCAN_DONE. The application must not wait for that event on the connect-triggered path.
7. WIFI_SCAN_PARAMS_DEFAULT_CONFIG sets active min/max dwell to 0/120 ms per channel, passive dwell to 360 ms, home-channel dwell to 30 ms, and max_offchan_duration_ms to zero (default active-scan behavior). The public type says passive dwell above 1500 ms may cause disconnection and is not recommended.
8. ESP_WIFI_SCAN_CACHE defaults off and depends on RRM. Without it scan results are flushed immediately. It is a roaming/11k cache lifetime choice, not a generic performance optimization.
9. ESP-IDF conditionally compiles roaming sources: 11KV or 11R adds common IEEE 802.11, BSS and scan sources; RRM adds rrm.c; WNM adds wnm_sta.c; 11R adds wpa_ft.c; MBO adds mbo.c. If neither 11KV nor 11R is enabled, the conditional roaming source group is empty. This is a real flash-pruning boundary, but no byte saving is claimed without a matched map.

## Scan ownership protocol

- Start one scan owner at a time; coalesce duplicate scan requests.
- On application scan completion, retrieve the result count and consume the result list exactly once.
- Bound max_scan_ap_num instead of leaving it at zero when the product has a finite candidate requirement.
- Do not start background scans while connecting.
- Use bounded reconnect attempts and capped backoff with jitter; reset failure state only after a stable connection interval.
- Give thermal/control traffic priority over background scan and roaming.
- Distinguish connect-triggered scans from application scans.

## Build and product decision

Keep 11KV, 11R, MBO, roaming app and scan cache disabled when the product has no supported network-assisted roaming/fast-transition requirement. Enable only the required bundle for multi-AP roaming, neighbor reports, BTM, FT or MBO certification. A single current AP is not proof that factory, deployment or field-service workflows never need roaming.

## Measurement plan

Capture IDF/toolchain/sdkconfig; AP count and RSSI distribution; scan channel/country filters; active/passive dwell; home dwell; off-channel bound; max_scan_ap_num; retrieval API; scan start/done times; result count; internal heap before/after repeated scans; allocation failures; overlapping scan attempts; connection/reconnect state; packet loss/retransmits; command latency and thermal sample age/output jitter.

Stress dense AP areas, hidden SSIDs, wrong password/nonexistent AP, AP reboot, weak RSSI, crowded channels, repeated connect failure, MQTT/TLS traffic and OTA. Include repeated scans without reboot to expose scan-result lifetime leaks.

## Clean-room and safety

Based on public ESP-IDF v6.1.1 API headers, Kconfig, docs and CMake source-selection rules. No production scan, roaming, reconnect or security setting changed. No THERMION heap or flash improvement measured. Actual THERMION callsites, max_scan_ap_num and final feature configuration remain open. Independent clean-room review and thermal P0 gates remain open.

## References
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi_types_generic.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-driver/overview.rst
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/wifi-driver/station-scenarios.rst
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/wpa_supplicant/CMakeLists.txt
