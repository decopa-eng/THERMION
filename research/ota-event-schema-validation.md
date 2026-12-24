# Stage 126 — OTA event-type discriminators and JSON field contracts

Agent 00 / 2026-12-24. Firmware snapshot: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image 04.00.00.02. ESP-IDF reference: signed upstream v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e. [Structured address/type evidence](ota-event-schema-validation-evidence.json).

## 1. Event names are discriminated by strcmp, not guessed from field names

The validator at 0x4200c9f2 compares the event-name argument using ESP32-C3 ROM `strcmp` (0x4000036c):
- 0x4200ca40 compares against the exact string `ota_upgrade` at 0x3c0f4278.
- 0x4200cac4 compares against the exact string `ota_device_status` at 0x3c0f429c.

The ROM linker map in the pinned ESP-IDF v5.3.3 ESP32-C3 `esp32c3.rom.newlib.ld` resolves 0x4000036c to `strcmp`. The two branch outcomes select separate JSON field-validation paths.

## 2. JSON type-check helpers are explicit byte-tag predicates

The helper wrappers read the JSON node type byte at offset +12 and compare exact values:
- 0x42047214: Number = 8.
- 0x42047226: String = 16.
- 0x42047238: Object = 64.

The type byte is loaded with `lbu`, not a word load. This matters when reconstructing the object layout and prevents a false 32-bit field interpretation.

## 3. ota_upgrade payload contract

On the branch where the event name equals `ota_upgrade`, the validator retrieves fields from the top-level JSON object and checks:
| Field | Exact key address | Required JSON type |
|---|---:|---|
| `cmd_id` | 0x3c0f5314 | String (16) |
| `status` | 0x3c0f5890 | String (16) |
| `biz_code` | 0x3c0f4284 | Number (8) |
| `message` | 0x3c0fb7f0 | String (16) |

Each field is looked up through object-item wrapper 0x42046fd6 before the corresponding type predicate. Missing fields and wrong-type values branch to the validator's failure path.

## 4. ota_device_status payload contract

On the branch where the event name equals `ota_device_status`, the validator requires:
| Field | Exact key address | Required JSON type |
|---|---:|---|
| `sequence` | 0x3c0f4290 | Number (8) |
| `release_version` | 0x3c0f42b0 | String (16) |

It also performs a nested lookup:
1. Retrieve `components` at 0x3c0f431c from the top-level object.
2. From the returned child object, retrieve `hw0003` at 0x3c0f4308.
3. Require the `hw0003` child value to pass the String (16) type predicate.

This is a real nested-object access path, not merely a string-table association. The full component map (additional component identifiers, their required values, and optional/mandatory status) is not yet reconstructed.

## 5. Other event branch remains separate

When the event name is neither `ota_upgrade` nor `ota_device_status`, control reaches another validation path that references fields including `stage`, `task_id`, `progress`, `error_code`, and `message`. Stage 126 does not assign a product-level event name to this third path or claim its full schema. It remains an explicit Stage 127+ target.

## 6. Independent CI

[Stage 126 CI run 51603047999](https://github.com/decopa-eng/THERMION/actions/runs/51603047999), job 159496300733, checker commit d80f527219e4254a15d725306aab366494dfc78b, succeeded:
- 8/8 exact event/field string identities;
- 2/2 event-name discriminator calls mapped to ESP32-C3 ROM strcmp;
- 6/6 JSON field lookups precede explicit type validation;
- 3/3 Number/String/Object type-check helper semantics;
- 4/4 ota_upgrade field/type bindings;
- 2/2 ota_device_status sequence/release_version field/type bindings;
- 4/4 nested components.hw0003 lookup/type cut-points.

This is static firmware disassembly and host CI. It does not confirm server-side schema acceptance, transport protocol, or real OTA session behavior. Exact vendor 5.3.3-dirty source equivalence is not proven. Independent Clean-Room Firmware remains mandatory.

**Stage 128 closure:** the third fallback validator path is now mapped as an unnamed task-result contract. Its stage/task_id/cmd_id/progress field types, FAILED-gated 22-code error allow-list, optional message/component_code rules, component_sn presence rejection, and CONFIRMED reuse of the release_version/components.hw0003 tail are recorded in [Stage 128](ota-task-result-schema.md). Do not assign a third event name: this branch has no third event-name strcmp.
