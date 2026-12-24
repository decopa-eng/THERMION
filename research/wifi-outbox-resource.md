# Stage 34 — Wi-Fi buffer configuration and MQTT outbox lifetime

Ajan 00 / 2026-12-24. Six official Panda_Breath application BINs pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](wifi-outbox-resource-evidence.json). Bounded local stack-store propagation and operand checks; matching public SDK contracts. No vendor implementation, firmware bytes, disassembly or credential contents published.

## THM-RES-009 — six-image Wi-Fi initialization requests

The public wifi_init_config_t definitions in [v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_wifi/include/esp_wifi.h) and [v5.3.3](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_wifi/include/esp_wifi.h) identify the final magic 0x1f2f3f4f. All six images have a selected magic construction followed by a stack store and init-candidate call. The five 1.x selected records begin at sp+8, magic offset 208; 04.x starts at sp, magic offset 216, consistent with two additional SDK fields. The bounded local constant tracker resolves twenty shared named fields, with exact store sites in JSON. In 04.x the selected init wrapper also checks an initialized flag, invokes a driver candidate and checks its return; the selected separate consumer reads magic at +216 and compares against the SDK constant. No complete call graph or recovered ELF symbol identity asserted.

| Shared field | Selected value in all 6 |
|---|---:|
| Static RX buffers | 10 |
| Dynamic RX buffer limit | 32 |
| TX type | 0 (static) |
| Static TX buffers | 16 |
| Dynamic TX buffers | 0 |
| RX management buffer type/count | 0 / 5 |
| Cache TX buffers | 0 |
| RX/TX AMPDU | 1 / 1 |
| RX BA window | 6 |
| Management short buffers | 32 |

TX type 0 agrees with the public Kconfig static selection. The selected sta_disconnected_pm flag equals one in all six; this does not establish the active connected-station modem-sleep mode (Stage 31 remains open). Feature-capability low word differs (1 versus 161); its bit semantics are not assigned. The selected 04.x extra fields have values 1 and 0. No assumption about HE operation.

## THM-RES-010 — resource estimate, not a heap measurement

Both pinned [v5.1.4 Kconfig](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_wifi/Kconfig) and [v5.3.3 Kconfig](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_wifi/Kconfig) describe each static RX/TX buffer as approximately 1.6 KB and describe lifetime at initialization/deinitialization. For the observed 26 selected static buffer requests, an illustrative decimal estimate is about 41.6 kB. Actual driver memory, alignment, metadata, management, dynamic RX frame lengths, network stack and TLS allocations are unmeasured. Static TX is not evidence that all buffers are allocated concurrently in a measured boot. No sizing change or savings claim authorized.

## THM-RES-011 — MQTT outbox per-message resource path

04.x outbox enqueue candidate 0x42017938 matches the pinned [mqtt_outbox.c](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/lib/mqtt_outbox.c) structure: one 40-byte metadata allocation, separate payload allocation based on the sum of initial and remaining data lengths, null check and metadata free on payload allocation failure, initial/conditional remaining data copy, list append and accounting update. The payload capability argument is 4096, consistent with MALLOC_CAP_DEFAULT in the [SDK heap header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/heap/include/esp_heap_caps.h). The selected direct caller at 0x420156ba passes a time value from 0x42017d12. Stage 33's configured outbox limits therefore remain distinct from physical heap demand: accounting includes message lengths while per-item metadata and allocator overhead are additional. No exhaustive allocation-failure or concurrency test.

## THM-RES-012 — outbox expiry versus inbound freshness

The selected caller at 0x4201577a supplies an age limit of 30000 (0x7000+1328) to candidate 0x42017b66 after a time helper call. The candidate computes a two-word age difference, compares against supplied limit, unlinks selected expired entries, frees payload and metadata and decrements accounting. The separate delete-all candidate 0x42017c1e also decrements accounting and frees both allocations. This strongly matches the pinned SDK [client expiry call](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/mqtt_client.c#L1526-L1540), [outbox expiry behavior](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/lib/mqtt_outbox.c), [default timeout](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/lib/include/mqtt_config.h) and [millisecond clock contract](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/lib/platform_esp32_idf.c). Nominal outbound queue age is 30 seconds, not inbound telemetry TTL, guaranteed reclamation deadline or safety deadline. No measured expiry under task starvation or reconnect burst.

Independent research targets: characterize actual Wi-Fi static/dynamic buffers and TLS allocations on isolated target under matched workload; bounded item-count and byte budgets, high-watermark, failure-path and reconnect stress tests; maintain independent fresh-data and hardware safety requirements. No production parameters selected. No P0 closure, deployment or physical operation. GNU C++23 / ESP-IDF 6.1.1 unchanged.
