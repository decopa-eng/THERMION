# Stage 61 — Application startup BSS initialization and request-state boundary

Ajan 00 / 2026-12-24. All six official Panda_Breath images at pinned 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](startup-request-initialization-evidence.json). Static primary analysis; no firmware bytes or vendor implementation distributed.

## THM-BOOT-017 — six-image startup zero-fill range

The application entry windows contain a selected call to ROM memset (0x40000354) with destination, zero fill and end-minus-start length, following the ROM reset-reason read. This matches public [CPU startup](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_system/port/cpu_start.c#L440-L460) and [ROM newlib symbol map](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld). Legacy images use the same local instruction anchors but different range operands. Selected ranges are half-open:

| Version | Start | End exclusive | Bytes |
|---|---|---|---:|
| 1.0.1 | 0x3fc905b0 | 0x3fc969d0 | 25632 |
| 1.0.2 | 0x3fc905b0 | 0x3fc969e0 | 25648 |
| 1.0.3 | 0x3fc905b0 | 0x3fc9bf70 | 47552 |
| 1.0.4 | 0x3fc905d0 | 0x3fc9cd70 | 51104 |
| 1.0.5 | 0x3fc905d0 | 0x3fc9ce28 | 51288 |
| 04.00.00.02 | 0x3fc938c0 | 0x3fc9fbd0 | 49936 |

The selected ranges begin after file-backed DRAM segments, with a 12-byte gap in 1.0.1/2/4/5, four bytes in 1.0.3 and no gap in 04.x. Do not count BSS bytes as file-backed RAM payload or runtime free heap. This identifies a selected application initialization operation, not the ROM/bootloader phase or measured reset behavior.

## THM-BOOT-018 — logical output request initialization

Cross-linking THM-CTL-001, both previously identified IRQ-visible request bytes fall inside the selected zero-fill range in each of the six images. On execution of that startup call these bytes are initialized to zero. The selected 04.x intermediate policy request pair, sensor publication record, notification word and update guard bytes also fall inside the same range. This does not establish that zero means physical load-off, that no later initialization changes the requests, or that a reset always reaches application startup. In particular a sensor status initialized to zero is not evidence of a successful sample. Independent startup acceptance must prove validity gating before any actuation and safe hardware state throughout reset and startup.

## THM-BOOT-019 — selected RTC zero-span and reset branch

04.x reads the raw ROM reset reason, tests code 5 (deep sleep), and skips the selected RTC BSS memset on that branch. The other branch computes start and end both 0x50000004 and calls memset with zero length. This matches the public conditional RTC BSS startup contract, but this local operation establishes no blanket RTC memory erasure or retention guarantee. The legacy selected reset comparison is present; the complete legacy branch and RTC clear range were not traced here. Physical reset sources, retained state and the bootloader are outside the available application-image evidence.

## THM-BOOT-020 — repeatable static verification and P0 boundary

The independent host script validates hash and entry metadata, selected startup operands and direct ROM targets, mapped DRAM segment ends and request containment for all six images. It also validates the selected 04.x RTC zero-span branch. No target execution, physical reset experiment or firmware modification. The prior boot/reset/physical cutoff gates remain OPEN: independent hardware off behavior, PCB mapping/polarity, asynchronous power loss, explicit validated re-arm and the safety of the complete startup sequence must be demonstrated before deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged. CI status is recorded separately.

**CI execution follow-up:** [run 51506685175](https://github.com/decopa-eng/THERMION/actions/runs/51506685175), job 159177981357, exact commit d390949bb75c5dbee24441bed61d118a49062d04. Completed successfully; all six startup image groups (including the additional 04.x RTC/object check) and prior regressions passed. [CI result](agent00-stage61-ci-result.json). No physical reset or output verification.
