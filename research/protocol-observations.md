# Panda Breath protocol observations and independent validation targets

Prior connector analysis, primary source pinned in manifest. This document consolidates earlier behavioral observations, not a recovered implementation or authorization to deploy.

## Static interface evidence
- 1.x: Bambu MQTT report/request format strings and gcode state/print error fields. UDP discovery corroborated in related Vent manual, not a full captured Breath protocol trace.
- HA discovery in 1.0.4 and 1.0.5: 15 entities, 9 command-capable and 6 read-only. Mode options auto mode, power on, filament drying; drying profiles pla, petg, custom; work_on separate from mode. Exact access control, command precedence and response semantics require runtime tests.
- Read-only fields: chamber_temp, drying_remaining_min, printer_sn, printer_bind, printer_ip, printer_name.
- Command-capable fields: work_on, mode, filament_drying_mode, target_temp, filter_temp, heater_temp, custom_temp, custom_timer, drying_running.
- Klipper/Moonraker 1.0.3–1.0.5: printer.objects.query for webhooks state, virtual_sdcard progress, print_stats state, extruder temperature/target, heater_bed temperature/target and _KNOMI_STATUS object. No claim all returned fields are consumed.
- 04.x: documented absence of web/HA/Klipper binding, BIQU Hub support and BLE provisioning traces. Separate PTC sensor, heater and chamber sensor fault categories, alarm creation/clearing traces. No confirmed alarm lifetime or actuator action.
- Earlier bounded string-reference scans for 1.0.1/1.0.2/1.0.5/04.x returned 39/21/21/24 selected thermal reference candidates. Absence of diagnostic text is not proof of removed protection.

## Independent test inventory (not run)
- S01: Chamber sensor open. NOT RUN.
- S02: Chamber sensor short. NOT RUN.
- S03: PTC sensor open. NOT RUN.
- S04: PTC sensor short. NOT RUN.
- S05: Frozen/stale sample. NOT RUN.
- S06: Calibration failure. NOT RUN.
- S07: Unexpected temperature rise. NOT RUN.
- S08: Insufficient heat rise. NOT RUN.
- S09: Fan failure simulation. NOT RUN.
- S10: Airflow failure simulation. NOT RUN.
- S11: MQTT disconnect. NOT RUN.
- S12: Stale printer state. NOT RUN.
- S13: Invalid temperature request. NOT RUN.
- S14: Reset during operation. NOT RUN.
- S15: Interrupted update. NOT RUN.
- S16: Corrupt configuration. NOT RUN.
- S17: Drying timer overflow. NOT RUN.
- S18: Conflicting commands. NOT RUN.
- S19: Watchdog reset. NOT RUN.
- S20: Network load vs control timing. NOT RUN.

Require safe simulated output and verified hardware constraints; no numerical safety parameters copied from vendor. Separate regulation, supervision, adapters, telemetry and fault management. Preserve all existing open issues. No physical power-on or flash.
