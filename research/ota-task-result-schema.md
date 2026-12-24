# Stage 128 — OTA task-result fallback schema and conditional failure validation

Agent 00 / 2026-12-24. Firmware: Panda Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241, image 04.00.00.02. Reference SDK: signed upstream ESP-IDF v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e; vendor image reports 5.3.3-dirty. [Structured address/type evidence](ota-task-result-schema-evidence.json).

## 1. This is a fallback validator branch, not a named third event

The validator at 0x4200c9f2 compares the event name to `ota_upgrade` and `ota_device_status`. When neither matches, control reaches a third branch that validates a task-result-shaped payload. The observed branch contains no third `strcmp` against an event-name literal. Therefore the schema is statically established, but the product-level event name is not. Do not label this `ota_task_status`, `ota_progress`, or any other invented name.

## 2. Required core fields and exact JSON types

The fallback branch performs these object lookups and type checks:
| Field | Key address | Required JSON type |
|---|---:|---|
| `stage` | 0x3c0f42c0 | String (16) |
| `task_id` | 0x3c0f42c8 | Number (8) |
| `cmd_id` | 0x3c0f5314 | String (16) |
| `progress` | 0x3c0f42d0 | Number (8) |

The node type tag is loaded as an unsigned byte at node offset +12. The Number and String helpers use exact tags 8 and 16, matching Stage 126's type-helper map.

## 3. FAILED is a conditional error contract

When the stage string equals the exact literal `FAILED` (0x3c0f0e3c), the validator:
1. Looks up `error_code`.
2. Requires its value to be a JSON String.
3. Passes the string value into allow-list checker 0x4201324c.
4. Rejects the payload if the allow-list checker returns false.

The checker walks a 22-entry pointer table at 0x3c100d20. Exact values, in table order:

1. `TASK_START_FAILED`
2. `DOWNLOAD_TIMEOUT`
3. `DOWNLOAD_FAILED`
4. `MANIFEST_INVALID`
5. `PACKAGE_INVALID`
6. `PACKAGE_SIGNATURE_INVALID`
7. `PACKAGE_AUTH_FAILED`
8. `PACKAGE_HASH_MISMATCH`
9. `PACKAGE_TARGET_MISMATCH`
10. `INSUFFICIENT_MEMORY`
11. `IMAGE_TOO_LARGE`
12. `NO_APPLICABLE_TARGET`
13. `DEVICE_NOT_READY`
14. `HOST_WRITE_FAILED`
15. `HOST_ACTIVATE_FAILED`
16. `HOST_BOOT_CHECK_FAILED`
17. `NODE_INSTALL_FAILED`
18. `NODE_TRANSFER_TIMEOUT`
19. `NODE_APP_CHECK_TIMEOUT`
20. `NODE_APP_MISMATCH`
21. `RESULT_UNCONFIRMED`
22. `INTERNAL_ERROR`

This is a firmware-enforced allow-list, not a guess based on error-code naming. The `message` field is optional in this FAILED path; when present, its node must be a String.

## 4. Component metadata guards

The branch treats `component_code` as optional. If present, it must be a String and its value must equal `hw0003`. A mismatch takes the validator failure path.

The `component_sn` property is looked up separately. If the lookup returns a non-null node, the observed branch rejects the payload. This is recorded as an exact presence guard; its business rationale is not inferred.

## 5. CONFIRMED reuses the device-status metadata tail

When `stage` equals `CONFIRMED` (0x3c0f4310), the validator branches to the same tail used by `ota_device_status`: it requires `release_version` to be a String and `components` to be an Object, then requires nested `components.hw0003` to be a String.

This is a control-flow reuse, not a third event-name mapping. Other stage values are not fully enumerated by this slice; no complete allowed-stage enum is claimed.

## 6. Independent CI

[Stage 128 CI run 51605593309](https://github.com/decopa-eng/THERMION/actions/runs/51605593309), job 159504784949, checker commit d8550e644d8275355ed9c86a455bf833705bec70, succeeded:
- 13/13 exact field, discriminator and status strings;
- 3/3 FAILED, CONFIRMED and component-code strcmp calls mapped to ESP32-C3 ROM;
- 4/4 required core field lookup/type callsites;
- 6/6 FAILED-gated error-code String and allow-list control-flow cut-points;
- 22/22 immutable OTA failure-code table entries;
- 4/4 optional message/component_code and component_sn presence guards;
- 2/2 CONFIRMED stage reuse of release-version/components validation.

This is pinned-image static analysis and host CI. It does not establish the third event name, server acceptance, MQTT/HTTP/WebSocket transport, OTA runtime behavior, exact vendor 5.3.3-dirty source equivalence, or physical failure resilience. Independent Clean-Room Firmware remains mandatory.
