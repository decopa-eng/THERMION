# Research-to-workflow use register

Revision 02 | Pinned source inventory e0987f1ebdf3ceca616ce47258f88d1a95899137 | Analyst navigation only. 360 Markdown source reports, exact source blob and bytes in [JSON](RESEARCH-TO-WORKFLOW.json). All title-based routes require actual source verification; no implementation admission. Five otherwise unclear reports directly rechecked. Every representative task's primary workflow owner is included; release provenance is explicitly routed to WF-22.

## Research groups

| Group | Stages | Representative existing task IDs |
|---|---|---|
| continuity — Catalogue, provenance, handover | WF-00, WF-01, WF-02, WF-21, WF-22, WF-23 | THM-WP-CR-01, THM-WP-CR-05, THM-WP-CR-06, THM-WP-CR-08 |
| hardware — Board, pins, startup and reset | WF-05, WF-06, WF-07, WF-16, WF-17 | THM-WP-HAL-01, THM-WP-HAL-02, THM-WP-HAL-03, THM-WP-HAL-04, THM-WP-P0-01 |
| sensor — ADC, metrology and sample quality | WF-05, WF-06, WF-07, WF-17, WF-18 | THM-WP-SNS-01, THM-WP-SNS-03, THM-WP-SNS-04, THM-WP-SNS-08, THM-WP-P0-03 |
| control — Authority, timing, thermal control | WF-06, WF-07, WF-08, WF-13, WF-17, WF-18 | THM-WP-SAF-08, THM-WP-SAF-11, THM-WP-PID-02, THM-WP-MOD-12, THM-WP-P0-02 |
| storage — Persistence and durable faults | WF-07, WF-09, WF-14, WF-17, WF-21 | THM-WP-NVS-04, THM-WP-NVS-05, THM-WP-NVS-08, THM-WP-NVS-12 |
| update — Image, boot, OTA, recovery | WF-04, WF-14, WF-16, WF-17, WF-20, WF-21 | THM-WP-SDK-09, THM-WP-SDK-10, THM-WP-OTA-02, THM-WP-USB-04, THM-WP-P0-05 |
| network — Network, security, ownership | WF-10, WF-13, WF-15, WF-17, WF-19, WF-21 | THM-WP-NET-08, THM-WP-NET-12, THM-WP-NET-15, THM-WP-SEC-06, THM-WP-WFO-16 |
| printer — Provider and advisory observations | WF-01, WF-10, WF-11, WF-12, WF-17, WF-21, WF-23 | THM-WP-INT-01, THM-WP-INT-06, THM-WP-INT-09, THM-WP-INT-12 |
| ui — Local/web and diagnostics | WF-08, WF-12, WF-13, WF-15, WF-19, WF-21 | THM-WP-LOC-07, THM-WP-UI-14, THM-WP-DIA-01, THM-WP-DIA-11 |
| build — SDK, toolchain, link | WF-03, WF-04, WF-15, WF-16, WF-19, WF-21 | THM-WP-SDK-01, THM-WP-SDK-02, THM-WP-SDK-07, THM-WP-TST-19 |
| resource — Flash, RAM, CPU and Wi-Fi measurement | WF-03, WF-04, WF-13, WF-15, WF-17, WF-19, WF-21 | THM-WP-FWO-01, THM-WP-RAM-16, THM-WP-CPU-15, THM-WP-WFO-14, THM-WP-REL-04 |
| verification — Original tests and acceptance | WF-01, WF-02, WF-04, WF-15, WF-17, WF-21, WF-23 | THM-WP-CR-04, THM-WP-TST-02, THM-WP-TST-13, THM-WP-REL-02 |
| dragon — Dragon family evidence | WF-01, WF-02, WF-04, WF-05, WF-06, WF-07, WF-08, WF-09, WF-10, WF-11, WF-12, WF-13, WF-14, WF-15, WF-16, WF-17, WF-18, WF-19, WF-21, WF-23 | THM-WP-CR-03, THM-WP-CR-05, THM-WP-CR-06, THM-WP-AC-25 |
| conditional — Conditional source and feature gaps | WF-01, WF-23 | THM-WP-CR-03, THM-WP-RES-05 |

## Direct Dragon findings

| Finding | Topic | Stage use | Existing task IDs |
|---|---|---|---|
| DF-01 | Structure | WF-01, WF-02, WF-04, WF-15 | THM-WP-CR-02, THM-WP-CR-03, THM-WP-CR-07, THM-WP-SDK-05, THM-WP-SDK-07 |
| DF-02 | Pins and board | WF-05, WF-06, WF-07, WF-08, WF-16, WF-17 | THM-WP-HAL-01, THM-WP-HAL-02, THM-WP-HAL-03, THM-WP-HAL-04, THM-WP-HAL-13, THM-WP-P0-01, THM-WP-P0-03 |
| DF-03 | Fan capability | WF-01, WF-05, WF-07, WF-08, WF-17, WF-18 | THM-WP-HAL-06, THM-WP-FAN-02, THM-WP-FAN-03, THM-WP-FAN-05, THM-WP-FAN-06, THM-WP-FAN-07, THM-WP-P0-02 |
| DF-04 | Sensor metrology | WF-05, WF-06, WF-07, WF-17, WF-18 | THM-WP-SNS-01, THM-WP-SNS-03, THM-WP-SNS-04, THM-WP-SNS-05, THM-WP-SNS-08, THM-WP-SNS-12, THM-WP-P0-03 |
| DF-05 | Authority and remote lease | WF-01, WF-08, WF-10, WF-11, WF-21 | THM-WP-MOD-04, THM-WP-MOD-09, THM-WP-MOD-10, THM-WP-MOD-11, THM-WP-MOD-12, THM-WP-NET-08, THM-WP-NET-12, THM-WP-INT-10 |
| DF-06 | Local controls and cooling | WF-01, WF-07, WF-08, WF-09, WF-12, WF-17, WF-18 | THM-WP-LOC-01, THM-WP-LOC-02, THM-WP-LOC-07, THM-WP-SAF-09, THM-WP-SAF-10, THM-WP-SAF-13, THM-WP-FAN-08, THM-WP-NVS-12 |
| DF-07 | HIL isolation | WF-04, WF-07, WF-08, WF-13, WF-15, WF-16, WF-17, WF-21 | THM-WP-SDK-11, THM-WP-TST-03, THM-WP-TST-07, THM-WP-TST-13, THM-WP-TST-18, THM-WP-SAF-12, THM-WP-AC-23 |
| DF-08 | Build provenance | WF-03, WF-04, WF-15, WF-16, WF-19, WF-21 | THM-WP-SDK-01, THM-WP-SDK-02, THM-WP-SDK-07, THM-WP-SDK-12, THM-WP-TST-13, THM-WP-TST-18, THM-WP-TST-19, THM-WP-AC-22 |
| DF-09 | Image and recovery | WF-04, WF-09, WF-14, WF-16, WF-17, WF-20, WF-21 | THM-WP-SDK-09, THM-WP-SDK-10, THM-WP-OTA-02, THM-WP-OTA-03, THM-WP-OTA-06, THM-WP-USB-04, THM-WP-USB-05, THM-WP-USB-06, THM-WP-P0-05 |
| DF-10 | UI and diagnostics | WF-10, WF-12, WF-13, WF-15, WF-19, WF-21 | THM-WP-UI-03, THM-WP-UI-13, THM-WP-UI-14, THM-WP-UI-15, THM-WP-UI-18, THM-WP-NET-13, THM-WP-DIA-01, THM-WP-DIA-11, THM-WP-AC-21 |
| DF-11 | Printer helpers | WF-01, WF-10, WF-11, WF-12, WF-17, WF-20, WF-21, WF-23 | THM-WP-CR-03, THM-WP-INT-01, THM-WP-INT-10, THM-WP-INT-11, THM-WP-INT-12, THM-WP-REL-12, THM-WP-AC-24 |
| DF-12 | Future integration RFCs | WF-01, WF-02, WF-10, WF-11, WF-21, WF-23 | THM-WP-CR-03, THM-WP-CR-07, THM-WP-NET-07, THM-WP-INT-01, THM-WP-AC-24, THM-WP-RES-05 |
| DF-13 | Persistence | WF-08, WF-09, WF-10, WF-14, WF-17, WF-21 | THM-WP-NVS-04, THM-WP-NVS-05, THM-WP-NVS-08, THM-WP-NVS-09, THM-WP-NVS-10, THM-WP-NVS-12, THM-WP-SEC-03, THM-WP-OTA-08 |
| DF-14 | Evidence limits | WF-00, WF-01, WF-02, WF-21, WF-23 | THM-WP-CR-01, THM-WP-CR-04, THM-WP-CR-05, THM-WP-CR-06, THM-WP-CR-08, THM-WP-AC-25 |

Complete 27 reference component routes and 36 pinned anchors: [R027](agent02/dragon-structure-r027.md).

## All research Markdown routes

| Source | Topic group(s) | Route basis |
|---|---|---|
| [AGENT98-CONSOLIDATED-RESEARCH.md](AGENT98-CONSOLIDATED-RESEARCH.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [CONSOLIDATED-RESEARCH.md](CONSOLIDATED-RESEARCH.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [README.md](README.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [adc-calibration-arithmetic.md](adc-calibration-arithmetic.md) | sensor | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [adc-calibration-cross-version.md](adc-calibration-cross-version.md) | sensor, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [adc-filter-workload.md](adc-filter-workload.md) | sensor, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent00-primary-catalogue.md](agent00-primary-catalogue.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent00-primary-supplement.md](agent00-primary-supplement.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent01/CONSOLIDATED-RESEARCH.md](agent01/CONSOLIDATED-RESEARCH.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent01/HANDOFF.md](agent01/HANDOFF.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent01/README.md](agent01/README.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent01/blocker-triage-01.md](agent01/blocker-triage-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/klipper-01.md](agent01/klipper-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/klipper-02.md](agent01/klipper-02.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/klipper-03.md](agent01/klipper-03.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/klipper-04.md](agent01/klipper-04.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/moonraker-contract-01.md](agent01/moonraker-contract-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/provider-metadata-01.md](agent01/provider-metadata-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-01.md](agent01/prusa-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-03.md](agent01/prusa-03.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-04.md](agent01/prusa-04.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-05.md](agent01/prusa-05.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-06.md](agent01/prusa-06.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-07.md](agent01/prusa-07.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-08.md](agent01/prusa-08.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-09.md](agent01/prusa-09.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/prusa-10.md](agent01/prusa-10.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-01.md](agent01/snapmaker-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-02.md](agent01/snapmaker-02.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-03.md](agent01/snapmaker-03.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-04.md](agent01/snapmaker-04.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-05.md](agent01/snapmaker-05.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-06.md](agent01/snapmaker-06.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-07.md](agent01/snapmaker-07.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-08.md](agent01/snapmaker-08.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/snapmaker-09.md](agent01/snapmaker-09.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent01/traceability-01.md](agent01/traceability-01.md) | build, printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent02/CONSOLIDATED-RESEARCH.md](agent02/CONSOLIDATED-RESEARCH.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent02/HANDOFF.md](agent02/HANDOFF.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent02/acceptance-matrix-01.md](agent02/acceptance-matrix-01.md) | verification, continuity | AGENT02_TOPIC_ROUTE |
| [agent02/components-r024.md](agent02/components-r024.md) | build, network, resource | AGENT02_TOPIC_ROUTE |
| [agent02/components-r026.md](agent02/components-r026.md) | build, network, resource | AGENT02_TOPIC_ROUTE |
| [agent02/config-r019.md](agent02/config-r019.md) | storage | AGENT02_TOPIC_ROUTE |
| [agent02/crypto-r025.md](agent02/crypto-r025.md) | network, resource | AGENT02_TOPIC_ROUTE |
| [agent02/dependencies-r023.md](agent02/dependencies-r023.md) | build | AGENT02_TOPIC_ROUTE |
| [agent02/dragon-family-02.md](agent02/dragon-family-02.md) | dragon, build, update | AGENT02_TOPIC_ROUTE |
| [agent02/dragon-family-03.md](agent02/dragon-family-03.md) | control, verification | AGENT02_TOPIC_ROUTE |
| [agent02/dragon-family-04.md](agent02/dragon-family-04.md) | resource, ui, network | AGENT02_TOPIC_ROUTE |
| [agent02/dragon-family-05.md](agent02/dragon-family-05.md) | network, resource, build | AGENT02_TOPIC_ROUTE |
| [agent02/dragon-structure-r027.md](agent02/dragon-structure-r027.md) | dragon, hardware, verification | AGENT02_TOPIC_ROUTE |
| [agent02/dragonbreath-01.md](agent02/dragonbreath-01.md) | dragon, hardware, control | AGENT02_TOPIC_ROUTE |
| [agent02/dragonbreath-02.md](agent02/dragonbreath-02.md) | dragon, update | AGENT02_TOPIC_ROUTE |
| [agent02/dragonbreath-03.md](agent02/dragonbreath-03.md) | dragon, control, verification | AGENT02_TOPIC_ROUTE |
| [agent02/dragoncore-01.md](agent02/dragoncore-01.md) | dragon, build, network | AGENT02_TOPIC_ROUTE |
| [agent02/fragment-r017.md](agent02/fragment-r017.md) | network | AGENT02_TOPIC_ROUTE |
| [agent02/libc-r020.md](agent02/libc-r020.md) | build, resource | AGENT02_TOPIC_ROUTE |
| [agent02/libc-r022.md](agent02/libc-r022.md) | build, resource | AGENT02_TOPIC_ROUTE |
| [agent02/observation-r016.md](agent02/observation-r016.md) | printer, control | AGENT02_TOPIC_ROUTE |
| [agent02/ownership-r021.md](agent02/ownership-r021.md) | network, resource | AGENT02_TOPIC_ROUTE |
| [agent02/pin-audit-01.md](agent02/pin-audit-01.md) | hardware, sensor | AGENT02_TOPIC_ROUTE |
| [agent02/pin-audit-02.md](agent02/pin-audit-02.md) | hardware, sensor, control | AGENT02_TOPIC_ROUTE |
| [agent02/resource-r015.md](agent02/resource-r015.md) | resource, build | AGENT02_TOPIC_ROUTE |
| [agent02/resource-r018.md](agent02/resource-r018.md) | resource, network | AGENT02_TOPIC_ROUTE |
| [agent02/sdk-r006.md](agent02/sdk-r006.md) | build | AGENT02_TOPIC_ROUTE |
| [agent02/sdk-r012.md](agent02/sdk-r012.md) | build | AGENT02_TOPIC_ROUTE |
| [agent02/sdk-r013.md](agent02/sdk-r013.md) | build, update | AGENT02_TOPIC_ROUTE |
| [agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md](agent98-c3-adc-oneshot-continuous-dma-calibration-monitor-budget-43.md) | sensor, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md](agent98-c3-adc-pwm-sampling-control-peripheral-budget-31.md) | sensor, control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md](agent98-c3-capability-heap-wifi-dma-allocation-measurement-26.md) | network, build, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md](agent98-c3-compiler-linker-logging-libc-firmware-size-budget-28.md) | ui, build, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md](agent98-c3-dfs-pm-lock-light-sleep-timer-budget-32.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md](agent98-c3-dhcp-dns-tcpip-ipc-lifecycle-18.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-eco-rom-symbol-delta-07.md](agent98-c3-eco-rom-symbol-delta-07.md) | hardware, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-event-loop-queue-payload-lifecycle-17.md](agent98-c3-event-loop-queue-payload-lifecycle-17.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md](agent98-c3-event-loop-wifi-netif-queue-callback-budget-36.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-flash-cache-critical-window-09.md](agent98-c3-flash-cache-critical-window-09.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-flash-ota-cache-window-control-budget-22.md](agent98-c3-flash-ota-cache-window-control-budget-22.md) | control, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md](agent98-c3-freertos-scheduler-stack-watchdog-budget-34.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md](agent98-c3-freertos-scheduler-stack-watermark-watchdog-cpu-budget-46.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md](agent98-c3-gptimer-gpio-isr-cache-off-control-loop-budget-41.md) | hardware, control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md](agent98-c3-heap-capabilities-fragmentation-allocation-diagnostics-budget-42.md) | network, ui, build, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md](agent98-c3-i2c-master-fifo-async-iram-bus-recovery-budget-45.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md](agent98-c3-i2c-sensor-bus-buffer-ownership-isr-pm-budget-33.md) | sensor, control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md](agent98-c3-iram-dram-flash-placement-rom-revision-budget-29.md) | hardware, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md](agent98-c3-ledc-pwm-clock-sleep-fade-output-control-budget-44.md) | control, ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md](agent98-c3-lwip-tcp-buffer-memory-deep-dive-10.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md](agent98-c3-mbedtls-tls-https-ota-peak-memory-security-budget-37.md) | update, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md](agent98-c3-nvs-append-atomicity-powerloss-flash-yield-wear-budget-49.md) | storage, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md](agent98-c3-nvs-hmac-efuse-key-provisioning-credential-protection-budget-50.md) | storage, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-nvs-ram-init-wear-commit-23.md](agent98-c3-nvs-ram-init-wear-commit-23.md) | storage, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md](agent98-c3-ota-slot-atomicity-rollback-antirollback-update-recovery-budget-51.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md](agent98-c3-panic-brownout-reset-reason-coredump-recovery-budget-48.md) | hardware, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md](agent98-c3-pbuf-fragmentation-arp-nd6-memory-20.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md](agent98-c3-pm-dfs-lock-lifecycle-tickless-sleep-integration-budget-47.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md](agent98-c3-riscv-save-restore-lto-zcmp-compiler-30.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-rom-services-crypto-crc-audit-08.md](agent98-c3-rom-services-crypto-crc-audit-08.md) | hardware, network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md](agent98-c3-secure-boot-v2-image-verification-ota-rollback-antiro-39.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md](agent98-c3-spi-flash-nvs-ota-cache-blackout-wear-budget-38.md) | storage, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-tcp-pcb-window-mailbox-budget-19.md](agent98-c3-tcp-pcb-window-mailbox-budget-19.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md](agent98-c3-tcpip-window-mailbox-ooseq-retransmission-budget-35.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md](agent98-c3-tls-mbedtls-https-ota-memory-security-budget-24.md) | update, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md](agent98-c3-wifi-ampdu-iram-modem-sleep-cross-layer-budget-40.md) | control, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md](agent98-c3-wifi-buffer-ownership-aggregation-power-save-budget-25.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md](agent98-c3-wifi-cpu-priority-watchdog-control-budget-21.md) | control, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-feature-capability-mask-15.md](agent98-c3-wifi-feature-capability-mask-15.md) | network, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-feature-pruning-security-size-matrix-14.md](agent98-c3-wifi-feature-pruning-security-size-matrix-14.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md](agent98-c3-wifi-lwip-pbuf-pool-zero-copy-ownership-27.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-power-rx-buffer-budget-12.md](agent98-c3-wifi-power-rx-buffer-budget-12.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md](agent98-c3-wifi-scan-lifetime-reconnect-budget-16.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-c3-wifi-task-stack-security-feature-budget-13.md](agent98-c3-wifi-task-stack-security-feature-budget-13.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-cpu-flash-profiling-deep-dive-03.md](agent98-cpu-flash-profiling-deep-dive-03.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-esp32c3-64bit-division-cost-05.md](agent98-esp32c3-64bit-division-cost-05.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-esp32c3-revision-and-release-build-profile-06.md](agent98-esp32c3-revision-and-release-build-profile-06.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-esp32c3-soft-float-rom-proof-04.md](agent98-esp32c3-soft-float-rom-proof-04.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-optimization-research-01.md](agent98-optimization-research-01.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-panda-breath-stock-layout-recovery-audit-52.md](agent98-panda-breath-stock-layout-recovery-audit-52.md) | update, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-tls-mqtt-ota-peak-memory-11.md](agent98-tls-mqtt-ota-peak-memory-11.md) | update, network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98-wifi-memory-power-contracts-02.md](agent98-wifi-memory-power-contracts-02.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/CONSOLIDATED-RESEARCH.md](agent98/CONSOLIDATED-RESEARCH.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/HANDOFF.md](agent98/HANDOFF.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/OPTIMIZATION-PROGRESS.md](agent98/OPTIMIZATION-PROGRESS.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R001-virtual-target-clean-room.md](agent98/R001-virtual-target-clean-room.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R002-repro-crash-lifetime.md](agent98/R002-repro-crash-lifetime.md) | resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R003-thermal-observability.md](agent98/R003-thermal-observability.md) | control, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R004-resource-measurement.md](agent98/R004-resource-measurement.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R005-image-capacity.md](agent98/R005-image-capacity.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R006-link-reachability.md](agent98/R006-link-reachability.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R007-cache-closure.md](agent98/R007-cache-closure.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R008-relocation-graph.md](agent98/R008-relocation-graph.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R009-indirect-transfer.md](agent98/R009-indirect-transfer.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R010-storage-lifecycle.md](agent98/R010-storage-lifecycle.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R011-official-compiler.md](agent98/R011-official-compiler.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R012-sdk-providers.md](agent98/R012-sdk-providers.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R013-provider-closure.md](agent98/R013-provider-closure.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R014-helper-attribution.md](agent98/R014-helper-attribution.md) | build, resource | DIRECT_REPORT_TOPIC_RECHECK |
| [agent98/R015-measured-helper-costs.md](agent98/R015-measured-helper-costs.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R016-retained-relocations.md](agent98/R016-retained-relocations.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R017-measured-relocations.md](agent98/R017-measured-relocations.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R018-versioned-persistence.md](agent98/R018-versioned-persistence.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R019-time-domain-boundaries.md](agent98/R019-time-domain-boundaries.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R020-numeric-validity.md](agent98/R020-numeric-validity.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R021-numeric-codegen.md](agent98/R021-numeric-codegen.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R021-sdk-result.md](agent98/R021-sdk-result.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R022-binary-layout.md](agent98/R022-binary-layout.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R023-mixed-language-abi.md](agent98/R023-mixed-language-abi.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R023-sdk-result.md](agent98/R023-sdk-result.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R024-snapshot-coherency.md](agent98/R024-snapshot-coherency.md) | sensor | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R025-progress-priority.md](agent98/R025-progress-priority.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R026-notification-loss.md](agent98/R026-notification-loss.md) | control, ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R027-boot-identity.md](agent98/R027-boot-identity.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R028-diagnostic-reentry.md](agent98/R028-diagnostic-reentry.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R029-lifetime-termination.md](agent98/R029-lifetime-termination.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R030-startup-order.md](agent98/R030-startup-order.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R031-constructor-retention.md](agent98/R031-constructor-retention.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R032-integer-range.md](agent98/R032-integer-range.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R033-rounding-quantization.md](agent98/R033-rounding-quantization.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R034-sdk-rounding.md](agent98/R034-sdk-rounding.md) | control, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R035-constant-divisor-sdk.md](agent98/R035-constant-divisor-sdk.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R036-mixed-signedness.md](agent98/R036-mixed-signedness.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R037-closeout-optimization-priorities.md](agent98/R037-closeout-optimization-priorities.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R038-wifi-resource-baseline.md](agent98/R038-wifi-resource-baseline.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R039-wifi-archive-placement.md](agent98/R039-wifi-archive-placement.md) | network, build, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R040-wifi-dependency-inventory.md](agent98/R040-wifi-dependency-inventory.md) | network, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R041-bounded-payload-storage.md](agent98/R041-bounded-payload-storage.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R042-fifo-stack-codegen.md](agent98/R042-fifo-stack-codegen.md) | build, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R043-memcpy-provider.md](agent98/R043-memcpy-provider.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R044-memory-group-inventory.md](agent98/R044-memory-group-inventory.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R045-pm-lock-residency.md](agent98/R045-pm-lock-residency.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R046-wifi-scan-ownership.md](agent98/R046-wifi-scan-ownership.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R047-runtime-measurement.md](agent98/R047-runtime-measurement.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R048-runtime-stats-cost.md](agent98/R048-runtime-stats-cost.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R049-counter-formatting.md](agent98/R049-counter-formatting.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R050-tcp-backpressure.md](agent98/R050-tcp-backpressure.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R051-socket-readiness.md](agent98/R051-socket-readiness.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R052-tcp-wait-cost.md](agent98/R052-tcp-wait-cost.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R053-descriptor-readiness-cost.md](agent98/R053-descriptor-readiness-cost.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R054-vfs-source-audit.md](agent98/R054-vfs-source-audit.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R055-vfs-dispatch-ownership.md](agent98/R055-vfs-dispatch-ownership.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R056-optimization-closeout.md](agent98/R056-optimization-closeout.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R057-transition-recheck.md](agent98/R057-transition-recheck.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R058-cross-agent-admission.md](agent98/R058-cross-agent-admission.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R059-final-receipt-preflight.md](agent98/R059-final-receipt-preflight.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/R060-provider-reconciliation.md](agent98/R060-provider-reconciliation.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/R062-final-receipt-verification.md](agent98/R062-final-receipt-verification.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/RESIDUAL-RESEARCH-PLAN.md](agent98/RESIDUAL-RESEARCH-PLAN.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent98/RP01-flow-coverage.md](agent98/RP01-flow-coverage.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP02-gpio-lifecycle.md](agent98/RP02-gpio-lifecycle.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP03-sensor-uncertainty.md](agent98/RP03-sensor-uncertainty.md) | sensor | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP04-authority-continuity.md](agent98/RP04-authority-continuity.md) | control, network, ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP05-blackout-backlog.md](agent98/RP05-blackout-backlog.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP06-local-action-diagnostics.md](agent98/RP06-local-action-diagnostics.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP07-network-ownership.md](agent98/RP07-network-ownership.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP08-persistence-recovery.md](agent98/RP08-persistence-recovery.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP09-interoperability-boundary.md](agent98/RP09-interoperability-boundary.md) | printer, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP10-sdk-integration.md](agent98/RP10-sdk-integration.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP11-coupled-optimization.md](agent98/RP11-coupled-optimization.md) | ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent98/RP12-final-research-closure.md](agent98/RP12-final-research-closure.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent99/R001-intake.md](agent99/R001-intake.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent99/R002-pinned-evidence.md](agent99/R002-pinned-evidence.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent99/R003-thermal-authority.md](agent99/R003-thermal-authority.md) | control, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R004-measurement-resources.md](agent99/R004-measurement-resources.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R005-network-lifetime.md](agent99/R005-network-lifetime.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R006-persistence-ota.md](agent99/R006-persistence-ota.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R007-consolidation-diagnostics.md](agent99/R007-consolidation-diagnostics.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R008-admission-performance.md](agent99/R008-admission-performance.md) | resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R009-provenance-measurement.md](agent99/R009-provenance-measurement.md) | resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R010-link-evidence.md](agent99/R010-link-evidence.md) | build, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R011-libc-provider-evidence.md](agent99/R011-libc-provider-evidence.md) | build, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R012-linker-script-isolation.md](agent99/R012-linker-script-isolation.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R013-riscv-symbol-evidence.md](agent99/R013-riscv-symbol-evidence.md) | build, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [agent99/R014-research-closure.md](agent99/R014-research-closure.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent99/R015-closure-delta.md](agent99/R015-closure-delta.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [agent99/RESEARCH-MASTER.md](agent99/RESEARCH-MASTER.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [auto-observation-acceptance.md](auto-observation-acceptance.md) | ui, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [auto-observation-order.md](auto-observation-order.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [auto-source-freshness.md](auto-source-freshness.md) | control, printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [auxiliary-final.md](auxiliary-final.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [bambulab-01.md](bambulab-01.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [bambulab-02.md](bambulab-02.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [bambulab-03.md](bambulab-03.md) | printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ble-app-auto-cross-version.md](ble-app-auto-cross-version.md) | network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ble-lifecycle.md](ble-lifecycle.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ble-parser-admission.md](ble-parser-admission.md) | network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ble-provisioning-cross-version.md](ble-provisioning-cross-version.md) | network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [brownout-shutdown.md](brownout-shutdown.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [button-event-lifetime.md](button-event-lifetime.md) | control, ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [button-mode-cross-version.md](button-mode-cross-version.md) | control, ui, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [clock-power-saving.md](clock-power-saving.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [cloud-mqtt-session-lifetime.md](cloud-mqtt-session-lifetime.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [control-startup-order.md](control-startup-order.md) | hardware, control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [crypto-allocator-resource.md](crypto-allocator-resource.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [crypto-gdma-lock.md](crypto-gdma-lock.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [drying-cross-version.md](drying-cross-version.md) | control, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [drying-legacy-profile.md](drying-legacy-profile.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [drying-material-cancellation.md](drying-material-cancellation.md) | control, printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [drying-session-lifetime.md](drying-session-lifetime.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ecc-curve-resource.md](ecc-curve-resource.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [esp-timer-dispatch.md](esp-timer-dispatch.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [expansion-01.md](expansion-01.md) | build, network, conditional | DIRECT_REPORT_TOPIC_RECHECK |
| [expansion-02.md](expansion-02.md) | update, build, network, verification | DIRECT_REPORT_TOPIC_RECHECK |
| [fault-work-gate-acceptance.md](fault-work-gate-acceptance.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [gpio-driver-service.md](gpio-driver-service.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [gpio-request-mirror.md](gpio-request-mirror.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [hardware-protection-partition-boundary.md](hardware-protection-partition-boundary.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-aggregate-accounting.md](heap-aggregate-accounting.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-api-cross-metric.md](heap-api-cross-metric.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-diagnostic-accounting.md](heap-diagnostic-accounting.md) | ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-monitor-lifetime.md](heap-monitor-lifetime.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-realloc-coalescing.md](heap-realloc-coalescing.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-telemetry-largest-fit.md](heap-telemetry-largest-fit.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [heap-tlsf-resource.md](heap-tlsf-resource.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [interrupt-context-resume.md](interrupt-context-resume.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [interrupt-watchdog-event.md](interrupt-watchdog-event.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [irq-persistence-cross-version.md](irq-persistence-cross-version.md) | control, storage, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [irq-timing-cross-version.md](irq-timing-cross-version.md) | control, resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [legacy-dirty-producers.md](legacy-dirty-producers.md) | storage, control, ui | DIRECT_REPORT_TOPIC_RECHECK |
| [legacy-fault-report-durability.md](legacy-fault-report-durability.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [legacy-websocket-lifetime.md](legacy-websocket-lifetime.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [legacy-websocket-shutdown.md](legacy-websocket-shutdown.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [local-action-address-provenance.md](local-action-address-provenance.md) | ui, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [local-action-indicator.md](local-action-indicator.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [local-action-record-ownership.md](local-action-record-ownership.md) | ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [lwip-mailbox-resource.md](lwip-mailbox-resource.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mode-change-recovery.md](mode-change-recovery.md) | control, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mode-ota-cross-version.md](mode-ota-cross-version.md) | control, update, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mode-restore-rearm.md](mode-restore-rearm.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-event-projection.md](mqtt-event-projection.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-finalization-lifecycle.md](mqtt-finalization-lifecycle.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-fragment-lifecycle.md](mqtt-fragment-lifecycle.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-memory-lifecycle.md](mqtt-memory-lifecycle.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-publish-queue-consumer.md](mqtt-publish-queue-consumer.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-reconnect-lifetime.md](mqtt-reconnect-lifetime.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-tls-verification.md](mqtt-tls-verification.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mqtt-topic-namespace.md](mqtt-topic-namespace.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [mutex-timeout-event-group.md](mutex-timeout-event-group.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [netconn-pbuf-resource.md](netconn-pbuf-resource.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [notification-producer-inventory.md](notification-producer-inventory.md) | control, ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-cross-version-migration.md](nvs-cross-version-migration.md) | storage, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-migration-fault-model.md](nvs-migration-fault-model.md) | control, storage, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-pending-marker-producers-and-worker-sweep.md](nvs-pending-marker-producers-and-worker-sweep.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-restore-error.md](nvs-restore-error.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-schema-deferred-write.md](nvs-schema-deferred-write.md) | storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [nvs-worker-puback-guard-origin.md](nvs-worker-puback-guard-origin.md) | storage, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [observations.md](observations.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [open-issues.md](open-issues.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [ota-ack-queue-trace.md](ota-ack-queue-trace.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-command-puback-compound-gate.md](ota-command-puback-compound-gate.md) | update, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-envelope-builder.md](ota-envelope-builder.md) | update, ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-event-schema-validation.md](ota-event-schema-validation.md) | storage, update, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-generation-delta.md](ota-generation-delta.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-integrity-cross-version.md](ota-integrity-cross-version.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [ota-journal-helper-xrefs.md](ota-journal-helper-xrefs.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-journal-puback-clear-validation.md](ota-journal-puback-clear-validation.md) | update, network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-journal-schema-integrity.md](ota-journal-schema-integrity.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [ota-journal-write-order.md](ota-journal-write-order.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-mqtt-publish.md](ota-mqtt-publish.md) | update, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-nvs-2288-entry-budget.md](ota-nvs-2288-entry-budget.md) | storage, update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-nvs-533-target-contract.md](ota-nvs-533-target-contract.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-nvs-api-abi-binding.md](ota-nvs-api-abi-binding.md) | storage, update, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-nvs-blob-transaction.md](ota-nvs-blob-transaction.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-nvs-page-manager-recovery.md](ota-nvs-page-manager-recovery.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-recovery-validation.md](ota-recovery-validation.md) | update, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-sequence-event-trace.md](ota-sequence-event-trace.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-sequence-reservation.md](ota-sequence-reservation.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-task-result-schema.md](ota-task-result-schema.md) | storage, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [ota-worker-puback-id-correlation.md](ota-worker-puback-id-correlation.md) | update, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [panda-breath-v1-0-5-image-and-usb-flash-boundary.md](panda-breath-v1-0-5-image-and-usb-flash-boundary.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [panda-breath-v1x-usb-slot-map-crosscheck.md](panda-breath-v1x-usb-slot-map-crosscheck.md) | update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [previous-result-puback-admission-guard.md](previous-result-puback-admission-guard.md) | network, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [primary-fingerprints.md](primary-fingerprints.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [primary-resource-ledger.md](primary-resource-ledger.md) | ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [printer-telemetry-cross-version.md](printer-telemetry-cross-version.md) | printer, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [protocol-observations.md](protocol-observations.md) | ui | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [puback-guard-rearm-lifecycle.md](puback-guard-rearm-lifecycle.md) | control, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [puback-guard-sequence-reservation-link.md](puback-guard-sequence-reservation-link.md) | network, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [puback-setter-ota-guard-timer.md](puback-setter-ota-guard-timer.md) | control, update, network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [queue-mutex-resource.md](queue-mutex-resource.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [related-integrity/README.md](related-integrity/README.md) | continuity, verification | CATALOGUE_NAVIGATION |
| [related-products.md](related-products.md) | printer, network, build, conditional | DIRECT_REPORT_TOPIC_RECHECK |
| [reset-recovery.md](reset-recovery.md) | hardware, update | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [restart-output-admission.md](restart-output-admission.md) | control, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [rtc-watchdog-lifecycle.md](rtc-watchdog-lifecycle.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [scheduler-selection.md](scheduler-selection.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [sensor-publication-coherency.md](sensor-publication-coherency.md) | sensor | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [sensor-status-freshness.md](sensor-status-freshness.md) | sensor, control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [source-field-freshness.md](source-field-freshness.md) | control, printer | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [sram-cache-boundary.md](sram-cache-boundary.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [stage-07-thermal-timing.md](stage-07-thermal-timing.md) | control, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [stage-08-architecture.md](stage-08-architecture.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [stage-09-control-flow.md](stage-09-control-flow.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [stage-09-delay-refinement.md](stage-09-delay-refinement.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [stage-11-resolved-cfg.md](stage-11-resolved-cfg.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [startup-heap-reclaim.md](startup-heap-reclaim.md) | hardware, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [startup-request-initialization.md](startup-request-initialization.md) | hardware | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [startup-watchdog.md](startup-watchdog.md) | hardware, control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [static-sram-budget-cross-version.md](static-sram-budget-cross-version.md) | resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [systimer-tick.md](systimer-tick.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-context-tls-boundary.md](task-context-tls-boundary.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-cpp23-destructor-provider.md](task-cpp23-destructor-provider.md) | build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-cpp23-tls-object-experiment.md](task-cpp23-tls-object-experiment.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-creation-rollback-ownership.md](task-creation-rollback-ownership.md) | update, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-delay-timeout.md](task-delay-timeout.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-initialization-admission.md](task-initialization-admission.md) | verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-notification-resource.md](task-notification-resource.md) | control, ui, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-resource-inventory.md](task-resource-inventory.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-stack-target-contract.md](task-stack-target-contract.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-termination-reclaim.md](task-termination-reclaim.md) | resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-archive-attribution.md](task-tls-archive-attribution.md) | network, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-cleanup-lifetime.md](task-tls-cleanup-lifetime.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-first-use-publication.md](task-tls-first-use-publication.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-placement-compatibility.md](task-tls-placement-compatibility.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-residual-dependencies.md](task-tls-residual-dependencies.md) | network, build | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [task-tls-return-flow.md](task-tls-return-flow.md) | network | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [tcp-pbuf-allocation.md](tcp-pbuf-allocation.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [thermal-control-cross-version.md](thermal-control-cross-version.md) | control, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [thermal-fault-routing.md](thermal-fault-routing.md) | control | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [thermal-state-persistence.md](thermal-state-persistence.md) | control, storage | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [tls-record-allocation.md](tls-record-allocation.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [update-admission-lifetime.md](update-admission-lifetime.md) | resource, verification | TITLE_TOPIC_VERIFY_BEFORE_USE |
| [wifi-outbox-resource.md](wifi-outbox-resource.md) | network, resource | TITLE_TOPIC_VERIFY_BEFORE_USE |

Counts: {"CATALOGUE_NAVIGATION":34,"TITLE_TOPIC_VERIFY_BEFORE_USE":294,"AGENT02_TOPIC_ROUTE":27,"DIRECT_REPORT_TOPIC_RECHECK":5}. All new research requires updated routing, review of actual findings and independently admitted neutral obligations. Raw non-Markdown artifacts remain linked through original reports and master.
