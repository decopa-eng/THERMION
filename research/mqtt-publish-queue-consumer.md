# Stage 132 — Outbound queue consumer and MQTT publish call boundary

Agent 00 / 2026-12-24. Firmware source snapshot: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`. ESP-MQTT public reference: commit `cac1552e62b0474c162547b7cce345d7cd1aecfe`, pinned as the ESP-IDF v5.3.3 submodule in Stage 130.

## 1. New closure: dequeue → topic selection → publish API boundary

Stage 131 already established that the OTA status producer passes the seventh configured topic-slot address (`0x3fc965ad`) and the serialized payload to the bounded application staging function at `0x4200c67c`. This stage follows the consumer-side record read and outbound call.

In the consumer path around `0x4200da94–0x4200dc8a`, the code reads the staging metadata and first record:

| Field | Read site | Width | Meaning established by Stage 131 |
|---|---:|---:|---|
| Pending count | `0x4200daae` | 1 byte | `record_count` at queue state +866 |
| Payload length | `0x4200dab6` | 2 bytes | First record length at +816 |
| Channel index | `0x4200daba` | 1 byte | First record channel at +818 |
| Auxiliary context | `0x4200dabe` | 4 bytes | First record context at +820 |

The consumer maps the channel index to one of the four outbound topic buffers already established by Stage 130/131:

| Channel index | Global topic slot | Static topic identity |
|---:|---:|---|
| 0 | `0x3fc9648d` (base +1165) | `device/<serial>/up/state` |
| 1 | `0x3fc964ed` (base +1261) | `device/<serial>/up/telemetry` |
| 2 | `0x3fc9654d` (base +1357) | `device/<serial>/up/event` |
| 3 | `0x3fc965ad` (base +1453) | `device/<serial>/up/ack` |

The dispatch path sets the selected topic pointer before entering the common publish sequence. Thus the OTA record's Stage 131 channel index 3 selects the `up/ack` topic in the consumer too; this closes the prior gap between queue admission and queue-consumer routing.

## 2. Direct call and six-argument ABI match

At `0x4200db9a`, the firmware makes a direct RISC-V `jal` to `0x42016f24`. The caller's immediately preceding register setup is:

| ABI register | Value at call | Interpretation |
|---|---|---|
| `a0` (`x10`) | Client-handle argument from the caller's handle/context path | Exact client identity is not resolved |
| `a1` (`x11`) | Selected topic pointer (`x25`) | One of the four `up/*` topic strings |
| `a2` (`x12`) | `0x3fc96610` (global staging-buffer base +1552) | Copied outbound payload |
| `a3` (`x13`) | `payload_length - 1` | Removes the NUL byte included in the queue's copy length |
| `a4` (`x14`) | `1` | QoS argument |
| `a5` (`x15`) | `0` | Retain argument |

Immediately before the call, the worker context dereference at `0x4200db86` loads `a0` from `[s0]` (`c.lw a0, 0(s0)`). This resolves the earlier uncertainty about whether `a0` was a pointer-to-context: the API receives the client-handle value stored in the worker's slot. The selected logical client profile (cloud vs. Bambu) is still not identified.

The target function entry at `0x42016f24` preserves the six incoming ABI arguments in distinct callee-saved registers: `a0→s0`, `a1→s2`, `a3→s1`, `a2→s3`, `a4→s4`, and `a5→s5`. This is consistent with the exact six-parameter declaration in the pinned ESP-MQTT header:

```c
int esp_mqtt_client_publish(
    esp_mqtt_client_handle_t client,
    const char *topic,
    const char *data,
    int len,
    int qos,
    int retain
);
```

The callee's internal path further matches the pinned implementation: it delegates to the internal publish helper with `store=false` (the public `publish` path, not the distinct enqueue API), and the binary's conditional zero/negative-length path resolves to the ESP32-C3 ROM `strlen` address `0x40000374`. After the queue consumer's publish path, its staging-buffer compaction call resolves to ROM `memmove` at `0x4000035c`. The exact ESP-IDF v5.3.3 tree points its `components/mqtt/esp-mqtt` submodule to the same pinned ESP-MQTT commit. The pinned source contains `mqtt_client_enqueue_publish(..., false)`, `esp_mqtt_write`, the QoS outbox `TRANSMITTED` state/timestamp path, and the `MQTT_EVENT_PUBLISHED` event definition. These are SDK source contracts; they do not prove runtime event registration or a delivered packet. The combination of (1) a direct call, (2) the exact six-argument ABI, (3) the callee's six-argument capture pattern and (4) the exact API prototype makes `0x42016f24` a strong static identification of the ESP-MQTT publish entry. The binary does not retain a symbol table or link map, and the vendor SDK's complete equivalence to the public v5.3.3 tree is not proven; retain that provenance qualification.

**OTA-specific result:** together with Stage 131's route selection, OTA status is not merely enqueued for an abstract outbound channel: its queue record is consumed through the `up/ack` topic-selection branch and reaches the direct publish-API call with QoS argument 1 and retain argument 0.

## 3. What this does and does not prove

**Proven statically:** queue record fields are read; channel 3 selects topic slot 7 / `up/ack`; the common consumer invokes the publish-shaped six-argument function; the call carries the staging-buffer payload, explicit length excluding the copied trailing NUL, QoS=1 and retain=0.

**Not proven:** which logical client profile (cloud vs. Bambu) the opaque handle denotes; the live connection state; the actual socket write outcome; broker receipt; PUBACK arrival/association; server-side parsing or acknowledgement; delivery under reconnect, power loss or queue saturation. Calling a publish API is not delivery. The upstream implementation may return an error or a pending message identifier depending on state; the product call's runtime return result was not observed.

The application queue's four-record/6144-byte/2048-byte constraints remain Stage 131 facts. This stage adds no measured memory, throughput, latency, flash or power savings.

## 4. Reproducibility and evidence

The canonical verifier (`tools/verify_agent00_ota_mqtt_publish.py`) decodes the pinned image's RISC-V instructions and checks worker-context/client-handle loading, OTA queue fields, channel-3 up/ack selection, all six caller and callee ABI registers, the internal publish helper/store flag, ROM `strlen`/`memmove` bindings, the ESP-IDF submodule pointer, and the pinned ESP-MQTT source contracts. Standard GitHub-hosted Linux CI run [51621981483](https://github.com/decopa-eng/THERMION/actions/runs/51621981483) passed all seven check groups (31 assertions/checks in aggregate). No device execution, packet capture or physical test is claimed.

## 5. Next discriminator

The remaining network-delivery question is the publish result and MQTT event/outbox lifecycle: trace the caller's return-value branch, the registered `MQTT_EVENT_PUBLISHED`/error callbacks, event message-ID matching, and the client instance/event-base ownership. Keep broker-side delivery and a real packet capture as separate evidence classes. Do not use this static result to close any physical safety gate or authorize implementation reuse.

Independent Clean-Room Firmware remains mandatory. This report is analyst evidence, not an approved implementation handoff.
