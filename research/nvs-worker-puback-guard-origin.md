# Stage 140 — NVS worker launch is the producer of the previous-result PUBACK guard Boolean

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. The unique setter caller launches a worker named `nvs`

Stage 137 found one direct JAL caller of the Boolean setter `0x42011a6e`: `0x42007682`. Reconstructing the caller's preceding argument setup shows:

- `0x4200764e` calls the generic internal worker/job launcher `0x420e7cc0`.
- Its first argument is the callback entry `0x4200a64a`.
- Its second argument is the exact image string `nvs` at `0x3c0f4030`.
- The remaining argument registers carry the launch metadata passed by this caller (including the `0x800` size-like argument, zero-valued arguments, priority-like value 1, and sentinel `0x7fffffff`). These are recorded as raw ABI values; this stage does not rename them to a FreeRTOS API signature.
- The launcher return in `a0` is normalized at `0x42007652–0x42007656` to `x9 = (return == 1)`.
- `0x42007680` moves that Boolean to `a0`, and `0x42007682` calls `0x42011a6e`.
- The setter stores the Boolean to `0x3fc9de2e` at `0x42011afe`, then creates/starts the one-second periodic `ota_guard` timer (Stage 137).

This is the missing producer-side context for the flag: its initial value on this caller path is based on whether the `nvs` worker/job launch helper reports success (exactly 1). It is not assigned from an MQTT `MQTT_EVENT_PUBLISHED` event or a broker PUBACK packet at this callsite.

The helper's internal object/queue implementation remains a vendor-specific launcher; no standard `xTaskCreate` symbol name is asserted. The raw callback/name/argument tuple and return normalization are the evidence.

## 2. The callback is an NVS persistence worker, not the MQTT acknowledgement callback

The callback at `0x4200a64a` is separately decoded:

- The callback reads a shared pending/dirty-state word at `0x3fc9dd44` (global base `0x3fc9e000 - 700`).
- It uses the common NVS BLOB writer `0x4200a1f4` for nine direct key/value writes and one additional write through helper `0x4200a266`. Reconstructing the arguments at the writer callsites gives this exact persistence set:

| Key | Key address | Value source | Bytes | Call path |
|---|---:|---:|---:|---|
| `wifi_info` | `0x3c0f4054` | `0x3fc946b0` | 228 | direct |
| `hotspot_ip` | `0x3c0f4060` | `0x3fc9dc8c` | 4 | direct |
| `bambu_mqtt_info` | `0x3c0f4088` | `0x3fc95fa8` | 169 | direct |
| `ha_mqtt_info` | `0x3c0f4098` | `0x3fc96104` | 146 | direct |
| `ui_info` | `0x3c0f40a8` | `0x3fc9dc88` | 4 | direct |
| `moonraker_info` | `0x3c0f40b0` | `0x3fc94278` | 132 | direct |
| `device_auth` | `0x3c0f406c` | `0x3fc96198` | 290 | direct |
| `ntc_bit` | `0x3c0f4080` | `0x3fc9dcb4` | 4 | direct |
| `sign` | `0x3c0f4078` | stack-local 4-byte value (`0x20261115`) | 4 | direct |
| `panda_breath` | `0x3c0f4034` | `0x3fc94a44` | 36 | helper `0x4200a266` → writer |

The adjacent string `ce_auth` exists in the image, but it is **not** one of the key arguments passed by this worker's identified write paths; it is intentionally excluded.
- Its loop invokes a delay/wait helper with literal argument `1000` before revisiting the pending-state word. The unit of this helper argument is not relabelled here without an independently mapped API contract.

The key strings are direct image strings; the writer call target is the same common NVS writer previously identified for the 8-byte `ota_status_seq` BLOB. This makes the callback an NVS persistence/flush worker by observed behavior, not by its name alone.

## 3. Why this changes the PUBACK interpretation

The observed call graph is now:

`parent initializer` → `worker launcher(0x4200a64a, "nvs", ...)` → Boolean `(return == 1)` → `previous_result_puback` setter → `ota_guard` periodic timer.

This is a producer-side state/availability dependency. It explains how the Boolean is first armed in the unique setter-caller path. It does **not** prove that an MQTT PUBACK has been received: the worker body is a generic NVS blob flush worker, and the setter's Boolean is the worker-launch result.

The other already-proven paths remain separate:
- Stage 134: the OTA MQTT client's `PUBLISHED` event compares the event `msg_id` with the publish-return ID, then copies a completion context token to `0x3fc9dd7c`.
- Stages 135–138: allocator, journal validation and sequence bootstrap paths clear `previous_result_puback` on specified failures.
- Stage 139: a separate OTA command handler requires `previous_result_puback != 0` alongside auxiliary state and the `ota_guard` handle.

Do not conflate the NVS worker launch Boolean, the PUBACK-labelled admission byte, the MQTT message-ID completion token, and actual broker receipt.

## 4. Limits

- The generic launcher `0x420e7cc0` is identified by its callback/name/argument and control-object behavior; it is not assigned a public FreeRTOS API name.
- The delay helper's `1000` unit is not inferred as milliseconds from its argument alone.
- No direct PUBLISHED callback write to `0x3fc9de2e` is established.
- No live MQTT packet, broker PUBACK, server semantic ACK, device task scheduling, NVS power-cut durability or physical OTA acceptance is claimed.

Independent Clean-Room Firmware remains mandatory.
