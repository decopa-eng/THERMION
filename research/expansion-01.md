# Expansion 01 — unresolved BIGTREETECH repository research

Date: 2026-12-24. Organization-wide research is **NOT COMPLETE**. Previous 195-name catalog is not a file-level audit. This pass adds 38 selected default/ref tree inspections (37 complete tree responses, one empty-repository response), plus the distinct KNOMI firmware branch. See [tree and source evidence](expansion-01-screening.json).

## THM-RE expansion — 15 additional images
All 15 actual BIN byte streams were retrieved and exact Git blob identities, file lengths, ESP XOR, embedded SHA-256 and strict file boundaries checked. SHA-256 known-answer test passed. No image or source byte streams published. [Full evidence](expansion-01-images.json).

| Metric | New | Cumulative selected archive corpus |
|---|---:|---:|
| Unique application images | 15 | 57 |
| Bytes | 26665072 | 87146896 |
| ESP XOR | 15/15 | 57/57 |
| Embedded SHA-256 matches | 15/15 | 57/57 |
| Strict image ends | 15/15 | 56/57 |

The previous Sense Pro trailer exception remains. This is not publisher authentication. Additional gzip signatures are header candidates only, not decoded resources. Primary Breath images still 6. New ancillary images 6 C3, 3 ESP32 and 6 S3.

## Same-architecture comparison
[Measured C3 comparison](expansion-01-c3-comparison.json) uses the same directional 64-byte exact-match metric as prior research, with 13,855 eligible sampled Breath 1.0.5 flash-code blocks. Includes SDK code.

| Candidate | Matched | Percent |
|---|---:|---:|
| PandaJetpackV2  | 4569 | 32.98% |
| Panda-Lux-RGB  | 4564 | 32.94% |
| PandaCoolerA1  | 1263 | 9.12% |
| PandaAura (A1) | 864 | 6.24% |
| PandaAura (A1 mini) | 864 | 6.24% |
| Panda_Aura_A1_Plus  | 864 | 6.24% |

RGB Controller remains the highest earlier measured candidate (39.9%). Jetpack V2 and Lux RGB now rank next among these measured candidates, both IDF 5.1.4. No function identity or application-code lineage claimed. Their mapped data segments contain app_rgb.c path traces. Cooler contains LEDC, gcode_state, nozzle_temper and bed_temper markers; its documentation explicitly describes print-state fan activation. These observations do not establish local NTC regulation, PWM wiring, or hardware suitability.

## Published KNOMI firmware branch
[KNOMI firmware](https://github.com/bigtreetech/KNOMI/tree/firmware) is genuine public Arduino-based source, not Panda Breath source, not proof the current PandaKnomi BINs were built from it. 125 blobs in observed tree; seven targeted source/config files read. Separate Moonraker request paths, Wi-Fi scanning/AP/STA, mDNS, OTA, EEPROM configuration and I2C SHT4x. The 60-second HTTP timeout is a networking implementation detail, not safe for a thermal task. The common partition blob e6075803727acf4a8f66159b3ef229c6923d1ecb in KNOMI, Knomi3D, Creator Knomi Hi and K-Touch corroborates shared layout; not evidence of Breath partition. No source copied or licensed for reuse by this analysis.

## Other useful public source references
- Klipper verify_heater: independent heat-rise/error/shutdown tests.
- Marlin temperature module: distinct chamber monitoring and runaway prevention tests.
- AsyncElegantOTA: upload begin/write/end failures are regression targets; MD5 is not authentication, no rollback proof.
- Pop Station Mini: configuration consistency, backup and post-update verification as conceptual requirements, not firmware. No SSH or remote commands run.
- Relay and MAX31865 are different hardware. KlipperPLR print recovery must not be transferred into automatic restart of a heater.

## Remaining gaps / completion criteria
- This pass is limited to observed trees and selected files; not all 195 repositories have full file/ref coverage. Metadata-only exclusions are not exhaustive proof.
- New release-only application PandaKnomi3D 01.00.00.02, in addition to previously cataloged five packages, has publisher digest metadata but has not been retrieved and parsed. The five assets for this release are listed; do not count all as applications. Legacy WiFi SD BIN, feeder merged recovery image, bootloader and filesystem assets not analyzed in this pass.
- No full CFG, NTC physical calibration, safe actuator chain, OTA recovery or hardware safety closure for Breath. Prior independent P0 gates remain.
- Practical stop criterion: disposition all identified relevant sources, verify accessible application images by hash, record and justify blocked assets and non-relevant repositories, and distinguish source discovery closure from primary device reverse-engineering and physical verification. Do not claim full completion while relevant evidence is open.

No vendor code or UI reproduced. No target flashing or execution. EmberCore/EmberBase excluded. No changes to BIGTREETECH repositories.
