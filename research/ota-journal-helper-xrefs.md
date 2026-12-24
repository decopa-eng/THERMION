# Stage 118 — OTA journal helper cross-reference and key-argument resolution

Agent 00 / 2026-12-24. Baseline 83d2f314f3b153fb9b5a47276dcd976db470153d. Official Panda Breath image commit 2b9596864c24d57048f6ae2f8554dceb617c3241; image SHA-256 a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207, Git blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. Extends Stages 116–117. [Structured evidence](ota-journal-helper-xref-evidence.json).

## THM-A00-OTA-118-01 — Two OTA keys share one generic helper

A direct-instruction scan finds 25 JAL callsites to 0x4200a1f4 in the pinned executable segment. This is not a one-off OTA-only routine. The helper has a normal compressed RISC-V stack-frame entry and is called from many application persistence sites with differing data preparation.

Two OTA callers have exact, independently reconstructed first-argument string addresses:

| Callsite | First argument resolves to | Key address | Target |
|---|---|---|---|
| 0x4200fed8 | `ota_journal_v2` | 0x3c0f48ec | 0x4200a1f4 |
| 0x4200ff60 | `ota_status_seq` | 0x3c0f48fc | 0x4200a1f4 |

These are LUI+ADDI address constructions followed by exact NUL-terminated literal comparisons in the mapped image. The journal caller also prepares a pointer into its journal record before invoking the helper. Two other callers to the same helper prepare payload sizes 228 and 290 bytes, supporting a generic persistence wrapper rather than a specialized journal-only routine.

## Read-path and namespace refinement

The same public image reconstructs the namespace string app_nvs at 0x3c0f402c. The writer helper prepares this string at 0x4200a222 and calls the opaque open/handle wrapper at 0x4200a226. The read helper at 0x4200fe34 independently prepares the same string at 0x4200fe4a and calls the same opaque wrapper at 0x4200fe52.

The OTA load path at 0x42011b36 also opens app_nvs. Before reading the versioned key, it passes the separate legacy key ota_journal (literal 0x3c0f4f30) to an operation wrapper at 0x4204be0c. The versioned ota_journal_v2 key is then passed to the shared read helper at 0x4200fe34 (callsite 0x42011b6e). The ota_status_seq key is also passed to that same read helper at 0x42011c20. This establishes a legacy-key lookup preceding the v2 journal read, consistent with a compatibility path. The exact result predicate, migration commit, and whether legacy data is rewritten or only read are not established by this local slice.

The read helper calls opaque wrappers at 0x4204bdfa, 0x4204c0ee and 0x4204c118. Their exact API identities are not named in the stripped image. The static call sequence is consistent with namespace open, value read, and handle cleanup, but these labels remain interpretations, not proven symbols.

## What this establishes — and what it does not

Established: the journal and sequence record names are both routed through the same application helper. This is stronger than the previous single-address observation and places both OTA records in a common persistence family.

Stage 122 resolves the API as `nvs_set_blob` with exact 2,288-byte and 8-byte BLOB lengths, using the `app_nvs` namespace on default `nvs` partition. This remains a strong static binary/source correlation rather than an ELF-symbol proof; see [Stage 122](ota-nvs-api-abi-binding.md). Physical flash durability and exact vendor dirty-tree equivalence remain unproven.

## Stage 117 CI honesty and correction

Stage 117 core [run 51583318798](https://github.com/decopa-eng/THERMION/actions/runs/51583318798), job 159430488980, checker commit 2d06b93967578195f0d724676a7e6a5a9d6460e5 passed 12/12 source-contract groups and 7/7 abstract cut-point classifications. Later extension run 51583467428 failed because the checker referenced `b_mismatch` and `b_orphans` without defining them. This was a checker implementation error, not a source finding. This revision defines both function bodies and adds their assertions; a fresh run is required before claiming the extended cleanup check closed. [Core CI receipt](agent00-stage117-ci-result.json).

## Reproducibility and next discriminator

The pinned-image checker verifies image SHA, all 25 direct helper xrefs, both OTA key-address derivations and both exact call destinations. No binary execution, firmware modification, private payload, flash write, NVS namespace assumption, or API mapping is used. The next desk discriminator is to resolve the operation wrapper beneath 0x4200a1f4 via its direct callees and vtable/function-pointer flow; do not infer backend identity by resemblance. Physical power-cut and device tests remain out of scope. Independent Clean-Room Firmware mandatory.

**Target SDK alignment:** the actual firmware reports 5.3.3-dirty. [Stage 119](ota-nvs-533-target-contract.md) validates the NVS source-level behavior against signed upstream v5.3.3; it does not prove opaque helper addresses map to the same API symbols or that the dirty tree is identical.


## Stage 122 correction and API binding

The previous legacy-key interpretation is superseded: `ota_journal` is erased (not read), commit is attempted only on successful erase, and the handle is always closed before `ota_journal_v2` is read. The generic writer and reader are strongly matched to NVS set/get BLOB APIs. Full call graph, exact lengths, ABI offsets, lock distinction and CI receipt are recorded in [Stage 122](ota-nvs-api-abi-binding.md).
