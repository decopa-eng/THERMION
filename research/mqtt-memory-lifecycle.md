# Stage 33 — MQTT buffer configuration and allocation lifecycle

Ajan 00 / 2026-12-24. Official primary 04.00.00.02 BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](mqtt-memory-lifecycle-evidence.json). Matching ESP-IDF v5.3.3 MQTT submodule [cac1552e62b0474c162547b7cce345d7cd1aecfe](https://github.com/espressif/esp-mqtt/tree/cac1552e62b0474c162547b7cce345d7cd1aecfe). Direct local operand decoding and SDK structural comparison; no vendor implementation, raw firmware or credentials distributed.

## THM-RES-005 — two selected MQTT client configurations
Direct screening of the init candidate 0x42016d98 resolved two callsites, Bambu-associated 0x4200b2be and cloud-associated 0x4200de4e. Both pass a configuration pointer at sp+32. Local configuration zeroing and subsequent stores were checked. The config consumer reads priority/stack/input/output at offsets 164/168/172/176 and copies a two-word outbox limit from +184/+188. This matches the relevant fields of the pinned public [mqtt_client.h](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/include/mqtt_client.h) and [mqtt_client.c](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/mqtt_client.c).

| Selected configuration | MQTT task priority | Task stack B | Input B | Output B | Outbox configured limit B |
|---|---:|---:|---:|---:|---:|
| Bambu-associated | 11 | 3072 | 4096 | 512 | 0 |
| Cloud-associated | 11 | 4096 | 3072 | 1024 | 8192 |

The first zeroes 192 bytes and does not override the two outbox words in the examined config construction; the second zeroes the preceding 184 bytes and explicitly stores both limit words. Public SDK checks positive limits; zero does not define a finite configured limit, not unlimited available memory. 8192 is an outbox accounting limit, not a physical heap bound. The two buffer sums are 4608 and 4096 bytes respectively. These are selected configuration requests, not concurrently resident memory or proof of broker behavior.

## THM-RES-006 — dynamic task stack and buffer allocation path
This refines Stage 32's unknown stack/priority arguments at 0x42016c3e: the task creator loads stack and priority from the internal config record at +4/+8. The two client constructors above supply explicit values, but the dynamic task-create call must remain dynamic in the generic inventory. Do not add both to every instance or assume that the separate cloud_mqtt task's 7168-byte request is the same task.

The config function at 0x4201670a selects a 1024-byte input fallback if input size is nonpositive; output defaults to input if its own configured size is nonpositive. The local stack default is 6144 and priority default 5. It frees the prior output buffer via a wrapper, allocates the selected output via 0x42017898, frees prior input, allocates input and checks for null. The output helper uses zero-initializing allocation and returns 257 on a null result. The SDK source corroborates these selected behaviors. These defaults are not proposed THERMION settings.

## THM-RES-007 — selected heap object requests and cleanup
Observed one-object requests in the init/config chain: client 248 bytes, error record 24, config 136, outbox object 16, outbox list 8. The last two are separate allocations; local list failure frees the object. The literal requests total 432 bytes excluding buffers and other objects, not actual heap use. Additional mutex/event/transport objects and allocator overhead are not quantified. The public [mqtt_outbox.c](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/lib/mqtt_outbox.c) shows separate per-message metadata and payload allocations, so outbox accounting alone is not a complete RAM bound.

The init failure path at 0x42016e3c reaches destroy candidate 0x42016d32. Selected destroy operations: stop if running, config/buffer cleanup, transport candidate, outbox delete-all and free candidates, event/lock cleanup candidates, error record and client free. Earlier Stage 20 Bambu teardown calls the same destroy candidate at 0x4200b31a and clears its handle at 0x4200b31e. This corroborates a normal selected teardown as well as init-failure cleanup, not leak-free execution or guaranteed memory reclamation.

## THM-RES-008 — independent optimization targets
Keep bounded outbox policy, control-plane telemetry freshness and heap usage separate. Measure input fragmentation, output publish fragmentation, reconnect bursts, queue occupancy, heap minimum/largest block, dynamic task stack watermark and allocation failure recovery in an independent host/device test plan. Avoid interpreting one configured limit as total network memory; TLS and Wi-Fi buffers are unquantified. No vendor sizing values adopted, no firmware build, physical operation or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 84 follow-up:** [cloud MQTT session lifetime](cloud-mqtt-session-lifetime.md) resolves selected cloud admission, subscription count and teardown contracts. No actual broker acknowledgement or physical acceptance.
