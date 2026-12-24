# Agent 98 — ESP32-C3 I2C Master FIFO, Async Queue, IRAM, Clock and Bus-Recovery Budget 45
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Method: pinned new I2C master driver implementation, private queue structures, Kconfig, C3 SoC/clock capabilities, public API and official I2C guide. This audit focuses on sensor-bus determinism, queue allocation, bus recovery and flash/cache interactions.
Status: source-level behavior and capability limits verified; actual sensor roster, bus electrical design, generated sdkconfig, clock-lock behavior on the built target and physical fault timing remain open.

## 1. Executive findings
1. ESP32-C3 has exactly one high-performance I2C controller (`SOC_I2C_NUM=1`, `SOC_HP_I2C_NUM=1`). A single physical controller is shared by every attached sensor; software handles do not create independent wire-level buses. A stuck SDA/SCL or one slow clock-stretching slave can therefore block every sensor on that controller.
2. C3 supports I2C master, slave, 7-bit and 10-bit addressing, XTAL and RC_FAST clock sources. `I2C_CLK_SRC_DEFAULT` is XTAL. The hardware FSM-reset capability macro is not declared by the inspected C3 capability header; the driver contains a software reset/recovery fallback for targets without the corresponding hardware support.
3. The C3 new I2C master driver is FIFO/interrupt driven, not DMA-driven. It writes TX bytes with `i2c_ll_write_txfifo()` and reads RX bytes with `i2c_ll_read_rxfifo()`. When a transfer exceeds the hardware FIFO capacity, the driver feeds/empties the FIFO over successive interrupt events. Do not budget a hidden DMA payload pool for this master driver.
4. The synchronous transaction path uses a fixed-size operation array embedded in the bus object and a small operation array on the caller's stack. The driver copies operation descriptors into the bus object; caller data buffers remain caller-owned and are consumed during the transaction. The normal synchronous path does not allocate a new payload buffer for every I2C transfer.
5. The master bus object is allocated from internal byte-addressable memory because it contains atomic state. With `CONFIG_I2C_ISR_IRAM_SAFE=n`, most I2C driver allocations use `MALLOC_CAP_DEFAULT`; with it enabled, the allocation capability is tightened to `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT` to keep objects reachable when cache is disabled.
6. Creating one bus also creates a bus semaphore, command semaphore and a one-item event queue. Device registration allocates a device object and linked-list node. These allocations are initialization-time costs and should not be repeated in a sampling/control loop.
7. `CONFIG_I2C_MASTER_ISR_HANDLER_IN_IRAM` defaults enabled, but `CONFIG_I2C_ISR_IRAM_SAFE` defaults disabled. The first only places the ISR handler in IRAM for cache-miss performance; it does not guarantee the interrupt executes while flash cache is disabled. During flash erase/write, I2C interrupts are deferred unless the full IRAM-safe option is enabled.
8. With `CONFIG_I2C_ISR_IRAM_SAFE=y`, the ISR handler is registered with `ESP_INTR_FLAG_IRAM`, I2C driver objects are forced to internal RAM, and callbacks/read buffers are validated for IRAM/internal placement. The callback and every transitive helper/data reference must still meet IRAM/DRAM constraints.
9. All I2C master completion callbacks execute in ISR context. They must not block, allocate, log heavily, access flash-resident literals or perform sensor conversion. Use an ISR-safe task notification/queue and return immediately.
10. The asynchronous transaction feature is explicitly documented as experimental. Espressif warns that very large asynchronous transactions can cause memory problems; only one device on a given bus can use asynchronous operation; asynchronous `i2c_master_probe()` is not compatible; and the current async API does not reliably propagate bus errors through a synchronous return code.
11. Async mode has material fixed RAM scaling: a transaction queue depth `D` creates three queues of depth `D` (READY, PROGRESS, COMPLETE), plus an operation-descriptor array of `D × I2C_STATIC_OPERATION_ARRAY_MAX`. It also uses a transaction pool embedded in the bus allocation. Increasing `trans_queue_depth` therefore grows internal/default heap use even before any transfer is submitted.
12. Async API submission copies operation descriptors but retains caller data-buffer pointers. The public API warns that all data buffers must be completely prepared before callback registration/transaction submission or data may be corrupted. Keep TX/RX buffers valid until the completion callback and never recycle them early.
13. In the ISR, the driver resolves the current device by searching the linked list for a matching I2C address, then invokes the registered completion callback only when the hardware transaction reaches the `trans_done` success state. NACK/timeout are recorded as error events internally, but the callback dispatch path is nested under `if (trans_done)`. This aligns with the guide's warning that async errors cannot be obtained like normal blocking API errors; do not use async I2C as the sole channel for safety-critical error reporting.
14. Synchronous transfers serialize through the bus-operation semaphore. The public guide guarantees the master operation functions are thread-safe through this bus semaphore, but other APIs are not generally guaranteed thread-safe. Device add/remove/address change, callback registration and bus reset should be controlled by one owner or explicitly locked.
15. The transfer timeout is an overall software/hardware wait budget in milliseconds. `-1` means wait forever. A forever wait is inappropriate for a control task unless a separate watchdog/fault path guarantees bounded recovery. Distinguish bus-lock acquisition timeout, hardware SCL timeout, arbitration/NACK and an actual physically stuck line.
16. Per-device `scl_wait_us` controls the hardware's SCL-low wait/clock-stretch timeout. The driver validates this value against a hardware maximum derived from source clock and register range; excessive values are rounded down and a warning is logged. Do not assume a large configured microsecond timeout is represented exactly.
17. The I2C driver enables glitch filtering using `glitch_ignore_cnt`; the guide's typical value is 7 I2C module clock cycles. This filter is a digital noise/glitch rejection mechanism, not a substitute for correct pull-ups, bus capacitance, rise-time or signal-integrity design.
18. The driver supports internal pull-ups, but the public guide says they are not strong enough for high-speed operation and recommends suitable external pull-ups. Probe timeout is often an electrical/pull-up issue, not evidence that the device address is absent. NACK is the normal absent-device response; timeout usually means the bus did not complete a valid ACK/NACK handshake.
19. Bus reset attempts to reset the hardware FSM and optionally clear the bus. The generic software clear fallback switches SDA/SCL to open-drain GPIO, generates up to nine SCL pulses while SDA remains low, then synthesizes a STOP condition and restores I2C pin routing. This is a bus-recovery attempt, not a guarantee: a shorted line, unpowered slave clamping the bus, failed pull-up or damaged device cannot be repaired by clock pulses.
20. I2C PM lock behavior has a source/documentation detail requiring explicit validation. The public guide says XTAL/REF_TICK sources do not need the APB-frequency lock; the inspected generic source creates a PM lock whose default type is `ESP_PM_NO_LIGHT_SLEEP`, changes it to `ESP_PM_APB_FREQ_MAX` for APB, and acquires/releases it around transactions. C3 defaults to XTAL and does not advertise APB support in the inspected capability header. Capture the actual generated build and runtime PM lock type before making a light-sleep claim.
21. C3's I2C hardware is not independent of light-sleep just because XTAL is selected. The generic source notes the FIFO is connected to APB and RC_FAST operation still prevents light-sleep; a peripheral transaction must complete before the system can safely enter a state that changes/stops the relevant clocks.
22. The bus configuration's `allow_pd` power-down/retention option is rejected when the target lacks I2C sleep-retention capability. The inspected C3 capability header does not declare `SOC_I2C_SUPPORT_SLEEP_RETENTION`; do not assume I2C registers can be retained while powering off the peripheral domain on this C3 profile.
23. The new driver uses one ISR event queue item, one command semaphore and a binary bus mutex per bus. It does not dedicate a FreeRTOS task to every I2C device. The control task that calls a synchronous transfer blocks until the command completion semaphore is given by the ISR; keep transactions short and avoid holding unrelated application locks across them.
24. The best C3 thermal-sensor baseline is a single bus owner with synchronous, bounded `write_read`/`transmit_receive` transactions and fixed caller buffers. Use asynchronous mode only after a real throughput/overlap requirement is demonstrated and its memory/error semantics are explicitly accepted.

## 2. C3 I2C capability boundary
| Capability | C3 source result |
|---|---:|
| I2C controllers | 1 |
| High-performance I2C controllers | 1 |
| I2C master | Supported |
| I2C slave | Supported |
| 10-bit address | Supported |
| XTAL clock | Supported |
| RC_FAST clock | Supported |
| Default clock | XTAL |
| Hardware FSM reset capability macro | Not declared in inspected C3 SoC header |
| Sleep-retention capability macro | Not declared in inspected C3 SoC header |

The single-controller limit is a topology constraint, not a driver limitation that can be solved by creating additional bus handles. If any sensor can hold the bus low or stretch indefinitely, all other I2C sensors share that failure domain.

## 3. FIFO transaction engine and synchronous RAM profile
Master TX/RX uses the hardware FIFO and interrupt handler:
- Write operation fills available TX FIFO space, accounting for address bytes and remaining data.
- Read operation programs the hardware read amount and drains RX FIFO into the caller's buffer when completion/END events arrive.
- Payloads larger than the FIFO are streamed in chunks via repeated interrupts.
- There is no ADC-like or SPI-like DMA descriptor pool in the inspected I2C master path.

Steady synchronous RAM:
- One internal I2C master bus object, including its fixed `i2c_ops[I2C_STATIC_OPERATION_ARRAY_MAX]` descriptor array and 20-entry transaction-pool reservation.
- One binary bus mutex, one command semaphore and one one-item event queue.
- Per-device handle plus linked-list node.
- Caller-owned TX/RX payload buffers.
- Interrupt allocation metadata and shared heap/FreeRTOS bookkeeping.

The 20-entry transaction-pool reservation is part of the flexible bus-object allocation even when async mode is not selected. Exact bytes depend on the target ABI, HAL command structure sizes and FreeRTOS queue/semaphore implementation; verify with `sizeof`/map/heap deltas in the actual build rather than extrapolating from pointer counts.

## 4. Asynchronous mode memory and correctness cost
Set `trans_queue_depth=D` to enable asynchronous mode. The source allocates:
`async_queue_RAM(D) ≈ 3 × D × sizeof(i2c_transaction_t) + D × I2C_STATIC_OPERATION_ARRAY_MAX × sizeof(i2c_operation_t) + queue control/metadata + alignment`.

Additional constraints:
- All three queues are created at bus initialization, not on demand per transaction.
- The operation array uses the hardware command-register count as its fixed descriptor dimension, so each async slot reserves the maximum command-list footprint even when a submitted transaction uses fewer commands.
- A ring of transaction slots is recycled from READY/PROGRESS/COMPLETE queues.
- Only one device on the same I2C bus can use asynchronous operation.
- The ISR looks up the device from the transaction address list and executes the completion callback in ISR context.
- Large async transactions are explicitly called out by Espressif as a memory problem.
- `i2c_master_probe()` is not compatible with async mode according to the driver warning.
- Buffer lifetime extends through completion; descriptors being copied does not copy the payload bytes.

Do not set a large queue depth to 'future-proof' the bus. Size it from a verified maximum number of in-flight transfers and measure allocated bytes.

## 5. NACK, timeout, arbitration and callback semantics
Synchronous mode:
- Returns `ESP_ERR_INVALID_RESPONSE` for NACK.
- Returns `ESP_ERR_TIMEOUT` when bus wait/hardware operation exceeds the timeout.
- Hardware FSM is reset after transaction errors in the synchronous path.
- The control task can inspect the returned error and decide whether to retry, mark the sensor stale or enter a degraded/safe state.

Asynchronous mode:
- The ISR records NACK/timeout state in the internal event queue and drives the async state machine.
- The registered callback is invoked only inside the `trans_done` success branch in the inspected ISR implementation.
- The guide warns async bus errors are not available through the normal API return semantics.
- The callback is an ISR notification, not a blocking completion future/promise.

Production rule: if an actuator decision depends on a fresh sensor value, the sensor read's explicit success/error and timestamp must be checked in task context. Never treat a callback count or previous buffer contents as a successful new sample.

## 6. IRAM/cache-off contract
Defaults:
| Option | Default | Meaning |
|---|---:|---|
| `I2C_MASTER_ISR_HANDLER_IN_IRAM` | y | ISR code in IRAM for cache-miss performance |
| `I2C_ISR_IRAM_SAFE` | n | Full cache-off interrupt operation disabled by default |
| I2C debug log | n | Driver debug logging omitted by default |

When `I2C_ISR_IRAM_SAFE=y`:
- The interrupt is allocated with `ESP_INTR_FLAG_IRAM`.
- Driver object allocations use internal 8-bit memory.
- Registered callback function must be in IRAM.
- `user_data` and variables accessed by the callback must be internal SRAM.
- Read destination buffers are checked for internal-memory placement.
- Every transitive callback helper and referenced literal/data object must be IRAM/DRAM-safe.

Without the option, I2C ISR execution is deferred while flash cache is disabled; transactions that cross flash erase/write windows can experience completion latency or timeout. `I2C_MASTER_ISR_HANDLER_IN_IRAM=y` alone is not sufficient to remove this limitation.

Do not put sensor conversion, logging, heap allocation or I2C transactions inside the I2C ISR callback. Notify the owner task and process the data after the interrupt returns.

## 7. Clock, timeout and power-management behavior
C3 default I2C source: XTAL, with RC_FAST also available. C3's capability header does not advertise APB as a supported I2C clock in the inspected target profile.

The driver records the source clock frequency and computes the SCL timing. For a given device handle, `scl_speed_hz` and `scl_wait_us` are applied to the transaction configuration. The SCL-wait timeout is clamped to the hardware representable range; confirm the actual value after configuration and under the intended source clock.

PM lock source note:
- The I2C guide says XTAL/REF_TICK avoids the APB-frequency lock and may suit low-power use.
- The generic implementation initializes a PM lock type as `ESP_PM_NO_LIGHT_SLEEP`, changes it to `ESP_PM_APB_FREQ_MAX` for APB, and acquires/releases the lock around transactions.
- C3's default source is XTAL and APB capability is not declared in its I2C capabilities.
- This documentation/implementation distinction must be confirmed in a built C3 target by inspecting the PM lock path and measuring sleep admission during and between I2C transfers.

Do not keep an I2C transaction open while waiting for a sensor conversion delay. Issue a command, release the bus, wait in the task, then perform the read on a later bounded transaction.

## 8. Electrical and bus-recovery model
Open-drain bus requirements:
- SDA/SCL require external pull-ups selected for bus capacitance, voltage and target edge-time requirements.
- Internal pull-ups are weak and not recommended as the only pull-up for high-speed bus operation.
- A probe NACK means no matching address ACK; a probe timeout more often points to line/pull-up/clock-stretch or bus-state problems.
- `glitch_ignore_cnt=7` is a typical digital glitch filter setting, expressed in I2C module clock cycles, not microseconds.

Recovery fallback:
1. Reset the I2C state machine/registers while preserving timing and glitch-filter settings.
2. If hardware bus clear is unavailable, switch SDA/SCL to open-drain GPIO.
3. Drive SCL low, release SDA and clock up to nine SCL pulses while SDA remains low.
4. Generate a STOP condition by pulling SDA low, releasing SCL high, then releasing SDA high.
5. Restore the I2C pin matrix/function.

Recovery acceptance must include SDA stuck low, SCL stuck low, slave mid-read, unpowered slave, missing pull-up, shorted line and power-cycled sensor. A software bus clear cannot repair physical shorts or an unpowered device clamping a line; use a per-sensor power switch or bus isolator where recovery requirements demand it.

## 9. Recommended thermal-controller I2C topology
- One dedicated I2C owner task serializes all sensor transactions.
- Use synchronous transactions with finite timeouts and fixed-size buffers for the baseline.
- Keep each register write/read as one combined transaction where the device protocol expects a repeated START.
- Do not hold the bus during sensor conversion intervals; use a nonblocking task state machine.
- Track sensor timestamp, sequence, device error, CRC/status if provided, and maximum sample age.
- On NACK/timeout/bus-stuck, mark only the affected sensor stale, attempt bounded bus recovery, then power-cycle/isolate the device if hardware supports it.
- Do not let a network task, event callback or diagnostic console directly transact on the sensor bus.
- Keep a separate independent thermal cutoff and actuator inhibit; I2C recovery cannot be the only over-temperature response.

## 10. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| I2C-45-01 | C3 bus inventory | Confirm only one HP controller and enumerate SDA/SCL choices | Every sensor and possible failure domain recorded |
| I2C-45-02 | FIFO vs payload cost | Compare synchronous transfer lengths below/above FIFO | No hidden DMA pool; ISR count and caller buffer sizes quantified |
| I2C-45-03 | Async queue RAM sweep | `trans_queue_depth` 0/1/2/4 with target command list | Exact allocated RAM and max in-flight behavior measured |
| I2C-45-04 | Async error semantics | Inject NACK, SCL timeout and arbitration/error events | No false success; sync path preferred unless async error handling proven |
| I2C-45-05 | Cache-off I2C | Flash erase/write with IRAM safe off/on | Completion delay and buffer placement validated |
| I2C-45-06 | Stretch/timeout | Emulate device clock stretch and hung SCL | Hardware clamp and software timeout behavior understood |
| I2C-45-07 | Bus recovery | SDA stuck low during mid-read, then recovery | Up to 9 clocks + STOP restores bus when line is physically releasable |
| I2C-45-08 | Electrical margin | Sweep pull-up/capacitance/clock rate/temperature | Rise/fall times and NACK/timeout rate remain in spec |
| I2C-45-09 | PM clock behavior | XTAL and RC_FAST, operation/idle/sleep trace | Actual PM lock and light-sleep admission documented |
| I2C-45-10 | Multi-task contention | Sensor owner vs competing bus callers | Bounded queue wait, no priority inversion or stale-control update |

## 11. Measurement contract
Record IDF commit, C3 revision, generated I2C Kconfig, controller number, SDA/SCL pins, pull-up values, bus capacitance, source clock and measured frequency, SCL speed, glitch-ignore count, `scl_wait_us` requested and effective maximum, interrupt priority, IRAM flags, async queue depth, device count, operation descriptor count, caller buffer sizes, and PM lock type/lifetime.

Measure transaction duration and jitter, FIFO interrupt count per byte/frame, bus-lock wait, timeout/NACK/arbitration counts, callback latency, bus-reset duration, nine-clock recovery result, total and largest internal heap before/after initialization, async queue memory delta, cache-off completion delay, SDA/SCL rise/fall time and sample age at control-loop use.

Test sensor disconnect, NACK, line-stuck, slave stretch, weak pull-up, Wi-Fi/TLS CPU load, flash erase/OTA, NVS compaction, light-sleep attempts and warm/cold reset. Report p50/p95/p99/max latency and explicit stale-sensor handling rather than only average bus throughput.

## 12. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 I2C driver, private driver structures, C3 SoC/clock capabilities and official I2C documentation only.
- No proprietary sensor firmware, secret calibration data, credentials or private device protocol copied.
- No I2C clock, queue depth, pull-up, timeout, IRAM or bus recovery setting changed.
- No THERMION I2C throughput, bus-recovery success, sensor accuracy or CPU/RAM saving claimed.
- Actual sensor roster, bus electrical design, generated sdkconfig and board-level stuck-line/clock timing remain open.
- Sensor freshness, independent hardware thermal cutoff and actuator safe-state behavior remain mandatory.

## 13. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/i2c_master.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/i2c_common.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/i2c_private.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/include/driver/i2c_master.h
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/include/driver/i2c_types.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/clk_tree_defs.h
9. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/i2c.rst

## 14. Conclusion
ESP32-C3 has one I2C controller, and the new master driver is FIFO/ISR-driven rather than DMA-backed. Synchronous transfers are the predictable low-RAM baseline; asynchronous mode allocates three queues plus per-slot maximum command arrays and remains explicitly experimental. The driver's standard ISR is in IRAM by default, but cache-off execution is not enabled by default. Use bounded synchronous transactions, one bus owner, real external pull-ups, explicit stale-sensor handling and tested nine-clock recovery; never make I2C alone responsible for heater safety.