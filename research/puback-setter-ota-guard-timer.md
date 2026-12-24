# Stage 137 — Boolean PUBACK-state setter caller and OTA guard timer lifecycle

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`. ESP-IDF contract baseline: signed upstream v5.3.3 commit `6db3dc25df7325c1c81b7cd7d4e42babff7a818e`.

## 1. The only direct caller found for the boolean setter

The function beginning at `0x42011a6e` copies its incoming `a0` to `s3/x19` at `0x42011a7a`, then stores that byte at `0x3fc9de2e` at `0x42011afe`. A decoded executable-segment cross-reference scan finds one direct RISC-V `JAL` call to this entry:
- caller: `0x42007682`;
- immediately before the call, `0x42007680` moves `x9` into `a0/x10`.

In the caller routine:
- `0x42007628` initializes `x9 = 0`;
- one conditional path invokes helper `0x420e7cc0` at `0x4200764e`;
- the helper's `a0` return is normalized into `x9 = (a0 == 1)` by `addi x9,a0,-1` at `0x42007652` followed by `sltiu x9,x9,1` at `0x42007656`;
- the resulting value is passed to the setter at `0x42007682`.

This closes the missing direct caller edge and shows that the flag is not unconditionally set to 1 at this call site. The setter receives a Boolean: zero on the initialized/early path, otherwise 1 only when helper `0x420e7cc0` returns exactly `1`; all other helper return values normalize to zero. The business meaning of helper `0x420e7cc0` and all indirect caller possibilities remain unresolved.

## 2. The setter also creates a named ESP timer

The same function builds the exact ESP-IDF `esp_timer_create_args_t` object on its stack. The structure base is `sp + 28`, proven by the `c.addi4spn a0, sp, 28` at `0x42011ac2`. Its fields match the pinned ESP-IDF 5.3.3 header order:

| ESP-IDF field | Stack address | Evidence |
|---|---:|---|
| `callback` | `sp+28` | `0x42011aa2/aa6` materialize `0x4200fd52`; `0x42011aaa` stores it |
| `arg` | `sp+32` | `0x42011ac4` stores zero |
| `dispatch_method` | `sp+36` | `0x42011ac6` stores zero (`ESP_TIMER_TASK`) |
| `name` | `sp+40` | `0x42011aac/ab0` materialize `0x3c0f4f24`, the NUL-terminated string `ota_guard`; `0x42011aba` stores it |
| `skip_unhandled_events` | `sp+44` | zero-initialized at `0x42011ab8`, then set to 1 at `0x42011ac8` |

The create call is `0x42011acc → 0x4204ba5e`, with output handle pointer `0x3fc9de18` built at `0x42011abc`. If creation reports an error, the start path is skipped.

On create success, the code loads the handle from `0x3fc9de18`, passes the literal `0x000F4240` as the second start-call argument, and calls the PC-relative target `0x40387e48` (`AUIPC/JALR` at `0x42011ae0/0x42011ae4`). A failed start causes a cleanup call at `0x42011aee` and clears the handle slot at `0x42011af2`.

The pinned ESP-IDF header defines `esp_timer_create_args_t` with the exact five fields above and documents `esp_timer_start_once(timer, timeout_us)` and `esp_timer_start_periodic(timer, period)`. The linked target resolves to `0x40387e48` in the image's executable IRAM segment. Its control flow calls the minimum-period helper at `0x403817b8` before reading current time at `0x40381710`, then stores the supplied period low word in the timer record. The adjacent `0x40387dca` path calls the clock helper without the minimum-period clamp and explicitly writes zero to the period field. These two shapes match the pinned ESP-IDF v5.3.3 source implementations of `esp_timer_start_periodic` and `esp_timer_start_once`, respectively. The `ota_guard` timer therefore resolves to the periodic start path. Its period argument is `0x000F4240` = 1,000,000 microseconds = one second. This remains a static source-equivalence identification, not ELF symbol recovery or a live timer observation.

## 3. The OTA guard callback is a distinct function

The timer callback begins at `0x4200fd52`. Its body reads a separate cluster of global state around `0x3fc9de00`:
- `0x4200fd6e`: byte at offset `-512`;
- `0x4200fd8e`: word at `-492`;
- `0x4200fda0`: word at `-504`;
- `0x4200fdb2`: word at `-496`;
- `0x4200fdf0`: word at `-500`;
- `0x4200fe08`: word at `-508`;
- `0x4200fe20`: clears the byte at `-512` on its cleanup branch.

No direct load/store of the `previous_result_puback` byte at `0x3fc9de2e` occurs in the callback body range `0x4200fd52–0x4200fe34`. The callback does invoke other helpers; their indirect side effects are not excluded. The timer name and callback behavior support the label `ota_guard`, but they do not by themselves establish the precise timeout policy or whether this is the only watchdog for OTA.

## 4. Combined state interpretation after Stages 133–137

Three state paths must remain separate:
1. `previous_result_puback` (`0x3fc9de2e`) is set by the OTA-manager boolean setter, tested by OTA admission/re-arm paths, and cleared by the Stage 124 sequence allocator's high-water/NVS-failure fallback.
2. The sequence-reservation inhibit byte (`0x3fc9de20`) is set on allocator failure and cleared only on successful high-water reservation in the inspected executable image; it gates re-arming of the PUBACK flag.
3. The `ota_guard` timer handle/configuration lives at `0x3fc9de18` and its callback monitors a different state cluster at `0x3fc9de00–0x3fc9de14`.

Separately, Stage 134's MQTT `PUBLISHED` ID match copies a staged context word to `0x3fc9dd7c`; it is not a direct writer of either PUBACK state byte. No callback-to-`previous_result_puback` clear edge is claimed.

## 5. Limits

- The semantic meaning of `0x420e7cc0`'s return, which becomes the setter's boolean, is unresolved.
- The linked timer-start symbol at `0x41e89448` is unresolved; one-shot versus periodic is not asserted.
- A single direct JAL caller was found; indirect function-pointer invocations cannot be ruled out by direct-call scanning.
- No live broker/PUBACK, device timer firing, server semantic acknowledgement, physical flash witness or physical safety acceptance was performed.

The Stage 137 verifier pins the binary and ESP-IDF source commits, checks the unique direct callsite, caller boolean normalization, exact timer structure and field values, timer callback target/name/handle slot, one-second period argument, periodic minimum-period path versus adjacent one-shot zero-period path, callback state accesses, and absence of a direct `-466` access in the callback body. Independent Clean-Room Firmware remains mandatory.
