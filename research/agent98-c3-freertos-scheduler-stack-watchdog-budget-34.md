# Agent 98 — ESP32-C3 FreeRTOS Scheduler, Task Stack and Watchdog Budget 34
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core RISC-V)
Status: pinned FreeRTOS/Kconfig/watchdog contracts verified; generated THERMION sdkconfig, task inventory, runtime stack watermarks and timing traces remain open.

## 1. Executive findings
1. ESP32-C3 exposes one CPU core (`SOC_CPU_CORES_NUM=1`). The target therefore has no second core to absorb background work: long-running network, logging, flash, sensor or application tasks directly compete with the thermal-control task for the same CPU.
2. ESP-IDF FreeRTOS tick defaults to 100 Hz (10 ms). Tick-driven delays and timeout granularity are consequently not sub-millisecond scheduling primitives. Use `esp_timer`/hardware peripherals for precise time measurement and use task notifications or bounded waits for task coordination.
3. The optimized task-selection path defaults enabled when `FREERTOS_UNICORE && !FREERTOS_SMP`; its purpose is to accelerate ready-task selection. It is a scheduler implementation optimization, not a guarantee of bounded task latency.
4. ESP-IDF implements fixed-priority preemptive scheduling. Higher-priority ready tasks preempt lower-priority tasks, but equal-priority round-robin behavior is best-effort in the IDF scheduler model. For a single-core C3 this is simpler than SMP, but same-priority CPU-bound tasks can still create non-deterministic service delays.
5. ESP-IDF changes FreeRTOS task stack-depth units from vanilla FreeRTOS words to bytes. The default idle-task stack is 1,536 bytes and software timer-task stack is 2,048 bytes. Porting a vanilla task definition that assumes words can under-allocate stack by the architecture word-size factor.
6. Stack overflow checking defaults to canary-byte method (method 2), checked on context switches. It is more thorough than stack-pointer-range checking but slightly slower. The hardware end-of-stack watchpoint defaults off; if enabled it reserves the last 32-byte region and can reduce usable stack by up to 60 bytes due to alignment.
7. Stack-fill/high-water instrumentation is only enabled when one of the applicable configurations requires it (overflow method 2, trace facility, or high-water APIs). Measuring minimum free stack is useful, but it is a watermark over the observed workload, not proof of worst-case call depth.
8. Task Watchdog (TWDT) defaults enabled and initializes at startup; default timeout is 5 seconds and CPU0 Idle task is subscribed. This intentionally detects CPU starvation because a continuously runnable task can prevent the idle task from running and feeding the watchdog.
9. Interrupt Watchdog (IWDT) defaults enabled with a 300 ms timeout on non-PSRAM configuration (800 ms when PSRAM is enabled). It detects tick interrupts blocked by long critical sections, disabled interrupts or stuck ISR execution. The official guide requires IWDT timeout to be at least twice the FreeRTOS tick period; with 100 Hz tick, that means strictly more than 20 ms.
10. The TWDT default timeout should be at least as long as any intentionally CPU-monopolizing operation. That does not justify increasing it to mask a control-task spin loop; identify whether the idle task is starved, which subscribed task/user failed to reset, and whether the operation should instead yield or be moved to a bounded worker.
11. The Task WDT feeds the idle task from an idle hook. If application code starves idle, the WDT fires even if the control loop itself is still toggling an output. Conversely, feeding TWDT from a separate high-priority supervisor does not prove that the control path is healthy; use user subscriptions for specific code-path liveness.
12. The C3 Task WDT uses the hardware watchdog implementation; the ESP-IDF documentation's special software-TWDT-via-esp_timer case is for ESP32-C2, which has only one Timer Group. Do not apply the C2 implementation note to C3.
13. Software timer callbacks execute in the timer service task. Default timer-task priority is 1, stack is 2,048 bytes and command queue length is 10. A long callback delays all other callbacks and can cause timer command queue pressure; callbacks must only perform bounded work and notify dedicated tasks.
14. FreeRTOS software timer creation/start/reset commands are queued to the timer task. Successful enqueue is not equivalent to callback execution. Use `xTimerPendFunctionCall`/timer callbacks for short deferred work only; do not put blocking I2C, TLS, flash, logging bursts or control computations there.
15. ESP-IDF can reclaim memory for a self-deleting task only when the idle task runs. CPU starvation can therefore delay cleanup of task control blocks/stacks as well as trigger TWDT. Repeated transient task creation/deletion is a poor steady-state architecture for a constrained single-core controller.
16. Stack depth should be tuned from high-water measurements under the maximum call path, interrupt nesting, C++ wrapper, logging, TLS handshake, OTA and error paths, with a documented guard margin. Never shrink production stacks to the observed nominal watermark alone.

## 2. C3 scheduler and tick baseline
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/freertos_idf.rst

Verified configuration:
- `SOC_CPU_CORES_NUM=1`.
- `CONFIG_FREERTOS_HZ=100` by default (10 ms tick period).
- `CONFIG_FREERTOS_OPTIMIZED_SCHEDULER` defaults enabled when the single-core non-SMP configuration applies.
- ESP-IDF scheduler is fixed-priority preemptive; equal-priority time slicing is best-effort in the IDF scheduler model.

Scheduling implications:
- A high-priority CPU-bound task can starve lower-priority tasks and idle.
- `vTaskDelay(1)` is a tick-granularity yield/delay, not a precise 1 ms wait.
- Busy waits and long critical sections block the scheduling opportunities that the control and watchdog architecture relies on.
- Prefer event-driven blocking (task notifications, queues, semaphores) over periodic polling loops.
- Keep the thermal control task's execution bounded and move protocol, formatting and persistence work into lower-priority workers.

## 3. Stack units, defaults and overflow detection
ESP-IDF explicitly changes `ulStackDepth` task-creation units: vanilla FreeRTOS uses words, while ESP-IDF uses bytes.

Verified defaults:
| Item | Default |
|---|---:|
| FreeRTOS tick | 100 Hz |
| Idle task stack | 1,536 bytes |
| Timer task priority | 1 |
| Timer task stack | 2,048 bytes |
| Timer command queue | 10 entries |
| Max task name length | 16 chars |
| Task notification array entries | 1 |
| Stack overflow checking | Canary bytes / method 2 |
| End-of-stack debug watchpoint | Disabled |

Method 1 checks whether the stack pointer remains in range on context switch; it is quick but can miss overwrites between switches. Method 2 places canary bytes and checks them on context switch; it is more thorough but slightly slower.

The end-of-stack watchpoint can break when the final 32-byte stack region is overwritten, but hardware watchpoint alignment can reduce usable stack size by up to 60 bytes. It is a debug aid, not a substitute for canary/runtime high-water checks.

Stack-sizing protocol:
1. Record stack size in bytes in every task declaration and code review.
2. Enable/verify high-water measurement APIs in the diagnostic build.
3. Exercise worst-case nested calls: logging/error path, TLS handshake, OTA, JSON/protocol parsing, sensor faults and C++ wrappers.
4. Record minimum-ever free stack and maximum observed call depth.
5. Retain explicit margin for interrupt/context frames and unobserved failure paths.
6. Re-run the clean non-instrumented build; trace/task-tracking builds are not performance baselines.

## 4. Idle task and task-deletion memory reclamation
FreeRTOS deletion can defer freeing a currently running task's memory to the idle task. This is especially important on a single-core device: if the application never blocks/yields sufficiently, idle cannot perform deferred cleanup.

Consequences:
- A design that repeatedly creates short-lived tasks and self-deletes can accumulate deferred TCB/stack allocations during CPU starvation.
- TWDT idle subscription can reveal this starvation, but the symptom may be reported as IDLE0 not resetting rather than the application task that caused it.
- Prefer long-lived service tasks and bounded work queues over create/run/delete cycles.
- Before deleting another task, ensure it is in a known state, does not hold a mutex, has released resources and is not mid-transaction.

## 5. Watchdog layers and defaults
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/task_wdt/task_wdt.c
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/wdts.rst

| Watchdog | Default | Detects |
|---|---|---|
| Interrupt WDT | Enabled | FreeRTOS tick/interrupt service blocked too long |
| IWDT timeout | 300 ms without PSRAM; 800 ms with PSRAM | Long critical section, disabled interrupts or stuck ISR |
| Task WDT | Enabled | Tasks failing to yield/reset; CPU starvation |
| TWDT init | Enabled at startup | Idle task subscribed automatically |
| TWDT timeout | 5 s | Task/idle not feeding during timeout |
| TWDT panic | Configurable; default false in inspected Kconfig | Warning/backtrace by default rather than panic |

The IWDT timeout must be at least twice the FreeRTOS tick period. At 100 Hz, this is more than 20 ms. The default 300 ms gives additional room for long interrupt-disabled sections, but the right acceptance target is to eliminate long critical sections rather than merely increase the timeout.

The TWDT timeout must be at least as long as any explicitly permitted CPU-monopolizing operation. If flash erase/write or another bounded operation can cause a long task stall, use the documented flash-operation mitigation and deliberate WDT policy rather than unconditional timeout inflation.

## 6. TWDT subscription model and correct liveness
The TWDT supports:
- task subscription via `esp_task_wdt_add()`;
- task feed via `esp_task_wdt_reset()`;
- user/code-path subscription via `esp_task_wdt_add_user()`;
- user feed via `esp_task_wdt_reset_user()`;
- task/user unsubscription via the corresponding delete APIs.

On C3, CPU0 Idle is subscribed by default. `idle_hook_cb` feeds the idle task/user handle when idle executes. This makes TWDT a CPU-starvation detector.

Recommended control architecture:
1. Keep the idle task subscribed in production unless there is a documented reason not to.
2. Add a TWDT user to the thermal control cycle only if it is useful to prove that the full control-cycle checkpoint is reached.
3. Feed that user only after sensor validity, control computation and output-state verification—not from a generic supervisor loop.
4. Keep independent watchdog supervision of the control path distinct from hardware thermal cutoff.
5. Ensure all feeds occur on successful work; do not have a second task feed another task's liveness token without an explicit design.

## 7. Software timers and timer-task starvation
Default software timer settings: timer service task priority 1, stack 2,048 bytes, queue length 10.

Timer commands are sent through a queue to the timer service task. Timer callback execution is serialized within that task. A blocking callback delays subsequent timer callbacks and consumes the timer task's stack; many producers can fill the command queue.

Rules:
- Keep timer callbacks short, deterministic and non-blocking.
- Use callbacks to set a bit/notify a worker, not to perform sensor I/O or network operations.
- Do not rely on a software timer callback for an emergency output-off path.
- Check `xTimerStart`/`xTimerReset` return values; successful queueing is not proof the callback has run.
- Prefer one-shot timers or event-based timeouts over many periodic timers doing duplicate polling.

## 8. FreeRTOS tickless idle and WDT interaction
`CONFIG_FREERTOS_USE_TICKLESS_IDLE` defaults off and depends on PM support. When enabled, expected idle time controls entry into automatic light-sleep. The Kconfig default minimum idle interval is 3 ticks (30 ms at default 100 Hz) unless special conditions select 8 ticks.

ESP Timer handles its own elapsed-time accounting around light-sleep; FreeRTOS tick count and ESP Timer time should not be treated as identical. Periodic ESP Timers can prevent sleep unless `skip_unhandled_events` semantics are appropriate.

An idle task subscribed to TWDT must still get its intended idle opportunity; test watchdog feed behavior across repeated sleep/wake and tick compensation. Do not disable idle-task TWDT merely because tickless idle is enabled.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| RTOS-01 | Effective scheduler baseline | Capture sdkconfig, core count, tick rate, priorities | Runtime matches expected C3 single-core configuration |
| RTOS-02 | Priority starvation | Saturate highest-priority task while monitoring idle | No unbounded CPU monopolization; TWDT detects deliberate starvation |
| RTOS-03 | Tick granularity | Compare `vTaskDelay` with ESP Timer timestamps | No sub-tick timing assumption in control logic |
| RTOS-04 | Stack high-water | Worst-case calls for every task | Documented margin remains after all fault/log/OTA paths |
| RTOS-05 | Stack unit migration | Audit every task-creation callsite | All stack depths interpreted as bytes |
| RTOS-06 | Idle cleanup | Create/delete stress in diagnostic test | Deferred memory is reclaimed; production avoids transient-task churn |
| WDT-07 | IWDT stress | Long critical section/ISR diagnostic injection | WDT detects blocking; normal path remains below safe latency |
| WDT-08 | TWDT liveness | Idle + control user subscriptions | Only real successful control-cycle progress feeds user |
| TIMER-09 | Timer callback blocking | Deliberately block callback in diagnostic build | Test detects queue delay; production callback stays bounded |
| TIMER-10 | Timer queue saturation | Multiple producers under load | Queue errors observed/handled; no assumed callback execution |

## 10. Measurement contract
Record generated sdkconfig, exact FreeRTOS kernel/port commits, core count, tick rate, max priorities, scheduler optimization, time-slicing settings, task names/priorities/affinity, stack bytes, stack high-water, static/dynamic task allocation, idle runtime %, CPU runtime counters, timer task queue occupancy, timer callback execution latency, IWDT/TWDT timeout and panic configuration, task/user WDT subscriptions and last successful reset timestamps.

Stress conditions: Wi-Fi/TLS traffic, OTA flash erase/write, NVS page reclamation, I2C sensor stalls, ADC callbacks, logging bursts, repeated reconnect, malformed input, sensor fault, maximum control computation and deliberate high-priority starvation. Measure control release/start/finish jitter and CPU starvation.

## 11. Clean-room and safety boundary
- Public ESP-IDF v6.1.1 FreeRTOS Kconfig/kernel/port, Task WDT source, watchdog docs and C3 SoC capability header only.
- No proprietary firmware, private binary, credentials or vendor protocol copied.
- No scheduler priorities, tick rate, stack sizes or watchdog thresholds changed.
- No THERMION CPU/stack/latency improvement claimed.
- Actual generated sdkconfig, application task inventory, stack watermarks and watchdog runtime traces remain open.
- Safety output and independent hardware cutoff remain outside the scope of software watchdog guarantees.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/FreeRTOS-Kernel/tasks.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/FreeRTOS-Kernel/portable/riscv/port.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/task_wdt/task_wdt.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/freertos_idf.rst
7. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/wdts.rst
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 13. Conclusion
On ESP32-C3, scheduling, stack and watchdog configuration are directly coupled because there is one CPU core. The default 10 ms RTOS tick is not a precision timing source; task stack sizes are bytes; idle-task starvation is deliberately detected by TWDT; and long critical sections are detected by IWDT. Keep tasks long-lived, callbacks bounded, stack margins evidence-based and watchdog feeds tied to successful work rather than periodic optimism.