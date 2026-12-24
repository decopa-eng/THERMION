# Stage 134 — OTA worker client ownership and publish-return / PUBLISHED-ID correlation

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`, image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`. SDK: ESP-IDF v5.3.3 `6db3dc25df7325c1c81b7cd7d4e42babff7a818e`; ESP-MQTT `cac1552e62b0474c162547b7cce345d7cd1aecfe`.

## 1. Same client-handle slot: queue worker and second MQTT event callback

The long-lived worker context uses the global handle slot `0x3fc962e0`:

- `0x4200d76a`: `lui x8, 0x3fc96000`
- `0x4200d864`: `addi x8, x8, 736` → `x8 = 0x3fc962e0`
- `0x4200db86`: compressed `lw a0, 0(x8)` → the queue consumer passes the value in that slot as the MQTT client handle to `esp_mqtt_client_publish`.

In the same worker-owned context, the second MQTT client is created and its handle is written to that exact slot:

- `0x4200de52`: compressed `sw a0, 0(x8)` after the create-client call.
- `0x4200de56` / `0x4200de5c`: materialize callback address `0x4200cd6e`.
- `0x4200de60`: `a1 = -1` (`ESP_EVENT_ANY_ID`).
- `0x4200de62`: direct call to the register-event wrapper `0x42017074`.

The wrapper's six register mapping and the callback's ESP event ABI are independently checked by the successful Stage 133 callback audit (run 51625295853). Here, the shared persistent `s0/x8` slot is the additional ownership bridge: the OTA queue worker reads the same client-handle slot that the second callback-registration path writes. The logical profile name (cloud vs. Bambu) is still not assigned to this slot; no string-name guess is made.

## 2. Publish return value is the pending message ID

At the common queue consumer:

- `0x4200db9a`: direct publish call to `0x42016f24`.
- `0x4200db9e`: `c.mv x25, a0` preserves the publish return value.
- `0x4200dbce`: `sw x25, -1640(x3)` stores that returned value in the worker's global pending-ID slot.

The exact pinned ESP-MQTT `esp_mqtt_client_publish` source returns `pending_msg_id` on its successful QoS>0 path, after outbox enqueue and write. Its documented/source behavior also has negative error returns; the firmware's later positive-ID guard determines whether the pending ID proceeds into the correlation path. Thus this is a message-ID contract, not a claim that every publish call succeeds.

## 3. PUBLISHED callback compares the same ID slot

The second callback `0x4200cd6e` has a selected event-ID-5 branch:

- `0x4200cdd4`: load literal 5.
- `0x4200cdd6`: branch to the PUBLISHED handler at `0x4200d036` when event ID equals 5.
- `0x4200d050`: load `msg_id` from event-data offset 32 into `x13`.
- `0x4200d060`: load the pending ID from `-1640(x3)` into `x15`.
- `0x4200d064`: `bne x13, x15, 0x4200d078`; a nonmatching ID exits this selected path.
- A matching ID falls through to `0x4200d068–0x4200d074`, where a staged auxiliary context word is copied from `0x3fc9dd80` (`-640` from the global base) to `0x3fc9dd7c` (`-644`).

The producer side stores the queue record's auxiliary context at `0x4200dbca` (`sw x22, -640(x15)`) before storing the publish return ID at `0x4200dbce`. The PUBLISHED match path copies that staged context to the adjacent completion field only after the message-ID equality branch. This is static evidence of a message-correlated completion side effect.

## 4. Relationship to previous_result_puback guard — deliberately bounded

This stage closes a stronger chain than “the app has a PUBLISHED callback”: the same MQTT client handle is used by the OTA queue worker and the callback registration; the publish return value is stored; the PUBLISHED callback reads the event's `msg_id` and compares it with that stored return value.

It does **not** prove that the `0x3fc9de2e` `previous_result_puback` byte is cleared by this match. The observed match-side effect writes the staged auxiliary context to `0x3fc9dd7c`, not directly to `0x3fc9de2e`. A later consumer may connect these states, but no such connection is claimed until its reads/writes and control-flow are traced. This also does not prove a broker accepted the message or a server semantically processed the OTA result; it identifies the client-side MQTT PUBLISHED/PUBACK event correlation path.

## 5. Reproducibility

The new verifier decodes the pinned RISC-V image, checks the shared handle-slot address, client-handle store/load, callback registration address and event ID, publish return-ID store, PUBLISHED event branch, event-data `msg_id` offset, same global pending-ID load/compare, and the match-only auxiliary-context copy. It also checks the exact pinned ESP-MQTT return contract and event struct field order.

CI is host-side static analysis only. No physical device, broker, packet capture, live PUBACK, performance or resource-saving result is claimed. Independent Clean-Room Firmware remains mandatory; this report is not an implementation handoff.
