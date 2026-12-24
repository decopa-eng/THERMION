# Stage 125 — OTA sequence ID to JSON status event trace

Agent 00 / 2026-12-24. Firmware snapshot: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image `Firmware/04.00.00.02/panda_breath_04.00.00.02.bin`. ESP-IDF baseline: signed upstream v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. [Structured evidence](ota-sequence-event-trace-evidence.json).

## 1. Three allocation branches converge on one report field

The three direct calls to the 64-ID sequence allocator 0x4200ff08 are:
- 0x420123e2, preceded by a compressed stack-address calculation at 0x420123e0;
- 0x42012422, preceded at 0x42012420;
- 0x42012574, preceded at 0x42012572.

All three pass `sp+24` as the output pointer. The allocator returns its success flag in a0 and writes the 64-bit identifier to the caller's local pair at stack offsets +24/+28. All three paths converge on the common report construction path, which reloads that pair at 0x420127f4/0x420127f6.

## 2. The 64-bit identifier is converted to a JSON number

The reloaded low/high words are passed to 0x40000804 at 0x420127f8/0x420127fc. ESP-IDF v5.3.3's pinned ESP32-C3 ROM libgcc linker map resolves 0x40000804 to `__floatundidf` (unsigned 64-bit integer to IEEE-754 double).

The double result is passed through the wrapper at 0x42047102:
- 0x42047102 forwards the double's two ABI words to numeric-value factory 0x4204707a;
- it then passes the resulting node, original object, and key to object-insertion helper 0x42046406;
- caller 0x4201280e supplies the exact key pointer 0x3c0f4290, whose NUL-terminated image string is `sequence`.

This establishes the semantic path: 64-bit OTA sequence ID → uint64-to-double conversion → JSON numeric property named `sequence`. It is not merely a similarly named field or an unrelated telemetry counter.

## 3. The enclosing status event

After adding the `sequence` property, the caller passes the JSON object and the exact string at 0x3c0f429c (`ota_device_status`) to event-builder entry 0x4200c9f2 at 0x42012828. In this call shape:
- a0 is the event-name pointer `ota_device_status`;
- a2 is the object pointer containing the numeric `sequence` field;
- other scalar arguments are forwarded from the surrounding report path and are not assigned names by this stage.

Therefore the allocator's ID is attached to the `ota_device_status` event payload. This stage does not assert whether the event is transported over MQTT, HTTP, a queue, or another backend; downstream dispatch and server schema remain separate work.

## 4. Critical numeric exactness invariant: 2^53

Stage 124 established that the allocator refuses to advance the exclusive high-water boundary to a value whose high 32-bit word is `0x00200000` or greater. Consequently every successfully returned ID is below `2^53` (maximum representable integer is `2^53-1`).

That ceiling is significant because this firmware converts the 64-bit ID to an IEEE-754 double before adding it to JSON. All integers in the permitted range remain exactly representable; no sequence-ID rounding occurs at the JSON-number boundary. The persistence allocator ceiling and the serializer's numeric representation therefore form one coherent design invariant.

## 5. Independent CI

[Stage 125 CI run 51600782377](https://github.com/decopa-eng/THERMION/actions/runs/51600782377), job 159488734454, checker commit 1ff3db78299ab858fc3c30cc501ebc6fc1e9c5a7, succeeded:
- 3/3 allocator call sites share the same 64-bit output slot;
- 2/2 exact event/property string bindings (`ota_device_status`, `sequence`);
- 1/1 uint64-to-double ROM function mapping;
- 7/7 double argument and JSON numeric-property insertion ABI checks;
- 5/5 event-builder argument/call-flow checks.

This is pinned-image static disassembly and host CI. It does not exercise a real OTA session or confirm downstream transport delivery. The exact vendor 5.3.3-dirty source tree, physical persistence under power failure, and backend acceptance remain untested. Independent Clean-Room Firmware remains mandatory.

**Stage 126 event schema extension:** the ota_device_status JSON payload's `sequence` field is validated as Number, `release_version` as String, and `components.hw0003` as String. The separate ota_upgrade event uses cmd_id/status/message strings and biz_code number. See [Stage 126](ota-event-schema-validation.md).

**Stage 127 provenance note:** archived 1.0.1–1.0.5 images retain a separate generic sequence_id/pushall marker, but no ota_status_seq or ota_device_status markers. They do not contain the literal ota_journal key either. See [Stage 127](ota-generation-delta.md).

**Stage 129 envelope connection:** the OTA status payload is wrapped in a JSON envelope with type=ack, sub_type=ota_device_status, ten-iteration locally generated msg_id, timestamp number, serial, and conditional payload/reply_to. The generator reads ESP32-C3 SYSCON_RND_DATA_REG and calls ets_get_cpu_frequency; cryptographic entropy is not proven. Timestamp is signed i64 /1000 -> double; source epoch/unit unresolved. See [Stage 129](ota-envelope-builder.md).
