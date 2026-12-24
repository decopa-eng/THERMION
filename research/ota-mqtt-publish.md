# Stage 132 — OTA up/ack queue to QoS 1 MQTT publish

Agent 00 / 2026-12-24. Firmware 04.00.00.02 is pinned to Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241 and SHA-256 a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207. Public comparison baseline: ESP-IDF v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e; pinned ESP-MQTT submodule commit cac1552e62b0474c162547b7cce345d7cd1aecfe. Structured evidence is in ota-mqtt-publish-evidence.json.

## Route and queue record

The outbound worker loads its MQTT client handle from worker context at 0x3fc96000+736 (load at 0x4200db86). The queue record supplies a u16 length at offset 816 (including the trailing NUL), a channel byte at offset 818 and an auxiliary u32 at offset 820. Channel index 3 selects topic slot 0x3fc96000+1453. Stage 130 maps that slot to device/<serial>/up/ack.

## Publish call ABI

At 0x4200db9a the worker calls 0x42016f24 with six arguments: a0 client handle; a1 up/ack topic; a2 staging payload at 0x3fc96610; a3 queued length minus one (NUL excluded); a4 QoS 1; a5 retain false. The callee preserves these arguments in saved registers. Its code shape matches the pinned public esp_mqtt_client_publish implementation: client guard, len<=0 fallback to ROM strlen, publish packet helper and a store flag of zero distinguishing the immediate publish path from enqueue-only storage. Packet helper chain: 0x42016fc2 to 0x420156c6, then 0x420156f6 to 0x420175da.

No ELF/map symbols were present, so the binary symbol spelling is not proven directly. The six-argument ABI and distinctive code/data flow are statically matched against the exact pinned ESP-MQTT source.

## QoS 1 semantics and boundary

The firmware selects QoS 1 and retain false. The pinned upstream ESP-MQTT source stores QoS>0 pending messages in its outbox; when connected it writes through the transport and marks the message transmitted. When disconnected, QoS>0 messages remain pending for resend. The source includes an MQTT_EVENT_PUBLISHED path associated with publish acknowledgement.

This does not prove that a broker accepted a real packet, that PUBACK arrived, or that the backend processed the OTA status. No network capture or target runtime was performed. Exact client instance mapping (cloud_mqtt vs bambu_mqtt), broker endpoint, TLS/session settings, outbox limit and retry interval remain open. Vendor 5.3.3-dirty equivalence to public v5.3.3 is not established.

## Independent CI

Run 51621981483, job 159559825603, checker commit ef730e6b067c5449c854647d26f11244cca00bdd, succeeded: 3/3 queue metadata; 4/4 client and up/ack route; 6/6 publish ABI values; 6/6 callee argument/strlen flow; 3/3 publish-vs-enqueue; 2/2 ROM bindings; 7/7 pinned ESP-MQTT source contracts.

Independent Clean-Room Firmware remains mandatory.
