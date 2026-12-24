# Stage 68 — Cross-version NVS schema and migration boundary

Ajan 00 / 2026-12-24. Six pinned official images at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](nvs-cross-version-migration-evidence.json). Static selected requested-length and marker evidence; no stored values, vendor code, raw firmware or disassembly distributed.

## THM-NVS-012 — expanded legacy record inventory

Stage 17's partial legacy call list is expanded by rereading the selected read, initialization-write and deferred-write calls for each record in the five legacy images. For 04.x use the independently verified Stage 67 schema. A dash means not demonstrated in the selected legacy paths, not a global absence claim.

| Key | 1.0.1 | 1.0.2 | 1.0.3 | 1.0.4 | 1.0.5 | 04.00.00.02 |
|---|---:|---:|---:|---:|---:|---:|
| `sign` | 4 | 4 | 4 | 4 | 4 | 4 |
| `ntc_bit` | 4 | 4 | 4 | 4 | 4 | 4 |
| `wifi_info` | 228 | 228 | 228 | 228 | 228 | 228 |
| `bambu_mqtt_info` | 169 | 169 | 169 | 169 | 177 | 169 |
| `hotspot_ip` | 4 | 4 | 4 | 4 | 4 | 4 |
| `ui_info` | 4 | 4 | 4 | 4 | 4 | 4 |
| `panda_breath` | 16 | 16 | 20 | 20 | 20 | 36 |
| `moonraker_info` | — | — | 132 | 132 | 132 | 132 |
| `ha_mqtt_info` | — | — | — | 146 | 146 | 146 |
| `device_auth` | — | — | — | — | — | 290 |
| `dev_wifi_type` | — | — | — | — | — | 4 |
| Selected payload sum (B) | 429 | 429 | 565 | 711 | 719 | 1021 |

Selected record counts: 7, 7, 8, 9, 9, 11. These are payload sums only, excluding NVS management overhead, other namespaces, versions, page usage and garbage collection. No actual flash utilization measured.

## THM-NVS-013 — size compatibility boundary

The selected mode record changes from 16 to 20 to 36 bytes. The selected Bambu MQTT record changes from 169 to 177 in 1.0.5, then returns to 169 in 04.x. Moonraker and HA-associated records appear in selected initialization/restore paths starting at 1.0.3 and 1.0.4, respectively. The 04.x schema additionally includes two selected keys not demonstrated in the legacy paths. Matching key and requested length does not establish ABI or semantic equivalence. An older shorter blob can be accepted by the public generic NVS get contract if the caller provides sufficient space; a too-small destination yields an error. See [public NVS header](https://github.com/espressif/esp-idf/blob/v5.3.3/components/nvs_flash/include/nvs.h). No direct import, conversion or downgrade behavior is authorized.

## THM-NVS-014 — selected startup marker comparison

| Version | Expected marker | Match target |
|---|---|---|
| 1.0.1 | 0x20260116 | 0x4200c288 |
| 1.0.2 | 0x20260127 | 0x4200c19e |
| 1.0.3 | 0x20260122 | 0x4200cfac |
| 1.0.4 | 0x20260421 | 0x4200d6c6 |
| 1.0.5 | 0x20261212 | 0x4200d6a2 |
| 04.00.00.02 | 0x20261114 | 0x4200a552 |

All six expected markers differ. In each legacy image the selected startup sign read is followed by a stack load and comparison with a materialized constant, not an immediate read-status branch. The alternate selected path materializes the same expected marker and calls the write wrapper, followed by default record writes. The 04.x marker branch and default-write path were previously traced in Stages 25, 66 and 67. These are opaque version-associated constants, not timestamps or cryptographic authenticity. Comparing every ordered pair of different versions yields 30/30 different expected markers. This is arithmetic on metadata, not a simulated or observed update: actual OTA paths may perform other writes, and the actual stored marker may differ. No proof that every upgrade or downgrade resets data.

## THM-NVS-015 — independent migration acceptance

The independent verifier checks 40 legacy record groups (120 selected call sites), five marker comparisons/default materializations, and the Stage 67 cross-link/04.x selected marker operands. Before any production import, independently define versioned data contracts, exact-length/domain validation, safe defaults, deliberate re-arm, and power-loss-safe durable migration; preserve sensitive values only through authorized interfaces and validate independently. Unknown schema versions should not be treated as safe operational settings. No actual NVS read/write, target run, migration implementation, deployment or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged. CI evidence recorded separately.

**CI execution follow-up:** [run 51512410635](https://github.com/decopa-eng/THERMION/actions/runs/51512410635), job 159196722220, exact commit 5a56acbc8395a0ba92625c0e1337ad5e971db28a. Completed successfully; 40/40 legacy record groups, 6/6 cross-version marker groups and all prior regression checks passed. [CI result](agent00-stage68-ci-result.json). No actual data migration or hardware verification.

**Stage 69 follow-up:** [THM-NVS-016–019](nvs-migration-fault-model.md) adds upstream durability boundaries, directional length matrix, abstract interruption/publication models and nominal entry accounting. Not actual migration or Flash fault injection.
