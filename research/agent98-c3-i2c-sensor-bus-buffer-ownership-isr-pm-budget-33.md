# Agent 98 — ESP32-C3 I2C Sensor Bus, Buffer Ownership, ISR and PM Budget 33
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3
Status: pinned driver/API/SoC contracts verified; actual THERMION sensor inventory, generated sdkconfig, bus electrical measurements and runtime transaction latency remain open.

## 1. Executive findings
1. ESP32-C3 exposes one high-performance I2C controller (`SOC_I2C_NUM=1`) and the inspected v6.1.1 SoC capability header supports XTAL and RC_FAST clock sources. The I2C documentation warns that master SCL must not exceed 400 kHz. Do not plan multiple independent hardware I2C buses on this target.
2. The modern `esp_driver_i2c` master driver defaults to synchronous transactions when `trans_queue_depth=0`. The asynchronous transaction path is opt-in through a nonzero queue depth; the driver source explicitly warns that this path is experimental for general use and that users cannot receive bus errors through the API in the normal way. It is also incompatible with `i2c_master_probe()`.
3. Modern master-bus creation allocates the driver object plus a fixed 20-transaction descriptor area from `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`, then creates semaphores and an event queue. This is a small but non-movable internal-memory reservation. Queue-enabled mode creates additional transaction queues and operation arrays sized from `trans_queue_depth`; increasing queue depth is a direct RAM/latency trade.
4. The synchronous transaction path takes the bus semaphore with the caller timeout, copies operation descriptors into driver-owned storage, starts the hardware transaction and waits for completion. It does not copy all user payload bytes into an independent application buffer; callers must keep write/read buffers valid for the duration of the operation.
5. When a completion callback is registered, the API becomes asynchronous and returns without blocking. The public header states that I2C master callbacks run in ISR context. The write/read buffers must be completely prepared and remain valid until the callback indicates completion; premature stack-buffer reuse or modification can corrupt the transfer.
6. The asynchronous transaction engine copies operation descriptors into fixed-size driver-managed operation arrays, but payload pointers refer to caller-owned buffers. Descriptor copying does not transfer ownership of the pointed-to data. Queue saturation returns invalid state / requires increasing `trans_queue_depth`; do not treat `ESP_OK` at enqueue time as proof that the peripheral transaction completed successfully.
7. In async mode the driver emits an initialization warning: the feature is intended for specific scenarios, is experimental for other users because bus errors cannot be surfaced normally, and is incompatible with `i2c_master_probe()`. For ordinary low-rate thermal sensors, use the simpler synchronous `i2c_master_transmit_receive()` path unless measured contention requires queueing.
8. `CONFIG_I2C_ISR_IRAM_SAFE` defaults off. Without it, I2C interrupts are deferred while flash cache is disabled, so completion callbacks do not run on time during flash erase/write. Enabling it allows ISR service during cache-off, relocates ISR call-path functions to IRAM and driver objects to DRAM, and consumes additional IRAM. It is not supported by the legacy I2C driver.
9. The modern driver's transaction-done callback is always an ISR callback. With `CONFIG_I2C_ISR_IRAM_SAFE=y`, callback code and all transitive callees must reside in IRAM and accessed data in internal SRAM. Keep callback work to counters/metadata and an ISR-safe notification; do not parse sensor payloads, log, allocate or run control math in the callback.
10. With PM enabled, I2C source-clock choice changes the lock behavior. XTAL is documented to avoid installing a PM lock and is suggested for low-power use when it supplies enough timing resolution. APB-clock transactions acquire/release an APB-max PM lock around the operation. ESP32-C3's inspected SoC header exposes XTAL/RC_FAST but not `SOC_I2C_SUPPORT_APB`; verify the selected `I2C_CLK_SRC_DEFAULT` at runtime/build rather than assuming APB.
11. `allow_pd` backs up/restores I2C registers before/after sleep so the I2C power domain can be powered down, but consumes extra RAM. The C3 target does not advertise `SOC_I2C_SUPPORT_SLEEP_RETENTION` in the inspected capability header, and the driver rejects `allow_pd` when the SoC lacks that capability. Do not budget this as a C3 feature.
12. Internal pull-ups are explicitly described as insufficiently strong for high-speed buses. Use correctly selected external pull-ups and validate rise time against bus capacitance, wire length and sensor input thresholds. A software frequency setting cannot compensate for slow RC edges.
13. `glitch_ignore_cnt` is in I2C module clock cycles; the header notes 7 as a typical value. Changing it alters noise rejection and effective signal timing. Keep the normal documented value unless waveform measurements show a specific problem.
14. The device `scl_wait_us` parameter is a hardware clock-stretch/line-wait timeout in microseconds, distinct from the API's `xfer_timeout_ms` software wait budget. Setting it too low rejects legitimate sensor clock stretching or line disturbances; setting it too high delays recovery from a stuck bus. They must be sized separately.
15. The legacy driver builds linked command descriptors and can use dynamically allocated or caller-provided static command-link storage. Its API waits for commands to finish before callers may modify/free source data. Do not mix legacy and new driver APIs for the same controller at runtime; choose one driver generation and migrate atomically.

## 2. ESP32-C3 I2C hardware envelope
Sources:
- https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
- https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/i2c.rst

Verified target facts:
- `SOC_I2C_SUPPORTED=1`.
- `SOC_I2C_NUM=1` and `SOC_HP_I2C_NUM=1`.
- XTAL and RC_FAST clock-source support are declared.
- 7-bit and 10-bit addressing are supported.
- The I2C documentation describes Standard-mode up to 100 kHz and Fast-mode up to 400 kHz; master SCL must not exceed 400 kHz.

Electrical timing depends on pull-up resistance and total bus capacitance. The documentation gives 1–10 kΩ as a typical range and 2–5 kΩ as a common recommendation, with smaller resistance generally needed as frequency rises (but not below 1 kΩ per its note). Select actual values from rise-time/current limits and validate with an oscilloscope at the farthest device.

## 3. New driver synchronous path and memory ownership
Sources:
- `components/esp_driver_i2c/i2c_master.c`
- `components/esp_driver_i2c/include/driver/i2c_master.h`

At bus creation the driver allocates a single `i2c_master_bus_t` block plus 20 transaction descriptors from internal byte-addressable memory. It also creates the bus mutex, command semaphore and event queue. Device handles and other driver metadata are additional allocations.

With `trans_queue_depth=0`:
1. The public master API validates pointers and sizes.
2. It builds a local operation array describing START/WRITE/READ/STOP phases.
3. The synchronous engine takes the bus mutex using the configured timeout.
4. It copies operation descriptors into the bus-owned operation array.
5. Payload pointers still point to caller buffers; the data is transferred through the I2C FIFO by the driver/ISR path.
6. The routine returns after completion or an error/timeout, releasing the bus lock.

Memory optimization implications:
- Prefer fixed-size caller buffers sized to the sensor register response.
- Avoid allocating a new heap buffer for every sensor poll.
- Keep a single sensor-service task as the owner of the bus where possible; thread safety exists, but multi-task contention still adds queueing latency.
- Use combined write-then-read transaction for register-address + repeated-start reads rather than two unrelated transactions when the sensor protocol requires a repeated START.
- Avoid `xfer_timeout_ms=-1` in a control-critical path; an indefinite wait can stall the sensor service task permanently on a stuck bus.

## 4. Asynchronous path: descriptors are copied, payloads are not owned
Enabling nonzero `trans_queue_depth` initializes multiple queues and driver-managed operation arrays. The source copies `i2c_operation_t` descriptors into those arrays, but operation descriptor data members remain pointers to the caller's payload buffers.

Therefore:
- Queueing does not mean payload bytes were deep-copied.
- Write buffers must remain unchanged until the completion callback.
- Read buffers must remain allocated and exclusively owned until completion.
- Do not pass short-lived stack arrays from a task that returns before callback completion.
- Do not enqueue the same mutable buffer into multiple outstanding transactions.
- Treat the ISR callback as the ownership-return event.

The driver source's warning is explicit: asynchronous transaction support is experimental for general scenarios, bus errors cannot be reliably received via the API, and `i2c_master_probe()` is not compatible. Do not use it to hide an inadequate sampling architecture.

## 5. ISR, IRAM and flash-cache-off interaction
`CONFIG_I2C_ISR_IRAM_SAFE` defaults n; `CONFIG_I2C_MASTER_ISR_HANDLER_IN_IRAM` defaults y, but the former is the option that enables the full cache-off-safe mode and selects the relevant interrupt/placement configuration.

Without ISR-IRAM-safe mode, I2C interrupt service is deferred while flash cache is disabled by flash write/erase. A long-running transaction may remain physically in progress, but the completion callback/event is delayed. This matters if firmware performs NVS/OTA writes concurrently with sensor service.

When ISR-IRAM-safe mode is enabled:
- ISR path functions must be in IRAM;
- driver state must be in internal DRAM;
- callback itself and every function it calls must be in IRAM;
- variables accessed by callback must be in internal SRAM;
- read buffers are validated as internal memory by the new driver for the relevant APIs.

Do not simply turn the option on and mark the callback `IRAM_ATTR`. Inspect the full transitive call graph and every accessed constant/data object. Otherwise flash-resident code/data references can fault while cache is disabled.

For thermal safety, define what happens when a sensor read is in flight during OTA flash blackout: retain last valid sample with a bounded age, stop/derate output, or inhibit OTA. Never silently treat a stale sample as fresh.

## 6. Clock source, PM locks and sleep
The I2C guide states:
- APB source: driver takes `ESP_PM_APB_FREQ_MAX` around I2C transactions when PM is enabled.
- XTAL source: driver does not install a PM lock; this is suitable for lower-power use when timing resolution remains sufficient.
- C3 supports XTAL/RC_FAST according to SoC capabilities; APB support is not declared in the inspected C3 SoC capability header.

The bus configuration's `allow_pd` flag is for register-context save/restore and power-domain shutdown in light-sleep, at extra RAM cost. The inspected C3 capability header does not expose I2C sleep retention, and driver code returns `ESP_ERR_NOT_SUPPORTED` if `allow_pd` is requested without target support.

Do not rely on a configured I2C clock source alone to establish sensor continuity through system light-sleep. Light-sleep stops peripheral operation; use an explicitly supported wake/retention design or prevent sleep while a time-critical operation is required.

## 7. Hardware timing, pull-ups, glitch filter and timeouts
Bus setup includes:
- `glitch_ignore_cnt`: I2C peripheral-clock cycles; 7 is described as typical.
- `scl_wait_us`: hardware wait/clock-stretch timeout in microseconds.
- `xfer_timeout_ms`: software API wait budget for bus availability/hardware completion.

These timeouts serve different purposes. A small `scl_wait_us` can reject legitimate stretch/disturbance; a too-short `xfer_timeout_ms` can return before a valid slower transfer completes; an excessively large or infinite software timeout can prevent fault recovery.

Electrical acceptance:
1. Measure SCL/SDA rise and fall times at the farthest sensor.
2. Measure actual SCL frequency under bus capacitance, not just the programmed value.
3. Test clock stretching at sensor worst-case timing.
4. Inject stuck-low SDA/SCL and NACK/disconnect conditions.
5. Verify timeout, controller reset and bus-clear behavior on actual C3 hardware.
6. Confirm no sensor shares pins or pull-up domains with incompatible peripherals.

## 8. Legacy versus new I2C driver
The legacy API uses `i2c_driver_install()`, command-link create/write/read/start/stop routines and blocking `i2c_master_cmd_begin()`. Its command link can be allocated dynamically or created in caller-provided static storage.

The legacy implementation documents that user source data must not be modified or freed until `i2c_master_cmd_begin()` returns after command completion. This is a synchronous lifetime contract.

The new driver uses a bus/device model (`i2c_new_master_bus`, `i2c_master_bus_add_device`) and operation helpers. It supports callback-enabled asynchronous transactions, but that mode has the experimental limitations recorded above.

Migration rules:
- Do not call legacy `i2c_driver_install` and new `i2c_new_master_bus` on the same C3 I2C controller simultaneously.
- Remove legacy driver install/delete and command-link ownership as one atomic migration.
- Re-map GPIO, clock source, glitch filter, pull-ups, address width, ACK behavior and timeout policy explicitly.
- Compare identical bus traces and sensor output before claiming behavioral equivalence.
- Use a static legacy command-link buffer only when legacy retention is intentional; do not mistake static command descriptors for a zero-copy payload guarantee.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| I2C-01 | Driver generation inventory | Search all install/new-bus/command-link calls | Exactly one driver model owns controller |
| I2C-02 | Clock-source A/B | XTAL versus default on same wiring/load | Stable SCL and acceptable transfer timing; no leaked PM lock |
| I2C-03 | Transaction shape | Combined write-read versus split transactions | Correct repeated-start protocol with fewer bus acquisitions |
| I2C-04 | Buffer reuse | Reuse one fixed internal buffer per sensor service | No lifetime race; no per-poll heap allocation |
| I2C-05 | Async queue qualification | Compare queue depth 0 vs small nonzero depth | Only adopt if measured; all error/lifetime cases handled |
| I2C-06 | ISR cache-off | Run transaction during controlled flash erase/write | Callback latency bounded or stale-sample safety policy works |
| I2C-07 | SCL wait timeout | Sweep within sensor datasheet limits | Stretch/noise tolerated without long fault recovery |
| I2C-08 | Electrical integrity | Scope SCL/SDA across voltage/temp/cable corners | Rise/fall and logic levels pass device specs |
| I2C-09 | Bus fault recovery | NACK, disconnect, SDA-low and SCL-low injection | Bounded error detection and safe recovery |
| I2C-10 | ISR IRAM-safe mode | Clean A/B with map and full call-graph audit | Cache-off completion works; IRAM margin remains safe |

## 10. Measurement contract
Record exact IDF commit/sdkconfig, driver generation, bus config, clock source, SCL, glitch_ignore_cnt, scl_wait_us, transfer timeout, PM lock state, ISR priority, IRAM-safe state, transaction queue depth, bus/device allocation sizes, static internal RAM before/after bus creation, caller-buffer address/capability and lifetime, transaction duration, bus-lock wait duration, NACK/timeout counts, ISR callback timestamp, task wake timestamp, bus electrical rise/fall times and stale-sensor age.

Run normal polling, simultaneous sensor tasks, Wi-Fi/TLS traffic, OTA/NVS flash write, light-sleep attempt, slow clock-stretch sensor, missing sensor, stuck-low bus and brownout/reset cases. Report p50/p95/p99/max sensor acquisition latency and thermal-control jitter.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 I2C Kconfig, new/legacy driver source, public headers, C3 SoC capabilities and official I2C guide.
- No proprietary sensor firmware, vendor binary, private protocol or credentials copied.
- No production bus frequency, timeout, ISR mode, queue depth or driver generation changed.
- No THERMION sensor accuracy, RAM saving or control-latency improvement claimed.
- Actual sensor list, board pins, pull-up BOM, generated sdkconfig, bus waveform and runtime latency remain open.
- Independent thermal cutoff and safe output behavior remain mandatory; software sensor communication is not a substitute for hardware protection.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/Kconfig
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/i2c_master.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/i2c_common.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_driver_i2c/include/driver/i2c_master.h
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/driver/i2c/i2c.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32c3/include/soc/soc_caps.h
7. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/peripherals/i2c.rst

## 13. Conclusion
For low-rate ESP32-C3 thermal sensors, the least complex and most auditable design is one owner task, the new driver's synchronous combined write-read API, fixed reusable internal buffers, bounded software timeout, and a measured clock source/electrical bus. The async queue adds persistent RAM, caller-buffer lifetime constraints and an explicitly experimental error-reporting limitation. Cache-off I2C completion requires full ISR-IRAM safety; otherwise preserve sample-age policy and inhibit unsafe OTA/control overlap.