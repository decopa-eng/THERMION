# Stage 130 — 04.x MQTT topic namespace and ESP-MQTT source provenance

Agent 00 / 2026-12-24. Firmware: Panda Breath commit `2b9596864c24d57048f6ae2f8554dceb617c3241`, image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`. Reference SDK: ESP-IDF v5.3.3 commit `6db3dc25df7325c1c81b7cd7d4e42babff7a818e`; its exact `components/mqtt/esp-mqtt` gitlink points to ESP-MQTT commit `cac1552e62b0474c162547b7cce345d7cd1aecfe`. [Structured address and provenance evidence](mqtt-topic-namespace-evidence.json).

## 1. Shared three-segment topic constructor

Firmware data contains the exact format literal `device/%s/%s/%s` at 0x3c0f7030. A common formatter at 0x420454fc passes the three segments through the formatting helper at 0x420cdc8e. The topic-set wrapper at 0x42045530 is reached from caller 0x4200ddd2; inside it, seven fixed formatter call sites build channel topics.

The direction is not inferred from the channel name. It is read from the actual firmware string pointer:
- `down` at 0x3c0f7040
- `up` at 0x3c0f7048

The seven statically reconstructed topic forms are:

| Direction | Channel | Topic shape | Formatter call |
|---|---|---|---:|
| down | cmd | `device/<serial>/down/cmd` | 0x42045574 |
| down | config | `device/<serial>/down/config` | 0x4204558c |
| down | reply | `device/<serial>/down/reply` | 0x420455a4 |
| up | state | `device/<serial>/up/state` | 0x420455c0 |
| up | telemetry | `device/<serial>/up/telemetry` | 0x420455d8 |
| up | event | `device/<serial>/up/event` | 0x420455f0 |
| up | ack | `device/<serial>/up/ack` | 0x42045608 |

This is a concrete direction/channel map. In particular, `config` and `reply` are **down**, not up. The topic format callsite sequence and the exact LUI/ADDI effective-address arithmetic are part of the host-side checker.

## 2. Keep the legacy report/request namespace separate

The same image contains two other exact literals:
- `device/%s/report` at 0x3c0f4148
- `device/%s/request` at 0x3c0f415c

They are not the same three-segment template. The current stage proves their presence as a distinct literal family; it does not claim these are aliases of the seven topic buffers or that OTA uses them.

## 3. MQTT evidence and pinned upstream component

The firmware image contains:
- `cloud_mqtt`, `bambu_mqtt`
- `bambu_mqtt_info`, `ha_mqtt_info`
- `MQTT_EVENTS`, `mqtt_task`
- the URI-format fragment `%.*s?%.*s`

The ESP-IDF v5.3.3 `.gitmodules` entry pins `components/mqtt/esp-mqtt` to exact commit `cac1552e62b0474c162547b7cce345d7cd1aecfe`. The pinned public source exposes the expected `MQTT_EVENTS` event base, `esp_mqtt_task`, `esp_mqtt_client_publish`, `esp_mqtt_client_enqueue`, `outbox_enqueue`, and `MQTT_EVENT_PUBLISHED` machinery. The checker verifies exact submodule provenance and these library source contracts.

Upstream ESP-MQTT documentation/source distinguishes:
- `publish`: attempts first transmission immediately; QoS 1/2 messages remain in the outbox as needed;
- `enqueue`: stores a message in the outbox to be sent later;
- QoS 0 is sent once; QoS 1/2 can retry unacknowledged messages.

Those are upstream library semantics only. They are **not** proof of the device's selected QoS, which API this application calls, clean-session setting, retransmit interval, outbox limits, TLS configuration or broker endpoint.

## 4. Release-note cross-check

The same pinned firmware snapshot's `Firmware/04.00.00.02/readme.txt` states that this release does not support Web UI, Home Assistant or Klipper printer binding, and says Klipper binding will return in a later release. Therefore the mere presence of `ha_mqtt_info` or related strings must not be described as active Home Assistant support in 04.00.00.02.

## 5. Independent CI

[Stage 130 CI run 51616546191](https://github.com/decopa-eng/THERMION/actions/runs/51616546191), job 159541558370, checker commit d71d8091c9fa38e4ada1552e3b51f7bb1fc0ee2c, succeeded:
- 20/20 exact firmware topic, channel, client and MQTT marker strings;
- 1/1 shared three-segment topic formatting helper;
- 7/7 channel topic callsites and exact direction/channel address bindings;
- 2/2 legacy report/request literals kept separate;
- 2/2 topic-set wrapper call and guard;
- 3/3 ESP-IDF submodule and ESP-MQTT revision provenance checks;
- 7/7 pinned ESP-MQTT event/task/publish/enqueue/outbox/source-contract checks.

## 6. Limits and next target

The strongest remaining open link is not “does the firmware use MQTT?”—the binary, topic family and pinned MQTT component establish that context. The open link is **which concrete MQTT client instance and publish API receive the OTA JSON envelope**. No exact OTA payload-to-`esp_mqtt_client_publish` callsite, topic-buffer selection, QoS value, session/retry configuration, broker route or server delivery has been proven in this stage. There is no network capture or target runtime. The vendor image's `5.3.3-dirty` SDK equivalence to the public v5.3.3 tree is not proven.

The next reverse-engineering step is to follow the seven topic buffers into their owner structure, identify the MQTT client instance(s), then close the OTA envelope-to-publish call path. Independent Clean-Room Firmware remains mandatory.

## Stage 131 — OTA route linkage update

Stage 131 closes the previously open application queue route: OTA caller 0x4200ccce passes global topic slot base+1453 to common staging function 0x4200c67c with payload pointer s1. Stage 130 maps the seventh generated topic slot to `device/<serial>/up/ack`; the staging function maps that slot to channel index 3, copies the payload into its bounded queue and records metadata. This proves OTA-to-up/ack queue staging, not broker publication. See [Stage 131](ota-ack-queue-trace.md).
