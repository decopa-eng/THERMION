# Stage 133 — Previous OTA result PUBACK admission guard

Agent 00 / 2026-12-24. Firmware snapshot: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. Newly identified gate

The firmware contains the exact ASCII token `previous_result_puback` at image file offset `0x501c` (mapped address `0x3c0f501c`). A control-flow path at `0x42012d92–0x42012db8` reads a byte from global state address `0x3fc9de2e`, tests it, and on the nonzero branch passes the exact token address to the common OTA admission/error routine at `0x42012b28`.

Decoded branch:
- `0x42012d92`: `lbu x15, -466(x19)`
- `0x42012d9a`: `c.bnez x15, 0x42012db0`
- `0x42012db0`: `lui x10, 0x3c0f5000`
- `0x42012db4`: `addi x10, x10, 28` → `0x3c0f501c` (`previous_result_puback`)
- `0x42012db8`: `c.j 0x42012b28`

This proves that a nonzero global byte at `0x3fc9de2e` selects a named `previous_result_puback` rejection/error path before OTA admission continues. It is a materially stronger finding than the token's mere presence in the image.

## 2. State writers and reset paths

The same global byte is written at multiple sites:

| PC | Instruction-level effect | Interpretation |
|---|---|---|
| `0x4200fee6` | `sb x0, -466(x15)` | clear |
| `0x4200ff6e` | `sb x0, -466(x15)` | clear |
| `0x42011afe` | `sb x19, -466(x9)` | write caller-provided boolean/value; entry copied `a0` to `s3/x19` at `0x42011a7a` |
| `0x42011bba` | `sb x0, -466(x9)` | clear |
| `0x42011be2` | `sb x0, -466(x9)` | clear |
| `0x42011c38` | `sb x0, -466(x9)` | clear |
| `0x42012126` | `sb x15, -466(x19)`, with `x15=1` immediately before | set to 1 |

The repeated byte-sized reads/writes establish a shared state flag rather than a text-only error label. The setter at `0x42011afe` consumes a boolean-like value arriving in `a0`; the other explicit setter writes 1 after a separate state/time/eligibility branch. Several lifecycle paths clear the byte.

## 3. Interpretation — bounded

The name and branch placement strongly support this design interpretation: an earlier OTA result is treated as still requiring PUBACK-related resolution, and a nonzero state blocks or rejects a subsequent OTA admission with reason `previous_result_puback`.

This does **not** identify the writer at `0x42011afe` as an MQTT callback. Nor does it prove the flag is set only on MQTT publish, that it is cleared only by a real PUBACK, or that the broker/server received anything. The app has both `cloud_mqtt` and `bambu_mqtt` strings, but this gate's exact client/profile association remains unresolved. No application-level `MQTT_EVENT_PUBLISHED` registration or message-ID correlation has yet been tied to this byte.

Stage 132 remains the separate proven static chain: OTA queue channel 3 → `device/<serial>/up/ack` → ESP-MQTT publish-shaped call, QoS 1 / retain 0, with client handle loaded from the worker context. This stage adds an OTA admission guard linked to the previous-result PUBACK concept; it does not upgrade the evidence to delivered PUBACK.

## 4. Next discriminators

1. Resolve all callers and indirect-call registrations leading to the boolean writer at `0x42011a70` / `0x42011afe`.
2. Trace whether the OTA result publication path stores its MQTT message ID and whether an event handler compares the ID before clearing `0x3fc9de2e`.
3. Distinguish local publish success, outbox transmission, MQTT PUBACK receipt and server-side semantic acknowledgement.
4. Attribute the guard to the exact MQTT client instance without assuming the `cloud_mqtt` or `bambu_mqtt` profile.

## 5. Reproducibility

A pinned-image static verifier checks the exact string, gate load/branch/argument, all seven observed state write sites, and the setter's argument propagation. This is firmware static evidence only. No device execution, packet capture, broker interaction, resource savings or physical safety closure is claimed.

Independent Clean-Room Firmware remains mandatory; this report is not an implementation handoff.
