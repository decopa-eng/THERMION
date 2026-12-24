# Stage 117 — NVS blob write-through, versioned index and restart repair

Agent 00 / 2026-12-24. Baseline 94ecf77dddb3079e09c227bd674ec13ea4a4393a. Pinned ESP-IDF 6.1.1 source 051e4c4eb20346e043cdd47bc388fde75ff8af63; six-version primary Panda Breath corpus remains unchanged. Refines Stage 116 journal persistence boundary and Agent 99 R006 public NVS question. [Structured evidence](ota-nvs-blob-transaction-evidence.json).

## Critical correction: commit semantics

The pinned NVS public header documents that pending writes should be followed by `nvs_commit()`, while also allowing implementations to write earlier. In this exact implementation:
- `nvs_set_blob` dispatches to `NVSHandleSimple::set_blob`.
- `set_blob` immediately calls `Storage::writeItem(... ItemType::BLOB ...)`.
- `nvs_commit` has a source comment "no-op for now"; `NVSHandleSimple::commit()` returns `ESP_OK` without calling storage or the flash driver.

Therefore, for this pinned backend, a successful `nvs_set_blob` means the synchronous write path returned success; `nvs_commit` is not a second physical flush step. This corrects the overly generic interpretation in Agent 99 R006 that a separate commit is necessarily the durability boundary. It does **not** prove the Panda Breath helper actually invokes `nvs_set_blob`; exact helper-to-symbol identity and target NVS config remain open.

## BLOB update ordering and old-value retention

For the current NVS BLOB representation, `Storage::writeItem` looks up the current BLOB_INDEX. When an existing index is present it compares contents first; a same-value write can return without programming flash. Otherwise it toggles the blob chunk-start version between two offsets, writes the replacement with `writeMultiPageBlob`, and only after success attempts removal of the previous BLOB and its chunks.

Within `writeMultiPageBlob`, payload is split across one or more BLOB_DATA chunks/pages. Each page's variable-length item writer records metadata/CRC and then payload entries. The BLOB_INDEX is written only after all payload chunks are complete. On a reported write failure, the implementation locates and attempts to erase the new BLOB_DATA chunks already written. Cleanup failures are skipped while the original write error remains the returned result; this is not proof all partial debris was removed at that moment.

On NVS initialization, the pinned storage path enumerates blob indexes, attempts to erase mismatched index/data associations, then attempts to erase orphan BLOB_DATA entries before setting storage ACTIVE. Both cleanup helpers return void; an unsuccessful erase is not propagated to init. This is a best-effort restart-repair path, not an unconditional cleanup guarantee when flash erase continues failing. It is not an injected power-loss test, and the abstract cut-point model below must not be mistaken for proof of actual flash atomicity.

## Conditional mapping to the 2,288-byte firmware journal

The Panda Breath 04.x writer constructs a 2,288-byte record and calls helper candidate 0x4200a1f4. If that helper resolves to `nvs_set_blob` on the pinned NVS backend, the public implementation's relevant semantics would be the versioned BLOB path described above. No ELF symbol or full call graph maps the address conclusively; keep this conditional. The journal's own CRC over 2,280 bytes is application-level integrity, separate from NVS BLOB chunk CRCs and index/page metadata. Neither CRC layer authenticates origin.

## Restart cut-point classification

Seven abstract cut points are recorded: before new BLOB, during chunks, after all chunks but before index, after new index before old deletion, after cleanup, index entry torn/CRC-invalid, and interruption during old cleanup. These are ordering classifications only. They assume the old index remains valid until new index is accepted and that NVS page-entry integrity rejects a torn index. The harness does not simulate flash program granularity, page-state writes, cache/driver behavior, power rail decay, erase interruption, or recovery code execution. It is not a probability model nor a claim about exact old/new behavior on hardware.

## THM-A00-OTA-117-01 — Best-effort recovery cleanup

The mismatch repair scans for a BLOB_INDEX whose observed data size or chunk count differs, then tries page erasure; the helper does not return an error. Orphan cleanup similarly calls `eraseItem` without checking its result. `Storage::init` calls both helpers and then marks the store ACTIVE. Thus, under successful flash operations the source performs reconciliation; under continuing erase failure, initialization has no explicit signal from these helpers that cleanup was incomplete. Do not claim this proves bad data is returned: normal lookup/CRC/entry-state validation remains separate. It is a source-level failure-reporting limitation, not a reproduced data-corruption defect.

## Entry geometry for the 2,288-byte request

Pinned `nvs_constants.h` gives 4,096-byte pages, 32-byte entries, 126 entries per page and a 4,000-byte maximum variable-data chunk. The NVS public header specifies `1 + k + ceil(length/32)` entries for a BLOB, where `k` is the number of chunk/page headers. For 2,288 bytes, `ceil(2288/32)=72`; with one data chunk, the minimum is 74 entries (72 payload + 1 BLOB_DATA header + 1 BLOB_INDEX). This can fit within one empty page in entry-count terms, but current-page tailroom, fragmentation, index placement and old-value coexistence determine actual page demand. When split across `k` chunks, the metadata-entry cost is `73+k`. This is entry accounting, not physical program/erase count, byte-level amplification or a guarantee that this firmware uses this exact NVS backend.

## Evidence and next discriminator

Pinned source blobs are recorded in JSON. New CI replays thirteen implementation-contract groups plus seven abstract classifications. The key remaining discriminator is a reviewed isolated test of the exact storage helper / provider mapping with a benign data fixture and controlled host-side interrupted-write backend; no physical flash/power-cut exercise is part of this round. Do not copy the vendor journal schema, magic, version, offsets or implementation into THERMION. No product settings, device writes, eFuse changes, deployment, measured endurance or P0 closure. Independent Clean-Room Firmware mandatory.


**Geometry refinement:** pinned NVS constants and public BLOB entry formula added. For 2,288 B, one chunk requires at least 74 of 126 page entries; fragmentation adds one BLOB_DATA header per additional chunk. No actual page layout or flash write count inferred.

**Stage 117 CI receipt:** [run 51583318798](https://github.com/decopa-eng/THERMION/actions/runs/51583318798), job 159430488980, exact checker commit 2d06b93967578195f0d724676a7e6a5a9d6460e5 SUCCESS: 12/12 pinned NVS source-contract groups and 7/7 abstract cut-point classifications. [Receipt](agent00-stage117-ci-result.json). First run 51583043545 failed due checker branch selection; retained. A later extension adds the best-effort cleanup status assertion; [run 51583467428](https://github.com/decopa-eng/THERMION/actions/runs/51583467428) was still in progress at handoff. Do not attribute the later assertion to the successful 12/12 run.

**Stage 118 cross-reference refinement:** the 04.00.00.02 journal and sequence names are both passed to the same generic helper 0x4200a1f4; 25 direct callsites found. This proves a shared persistence family, not the exact NVS API/backend. See [Stage 118](ota-journal-helper-xrefs.md).

**Target-version correction (Stage 119):** the firmware manifest reports ESP-IDF 5.3.3-dirty. NVS semantics were rechecked against signed upstream v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e, not assumed from 6.1.1. See [Stage 119](ota-nvs-533-target-contract.md). Dirty-tree equivalence and binary wrapper->NVS API identity remain unproven.
