# Stage 141 — NVS pending-marker producers and the worker's 11-mask dirty-bit sweep

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`.

## 1. Producer helper for the NVS pending-state word

The helper at `0x4200a3ce` is a producer for the word at `0x3fc9dd44`:

- `0x4200a3ce`: `andi x15,x10,112` computes `a0 & 0x70`, testing marker bits 4, 5 and 6 (values 16, 32 and 64).
- `0x4200a3d2`: if that masked result is zero, skip the notification-byte update.
- When any of bits 16/32/64 is present, the helper writes byte value 1 to `0x3fc9dd40` at `0x4200a3de`.
- It then loads the current word at `0x3fc9dd44` (`0x4200a3ea`), executes compressed `C.OR x15,x10` (`0x4200a3ee`), and stores the combined value back to `0x3fc9dd44` (`0x4200a3f0`).
- The helper returns immediately after this update.

This establishes that callers OR their supplied marker into the shared worker state. The notification-byte test is a bit-mask gate, not a numeric threshold: `16`, `32` and `64` set `dd40=1`; markers without any of those bits still update `dd44` but skip the byte write. No semantic name is assigned to `dd40`.

## 2. Direct producer callsites and raw marker values

A whole executable-segment direct-JAL scan finds 19 direct callsites to `0x4200a3ce`. The value passed in `a0` is:

| Marker value | Direct callsites |
|---:|---|
| 2 | `0x4200a9d2`, `0x4200acfc`, `0x4200ad2c` |
| 8 | `0x42009354`, `0x4200b5fa`, `0x4200edfe`, `0x4200ef82`, `0x4200efe4`, `0x4200f06e`, `0x4200f10a`, `0x4200f784`, `0x4200f96e` |
| 16 | `0x4200b7ae`, `0x4200d594` |
| 64 | `0x4200c296` |
| 128 | `0x4200e210` |
| 256 | `0x42015478`, `0x420154bc` |
| 1024 | `0x4201559e` (tail JAL, `rd=x0`) |

The 19 callsites include 18 linking JALs and one tail JAL. The callsite scan found no additional direct-JAL references to this helper in the pinned executable segments. This table records only the supplied integer values; it does not infer the business meaning of each originating operation.

## 3. Worker consumer: ordered dirty-bit sweep

The `nvs` callback at `0x4200a64a` begins each pass by calling wait helper `0x42007894` with literal argument 1000 (`0x4200a67e–0x4200a682`). It then loads the pending-state word at `0x3fc9dd44` and evaluates eleven ordered masks. Each check executes `ANDI x14,x15,N` and skips the corresponding work when the masked result is zero. Thus a bit is pending exactly when `(state & N) != 0`. After processing the item, the worker clears that bit with `state &= ~N` (using compressed or 32-bit ANDI).

| Mask N | Bit-test / zero-skip site | Bit-clear operation | Persistence / follow-on action |
|---:|---|---|---|
| 1 | `0x4200a68a: ANDI x14,x15,1`; `0x4200a68e → 0x4200a6b4` | `C.ANDI x15,-2` (`state &= ~1`) | `wifi_info` (228 B) and `hotspot_ip` (4 B) |
| 2 | `0x4200a6b8: ANDI x14,x15,2`; `0x4200a6bc → 0x4200a6d4` | `C.ANDI x15,-3` (`state &= ~2`) | `bambu_mqtt_info` (169 B) |
| 512 | `0x4200a6d8: ANDI x14,x15,512`; `0x4200a6dc → 0x4200a6fa` | `ANDI x15,x15,-513` (`state &= ~512`) | `ha_mqtt_info` (146 B) |
| 4 | `0x4200a6fe: ANDI x14,x15,4`; `0x4200a702 → 0x4200a720` | `C.ANDI x15,-5` (`state &= ~4`) | `ui_info` (4 B) |
| 128 | `0x4200a724: ANDI x14,x15,128`; `0x4200a728 → 0x4200a74a` | `ANDI x15,x15,-129` (`state &= ~128`) | `moonraker_info` (132 B) |
| 8 | `0x4200a74e: ANDI x14,x15,8`; `0x4200a752 → 0x4200a75e` | `C.ANDI x15,-9` (`state &= ~8`) | helper `0x4200a266` writes `panda_breath` (36 B) |
| 1024 | `0x4200a762: ANDI x14,x15,1024`; `0x4200a766 → 0x4200a788` | `ANDI x15,x15,-1025` (`state &= ~1024`) | `device_auth` (290 B) |
| 256 | `0x4200a78c: ANDI x14,x15,256`; `0x4200a790 → 0x4200a7b0` | `ANDI x15,x15,-257` (`state &= ~256`) | `ntc_bit` (4 B) |
| 16 | `0x4200a7b4: ANDI x14,x15,16`; `0x4200a7b8 → 0x4200a7e6` | `C.ANDI x15,-17` (`state &= ~16`) | `sign` (4 B) |
| 32 | `0x4200a7ea: ANDI x14,x15,32`; `0x4200a7ee → 0x4200a808` | `ANDI x15,x15,-33` (`state &= ~32`) | wait wrapper `0x420150e2`, with literal argument 2000 to the same wait helper |
| 64 | `0x4200a80c: ANDI x14,x15,64`; `0x4200a810 → 0x4200a67e` when the bit is clear | `ANDI x15,x15,-65` (`state &= ~64`) when not equal | helper `0x4200059a` is called on the non-sentinel path |

The worker writes the updated state word back to `0x3fc9dd44` at each corresponding store. It makes ten BLOB writes over nine direct writer calls and one helper-mediated call; two of those writes (`wifi_info` and `hotspot_ip`) share sentinel 1. The final mask 64 has a distinct control-flow role: if `(state & 64) == 0`, the worker returns to the 1000-argument wait point; if set, it clears bit 64 and calls `0x4200059a`. The helper's final business meaning is not assigned here.

## 4. Cross-check: producer OR and consumer AND form a dirty-bit state machine

The producer explicitly ORs incoming positive marker values into the shared word, so it is fair to call the caller inputs marker masks. However, the worker does **not** simply test individual bits. It compares the entire current word with negative sentinel values `-N` and then applies a mixture of `C.ANDI` and subtractive `ADDI` updates. The exact signed-state transition sequence is therefore preserved above rather than simplified to a conventional dirty-bit model.

The direct producer values observed so far (2, 8, 16, 64, 128, 256, 1024) do not cover every worker mask (1, 4, 32, 512). This is an observed coverage gap, not proof that those other bits can never be produced: indirect calls or other state initializers remain possible.

## 5. Limits

- The `1000` and `2000` wait arguments are literal integers; their units are not asserted without a mapped timing API contract.
- The `dd40` byte's exact semantic name remains unresolved.
- The `0x4200059a` helper is recorded by target and control-flow role, not assigned an RTOS task-delete or cleanup API name.
- No live scheduler execution, NVS commit, power-cut durability, MQTT PUBACK, server ACK, device or HIL validation is claimed.

Independent Clean-Room Firmware remains mandatory.
