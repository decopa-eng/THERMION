# Stage 127 — Archived firmware OTA protocol generation delta

Agent 00 / 2026-12-24. All six images are from the same pinned public Panda Breath repository commit 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured image/hash and marker evidence](ota-generation-delta-evidence.json).

## 1. Archived 1.x image family

The five archived images 1.0.1 through 1.0.5 each contain the legacy marker family:
- /ota
- ota_fw
- ota_img
- ota_get_img

Each also contains the generic push/status marker pair sequence_id and pushall. None of the five contains the exact NUL-terminated 04.x marker strings:
- ota_device_status
- ota_status_seq
- ota_journal
- ota_journal_v2
- ota_upgrade

This is a reproducible literal-string comparison, not a proof that every older OTA behavior is absent. The exact legacy route strings strongly indicate a distinct archived 1.x image-fetch path, but its complete call graph has not been reconstructed in this stage.

## 2. 04.00.00.02 image family

The 04.00.00.02 image contains all five 04.x marker strings:
- ota_device_status
- ota_status_seq
- ota_journal
- ota_journal_v2
- ota_upgrade

The 1.x image-fetch strings /ota, ota_fw, ota_img, and ota_get_img are absent as exact NUL-terminated strings in this image.

However, sequence_id and pushall remain present in 04.00.00.02. Therefore, the generic pushall sequence marker is not the same persistence mechanism as the new ota_status_seq key:
- the old/generic family is a JSON string marker named sequence_id used with pushall;
- the new OTA report path persists an 8-byte BLOB under ota_status_seq, allocates 64-bit IDs in blocks, then serializes those IDs as numeric JSON field sequence inside ota_device_status.

Do not conflate these protocols based on the shared English word "sequence".

## 3. Important provenance correction: ota_journal is not in the archived 1.x images

Stage 122 found that 04.00.00.02 opens NVS namespace app_nvs, attempts to erase the literal key ota_journal, commits only after a successful erase, then reads ota_journal_v2. The current string-delta sweep shows the five archived 1.x binaries do not contain the exact legacy key ota_journal.

Accordingly, the observed erase should not be described as a migration from any of these five archived 1.x firmware images. The legacy key may have originated in an intermediate/unarchived 04.x build, another development generation, or a prior runtime state; the available public snapshots do not identify its origin. The firmware's erase behavior itself remains directly established.

## 4. Reproducible CI and image identities

[Stage 127 CI run 51603255869](https://github.com/decopa-eng/THERMION/actions/runs/51603255869), job 159497002478, checker commit 72500af5d2b4bbc11a67cbb44724c2ff297b3226, succeeded:
- 5/5 archived 1.x images contain the legacy /ota image-fetch marker family;
- 5/5 archived 1.x images contain generic pushall sequence_id markers;
- 5/5 archived 1.x images lack the new 04.x OTA journal/event marker family;
- 04.00.00.02 contains the new OTA journal/event marker family;
- 04.00.00.02 retains generic pushall sequence_id markers;
- 04.00.00.02 lacks the archived 1.x /ota image-fetch marker family.

The checker fetches the exact pinned repository commit and prints SHA-256 for every image. Full size/hash inventory is in the evidence JSON.

## 5. Limits and next work

A literal string delta cannot establish endpoint behavior, actual network protocol, or the existence of unarchived intermediate versions. The exact origin of ota_journal remains unresolved. Stage 128 has now resolved the third validator branch's task-result field types, FAILED error allow-list, optional component/message rules and CONFIRMED tail reuse. Remaining targets: recover the complete components map and trace the 04.x envelope builder to its downstream transport; do not infer server acceptance. No device execution, OTA transfer, flash fault or power-cut test was performed.
