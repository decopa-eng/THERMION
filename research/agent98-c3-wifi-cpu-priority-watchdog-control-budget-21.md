# Agent 98 — ESP32-C3 Wi-Fi CPU Priority, Watchdog and Thermal-Control Scheduling Budget 21
Date: 2026-12-24 | Framework: ESP-IDF v6.1.1 | Target: ESP32-C3 single-core
Status: SDK contracts verified; THERMION task inventory, effective sdkconfig, control deadlines and runtime CPU traces remain open.

## 1. Executive findings
1. Espressif documents the Wi-Fi task at priority 23, ESP Timer task at 22, default event-loop task at 20, TCP/IP task at 18, and application main task at 1. These are SDK task defaults/documented values, not a verified THERMION runtime map.
2. ESP32-C3 is single-core. The configurable Wi-Fi task core choice depends on !FREERTOS_UNICORE and is therefore not a C3 load-balancing option. All runnable work competes on one CPU.
3. Wi-Fi priority 23 is above event 20 and TCP/IP 18. Under sustained Wi-Fi-task readiness, lower-priority event and TCP/IP work can be delayed until Wi-Fi blocks/yields. This is a stress-test requirement, not proof of a defect under normal traffic.
4. Default event handlers execute serially. A long event callback delays every later callback; Wi-Fi priority 23 can preempt event priority 20. Callback runtime and priority inversion/queue dependencies can propagate network latency.
5. ESP Timer task priority is 22. Task-dispatched timer callbacks therefore run close to Wi-Fi priority. Keep them bounded; do not perform TLS, MQTT, OTA, flash, synchronous DHCP/DNS/netif calls or large logging in timer callbacks.
6. FREERTOS_HZ defaults to 100 Hz, a nominal 10 ms tick. This is not a guarantee of 10 ms scheduling latency or a control deadline.
7. Interrupt Watchdog defaults enabled where supported. Timeout is 300 ms without SPIRAM and 800 ms with SPIRAM. It detects a tick interrupt not being serviced due to long interrupt masking or an ISR that fails to return; it is not a task-deadline monitor.
8. Task Watchdog defaults enabled and auto-initialized, timeout 5 seconds, panic default off, CPU0 idle task watched. Idle starvation is a CPU starvation signal, but a healthy TWDT does not prove a sub-second thermal deadline.
9. Resetting TWDT from one task does not prove another control task is healthy. Measure per-task deadlines and heartbeats independently.
10. Do not disable/extend watchdogs as an optimization. Do not raise thermal-task priority above Wi-Fi by guesswork: that can starve driver work, trigger packet loss/retransmissions and create more CPU load.
11. The public Wi-Fi init structure exposes task core and stack size; the inspected public init macro does not expose a normal application Kconfig knob for Wi-Fi task priority. Do not treat priority modification as a supported optimization.
12. The correct next experiment is a single-core scheduling trace under Wi-Fi bursts, reconnect, scan, MQTT/TLS and OTA while recording thermal-control deadlines, event callback time, TCP/IP waits and watchdog events.

## 2. Documented task-priority map
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/speed.rst

| Task | Documented priority | Multi-core placement | C3 interpretation |
|---|---:|---|---|
| Wi-Fi driver | 23 | Core 0 by default; core choice configurable where available | Highest of these network/system tasks |
| ESP Timer | 22 | Core 0 | Competes directly with Wi-Fi |
| Default ESP Event | 20 | Core 0 | Serial handler dispatch below Wi-Fi/timer |
| TCP/IP | 18 | No affinity by default in documented multi-core path | Lower priority on the same C3 CPU |
| Application main | 1 | Core 0 default | Initialization task; not a control-loop template |
| Conditional supplicant tasks (WPS/EAP-TLS/DPP/BTM) | 2 | Not pinned in multi-core guide | Additional low-priority tasks when enabled |

These are documented framework priorities. They do not establish the priority of THERMION-created tasks.

### 2.1 Single-core implications
The Wi-Fi core selection Kconfig is conditioned on !FREERTOS_UNICORE. On C3 there is no second CPU to absorb Wi-Fi work. Scheduling control is temporal: bounded execution, bounded critical sections, no busy loops, no blocking callbacks, explicit deadlines and worst-case response-time measurement.
Do not assign a control task above Wi-Fi on intuition alone. Measure both control response and network servicing/retransmission under the same workload.

## 3. ESP Timer and event-loop contention
ESP Timer priority is 22; default event priority is 20. Task-dispatched callbacks run in those high-priority system tasks.
- Timer callbacks should update minimal state or notify a worker; avoid synchronous network APIs, TLS/MQTT/OTA, flash and large logs.
- Event callbacks should validate, copy a small state snapshot, notify a dedicated worker and return.
- Do not make thermal control depend on completion of Wi-Fi/IP events.
- Use latest-value/coalescing queues only for replaceable telemetry; safety-relevant faults/transitions need sticky state or reliable delivery.
- Avoid an event callback waiting on a worker whose progress depends on another event from the same serialized loop.

## 4. FreeRTOS tick
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/Kconfig
FREERTOS_HZ defaults to 100 Hz; nominal tick interval is 10 ms. This is not a hard real-time guarantee: interrupts, higher-priority work, blocking and queue dependencies can extend runnable latency. Sub-10-ms control must use a suitable timer/peripheral mechanism and be measured for resolution and jitter. vTaskDelay(1) must not be treated as a precise deadline under all load.

## 5. Interrupt Watchdog
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
Defaults: ESP_INT_WDT enabled where supported; timeout 300 ms without SPIRAM and 800 ms with SPIRAM; range 10–10000 ms. The SDK asserts timeout is at least twice the RTOS tick period.
The implementation registers a FreeRTOS tick hook and routes the watchdog interrupt. It detects long interrupt masking or an ISR that does not return. A task running too long with interrupts enabled may not trigger IWDT. An overlong ISR or critical section may. Do not raise the timeout to hide a latency defect. Read the effective SPIRAM branch from generated sdkconfig.

## 6. Task Watchdog and idle starvation
Source: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
Defaults: task watchdog enabled and auto-initialized; timeout 5 s; panic-on-timeout off; CPU0 Idle Task watched. Kconfig states idle monitoring detects CPU starvation because FreeRTOS household tasks need idle runtime.
TWDT is a coarse liveness/starvation detector. It does not certify control-loop deadline, jitter or sensor sample age. A busy higher-priority task can starve idle even if another control task appears functional. Do not disable idle subscription to suppress warnings before finding the CPU hog.
Add a separate control heartbeat/deadline monitor recording release/start/finish time, execution time, deadline, miss count, maximum jitter and age of sensor data used for output.

## 7. Wi-Fi task core and stack
Sources: https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig and https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
The Wi-Fi core choice is conditioned on !FREERTOS_UNICORE and defaults to Core 0 where available. wifi_init_config_t includes wifi_task_core_id and wifi_task_stack_size. WIFI_INIT_CONFIG_DEFAULT passes the Kconfig-derived core ID and feature-dependent stack size. esp_wifi_init allocates driver resources and starts the Wi-Fi task.
For C3, core pinning is not a load-balancing lever. Stack capacity is separate from task priority/runtime. The public init structure does not expose a normal caller priority field. Do not infer priority from stack/core fields.

## 8. Ranked experiments and acceptance
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| SCHED-01 | Baseline task map | Capture task name, priority, affinity, stack high-water and state | Every task owner/core understood |
| SCHED-02 | Thermal deadline trace | Timestamp release/start/end via GPIO or cycle counter | Zero unexplained misses; explicit jitter/sample-age bounds |
| SCHED-03 | Wi-Fi burst interference | RX/TX, reconnect storm, scan, MQTT/TLS | Control deadline met; no Wi-Fi servicing starvation |
| SCHED-04 | Event callback audit | Per-handler timing and blocking wait instrumentation | Bounded callbacks; no network/flash blocking |
| SCHED-05 | ESP Timer callback audit | Identify task vs ISR dispatch and maximum runtime | Bounded, nonblocking callbacks |
| WDT-06 | IWDT fault injection | Diagnostic controlled interrupt-mask/ISR-overrun test | Fires at configured bounds; production settings unchanged |
| WDT-07 | TWDT starvation test | Controlled busy-loop and idle subscription | Starvation reported and recovery verified |
| SCHED-08 | Flash/OTA interference | OTA flash writes plus Wi-Fi/MQTT/control | Control timing safe through flash critical windows |
| SCHED-09 | Priority sensitivity | Change only application-owned worker priority across matched runs | Control and network requirements both met |

Each run reports control p50/p95/p99/max execution, release/start/completion jitter, deadline misses, sensor sample age, Wi-Fi RX/TX high-water, TCP/IP/event drops, per-task runtime, idle percentage and watchdog warnings. Never accept a priority change from intuition or a quiet-network test.

## 9. THERMION source audit required
Inspect the complete product checkout for xTaskCreate*/xTaskCreateStatic*, esp_timer_create dispatch methods/callbacks, event handler registrations, Wi-Fi/TCPIP task effective sdkconfig, portENTER_CRITICAL and interrupt disable/enable, ISR paths, busy loops, TWDT subscriptions/resets, thermal sampling/actuation deadlines, sensor-age checks and OTA flash/cache-disabled windows.
This pass did not inspect the complete THERMION product checkout or runtime traces. It does not claim that THERMION currently violates deadlines or that a specific priority adjustment is needed.

## 10. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 performance guide, Wi-Fi public Kconfig/header, FreeRTOS Kconfig and system watchdog sources only.
- No proprietary driver implementation, vendor binary or private firmware copied.
- No production task priority, stack, watchdog timeout, tick rate or interrupt policy changed.
- No measured THERMION CPU/timing/watchdog improvement claimed.
- Actual task inventory, sdkconfig, thermal deadline and simultaneous-load traces remain open.
- Independent clean-room review and applicable thermal P0 gates remain open.

## 11. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/performance/speed.rst
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/Kconfig
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_wifi/include/esp_wifi.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/int_wdt.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/task_wdt/task_wdt.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/Kconfig

## 12. Conclusion
The C3 scheduling fact is that Wi-Fi priority 23, ESP Timer 22, event 20 and TCP/IP 18 compete on one core. Control deadlines therefore cannot be evaluated apart from Wi-Fi bursts, event callback duration, TCP/IP IPC waits and flash/OTA behavior. Keep watchdogs enabled, do not raise the thermal task above Wi-Fi by guesswork, and accept scheduling changes only after measured response-time tests under simultaneous worst-case workloads.