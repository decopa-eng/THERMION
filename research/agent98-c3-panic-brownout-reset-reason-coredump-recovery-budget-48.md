# Agent 98 — ESP32-C3 Panic, Brownout, Reset-Reason and Core-Dump Recovery Budget 48
Date: 2026-12-24 | ESP-IDF v6.1.1 | Target: ESP32-C3 (single-core RISC-V)
Method: pinned C3 reset-reason implementation, common panic handler, system Kconfig, ESP-IDF core-dump component and RISC-V port, RTC watchdog path, and official fatal-error/core-dump/system API documentation.
Status: source-level reset/panic/dump contracts verified; actual THERMION sdkconfig, partition layout, supply transient waveform, panic-path stack usage, and post-reset output measurements remain open.

## 1. Executive findings
1. ESP32-C3 reset reason is not inferred from a single software flag. The target implementation reads the ROM reset cause and maps it to `esp_reset_reason_t`; selected software/panic/brownout/WDT causes are recovered from a validated RTC register hint. The hint is stored redundantly in both halfwords with a marker bit, then cleared during constructor initialization.
2. The C3 mapping distinguishes power-on, software, deep-sleep, task WDT, interrupt WDT, generic WDT, brownout and USB reset. `RESET_REASON_CORE_MWDT0` maps to `ESP_RST_TASK_WDT`; `RESET_REASON_CORE_MWDT1` maps to `ESP_RST_INT_WDT`; system brownout maps to `ESP_RST_BROWNOUT`. Several RTC/TIMG watchdog causes map only to generic `ESP_RST_WDT`, so not every hardware WDT reset can be attributed to a particular software subsystem.
3. The reset-reason hint allows panic, brownout and watchdog causes to survive a subsequent software reset path where the ROM cause alone would look like a generic CPU software reset. It is a narrow retained hint, not a persistent event log. It is cleared after `esp_reset_reason_init()` consumes it; an application that wants a multi-boot history must store its own sequence/checksum record separately.
4. `esp_restart()` invokes registered shutdown handlers in reverse registration order, suspends/preemption-disables the scheduler, then enters the no-OS restart path. This orderly software restart is not the same as panic, brownout or power-on reset; shutdown handlers must not be assumed to run after an unexpected power collapse or hardware watchdog reset.
5. The default panic action is print registers/backtrace and reboot. Other supported policies are halt, silent reboot and optional UART GDB stub. A JTAG-aware panic path can hand control to a connected debugger instead of printing a dump/rebooting. This changes field-recovery behavior and must be accounted for in production debug policy.
6. Core dump generation is disabled by default: `ESP_COREDUMP_TO_FLASH_OR_UART` defaults to `NONE`. If enabled, the format is ELF and SHA-256 checksum support is selected. A build that includes `espcoredump` but leaves the destination at NONE does not save task snapshots.
7. C3's RISC-V core-dump port validates task control-block/stack addresses before copying them. If a task stack is corrupt or outside sane bounds, the port replaces the invalid stack with a synthetic fake stack so one damaged task does not necessarily abort the entire dump. The crashed task's exception frame/registers are retained through the RISC-V port's stack-frame reconstruction.
8. Core dumps normally contain task registers, task control blocks/stacks and panic summary. Capturing all `.bss`, `.data` and heap data is an optional `CONFIG_ESP_COREDUMP_CAPTURE_DRAM` expansion; the Kconfig says at least 128 KiB additional storage should be reserved, with actual need depending on DRAM usage. It increases flash space and dump time.
9. The default maximum task count is 64. The crashed task's registers and stack are always included even if the configured limit is lower; other tasks are selected by priority, highest-priority ready task first. This means a limit reduces peripheral/background-task visibility, not the minimum evidence for the crashed task.
10. Core-dump reserved stack defaults to 0 bytes when the normal no-PSRAM-stack path is selected, meaning dump processing runs on the crashed task/ISR stack. SHA-256 needs more stack than CRC32. The component documentation recommends roughly 1300–1800 bytes for a dedicated dump stack, while Kconfig sets a 1792-byte default when a dedicated stack is forced for flash dumps with task stacks in external memory.
11. A dedicated core-dump stack consumes internal DRAM at all times, not only after a crash. Verbose core-dump logging can add another 100 bytes to the configured stack. The `espcoredump` Kconfig says disabling dump log strings saves approximately 5 KiB of internal memory. This is a measurable diagnostic-versus-footprint trade.
12. Flash core dumps require a partition of subtype `data,coredump`; custom partition tables must add it explicitly. The writer checks partition configuration CRC, partition presence/size, and capacity before writing. It optionally refuses to overwrite a previous dump. A too-small partition returns a no-memory error rather than a partial successful record.
13. Flash dump storage supports encrypted partitions. If flash encryption is enabled, the partition should carry the `encrypted` flag. The core-dump reader running on the ESP can decrypt and stream the dump for host analysis; direct host-side decoding of raw encrypted partition bytes is not supported.
14. Flash dump writes use an internal cache buffer and write aligned cache-sized chunks; tail padding and checksum bytes are included in partition-size validation. The report must size the partition for complete ELF payload, padding, checksum, constant overhead, task headers, TCBs and stacks—not merely the expected panic log.
15. `CONFIG_ESP_COREDUMP_CHECK_BOOT` defaults enabled for flash dumps. It checks existing dump integrity during boot by calculating its checksum. This is useful to identify a corrupted/incomplete dump, but boot-time checksum work adds startup latency when a dump is present.
16. `CONFIG_ESP_COREDUMP_FLASH_NO_OVERWRITE` defaults off. When enabled, the first saved dump is preserved and subsequent failures will not replace it until the partition is erased. This protects the original failure evidence from a crash loop but can hide later, different failures; define a retrieval/erase policy.
17. UART core dumps are Base64 encoded. The panic handler notes that 64 KiB of raw dump data can expand to about 85 KiB Base64 and take more than six seconds at 115200 baud. The panic path configures the RTC WDT to 10 seconds by default to give dump/apptrace work time to finish. Long UART dumps therefore need an appropriate console baud and panic timeout policy.
18. Panic handling reconfigures the RTC WDT because it is the watchdog capable of resetting both the main system and RTC subsystem; Timer Group WDTs cannot reset RTC. The panic path disables Timer Group watchdogs after arming the RTC watchdog so they do not pre-empt a long core-dump write and risk a lockup.
19. Panic handler IRAM placement defaults disabled. In that configuration, if a crash happens with flash cache disabled, the panic handler attempts to re-enable the flash cache before core dump/GDB work. Enabling `CONFIG_ESP_PANIC_HANDLER_IRAM` keeps panic code and required UART functions in IRAM, consumes scarce SRAM/IRAM, and is specifically relevant to crashes during flash writes or cache corruption.
20. There is a diagnostic trade between panic handler robustness and normal firmware memory. The IRAM panic handler may be justified for a product that must diagnose cache-off faults, but it should be sized from the final map and tested with actual flash erase/write fault injection; do not enable it solely as a checkbox.
21. Brownout detection is supported by C3 and enabled by default in the documented ESP-IDF profile. A brownout can reset the chip when supply voltage falls below the selected safe threshold. When supply collapses rapidly, UART output may be truncated; therefore a missing final log line is not evidence that brownout did not occur.
22. Brownout is a system integrity event, not a software exception that can reliably finish writing NVS or a core dump. The safe response is hardware-level power integrity, external actuator inhibit, reset-safe GPIO bias and post-boot classification. Do not attempt to keep heater control active or run complex shutdown handlers while VDD is below a reliable operating threshold.
23. The RTC WDT's panic timeout is distinct from the normal Task/Interrupt WDT timeouts. It is deliberately extended to approximately 10 seconds in the panic path to allow dump collection. Changing the normal watchdog timeout does not replace this panic-time reset mechanism.
24. The boot flow should classify the previous reset before resuming normal actuation: inspect `esp_reset_reason()`, record reset count and boot sequence, validate persistent configuration/CRC, reinitialize sensor data as stale, confirm outputs have safe hardware defaults, and only then permit control output. A prior panic/brownout/WDT must never be interpreted as a clean control-loop state.
25. For postmortem usefulness, the core dump should be paired with a compact retained fault record containing firmware build ID, reset reason, panic reason/exception cause, control state, sensor freshness, last actuator command, PM lock snapshot if safely available, and a monotonic sequence/checksum. This record should not store credentials, signing keys or raw private health/personal data.

## 2. ESP32-C3 reset-reason mapping
| ROM / RTC reset cause | Public reset reason |
|---|---|
| `RESET_REASON_CHIP_POWER_ON` | `ESP_RST_POWERON` |
| `RESET_REASON_CPU0_SW` / `RESET_REASON_CORE_SW` | Usually `ESP_RST_SW`; validated RTC hint can preserve PANIC/BROWNOUT/TASK_WDT/INT_WDT |
| `RESET_REASON_CORE_DEEP_SLEEP` | `ESP_RST_DEEPSLEEP` |
| `RESET_REASON_CORE_MWDT0` | `ESP_RST_TASK_WDT` |
| `RESET_REASON_CORE_MWDT1` | `ESP_RST_INT_WDT` |
| `RESET_REASON_CORE_RTC_WDT`, `SYS_RTC_WDT`, `SYS_SUPER_WDT`, CPU0 RTC/TIMG WDT | `ESP_RST_WDT` |
| `RESET_REASON_SYS_BROWN_OUT` | `ESP_RST_BROWNOUT` |
| `RESET_REASON_CORE_USB_UART` / `CORE_USB_JTAG` | `ESP_RST_USB` |

The map is intentionally not one-to-one for every WDT source. Preserve detailed watchdog/panic logs in the retained fault record rather than relying solely on `esp_reset_reason()`.

## 3. Panic policy and cache-off failure handling
Default panic policy: print register dump/backtrace and reboot. Alternative policies:
- Halt and wait for external reset.
- Silent reboot without register/backtrace print.
- Optional GDB stub over console UART (read-only/post-mortem).

If JTAG debugging is active and debug awareness is enabled, the panic handler can stop for the debugger instead of following the normal production sequence. A field image's JTAG policy must be explicit.

`CONFIG_ESP_PANIC_HANDLER_IRAM=n` by default. With flash cache disabled, the default path re-enables cache before executing flash-resident panic/GDB/core-dump work. With the IRAM option enabled, panic and required UART functions occupy IRAM. This can expose cache-off bugs more reliably but reduces application-available internal memory.

## 4. Core-dump defaults and C3 RISC-V behavior
| Setting | Default / behavior |
|---|---|
| Destination | NONE (disabled) |
| Format | ELF |
| Checksum | SHA-256 selected when enabled |
| Max tasks | 64 |
| Capture DRAM (`.bss`, `.data`, heap) | Disabled; at least 128 KiB extra partition space recommended if enabled |
| Flash boot integrity check | Enabled when flash dump is selected |
| Flash no-overwrite | Disabled |
| Dedicated dump stack | 0 B by default in no-PSRAM path; separate stack uses 1792 B default if forced for flash + ext task stacks |
| Dump logs | Enabled; disabling saves about 5 KiB internal memory |

C3 RISC-V stack sanity checks reject invalid start/end order, out-of-range pointers and excessive stack spans. Invalid stacks can be represented with a fake stack frame in the ELF file; the dump remains useful but that task's original stack contents are not trustworthy.

## 5. Flash core-dump partition sizing and encryption
Required partition geometry includes:
`ELF payload + 20 bytes constant overhead + 12 bytes per task + each included TCB + each included stack + flash-cache padding + SHA-256 checksum`.

Official sizing lower bound (excluding application-specific TCB and stack bytes):
`20 + max_tasks × (12 + TCB_size + max_task_stack_size)`.

Additional rules:
- Use partition type `data`, subtype `coredump`.
- Add the partition to custom CSV explicitly.
- Add `encrypted` when flash encryption is enabled.
- `CONFIG_ESP_COREDUMP_CAPTURE_DRAM` can require at least 128 KiB more storage.
- Flash writer validates partition config CRC and payload capacity.
- Boot-time checksum validation can detect corruption after an interrupted write.
- No-overwrite mode preserves first evidence but requires a deliberate retrieval/erase workflow.

The core-dump partition is separate from OTA app slots and must not overlap NVS, PHY init, OTA metadata, application images or other persistent data.

## 6. UART core-dump throughput and panic watchdog
UART output is Base64 encoded. Official panic code estimates 64 KiB binary -> approximately 85 KiB Base64 and >6 s at 115200 baud. The panic handler arms the RTC WDT at 10 seconds by default, or `CONFIG_ESP_SYSTEM_PANIC_REBOOT_DELAY_SECONDS + 10` seconds when a reboot delay is configured.

Do not assume UART is a reliable field capture path when the power rail is collapsing or console wiring/baud is unknown. Flash dumps are preferable for unattended field evidence when the partition is sized/encrypted correctly; UART is useful in controlled bench debugging.

## 7. Brownout and safe restart architecture
Brownout detector is enabled by default according to the fatal-error guide. A fast voltage collapse may prevent complete UART printing and can occur before orderly shutdown handlers execute.

Required post-reset gate:
1. Read reset reason immediately at boot.
2. Increment a retained boot/fault sequence and record the firmware image/build ID.
3. Mark all sensor samples stale until new validated conversions/transactions complete.
4. Ensure actuator enable outputs remain in hardware-safe reset bias; do not restore last PWM duty blindly.
5. Validate critical persistent configuration CRC/version before enabling control.
6. If previous reason was PANIC/BROWNOUT/WDT, execute a bounded recovery/self-test path and require fresh sensor/control initialization.
7. Only permit output after independent hardware cutoff, sensor freshness and control-state checks pass.

Shutdown handlers are useful for intentional `esp_restart()` calls, but they cannot guarantee execution during undervoltage, panic, watchdog or power loss. Hardware output safety cannot depend on them.

## 8. Recommended diagnostic record
Use a small versioned retained record, separate from the full core dump:
- Record magic/version/length/CRC.
- Boot sequence and reset reason.
- Firmware build ID and OTA partition/version.
- Panic exception/cause code where available.
- Control state and last control iteration sequence.
- Sensor validity flags and sample ages, not unbounded sensor histories.
- Last requested actuator command and hardware inhibit state.
- Watchdog/PM lock summary only if captured safely.
- Timestamp source and validity indicator.

Do not include secrets, Wi-Fi credentials, private keys, tokens or unredacted user data. A crash dump may include broad RAM contents when DRAM capture is enabled; treat it as sensitive diagnostic material with access control and retention limits.

## 9. Ranked experiments
| ID | Experiment | Method | Acceptance |
|---|---|---|---|
| REC-48-01 | Reset mapping proof | Trigger controlled software, panic, TWDT, IWDT, brownout and deep-sleep reset causes | `esp_reset_reason()` classification matches C3 ROM mapping |
| REC-48-02 | Hint retention | Panic then restart through supported paths; inspect RTC hint lifecycle | Hint preserves specific reason only when expected and is cleared after boot |
| REC-48-03 | Core dump baseline | Enable ELF/SHA256 to UART or flash in diagnostic build | Dump decodes and crashed task state matches injected fault |
| REC-48-04 | RISC-V invalid stack | Controlled task stack corruption in test image | Fake-stack handling prevents core-dump traversal failure |
| REC-48-05 | Flash partition bounds | Sweep coredump partition around computed full size | No assertion/overwrite; insufficient size returns explicit error |
| REC-48-06 | Flash encryption | Encrypted coredump partition with flash encryption enabled | On-device read/decrypt/export decodes; raw host partition access is not assumed |
| REC-48-07 | Torn dump recovery | Reset/power cut during dump write | Boot checksum identifies incomplete/corrupt dump; normal app recovery remains safe |
| REC-48-08 | No-overwrite policy | Generate two distinct faults | First dump preserved; retrieval/erase process documented |
| REC-48-09 | Panic while cache off | Inject fault during flash erase/write with panic IRAM off/on | Panic handler behavior and extra IRAM cost measured |
| REC-48-10 | Brownout output safety | Controlled supply ramp/drop while actuator command active | Hardware inhibit/reset bias forces safe output independent of logs/tasks |
| REC-48-11 | Post-reset control gate | Force each reset class during active control | No actuator output until fresh samples and safety self-test complete |
| REC-48-12 | UART dump throughput | Measure dump at supported console baud | RTC WDT margin remains adequate; no reliance on truncated output |

## 10. Measurement contract
Record exact IDF commit, generated sdkconfig, reset reason/hint, C3 silicon revision, panic policy, JTAG detect policy, panic-handler IRAM choice, brownout enable/threshold, TWDT/IWDT settings, RTC WDT panic timeout, core-dump destination/format/checksum/max-task count, DRAM capture flag, dump stack size, log strings, no-overwrite policy, partition address/size/encryption flag and build ELF SHA-256.

Measure reset-to-first-application instruction time, panic-to-reset duration, core-dump binary size, dump write/read/verify duration, SHA-256 time, core-dump stack high-water, internal RAM/IRAM delta, flash erase/write volume, UART bytes/time, reset-hint validity, boot-time checksum validation latency, supply voltage at brownout and actuator pin/power-stage state during and after reset.

Run at idle, active Wi-Fi/TLS, flash erase/write, OTA, NVS compaction, low-voltage transients, sensor bus stuck, watchdog timeout and repeated reset loops. Keep full DRAM dumps and retained fault records under restricted access because they may expose secrets or sensitive runtime data.

## 11. Clean-room and safety boundary
- Uses public ESP-IDF v6.1.1 C3 reset-reason, panic, core-dump and fatal-error implementations/documentation only.
- No device binary, private credentials, signing key, secret eFuse dump or proprietary firmware copied.
- No panic, brownout, watchdog, core-dump, partition or reset behavior changed.
- No THERMION crash-recovery, brownout threshold, post-reset GPIO or dump-time result claimed.
- Actual generated sdkconfig, partition CSV, voltage waveform and reset/power-stage tests remain open.
- Crash dumps are sensitive artifacts; do not upload raw full-RAM dumps to public GitHub. Publish only schemas, hashes, redacted summaries and sanitized test evidence.
- Independent hardware thermal cutoff and reset-safe actuator bias remain mandatory.

## 12. References
1. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/port/soc/esp32c3/reset_reason.c
2. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/panic.c
3. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/port/panic_handler.c
4. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/Kconfig
5. https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/esp_system.c
6. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/Kconfig
7. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/src/core_dump_common.c
8. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/src/core_dump_flash.c
9. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/src/core_dump_uart.c
10. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/src/core_dump_elf.c
11. https://github.com/espressif/esp-idf/blob/v6.1.1/components/espcoredump/src/port/riscv/core_dump_port.c
12. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/core_dump.rst
13. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-guides/fatal-errors.rst
14. https://github.com/espressif/esp-idf/blob/v6.1.1/docs/en/api-reference/system/misc_system_api.rst

## 13. Conclusion
ESP32-C3 has a precise reset-reason mapping with a validated RTC hint, but the public reset API intentionally groups several hardware watchdog causes. Panic defaults to register/backtrace print and reboot; core dumps are disabled by default. When enabled, C3 RISC-V dump code validates broken task stacks, writes ELF with SHA-256, and can store to encrypted flash or Base64 UART. Flash dump recovery depends on a correctly sized coredump partition and integrity check; UART dumps can outlast normal watchdog budgets, so the panic path arms RTC WDT for 10 seconds. Brownout can truncate logs and bypass orderly shutdown entirely. The product must recover safely from reset by defaulting outputs off, invalidating stale sensor data and requiring a bounded self-test before actuator re-enable.