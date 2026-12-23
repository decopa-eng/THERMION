# Cross-version IRQ, control handoff and persistent state

2026-12-24 — official Panda_Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. Companion to the existing stage-09 CFG and delay reports; distinct evidence IDs avoid concurrent stage numbering conflicts. [Machine-readable evidence](irq-persistence-evidence.json). All observations static; no vendor BIN, disassembly, source, credential or UI artifact published.

## THM-IRQ-001 — GPIO7 registration / GPIO18 and GPIO3 reachability, 6/6

Previous IROM-only searches missed the callers. Expanding to IRAM resolved two output edges per image.

| Version | Registration call | IRAM callback | GPIO18 call | GPIO3 call |
|---|---|---|---|---|
| 1.0.1 | 0x4200bb48 | 0x40381e9c | 0x40381f6e | 0x40381f88 |
| 1.0.2 | 0x4200bb84 | 0x40381e9c | 0x40381f6e | 0x40381f88 |
| 1.0.3 | 0x4200c97a | 0x40381f0c | 0x40381fde | 0x40381ff8 |
| 1.0.4 | 0x4200d07c | 0x40381f0c | 0x40381fde | 0x40381ff8 |
| 1.0.5 | 0x4200d08a | 0x40381f0c | 0x40381fde | 0x40381ff8 |
| 04.00.00.02 | 0x42015282 | 0x4038186e | 0x40381908 | 0x40381936 |

Five 1.x registration drivers contain a gpio_isr_handler_add name reference and invoke two wrappers whose constant pin arguments were independently reread; 04.x registration identification is based on argument shape (no matching function-name reference in its inspected window). 04.x callback directly calls the set-level candidate with the same two pin arguments. This refines THM-RE-019. GPIO7 electrical source, pin-to-load mapping, active polarity, cache safety, and actual latency remain OPEN.

## THM-IRQ-002 — partial sensor-fault and request-to-output handoff

1.0.4 getter at 0x4200cece returns 0x3fc9ca80. Chamber/PTC acquisition stores classified raw ADC statuses at offsets 2/3 (0x4200cc86 / 0x4200ce04). PTC control reads these bytes at 0x4200d442 / 0x4200d448; nonzero status branches to clear another state byte at 0x4200d452 and call state-update candidates. Complete fault-to-load shutdown unproven.

1.0.4 control task writes two byte request states (examples 0x4200d4a8 and 0x4200d48a); IRAM callback reads these same addresses, compares cached state, calls GPIO18/3 wrappers when unequal and updates cached bytes. 04.x analogous callback uses direct GPIO calls and cached states. Timestamp comparison and classification-like values 110/220 and 50/60 appear in callback; actual meaning and signal source unverified. Not proof of mains synchronization or a zero-cross detector.

P0: a request flag clear is not proof the physical load stopped. Examine external-event loss, ISR delay, flash-cache availability, reset/partial power and stuck switching elements. IRAM callback placement does not guarantee its IROM callees are cache-safe. No runtime fault injection, full controller CFG or PID proof.

## THM-IRQ-003 — four-record GPIO selection table, 6/6

The same 48-byte four-record table is present across six images: three 32-bit fields per record; the first two are matching ordinals 0–3, third values 21, 6, 5, 4. 04.x lookup at 0x4200b606 indexes 12-byte records, reads offset 8, defaults to 21 for out-of-range. app_task calls at 0x42009162/0x4200917c set selected output levels; 0x420091ea supplies GPIO21 explicitly. Mode-linked output candidate, not verified LED or heater/fan mapping. Addresses in evidence JSON.

## THM-NVS-001 — shared persistence record boundaries, 6/6

Namespace app_nvs and common record size arguments: sign 4 B, ntc_bit 4 B, wifi_info 228 B. 55 key/length callsite observations including OTA-specific records. 14 namespace callsites. Sign name is not cryptographic-signature proof; no Wi-Fi data/credential contents extracted.

Public NVS signatures: [v5.1.4](https://github.com/espressif/esp-idf/blob/v5.1.4/components/nvs_flash/include/nvs.h), [v5.3.3](https://github.com/espressif/esp-idf/blob/v5.3.3/components/nvs_flash/include/nvs.h). 1.0.4 read candidate 0x4200d4e6 passes length pointer; write candidate 0x4200d530 passes length by value and calls commit-like then close-like functions. Selected 1.0.4 error paths return before close-like call: possible handle-lifetime concern, not proven leak. Equivalent wrapper targets across 1.x are candidates. 04.x write candidate 0x4200a1f4 includes serialization-like calls around open/write/commit/close; exact primitive unproven. 04.x generic read wrapper not fully decoded.

## THM-NVS-002 — 04.x OTA journal and sequence records

| Key | Size | Write call | Exact-length read call |
|---|---:|---|---|
| ota_journal_v2 | 2288 B | 0x4200fed8 | 0x42011b6e |
| ota_status_seq | 8 B | 0x4200ff60 | 0x42011c20 |

Exact-length read candidate 0x4200fe34 checks length after close-like call at 0x4200fe74 and produces error on mismatch. Legacy ota_journal key operation at 0x42011b46 resembles erase_key followed by commit and close; migration and atomicity not yet proven. Record size is not partition size; sequence monotonicity, replay handling, power-loss recovery and rollback remain unverified.

## THM-NVS-003 — distinguish structured fields from stored keys

1.0.4 settings/work_mode/set_temp/filtertemp/hotbedtemp/custom_temp/custom_timer/status names reach separate shared helpers (e.g. 0x42018502/0x42018616); 1.0.5 analogous targets 0x420181ea/0x420182fe. This supports a structured-message candidate layer, not a list of NVS keys. 04.x chamber_target_temp_c, fan_start_temp_c, heat_start_temp_c reach structured configuration helpers (0x4200e76a/0x4200e788/0x4200e7a6). Storage types, accepted ranges and wire compatibility unproven.

## Boundaries

No other firmware project consulted in this analysis. Bounded custom decoder and local tracking, no full CFG or hardware execution. Physical P0 gates remain open; no production thresholds, polarities or pinout approved. THERMION's independent design must validate safe transitions and not copy vendor implementation. Existing concurrent research records preserved.
