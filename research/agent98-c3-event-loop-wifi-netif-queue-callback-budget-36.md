# Agent 98 — ESP32-C3 Event Loop, Wi-Fi/Netif Queueing and Callback Budget 36
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core)
Method: pinned ESP-IDF event-loop implementation, Wi-Fi default-handler registration, ESP-NETIF lwIP glue, system Kconfig, task priority/stack declarations and event-loop documentation.
Status: SDK event delivery/ownership contracts verified; THERMION event-handler inventory, event burst rates, generated sdkconfig and runtime queue/latency measurements remain open.

## 1. Executive findings
1. The default system event loop is a dedicated FreeRTOS task named `sys_evt`, pinned to CPU0. Its queue defaults to 32 entries, configured stack is 2,304 bytes, and task priority is 20 in the documented built-in task-priority table. Because ESP32-C3 is single-core, every system event callback competes directly with the thermal-control, TCP/IP, Wi-Fi and application tasks.
2. The configured event-task stack is not the final task allocation. `esp_task.h` adds `TASK_EXTRA_STACK_SIZE=512` unless Newlib Nano formatting is selected; with the normal non-Newlib-Nano profile this yields 2,816 bytes. If `CONFIG_LWIP_TCPIP_CORE_LOCKING` is enabled, another 2,048 bytes are added, yielding 4,864 bytes under the same stack-extra condition. Resolve effective sdkconfig before budgeting.
3. Event handlers execute synchronously and serially on the event-loop task. One slow callback delays every later handler/event on that loop. A callback that performs I2C transactions, DNS/socket work, TLS handshakes, flash/NVS operations, large logs or blocking waits can delay Wi-Fi state transitions and IP lifecycle handlers.
4. Default event queue size 32 is a queue capacity, not 32 payload buffers preallocated at boot. The queue stores event-post records. Larger event data is copied into heap storage and retained until the queued event has been dispatched and its post record is deleted; this creates burst-dependent transient heap pressure.
5. With `CONFIG_ESP_EVENT_POST_FROM_ISR=y` (default), task-context event payloads at or below the inline value storage are copied inline; larger task-context payloads are heap-allocated and copied. The configured inline threshold defaults to 4 bytes. With ISR posting enabled, `esp_event_isr_post_to()` rejects payloads larger than the inline storage with `ESP_ERR_INVALID_ARG`; it does not allocate an event payload in ISR context.
6. If `CONFIG_ESP_EVENT_POST_FROM_ISR=n`, the task posting path always allocates a persistent heap copy for non-empty event data. This changes allocation frequency and fragmentation behavior even for small payloads.
7. Posting to a full event queue returns `ESP_ERR_TIMEOUT`; task-context callers may wait up to `ticks_to_wait`, while ISR posting uses `xQueueSendToBackFromISR()` and cannot wait for queue space. Queue failure deletes the just-created post record and increments the dropped-event counter only when profiling is enabled. Every producer must check and handle the return value.
8. The event queue depth therefore trades burst tolerance against static queue memory and queueing delay. Increasing it does not make the event task faster and can increase the number of copied dynamic payloads retained during a long handler.
9. ESP-NETIF/Wi-Fi default handlers are registered on the default event loop. They drive interface start/stop/connect/disconnect and address lifecycle behavior. Application handlers should be registered after `esp_netif_attach()` so internal system handlers are registered first; the documentation states registration order determines dispatch order for matching handlers.
10. The ESP-NETIF default handler layer converts Wi-Fi/IP events into network-interface state transitions and may call DHCP/IP operations. An application callback registered ahead of system handlers can observe or block before those state transitions; follow the documented init/attach/register ordering.
11. The event-loop handler registry is implemented with linked lists. The source comments that lookup is O(n); it explicitly notes that a red-black tree was benchmarked but was not sufficiently faster to justify extra per-node pointers. Keep handler registrations bounded and avoid rapidly registering/unregistering handlers in hot paths.
12. The public event-loop documentation generally forbids registering or unregistering handlers from within a handler on the same loop, except that a handler may unregister itself. Violating this can conflict with the loop's serialized dispatch/mutex model.
13. `CONFIG_ESP_EVENT_LOOP_PROFILING` defaults off. When enabled it tracks events received/dropped, per-handler invocation counts and cumulative execution time; each callback is timed with `esp_timer_get_time()`. This is valuable for diagnostics, but its added counters/timing calls must be excluded from the clean production CPU/RAM baseline.
14. `CONFIG_ESP_EVENT_POST_FROM_IRAM_ISR` defaults on and places `esp_event_post()`/`esp_event_post_to()` APIs in IRAM. `CONFIG_ESP_EVENT_LOOP_IN_EXT_RAM` defaults off and requires PSRAM/task support. If external event-loop allocation is enabled while IRAM ISR posting is also enabled, queue-related allocations remain internal RAM to preserve the ISR-safe path.
15. The C3 application should not use the system event loop as a high-rate telemetry/data path. It is suitable for state-change notifications. Coalesce replaceable state events, keep payloads small, post only on state transitions, and hand off heavier work to dedicated tasks through bounded application queues.

## 2. Default system event-loop configuration
Sources: `components/esp_system/Kconfig`, `components/esp_event/default_event_loop.c`, `components/esp_system/include/esp_task.h`, and the ESP-IDF performance task-priority guide.

| Property | ESP-IDF v6.1.1 default |
|---|---:|
| Queue depth | 32 events |
| Event task name | `sys_evt` |
| Configured task stack | 2,304 bytes |
| Extra stack in normal non-Newlib-Nano profile | +512 bytes |
| Effective stack in that profile | 2,816 bytes |
| If lwIP core locking is enabled | +2,048 additional bytes |
| Built-in priority | 20 |
| CPU affinity | CPU0 |
| Profiling | Disabled |
| ISR posting | Enabled |
| Inline event-data threshold | 4 bytes |
| IRAM ISR post API placement | Enabled |
| Event-loop allocation in external RAM | Disabled |

The task priority and affinity are documented for the default loop. Custom event loops created with `esp_event_loop_create()` may use different task, priority, stack, affinity or no dedicated task.

## 3. Event payload ownership and allocation
Task-context post path (`esp_event_post_to()`):
1. Validates the event identifiers and increments the in-flight post count.
2. Creates a local event-post record.
3. With ISR posting support enabled, payloads that fit the inline value storage are copied directly into the post record; larger payloads are `calloc()`-allocated, copied and marked as allocated.
4. With ISR posting support disabled, every non-empty payload is copied into a heap allocation.
5. Enqueues the post record.
6. If enqueue fails, the post record and allocated payload are deleted and `ESP_ERR_TIMEOUT` is returned.
7. After dispatch, the event record is released; heap-backed payload storage does not belong to the receiving handler after the callback returns.

Consequences:
- A handler must copy any payload it needs to retain beyond its callback; it must not keep the transient event-data pointer.
- A producer must keep the source payload valid only until `esp_event_post_to()` returns because the posting API copies the bytes.
- Large, frequent event payloads create alloc/free churn and transient heap peaks.
- Prefer small POD event payloads (state, reason, handle, timestamp) and let the consumer fetch larger context from its owning component.

ISR post path (`esp_event_isr_post_to()`):
- Uses `xQueueSendToBackFromISR()`.
- It copies data only into the event record's fixed inline value storage.
- Payload larger than the inline storage is rejected with `ESP_ERR_INVALID_ARG`.
- It does not wait for queue space; a full queue returns a failure.
- The caller must propagate/record the ISR posting result without logging or blocking inside the ISR.

## 4. Queue pressure and overload semantics
The default queue depth of 32 means a maximum of 32 event-post records can be pending at once. It does not mean 32 full payload buffers are statically reserved.

Failure/overload model:
- Queue full + task post with zero wait: immediate `ESP_ERR_TIMEOUT`.
- Queue full + task post with finite wait: caller blocks up to the supplied tick budget; at 100 Hz one RTOS tick is 10 ms.
- Queue full + ISR post: immediate failure; no wait/retry in ISR.
- Event loop task stuck in a handler: queue occupancy rises even if the event producers are functioning correctly.
- Payload allocation failure before enqueue: `ESP_ERR_NO_MEM`.

Recommended producer policy:
1. Check every `esp_event_post()`/`esp_event_post_to()` return value.
2. Distinguish no-memory from queue-timeout and invalid ISR payload size.
3. Coalesce replaceable state updates rather than enqueueing every intermediate measurement.
4. Never drop safety trip or fault-latch transitions silently; use a dedicated safety path in addition to event notification.
5. Avoid `portMAX_DELAY` for state notifications from control-critical tasks.
6. Do not increase queue depth until handler execution time and actual queue high-water prove the queue is undersized.

## 5. Callback serialization and C3 scheduling
The event-loop task calls each matching handler synchronously before continuing to the next event. Handler cost adds directly to event-dispatch latency.

On C3, the default system event task has priority 20 and runs on CPU0. This can be beneficial for prompt network state handling but makes application callbacks high-impact: long work can starve lower-priority tasks and delay the thermal-control loop if priorities are misdesigned.

Callback design contract:
- Keep work bounded, ideally only state capture, validation and task notification.
- Do not block on I2C, network sockets, DNS, TLS, flash, NVS, long mutex waits or application queues with unbounded waits.
- Do not perform high-volume log formatting or heap allocation in event callbacks.
- Do not hold application mutexes while calling event-loop APIs if another handler can acquire them; avoid cross-loop lock inversion.
- Move reconnect, credential, telemetry and discovery work into explicit service tasks.
- For each handler record worst-case execution time, not just average time.

## 6. Wi-Fi and ESP-NETIF lifecycle ordering
Sources: `components/esp_wifi/src/wifi_default.c`, `components/esp_netif/lwip/esp_netif_lwip.c`, and `docs/en/api-reference/network/esp_netif.rst`.

Observed lifecycle:
1. `esp_event_loop_create_default()` creates the `sys_evt` task and queue.
2. Default network interface is created and its driver attached.
3. Wi-Fi default event handlers register for STA/AP start, stop, connect, disconnect and related events.
4. ESP-NETIF registers/uses system event handlers to update netif, DHCP and IP state.
5. Application event handlers should be registered after `esp_netif_attach()` so internal handlers are registered first.

The ESP-NETIF guide explicitly states that event handlers execute in registration order for matching events. The recommended registration sequence prevents an application callback from running before the internal ESP-NETIF state transition that the application expects to observe.

Do not assume Wi-Fi link-connected and IP-acquired are the same state. Handle Wi-Fi connection, IP acquisition, IP loss and netif-down as distinct transitions; application network readiness should be tied to the appropriate IP event and interface.

## 7. Handler registry cost and lifecycle
The event-loop source documents O(n) linked-list lookup and notes that an RB-tree variant was not sufficiently faster to justify per-node pointer overhead.

Each registered handler allocates a handler node and a handler context from the event allocator. Repeated registration/unregistration creates allocation/free activity. Keep handler count bounded and register at initialization rather than in frequent operational paths.

Registration/dispatch rules:
- Matching handlers run in registration order.
- Multiple tasks concurrently registering handlers can interleave their registration order.
- A handler generally must not register/unregister another handler on the same event loop while dispatch is active.
- Self-unregistration is the documented exception.
- Unregistering a handler from another task must account for queued/in-flight events and safe object lifetime.

## 8. Profiling and diagnostic strategy
`CONFIG_ESP_EVENT_LOOP_PROFILING` defaults off. When enabled, the library records:
- events posted/received;
- events dropped due to a full queue;
- handler invocation count;
- cumulative handler execution time.

The source brackets every callback with `esp_timer_get_time()` in profiling mode. Use this in a diagnostic build to find slow handlers and queue drops, then repeat final CPU/latency measurements with profiling disabled.

Diagnostic test cases:
- Burst the normal Wi-Fi connect/disconnect/IP-acquired/IP-lost event sequence.
- Add a deliberately slow test handler and verify queue growth/drop counters.
- Post event payloads below/above 4 bytes from task context and validate allocation paths.
- Attempt >4-byte ISR event payload and verify deterministic rejection.
- Fill the event queue from multiple producers and verify timeout propagation.
- Compare event task stack high-water before/after heavy logging and lwIP core-locking mode.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| EVT-01 | Default loop resource inventory | Capture generated queue/stack/priority and task state | Runtime matches declared baseline |
| EVT-02 | Handler WCET | Enable profiling and record per-handler max externally | No unbounded callback; control p99/max remains within budget |
| EVT-03 | Queue saturation | Multi-producer burst + slow handler | All failures surfaced; no safety state lost |
| EVT-04 | Payload ownership | 4-byte inline vs larger heap-backed event | No retained transient pointer; bounded alloc/free |
| EVT-05 | ISR posting | Test inline payload sizes and full-queue behavior | No unsupported payload or blocking ISR call |
| EVT-06 | Registration ordering | Attach netif, then register application handlers | Internal interface state is updated before application observer |
| EVT-07 | Callback deferral | Move heavy work into dedicated task | Shorter event callback WCET and lower queue delay |
| EVT-08 | Queue depth A/B | Default 32 vs measured candidate | No drops under target workload; RAM/latency trade accepted |
| EVT-09 | Stack high-water | Wi-Fi/IP transitions + error logs + core locking | Safe margin across every handler path |
| EVT-10 | Profiling perturbation | Profiling on/off matched workload | Acceptance metrics use profiling-off build |

## 10. Measurement contract
Record exact IDF/sdkconfig, queue depth, event-task priority/core/stack allocation, task high-water, handler count and registration order, per-handler invocation count and WCET, queue current/high-water, events posted/received/dropped, post result codes, payload sizes and heap allocation counts, event task CPU runtime, system event to application reaction latency, Wi-Fi connect/disconnect and IP event timestamps, netif/DHCP state timestamps, thermal-control release/start/finish jitter.

Stress Wi-Fi connect/disconnect storms, AP loss/recovery, DHCP renew/rebind, IP loss timer, simultaneous TLS/OTA/NVS operations, multiple event producers, large payload tasks, ISR notifications and maximum application callback load. Capture p50/p95/p99/max event delay and event-handler execution time.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 event-loop implementation/API/Kconfig, Wi-Fi default event handlers, ESP-NETIF glue and official documentation only.
- No proprietary Wi-Fi firmware, private binaries, credentials or customer traffic copied.
- No event queue size, task priority/stack, profiling, callback or ISR posting configuration changed.
- No THERMION event latency, RAM saving or CPU improvement claimed.
- Actual handler inventory, generated sdkconfig, queue high-water and runtime callback WCET remain open.
- Safety shutdown and hardware thermal cutoff must not depend on system event queue delivery.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/esp_event.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/default_event_loop.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/Kconfig
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_event/include/esp_event.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/src/wifi_default.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_netif/lwip/esp_netif_lwip.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task.h
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/esp_event.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/network/esp_netif.rst
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/speed.rst

## 13. Conclusion
The default event loop is a high-priority, single-core serialized execution path with a 32-entry queue. Its event payload ownership can allocate transient heap, its ISR posting path is limited to inline payloads, and one slow handler can delay all Wi-Fi/IP lifecycle processing. Keep callbacks short, register application observers after netif attachment, check every post result, use profiling only diagnostically, and keep actuator safety outside the event system.