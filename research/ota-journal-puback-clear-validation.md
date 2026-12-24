# Stage 138 — PUBACK guard coupling to OTA journal validation and sequence bootstrap

Agent 00 / 2026-12-24. Firmware: `bigtreetech/Panda_Breath` commit `2b9596864c24d57048f6ae2f8554dceb617c3241`; image `04.00.00.02`, SHA-256 `a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207`. NVS error-code baseline: signed upstream ESP-IDF v5.3.3 commit `6db3dc25df7325c1c81b7cd7d4e42babff7a818e`.

## 1. The setter's nonzero path immediately scans the v2 OTA journal

Stage 137 established that `0x42007682` is the only direct JAL caller found for the Boolean setter `0x42011a6e`, and that the setter receives `helper_return == 1`. If the normalized argument `x19` is zero, the scan path branches at `0x42011b26` to `0x42011c96`. If it is nonzero, the setter continues through the journal recovery/validation path:

- `0x42011b36` opens the `app_nvs` namespace in read/write mode.
- `0x42011b46` erases the legacy key `ota_journal`; `0x42011b4e` commits only when erase succeeds; `0x42011b54` closes the handle. Stage 122 proved this is erase-key, not legacy-value migration.
- `0x42011b6e` reads the `ota_journal_v2` BLOB via common reader `0x4200fe34`.
- On a successful journal load, `0x42011b78` establishes the record-table base `0x3fc98a60`. The end pointer is base + 2,272 at `0x42011b94–0x42011b9a`; the loop advances by 568 bytes at `0x42011bd0` and stops at the end pointer at `0x42011bd4`. This is a four-record scan, consistent with the already established 4 × 568-byte record region inside the 2,288-byte journal BLOB.
- Each record's state byte is read at offset 564 (`0x42011baa`). Zero state skips that record. State values above 7 bypass the valid-state branch and reach the invalid-record path.

The `previous_result_puback` byte is therefore not only used by OTA admission: when the setter is invoked with true, it also controls entry to a journal recovery/validation pass.

## 2. Exact journal conditions that clear previous_result_puback

The invalid-record label begins at `0x42011bb6`. It clears `0x3fc9de2e` at `0x42011bba`, then records the original setter Boolean in `x22` at `0x42011bc6`. Two families of invalid conditions reach this label:

### State and record-field validation

- State 0 is skipped.
- State greater than 7 does not take the `bgeu 7,state` branch at `0x42011bb2`; it reaches the clear label. Its count is incremented when `state - 6 > 1` at `0x42011bc8–0x42011bce`.
- State 1–7 proceeds to the bounded validation block at `0x42011e98`. A byte at record offset 565 is checked against 100; values greater than 100 branch to the invalid label.
- Four bounded NUL-presence checks are performed over spans beginning at record offsets 8, 137, 149 and 229, with respective lengths 129, 12, 64 and 256 bytes. A zero result from any helper call branches to the invalid label.
- For the non-state-7 path, a 13-byte field at record offset 213 is compared against the exact image string `PANDA-BREATH` at `0x3c0f4f3c`. A mismatch branches to the invalid label. The path also invokes an additional validator on the record+137 field.
- State 7 uses a separate helper at `0x4201324c`; a zero return goes to the invalid label, while a nonzero return rejoins the state-7 validation path.
- Additional nonzero word-pair and per-record sequence-range checks are present in this validation block; their field semantics remain bounded by the Stage 27/OTA recovery evidence rather than assigned new names here.

The four-record loop tracks the number of records whose state is greater than 7 in `x20`. If that count exceeds one, a second explicit clear of `0x3fc9de2e` occurs at `0x42011be2`. This is distinct from the per-record clear at `0x42011bba`.

## 3. Sequence-key bootstrap has an explicit NVS_NOT_FOUND exception

After the record pass, the code reads `previous_result_puback` at `0x42011bee`. The following behavior is observed:

- If the flag is zero, a 2,288-byte zero-initialization helper is called for the in-memory journal buffer (`a0 = 0x3fc98a60`, `a1 = 0`, `a2 = 2288`) before continuing.
- The path then reads the exact `ota_status_seq` key at `0x3c0f48fc` through `0x4200fe34`, requesting 8 bytes (`0x42011c0c–0x42011c20`).
- A successful read goes to the sequence-range check at `0x42011c40`.
- On read failure, the code constructs `0x1102` at `0x42011c26–0x42011c28`. The pinned ESP-IDF v5.3.3 header defines `ESP_ERR_NVS_BASE = 0x1100` and `ESP_ERR_NVS_NOT_FOUND = ESP_ERR_NVS_BASE + 0x02`, so this is the NVS_NOT_FOUND code.
- NVS_NOT_FOUND is specially tolerated only when `x22 == 0` (`0x42011c30`); that path preserves the PUBACK flag. If the result is any other error, or if the key is missing while `x22 != 0`, the code clears `0x3fc9de2e` at `0x42011c38`.
- Thus a missing sequence key is not by itself enough to clear the flag. It is the combination of missing sequence state and a journal-invalid marker inherited from the setter's true input that selects the clear path.

## 4. Stored sequence range is revalidated before publishing the mirrors

On a successful 8-byte read, the firmware checks the 64-bit value against the same JSON-exactness ceiling used by the Stage 124 allocator:

- High word at or above `0x00200000` branches to the invalid path at `0x42011c62`.
- The terminal high-word case receives an additional low-word comparison before acceptance.
- Invalid sequence range clears `0x3fc9de2e` at `0x42011c66`.
- A valid value is copied into both persisted and volatile mirrors at `0x42011c76`, `0x42011c7a`, `0x42011c82` and `0x42011c86`, matching Stage 124's four global mirror slots.

This is a boot/recovery validation path, not the allocator's normal +64 reservation path. It rechecks the stored high-water value before loading the mirrors.

## 5. Combined clear-path inventory

Stage 138 adds three classes of flag clearing to the previously proven allocator-failure fallback:

| Trigger | Clear site | Resulting path |
|---|---:|---|
| Record state > 7 or a bounded record validator fails | `0x42011bba` | Clear during four-record journal scan |
| More than one record has state > 7 | `0x42011be2` | Aggregate post-scan clear |
| `ota_status_seq` read fails with code other than NVS_NOT_FOUND, or NVS_NOT_FOUND with invalid-record marker set | `0x42011c38` | Clear during sequence bootstrap |
| Stored sequence violates 2^53 range check | `0x42011c66` | Clear before global mirror publication |

Stage 135's separate allocator failure still clears the same byte at `0x4200ff6e` while setting the inhibit byte `0x3fc9de20`. These are different control-flow causes and must remain distinguished.

## 6. Bounded interpretation

Confirmed statically:
- the Boolean setter's true path performs a four-record `ota_journal_v2` scan;
- record shape, bounded strings, identity, state, and sequence-range validation failures can clear `previous_result_puback`;
- the status sequence is read independently as an 8-byte NVS BLOB;
- NVS_NOT_FOUND (`0x1102`) is a narrow exception when no invalid-record marker is set;
- successful sequence validation republishes the stored value into the two 64-bit mirrors.

Not claimed:
- that this is the only path capable of clearing or setting the flag;
- that a cleared flag means a broker PUBACK was actually received;
- that the record-table fields are cryptographic/authentication guarantees;
- that the 2,288-byte zero-initialization is a flash erase (it is an in-memory buffer operation);
- that the vendor ESP-IDF 5.3.3-dirty source is identical to signed upstream v5.3.3;
- any physical flash durability, power-cut, OTA runtime, HIL or resource-saving result.

Independent Clean-Room Firmware remains mandatory.
