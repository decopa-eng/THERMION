# Stage 67 — Persistent schema and deferred-write ownership

Ajan 00 / 2026-12-24. Official 04.00.00.02 application image at pinned 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](nvs-schema-deferred-write-evidence.json). Selected static key-name, requested-length and transfer analysis; no credential values, proprietary code, disassembly or firmware bytes published.

## THM-NVS-008 — selected persistent record inventory

The selected initialization and restore paths cover 11 named records, with matching requested lengths. Two initialization paths invoke previously identified intermediate helpers. These are key names and byte lengths only; no stored values or credential contents examined.

| Key | Requested bytes | Deferred mask |
|---|---:|---:|
| `sign` | 4 | 16 |
| `ntc_bit` | 4 | 256 |
| `wifi_info` | 228 | 1 |
| `bambu_mqtt_info` | 169 | 2 |
| `ha_mqtt_info` | 146 | 512 |
| `hotspot_ip` | 4 | 1 |
| `ui_info` | 4 | 4 |
| `panda_breath` | 36 | 8 |
| `moonraker_info` | 132 | 128 |
| `device_auth` | 290 | 1024 |
| `dev_wifi_type` | 4 | Separate synchronous setter |

The sum is **1021 bytes** for one payload of each selected key. This is not installed NVS capacity, Flash consumption, actual persisted content or a complete schema. It excludes metadata, duplicate versions, other namespaces, OTA records and garbage collection. No cross-version ABI compatibility assumed. The mode helper preserves the earlier observed one-byte normalization (Stage 25).

## THM-NVS-009 — deferred worker ordering

The selected worker begins with a delay argument 1000 to the previously identified delay wrapper. It examines 11 masks in the local order 1, 2, 512, 4, 128, 8, 1024, 256, 16, 32, 64. Mask 1 covers two records; mask 8 invokes the mode-copy helper. The last three masks belong to the marker/delay/restart chain identified in Stage 66, not three independent persisted records. Selected clear stores occur before the associated write or action. There is no immediate returned-result branch after the selected ordinary writes before processing subsequent work. This extends Stage 25's NTC-specific finding. The local order is not a guaranteed transaction order across tasks or restarts; retries elsewhere remain unproven.

## THM-NVS-010 — request producer and concurrency boundary

A bounded mixed-width direct-target scan identifies 19 transfers to the common dirty-request setter. The helper tests the combined mask 112, conditionally sets a separate coordination byte bracketed by fences, and updates the dirty word using separate load, OR and store instructions. The local update is not itself an atomic read-modify-write instruction. Caller locking, scheduling and complete writer coverage are outside this scan; no actual lost update or race is claimed. The deferred worker similarly clears selected bits before invoking persistence. Distinguish a submitted intent, an accepted write, a durable record and a safe restart. Independent verification must exercise concurrent updates and write/commit failure without assuming an observed vendor bitmask contract.

## THM-NVS-011 — distinct synchronous configuration path

The selected device Wi-Fi type setter checks an unsigned bound of two, requests a four-byte write through the common wrapper and stores the selected value in RAM on the local success path. The selected restore route checks the read result and the upper bound before proceeding; its alternative clears the RAM word and transfers to the default-setting route. This differs from the deferred dirty paths. The exact business meaning of the three values, all caller synchronization and actual persistence are not established. No credentials or protected device data extracted.

Independent design acceptance requires explicit versioned schemas, validated lengths and domains, bounded failure handling and durable-intent tracking, with sensitive values protected separately. The selected vendor lengths are observations, not adopted production layouts. Public SDK contract: [NVS API](https://github.com/espressif/esp-idf/blob/v5.3.3/components/nvs_flash/include/nvs.h). Host verifier checks key names, selected call/argument anchors, worker ordering and the producer inventory. No target execution, physical safety acceptance or deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged. CI evidence recorded separately.

**CI execution follow-up:** [run 51511740680](https://github.com/decopa-eng/THERMION/actions/runs/51511740680), job 159194534712, exact commit 9ce6e6ac06585db6d6ab7501e94c8460da82ced5. Completed successfully; 11/11 selected NVS record groups, 7/7 deferred-write checks and all prior regression groups passed. [CI result](agent00-stage67-ci-result.json). No actual persistent data or durability verification.

**Stage 68 follow-up:** [THM-NVS-012–015](nvs-cross-version-migration.md) expands five legacy schemas, identifies differing mode/MQTT lengths and six distinct expected markers. No migration compatibility inferred.
