# Stage 119 — Target-version ESP-IDF 5.3.3 NVS contract audit

Agent 00 / 2026-12-24. Baseline f3df83ac7e08150cd2a9876ab08fe22bc0cad17e. Panda Breath 04.00.00.02 firmware manifest reports ESP-IDF 5.3.3-dirty. This pass replaces the previous assumption that the 6.1.1 NVS source was the closest target reference with the signed upstream v5.3.3 release baseline.

## Exact upstream pin

- Annotated tag: v5.3.3, tag object 93b06e4ddc4fe7654ab53ad901ade1b6ac954051.
- GitHub reports its tag signature as verified.
- Dereferenced commit: 6db3dc25df7325c1c81b7cd7d4e42babff7a818e.
- Source blobs are pinned in [structured evidence](ota-nvs-533-contract-evidence.json).

The suffix dirty means the firmware's precise SDK working tree may contain local modifications. The public release tag is version-matched evidence, not an exact source recovery of that dirty build. The tag signature validates the upstream tag, not the binary provenance.

## Confirmed in the matching v5.3.3 source baseline

1. `nvs_set_blob` validates/looks up the handle then dispatches to `NVSHandleSimple::set_blob`; that method immediately calls `Storage::writeItem`.
2. `nvs_get_blob` dispatches through the shared string/blob read helper; the handle ultimately calls `Storage::readItem`.
3. `nvs_commit` carries a source comment that it is a no-op for now; `NVSHandleSimple::commit` only validates handle state and returns `ESP_OK`. Consequently, in this public implementation the actual write work is performed by the set operation, not deferred to a later commit.
4. BLOB writes store BLOB_DATA payload chunks, then BLOB_INDEX metadata. Updating an existing BLOB toggles a version offset, writes the new version, and only then erases the previous version. This is a versioned replacement strategy, not proof of physical power-cut atomicity.
5. On partial write failure, v5.3.3 tracks used pages and attempts to erase written BLOB_DATA chunks; cleanup erase return values are not propagated by the cleanup loop.
6. Startup recovery attempts to erase mismatched BLOB_INDEX entries and orphan BLOB_DATA entries before marking storage ACTIVE. Those helpers return void; erase failures are not propagated to the initializer.
7. Target-version page geometry is 32-byte entries, 126 entries/page and a 4,000-byte maximum chunk payload.

## Critical revision to Stage 117

The Stage 117 v6.1.1 source study is still valid as a later SDK comparison, but it must not be treated as target-version evidence for the Panda Breath 04.00.00.02 binary. The target reports 5.3.3-dirty. This Stage 119 baseline is materially closer. The key architectural observations (write-through set_blob; no-op commit; versioned blob replacement; best-effort cleanup) are also present in the v5.3.3 source baseline, with implementation differences such as used-page tracking in partial cleanup.

The Stage 118 binary now shows:
- namespace literal app_nvs,
- ota_journal legacy read before ota_journal_v2 read,
- ota_journal_v2 and ota_status_seq both sent through the same application read helper,
- both keys sent through the same application write helper.

This makes NVS a strong architectural candidate, but no machine-code link has yet proven that opaque wrapper 0x4204bfa4 / 0x4204c0ee resolve exactly to nvs_set_blob / nvs_get_blob. Do not remove that qualification.

## Acceptance boundary

The v5.3.3 source-contract checker is a host-only, pinned-source replay. It does not build or execute firmware, access a device, write flash, inject power loss, or prove the dirty local SDK matches the release tag. No flash wear estimate, durable commit proof, API address binding, production code change, or P0 closure. Independent Clean-Room Firmware mandatory.

**Stage 119 CI closure:** [run 51586624038](https://github.com/decopa-eng/THERMION/actions/runs/51586624038), job 159441514552, exact checker commit 804abfc64e409bff04f2e131b94058d0c0683653, SUCCESS: 16/16 ESP-IDF v5.3.3 NVS source-contract groups. [Receipt](agent00-stage119-ci-result.json). Public release tag is version-matched baseline; the vendor dirty local tree is not proven identical.

Stage 120 PageManager power-recovery source audit passed 24/24 in run 51587085855. Stage 121 conditionally models a 2,288-byte NVS BLOB as 74 entries and 12–13 partition-abstraction write calls in an empty single-page scenario; exact binary API/length binding remains unresolved. See ota-nvs-2288-entry-budget.md.

**Stage 123 SoC alignment:** two firmware call targets match ESP32-C3 ROM maps: memset 0x40000354 and crc32_le 0x40000628. This strongly identifies the target as ESP32-C3. The v5.3.3 public C3 ROM linker maps are pinned in [Stage 123](ota-journal-schema-integrity.md); the dirty SDK equivalence caveat remains.
