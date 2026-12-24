# Stage 129 — OTA JSON envelope builder, message-ID source and timestamp transform

Agent 00 / 2026-12-24. Firmware: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image 04.00.00.02. SDK reference: ESP-IDF upstream v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e; vendor image reports 5.3.3-dirty. Structured evidence: [ota-envelope-builder-evidence.json](ota-envelope-builder-evidence.json).

## 1. OTA status message envelope

OTA status caller 0x4200cc0c calls envelope builder 0x4200c36a. Its arguments carry device-serial context, type, subtype/event name, optional reply_to and optional payload context. The builder creates a JSON Object root and inserts:

| Key | Observed contract |
|---|---|
| ver | String constant 1.0 |
| msg_id | Locally generated String; ten-iteration generation loop |
| ts | Numeric value from signed 64-bit integer / 1000, then double conversion |
| sn | String from device-serial context |
| type | String ack on this OTA status caller |
| sub_type | String ota_device_status on this OTA status caller |
| payload | Conditionally inserted generic JSON value/object |
| reply_to | Conditionally inserted String |

This proves an application-level JSON envelope, not a network protocol. No MQTT, HTTP, WebSocket or other transport label is assigned without a packet/API call trace.

## 2. msg_id reads the ESP32-C3 hardware RNG register

The ten-iteration generator at 0x4200c3c6 calls helper 0x40387c2c. The helper materializes 0x60026000 + 0xB0 = 0x600260B0 and reads that address at 0x40387c58 and 0x40387c68. Pinned ESP-IDF ESP32-C3 headers define DR_REG_SYSCON_BASE as 0x60026000 and SYSCON_RND_DATA_REG as base + 0x0B0, a read-only 32-bit random-data register.

The same helper blocks also call ROM ets_get_cpu_frequency at 0x40000584. This is stronger evidence than a time-only seed guess: the routine reads the hardware RNG register and also samples CPU frequency. However, it does not prove cryptographic entropy. ESP-IDF documents true-random output conditions for esp_random and the need to meet prerequisites when Wi-Fi/Bluetooth are not enabled. This binary slice does not establish entropy readiness, Wi-Fi/BT state, character alphabet mapping, rejection sampling, collision rate or CSPRNG suitability. Describe this as an RNG-register-backed 10-character message ID, not a cryptographically secure token.

## 3. ts divides a signed 64-bit value by 1000

The builder obtains a signed 64-bit integer through helper 0x42045d4e, divides it by 1000 using ROM __divdi3 at 0x400007B4, converts the result through ROM __floatdidf at 0x400007F4, and inserts the result as a JSON Number. The transform is proven; the source clock and original unit are not. Division by 1000 alone does not establish milliseconds, Unix epoch, wall-clock time or monotonic time.

## 4. Independent CI

[Stage 129 CI run 51611386246](https://github.com/decopa-eng/THERMION/actions/runs/51611386246), job 159524253609, checker commit c0fe48f051bb1c7e9eb188f049cca03dc0816a63, succeeded:
- 11/11 envelope key and constant strings;
- 5/5 OTA caller argument/prologue mappings;
- 8/8 JSON setter and conditional payload/reply_to branches;
- 4/4 timestamp integer-divide and double-conversion ROM/source bindings;
- 4/4 msg_id ten-iteration local-buffer loop checks;
- 7/7 hardware RNG register, register reads and CPU-frequency ROM bindings.

The checker pins the exact public firmware snapshot and SDK reference. This remains static disassembly and host CI: no network capture, entropy-quality assessment, backend acceptance or device runtime. Exact equivalence of vendor 5.3.3-dirty sources to upstream 5.3.3 is not proven. Independent Clean-Room Firmware remains mandatory.

**Stage 130 transport context:** the same 04.00.00.02 image has an independently verified MQTT topic namespace: device/<serial>/down/{cmd,config,reply} and device/<serial>/up/{state,telemetry,event,ack}. The exact pinned upstream ESP-MQTT submodule revision was checked against ESP-IDF v5.3.3. This establishes MQTT context, not the exact OTA envelope publish call, MQTT client instance, topic selection or QoS. See [Stage 130](mqtt-topic-namespace.md).

## Stage 131 — OTA output route

The OTA status producer's call at 0x4200ccce passes topic slot 0x3fc965ad (global base+1453) and payload pointer s1 to common outbound staging function 0x4200c67c. Stage 130's seven-entry topic constructor maps the seventh output slot to `device/<serial>/up/ack`. Stage 131 verifies dispatcher selection index 3, payload `strlen+1` with 2048-byte maximum, four pending records, 6144-byte aggregate bound and the ROM memcpy/record metadata path. This closes application queue routing only; downstream MQTT publish and broker delivery remain unresolved. See [Stage 131](ota-ack-queue-trace.md).
