# Agent 98 — ESP32-C3 Event-Loop Queue, Payload Lifetime and Network Callback Budget 17
Date: 2026-12-24
Framework: ESP-IDF v6.1.1
Target: ESP32-C3
Status: pinned source contracts verified; THERMION callbacks, effective sdkconfig and runtime queue/stack telemetry remain open

## 1. Executive findings

1. The default system event loop uses a queue depth of 32 (CONFIG_ESP_SYSTEM_EVENT_QUEUE_SIZE, default 32) and creates a dedicated task named sys_evt, pinned to core 0. Its priority is ESP_TASK_PRIO_MAX - 5.
2. The event task stack is derived, not simply the 2304-byte Kconfig base. ESP_TASKD_EVENT_STACK equals CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE + TASK_EXTRA_STACK_SIZE, plus another 2048 bytes when CONFIG_LWIP_TCPIP_CORE_LOCKING is enabled. TASK_EXTRA_STACK_SIZE is 0 with Newlib Nano and 512 otherwise.
3. In normal task context, esp_event_post_to() creates a persistent heap copy of every non-empty event payload before enqueueing it. The queued item stores a pointer to that copy. The copy is freed after all matching handlers run, or immediately if queue insertion fails. Pending payload memory therefore scales with queue occupancy and each payload size; queue depth alone is not a byte budget.
4. With CONFIG_ESP_EVENT_POST_FROM_ISR=y (default), payloads no larger than the configured inline storage (default 4 bytes) are copied into the queue record. Larger task-context posts still allocate a heap copy. The ISR-specific post API rejects data larger than the inline storage; at the default setting this is 4 bytes.
5. Queue insertion failure returns ESP_ERR_TIMEOUT from task-context posting and the payload copy is freed. ISR posting returns ESP_FAIL if the queue is full. These are overload signals; callers must not silently ignore them for connectivity/recovery events.
6. Event handlers execute sequentially on the loop task while holding the loop's recursive mutex. A slow handler delays every later event on that loop. Callbacks must not perform long TLS, MQTT, OTA, flash or retry work synchronously; they should notify a dedicated worker.
7. A handler that posts back to the same loop is enqueued with zero wait rather than blocking on itself. If the queue is full, that nested post can fail immediately.
8. CONFIG_ESP_EVENT_LOOP_PROFILING defaults off. When enabled, it tracks received/dropped events and per-handler invocation count/total runtime. esp_event_dump() is a no-op when profiling is disabled. Profiling wraps callbacks with esp_timer_get_time(), so compare instrumented and uninstrumented builds.
9. Wi-Fi default handlers register STA start/stop/connected/disconnected and IP got-IP events. These callbacks invoke ESP-NETIF actions; connect starts DHCP when appropriate, disconnect brings the netif down. A callback delay therefore delays network-state progression.
10. ESP-NETIF's static-IP connected path posts an IP_EVENT_GOT_IP event with zero wait. If the system event queue is saturated, this post can fail.

## 2. Default system event loop sizing

The default-loop creation source passes:
- Queue size: CONFIG_ESP_SYSTEM_EVENT_QUEUE_SIZE.
- Task name: sys_evt.
- Stack: ESP_TASKD_EVENT_STACK.
- Priority: ESP_TASKD_EVENT_PRIO.
- Core affinity: 0.

Kconfig defaults:
- CONFIG_ESP_SYSTEM_EVENT_QUEUE_SIZE = 32.
- CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE = 2304.

The task header defines:
- TASK_EXTRA_STACK_SIZE = 0 when CONFIG_LIBC_NEWLIB_NANO_FORMAT is enabled.
- TASK_EXTRA_STACK_SIZE = 512 otherwise.
- ESP_TASKD_EVENT_STACK = CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE + TASK_EXTRA_STACK_SIZE normally.
- With CONFIG_LWIP_TCPIP_CORE_LOCKING, another 2048 bytes are added.
- ESP_TASKD_EVENT_PRIO = ESP_TASK_PRIO_MAX - 5.

Do not report 2304 bytes as the actual task allocation without checking Newlib Nano and TCP/IP core-locking settings.

### 2.1 Queue capacity is not a heap ceiling

The FreeRTOS queue stores esp_event_post_instance_t records. With task-context payload copying, each queued event also owns a separate allocation of event_data_size bytes. Thus a 32-entry queue can retain up to 32 independent heap payload copies, with total bytes depending on actual event sizes.

Account for queue storage, queued payload allocations, event-loop object, mutex, registered handler nodes, task stack and allocator overhead. Do not estimate total event memory as 32 pointers.

The event payload is copied before queue insertion. If the queue is full, the just-created copy is freed before the call returns. A pending queued event retains its copy until dispatch completes.

## 3. Payload ownership and ISR/task-context behavior

The normal task-context path:
1. Allocates a zeroed buffer of exactly event_data_size bytes using the event allocator.
2. Copies the caller's bytes.
3. Stores the pointer in the queue post record.
4. Enqueues the record.
5. Frees the payload after handler dispatch, or on queue-post failure.

This protects handlers from stack-local/temporary caller buffers, but creates transient and queued heap usage.

Engineering implications:
- Keep event payload structures small; pass IDs/flags rather than large packet/document objects.
- Do not post large network buffers by value.
- Avoid duplicating the same state into another application queue unless required.
- Check all post return codes, especially disconnect, IP-ready, fault and OTA-state events.

Kconfig defaults:
- CONFIG_ESP_EVENT_POST_FROM_ISR = y.
- CONFIG_ESP_EVENT_POST_FROM_ISR_SIZE = 4 bytes, configurable 4–256.
- CONFIG_ESP_EVENT_POST_FROM_IRAM_ISR = y, dependent on ISR posting support.

The internal post record uses inline byte storage sized by CONFIG_ESP_EVENT_POST_FROM_ISR_SIZE (or a 4-byte fallback if absent), overlaid with a pointer union. With ISR support enabled, normal task-context posts fitting the inline area can be stored in the queue record; larger posts use a heap copy. The ISR-specific API checks the length against the inline storage and does not allocate a large payload. At the default 4-byte setting, ISR posts must carry no more than 4 bytes.

A larger inline area increases every queued post record, including those with small/no payloads. Choose it from actual ISR event needs and final queue-map evidence.

## 4. Queue overflow and callback serialization

For task-context posts, queue insertion failure frees any allocated payload, increments the dropped counter when profiling is enabled, and returns ESP_ERR_TIMEOUT.

For ISR posts, a full queue returns ESP_FAIL and increments the dropped counter when profiling is enabled.

The cleanup path prevents a payload leak, but it does not guarantee application-level recovery. A caller that ignores failure may lose a state transition. Define which events are coalescible/retryable and which need a sticky state flag or a separate reliable mailbox.

The event-loop worker:
- receives one post;
- takes the recursive loop mutex;
- executes loop-level, base-level and ID-level handlers in sequence;
- frees the payload;
- releases the mutex before processing the next event.

Consequences:
- Handler runtime directly adds to event dispatch latency.
- A handler waiting on network/TLS/MQTT/OTA/flash blocks all event delivery on that loop.
- Multiple handlers for one event add their runtimes serially.
- A handler posting to its own loop uses zero wait to avoid self-deadlock; saturation makes that nested post fail immediately.
- Avoid dependency cycles where the event task waits for work that itself needs the event task.

Recommended callback structure:
1. Validate the event and copy only a small fixed-size state snapshot or ID.
2. Update short state/notification.
3. Wake a dedicated network/state worker.
4. Worker performs reconnect, MQTT, HTTPS, OTA, flash or retry activity.
5. Worker completion posts a small result event and checks the return code.

## 5. Wi-Fi and ESP-NETIF event chain

The Wi-Fi default handler registers:
- WIFI_EVENT_STA_START
- WIFI_EVENT_STA_STOP
- WIFI_EVENT_STA_CONNECTED
- WIFI_EVENT_STA_DISCONNECTED
- SoftAP start/stop handlers when SoftAP is built
- IP_EVENT_STA_GOT_IP
- NAN events when that feature is enabled

Default actions:
- STA start initializes/starts the ESP-NETIF interface.
- STA connected raises the netif and, with DHCP client configured, starts DHCP when the client is in INIT state.
- Static-IP connected handling can post an IP got-IP event after comparing current and old IP data.
- STA disconnected brings the netif down and affects the LwIP interface/connection state.

ESP-NETIF static-IP handling posts the got-IP event with zero wait. This is a non-blocking enqueue attempt. Under queue saturation, the post can fail rather than wait.

Keep application callbacks short on the shared default loop. Inspect registration order and matching levels; make network readiness idempotent.

## 6. Profiling and evidence collection

Enable CONFIG_ESP_EVENT_LOOP_PROFILING=y in a diagnostic-only profile.

The event dump reports:
- event loop name/address;
- successfully posted event count;
- dropped event count due to a full queue;
- each handler's invocation count;
- each handler's cumulative runtime in microseconds.

The implementation measures each handler with esp_timer_get_time(). Profiling is disabled by default, and esp_event_dump() is a no-op without it.

Recommended workflow:
- Run an instrumented diagnostic build to identify event storms, queue drops and slow handlers.
- Pair it with an uninstrumented build for final latency/CPU measurements.
- Capture minimum free internal heap and largest block during event bursts.
- Correlate dropped events with Wi-Fi disconnect, DHCP, IP-ready, MQTT reconnect and OTA state transitions.
- Measure event task stack high-water under WPA3 association, reconnect storm, simultaneous OTA/MQTT and fault injection.
- Quantify profiling overhead before enabling it permanently.

## 7. Ranked experiments

| ID | Experiment | Baseline / candidate | Acceptance |
|---|---|---|---|
| EVENT-QUEUE-01 | Queue pressure | Default depth 32; inspect high-water/drops before change | No lost critical transitions; no burst saturation |
| EVENT-PAYLOAD-02 | Payload size | Current event structures vs compact IDs/flags | Lower peak heap, unchanged semantics |
| EVENT-CALLBACK-03 | Callback latency | Current handlers vs notify-and-return worker split | Bounded dispatch p99; no event-loop dependency cycle |
| EVENT-STACK-04 | Event task stack | Generated formula + runtime high-water | Margin above worst-case callbacks; no overflow |
| EVENT-ISR-05 | ISR inline bytes | Default 4-byte storage vs measured ISR needs | No invalid-size posts; no unnecessary queue-record growth |
| EVENT-PROFILE-06 | Diagnostic profiling | Profiling off/on paired builds | Drops/slow handlers identified; overhead quantified |
| NETIF-CHAIN-07 | Wi-Fi/IP chain | Disconnect/connect/DHCP/static IP under load | Idempotent readiness; no lost IP transition |
| EVENT-ERROR-08 | Full-queue errors | Force queue saturation and nested posts | All callers handle ESP_ERR_TIMEOUT/ESP_FAIL |

Do not shrink queue depth solely because average event traffic is low: the queue absorbs bursts while one task dispatches callbacks. Do not enlarge it without measuring payload-copy retention; a larger queue can retain more heap copies.

## 8. THERMION source audit

Search product inputs for:
- esp_event_loop_create_default() and custom esp_event_loop_create();
- esp_event_handler_register* and unregister paths;
- esp_event_post* return-value handling;
- maximum event payload sizes and large buffers passed as event data;
- callbacks doing blocking waits, logging-heavy work, flash writes or network operations;
- self-posting callbacks;
- Wi-Fi default handler registration and callback ordering;
- ESP-NETIF static IP/DHCP configuration and IP-ready callbacks;
- effective system event queue size, task stack, Newlib Nano and TCP/IP core-locking settings;
- event profiling and queue/stack high-water instrumentation.

GitHub code-search queries for THERMION returned no indexed matches for event APIs/default handler names. This is bounded search evidence, not proof of absence across non-indexed source, submodules, generated files or vendored artifacts. Inspect the complete checkout and effective compile_commands.json before product-specific conclusions.

## 9. Clean-room and safety boundary

- Public ESP-IDF v6.1.1 event-loop, system-task, Wi-Fi-default-handler and ESP-NETIF sources only.
- No vendor firmware, proprietary Wi-Fi implementation, credentials or binary content copied.
- No production queue depth, event stack, payload or callback changed.
- No THERMION-specific byte/latency saving claimed.
- Actual application callbacks, payload distribution, sdkconfig and runtime high-water remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 10. References

1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/esp_event.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/default_event_loop.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/include/esp_event.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/private_include/esp_event_internal.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_default.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/esp_netif_handlers.c

## 11. Conclusion

The default event loop is a bounded 32-entry queue but not a bounded-byte queue: normal event payloads are heap copies retained until sequential callback dispatch completes. The most defensible optimization is to reduce payload size and callback runtime, not blindly shrink queue depth or task stack. Profile drops and handler time, verify the generated stack formula, and keep critical Wi-Fi/IP state callbacks short and non-blocking.
