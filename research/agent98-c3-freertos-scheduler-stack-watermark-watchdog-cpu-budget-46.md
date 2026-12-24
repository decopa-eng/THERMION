# Agent 98 — ESP32-C3 FreeRTOS Scheduling, Stack Accounting, Runtime Telemetry and Watchdog Budget 46
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core RISC-V)
Method: pinned ESP-IDF FreeRTOS configuration, RISC-V port types, task kernel implementation, task/interrupt watchdog implementation and official scheduling/watchdog documentation.
Status: scheduler and watchdog contracts verified; generated THERMION sdkconfig, complete task inventory, stack high-water traces and contention measurements remain open.

## 1. Executive findings
1. ESP32-C3 has one CPU core. FreeRTOS is necessarily UNICORE on this target; there is no second core for network, control or background-task isolation. Every ready task, ISR preemption, flash operation and system callback ultimately competes for CPU0.
2. The C3 FreeRTOS configuration is preemptive (`configUSE_PREEMPTION=1`), time-sliced (`configUSE_TIME_SLICING=1`), uses 25 priority levels (`0..24`) and 32-bit ticks. Equal-priority ready tasks are time-sliced at tick/yield boundaries; higher-priority ready tasks preempt lower-priority tasks.
3. The default tick frequency is 100 Hz, i.e. a nominal 10 ms tick interval. This is not a 10 ms hard real-time guarantee: interrupt masking, higher-priority ISRs, critical sections and cache-off intervals can delay the tick. Do not use `vTaskDelay(1)` as a precision 1 ms timer.
4. `configIDLE_SHOULD_YIELD=0` is hard-coded in the ESP-IDF FreeRTOSConfig. Idle is priority 0. With the idle task subscribed to TWDT, any continuously-ready task that prevents idle from running can trigger task watchdog starvation detection even if that task keeps feeding its own watchdog subscription.
5. The tickless-idle option is configurable. If enabled, the kernel may suppress periodic ticks during idle/sleep windows; code that uses tick counts as a high-resolution clock or assumes a tick ISR at every nominal 10 ms must be validated against the actual PM/tickless configuration.
6. FreeRTOS task stack allocation sizes in ESP-IDF are specified in bytes, unlike Vanilla FreeRTOS' stack-word units. The Kconfig explicitly documents this. Task stacks and TCBs are allocated in internal memory by default; they are not automatically moved to external RAM.
7. The C3 RISC-V port defines `StackType_t` as `uint8_t`. The task kernel's `prvTaskCheckFreeStackSpace()` counts untouched stack bytes and divides by `sizeof(StackType_t)`. Therefore `uxTaskGetStackHighWaterMark()` and `uxTaskGetStackHighWaterMark2()` return byte counts on this specific C3 port. This is a target-specific result; do not copy stack high-water units from other architectures without checking their `StackType_t`.
8. Stacks are initialized with the `0xA5` fill pattern when stack checking/high-water support is enabled. High-water measurement scans from the stack boundary until the fill pattern changes. It is a historical minimum free-stack estimate, not instantaneous stack pointer distance and not proof that rare deep paths were exercised.
9. The default stack overflow detection mode is method 2 (canary bytes). Checks occur on context switches, so an overflow can corrupt adjacent memory before detection. The optional end-of-stack hardware watchpoint is disabled by default, watches the last 32-byte region and can reduce usable stack by up to 60 bytes due to alignment.
10. `CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS` defaults off. Enabling it selects trace facility and stats formatting support. Runtime stats add measurement code/counter reads and structure overhead; use them in a dedicated diagnostic build and compare against an uninstrumented production build.
11. The FreeRTOS timer daemon task is created only when FreeRTOS software timer APIs are used. Its default stack depth is 2048 bytes, priority 1 and command queue length 10. This is separate from ESP Timer's high-resolution task.
12. ESP Timer's task stack defaults to 3584 bytes. ESP Timer profiling defaults off; enabling it adds timer storage/memory and performance overhead. Keep high-frequency control deadlines in GPTimer/hardware or a bounded control task, not an unconstrained general-purpose timer callback queue.
13. System background tasks consume material internal RAM even before application tasks: main task stack defaults to 3584 bytes; event-loop task stack defaults to 2304 bytes when the event loop is used; idle task stack defaults to 1536 bytes. The ESP Timer task stack is 3584 bytes when that task is used. Actual task creation depends on enabled components.
14. ESP-IDF's stack-overflow canary check defaults enabled and method 2 is more thorough than pointer-bound method 1, but incurs some additional context-switch checking cost. Disabling it to reclaim a few cycles weakens fault detection and should not be done without a measured, explicit acceptance decision.
15. The Interrupt Watchdog (IWDT) defaults enabled. Its default timeout is 300 ms when PSRAM is not enabled and 800 ms when PSRAM is enabled. It watches the FreeRTOS tick interrupt; if CPU0 interrupts/tick are blocked too long, it invokes panic handling and then a second-stage reset if panic cannot run.
16. The IWDT detects interrupt starvation, not slow application progress. Long critical sections, disabled interrupts, non-returning ISRs or higher-priority ISRs that block the tick can trigger it. Its documented timeout should be at least twice the interval between FreeRTOS ticks; at 100 Hz, 300 ms is comfortably above that minimum, but the real budget depends on actual config and worst-case ISR behavior.
17. The Task Watchdog (TWDT) defaults enabled, automatically initialized, configured to 5 seconds, subscribed to CPU0 Idle task, and default panic-on-timeout disabled. By default a timeout prints a warning/backtrace and continues rather than necessarily rebooting. Product recovery policy must explicitly decide whether the observed condition should panic/reset.
18. TWDT hardware feeding is group-based: each subscribed task/user is marked as reset; the underlying timer is fed only when all current subscribed entries have reset. One task cannot conceal another subscribed task that has stopped progressing by feeding its own entry repeatedly.
19. TWDT user handles can monitor a specific phase/code path, not only a whole task. This is useful for checking that sensor acquisition, control iteration, persistence and network maintenance all reach their expected checkpoints within the timeout.
20. The C3 default uses the hardware TWDT implementation rather than the special ESP Timer software TWDT path reserved by Kconfig for ESP32-C2. C3's SoC header advertises MWDT XTAL support. Do not generalize C2's single-Timer-Group watchdog implementation to C3.
21. Flash erase/write can create a different watchdog failure mode from a CPU spin loop: the flash driver suspends tasks and masks non-IRAM-safe interrupts during cache-off operations. The official TWDT documentation specifically warns that erasing large flash areas can trigger TWDT and suggests increasing timeout. A safer architecture is to keep flash maintenance bounded/yielding between commands, keep control ISR/task assumptions explicit and avoid treating a global timeout increase as a performance fix.
22. A task that calls `esp_task_wdt_reset()` before it has completed meaningful work can continue feeding the watchdog while making no control progress. Feed only after a verified progress checkpoint, with valid sensor freshness, control state and actuator-update completion.
23. A high-priority control task that never blocks/yields can starve Wi-Fi, ESP Timer, event loop and idle tasks on C3. Use a periodic wake/notification with a bounded execution budget; never implement the control loop as an unbounded priority-24 spin loop.
24. `vTaskDelay()` is tick-quantized and has tick-boundary phase uncertainty. `vTaskDelayUntil()` provides a periodic release schedule referenced to an absolute tick count and avoids cumulative delay drift, but it still has tick resolution and cannot defeat higher-priority execution or interrupt masking. Use GPTimer/notifications or hardware timing when tighter release jitter is required.
25. Stack high-water, runtime CPU stats, TWDT and IWDT measure different failure domains: stack headroom, execution share, task progress/idle starvation and interrupt/tick starvation. No single metric substitutes for the others.
26. The C3 control architecture should use one bounded high-priority control task, minimal ISR notifications, explicit sensor freshness/deadline counters, a watchdog user reset only after a completed iteration, and a lower-priority maintenance path for Wi-Fi/TLS/NVS/OTA. External thermal cutoff remains independent.

## 2. Scheduler configuration and interpretation
| Parameter | ESP-IDF v6.1.1 default/setting | Implication |
|---|---:|---|
| CPU cores | 1 on C3 | All tasks contend on CPU0 |
| `CONFIG_FREERTOS_HZ` | 100 Hz | Nominal tick = 10 ms |
| `configUSE_PREEMPTION` | 1 | Higher-priority ready task preempts |
| `configUSE_TIME_SLICING` | 1 | Equal-priority tasks share CPU at tick/yield |
| `configMAX_PRIORITIES` | 25 | Valid task priorities 0–24 |
| `configIDLE_SHOULD_YIELD` | 0 | Idle does not voluntarily yield to same-priority ready tasks |
| Stack overflow check | Method 2 / canary | Canary checked at context switches |
| Runtime stats | Disabled | No production CPU-stat overhead by default |
| Optimized scheduler | Enabled where UNICORE and non-SMP | Faster ready-task selection on supported configuration |

Do not equate the FreeRTOS tick to the thermal-control sample period. Use the hardware timer period as the source of truth and record task wakeup lateness separately from computation time.

## 3. Task stack and memory accounting
ESP-IDF stack sizes are bytes. The C3 RISC-V port uses `StackType_t=uint8_t`, making high-water return values byte counts on this target.

Default task-stack reference points:
| Task | Default stack | Priority / creation note |
|---|---:|---|
| Idle0 | 1536 B | Priority 0, created by kernel |
| Main (`main` / `app_main`) | 3584 B | Priority 1; freed if `app_main()` returns |
| ESP Timer task | 3584 B | Created for ESP Timer callback dispatch |
| FreeRTOS timer daemon | 2048 B | Created when FreeRTOS timer APIs are used; priority 1 |
| Event loop task | 2304 B | Created if the system event loop is used |

These are stack payload defaults only. Add each task's TCB, task-local storage pointers, TLS deletion callback slots, queue/semaphore objects, alignment, allocator metadata and any separate ISR stack. Total memory depends on enabled components and runtime task creation.

Stack measurement protocol:
1. Enable the `uxTaskGetStackHighWaterMark2()` API in the diagnostic build where required.
2. Record the high-water value after boot, Wi-Fi/TLS, sensor bursts, OTA, errors, reconnect and worst-case logging paths.
3. On C3 RISC-V, interpret the returned value as bytes because `sizeof(StackType_t)==1`.
4. Exercise nested call paths and worst-case error handling; a high watermark from normal operation is not sufficient.
5. Keep a documented margin. Do not shrink stacks solely because the observed high-water is large in one workload.

Canary stack check detects corruption on context switch; the optional end-of-stack watchpoint catches writes in the protected 32-byte boundary region earlier but costs up to 60 bytes of usable stack and one hardware debug watchpoint. The watchpoint is not a substitute for worst-case call-graph analysis.

## 4. Watchdog architecture
### 4.1 Interrupt Watchdog (IWDT)
- Enabled by default when the SoC supports hardware watchdog.
- C3 no-PSRAM default timeout: 300 ms.
- Fed by the FreeRTOS tick interrupt on each CPU; C3 has CPU0 only.
- Detects interrupts/tick blocked by long critical sections, interrupt masking or high-priority ISR load.
- Default timeout path invokes panic handling; a second stage hard-resets if panic cannot execute.

Recommended: keep ISR and critical-section worst-case execution time far below IWDT timeout. Do not raise IWDT timeout to mask poor ISR design; first identify the longest non-preemptible section.

### 4.2 Task Watchdog (TWDT)
| Setting | Default |
|---|---:|
| Enabled | Yes |
| Auto-init | Yes |
| Timeout | 5 s |
| CPU0 Idle task subscribed | Yes |
| Panic on timeout | No |
| ESP Timer software backend | No on C3; special default only for C2 |

TWDT tracks subscribed tasks/users and only feeds the underlying timer when all entries have checked in for the current period. Use one user handle for each critical progress checkpoint where necessary. Avoid feeding before work is truly complete.

Large flash erases may require explicit maintenance coordination because they can suspend other tasks and delay expected progress. Do not blindly lengthen the timeout: bound the operation, defer optional work, and ensure safety-critical hardware does not depend on CPU progress during cache-off.

## 5. Priority, time-slicing and single-core starvation
On C3, priority is the only scheduler ordering dimension; there is no second CPU affinity option. The highest-priority ready task runs unless interrupts/critical sections prevent scheduling. A task that repeatedly wakes at priority 24 can starve all lower-priority tasks even if it periodically yields to other tasks at the same priority.

Recommended priority discipline:
- Safety/control task: high enough to meet deadline, but block on a periodic timer/notification and always finish within a bounded WCET.
- Sensor bus owner: bounded synchronous transactions; avoid indefinite I2C timeouts.
- Network/TLS/OTA/persistence: lower priority and explicitly deferrable.
- Diagnostics/logging: low priority and rate-limited.
- Keep Idle0 able to run; its starvation is an intentional TWDT signal.

Use `vTaskDelayUntil()` when tick-based periodic release is adequate; use GPTimer to timestamp or notify for tighter periods. Do not run blocking I2C, flash erase, TLS or logging while holding a control-critical mutex.

## 6. Runtime stats and measurement perturbation
`CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS` defaults off and selects trace/stats-formatting features when enabled. It requires an enabled runtime counter source. This consumes code/data and adds counter-read overhead to context accounting.

Recommended split:
- Diagnostic build: runtime stats, task lists, stack high-water, heap trace and detailed watchdog backtraces as needed.
- Production timing build: keep expensive tracing disabled; retain only bounded counters/timestamps with known overhead.

Runtime CPU percentages are only meaningful over a defined measurement window. The ESP-IDF example calculates task CPU share over a chosen interval; do not compare a lifetime aggregate to a phase-specific measurement.

## 7. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| RTOS-46-01 | Scheduler baseline | Capture actual sdkconfig, priorities, tick and created tasks | Complete CPU0 task inventory and stack allocations |
| RTOS-46-02 | Tick jitter | GPTimer marker vs tick ISR/task wake | p50/p95/p99/max scheduling lateness measured |
| RTOS-46-03 | Control WCET | Timestamp release/start/end under Wi-Fi/TLS/flash stress | Deadline miss and execution budget remain within target |
| RTOS-46-04 | Idle starvation | Run bounded/unbounded load profiles | TWDT catches starvation; control task never spinloops |
| RTOS-46-05 | Stack high-water | Stress every worst-case call path | Minimum remaining bytes retain approved safety margin |
| RTOS-46-06 | Watchpoint/canary | Inject bounded stack boundary corruption in test build | Detection path and usable-stack cost documented |
| RTOS-46-07 | TWDT user checkpoints | Add/reset sensor, control, storage progress users | Missing progress is identified by user/task name |
| RTOS-46-08 | Multi-subscriber feed | Deliberately stall one subscriber while others reset | Underlying timer is not falsely fed |
| RTOS-46-09 | Flash maintenance | OTA/NVS erase while scheduler and watchdog monitored | No unbounded starvation; cache-off policy explicit |
| RTOS-46-10 | Runtime stats perturbation | Compare diagnostic and production builds | Instrumentation overhead quantified and excluded from production baseline |

## 8. Measurement contract
Record C3 silicon revision, ESP-IDF commit, generated `sdkconfig`, `CONFIG_FREERTOS_HZ`, `CONFIG_FREERTOS_UNICORE`, priority map, all task names/handles/stacks/priorities, task creation time, idle/TWDT subscription state, stack overflow mode, watchpoint state, ISR stack size, tickless-idle setting, runtime-stat clock/config and both watchdog timeout/panic settings.

Measure per-task runtime share over explicit intervals, stack high-water bytes after each stress phase, control release lateness, computation WCET, preemption count, maximum interrupt-masked interval, IWDT/TWDT timeout count, TWDT subscriber list, idle runtime percentage, flash cache-off interval, I2C blocking duration, and queue/lock wait distributions.

Run Wi-Fi bursts, TLS handshake, OTA erase/write/finalize, NVS compaction, ADC sampling, I2C timeout/recovery, simultaneous GPIO fault events, logs, low-memory paths and repeated resets. Diagnostic and production builds must be reported separately.

## 9. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 FreeRTOS kernel/config, C3 RISC-V port, Task WDT implementation and official documentation only.
- No proprietary firmware, credentials, device secrets or private binary copied.
- No scheduler priority, tick rate, stack size, watchdog timeout or panic behavior changed.
- No THERMION task runtime, stack headroom, WCET or deadline pass claimed.
- Actual generated sdkconfig, created-task inventory and board measurements remain open.
- Watchdogs are diagnostic/recovery mechanisms, not thermal protection. Independent hardware cutoff and actuator inhibit remain mandatory.

## 10. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/config/include/freertos/FreeRTOSConfig.h
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/Kconfig
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/FreeRTOS-Kernel/portable/riscv/include/freertos/portmacro.h
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/freertos/FreeRTOS-Kernel/tasks.c
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/task_wdt/task_wdt.c
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_task_wdt.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_timer/Kconfig
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/freertos.rst
10. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/freertos_idf.rst
11. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/wdts.rst
12. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h

## 11. Conclusion
C3 FreeRTOS is a preemptive, tick-driven, single-core scheduler with a 100 Hz default tick, 25 priorities and canary stack checking. Stack allocation sizes are bytes, and the C3 RISC-V `StackType_t` is `uint8_t`, so high-water results are also bytes. IWDT detects interrupt/tick starvation (300 ms default without PSRAM); TWDT detects task/idle starvation (5 s default) and only feeds when every subscribed task/user has checked in. Build the control task around bounded periodic work and real progress checkpoints; never let watchdog feeding or high priority conceal a non-progressing controller.