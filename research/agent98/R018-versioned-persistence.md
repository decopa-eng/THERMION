# THERMION — Agent 98 R018 | Cross-version persistence and rollback compatibility

**Date:** 2026-12-24  
**Baseline:** [e255a18a1dff72c88230e2eaf9bde29775935dd8](https://github.com/decopa-eng/THERMION/tree/e255a18a1dff72c88230e2eaf9bde29775935dd8)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** CONTRACT REVIEW AND ABSTRACT COMPATIBILITY MODEL COMPLETE / ACTUAL MIGRATION AND PRODUCT ACCEPTANCE OPEN

## 1. Incremental scope

Agent 99 R006 covers interrupted writes, mixed generations, status/readback and rollback eligibility; Agent 00 cross-version persistence reports selected OEM record boundaries and unresolved restore semantics. R010 covers storage ageing and write demand. R018 isolates a different issue: executable rollback eligibility is not equivalent to persistent-data compatibility. The four project source identities are preserved in the receipt. No private or vendor schema, values or implementation are adopted.

## 2. Pinned public contract register

- [docs/en/api-reference/system/ota.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/ota.rst) — blob `60dcc04451ce36baade575b6787cc6c14dead20c`, selected lines 38–45, 94–120, 149–170.
- [components/app_update/include/esp_ota_ops.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/app_update/include/esp_ota_ops.h) — blob `4d99d7ae8f04645879b5b74df3e0b3c22de00d93`, selected lines 60–65, 333–382, 405–423.
- [docs/en/api-reference/storage/nvs_flash.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/storage/nvs_flash.rst) — blob `9f8e041c42c95393e0f8456713727c70f8ab5b1c`, selected lines 184, 350–375.
- [components/nvs_flash/include/nvs.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/include/nvs.h) — blob `c6c50f61a05dc4ba7b994ac60a32d7496d3b5dda`, selected lines 18–63.
- [components/nvs_flash/include/nvs_flash.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/include/nvs_flash.h) — blob `5dba3797a4d60b375efaa20f5e16f97e3e068744`, selected lines 20–100, 169–220.

| ID | Finding and independent evidence implication |
|---|---|
| DC01 | SDK rollback applies to application partitions; application confirmation and invalidation concern boot selection, not an atomic transaction with application-owned persistent records. |
| DC02 | With rollback enabled, a pending verification image may be aborted on another boot before confirmation. Shared persistent changes may therefore be observed by the previous executable. Exact actual SDK and product configuration must be verified. |
| DC03 | Security version eligibility is distinct from application schema compatibility. The documented anti-rollback flow may update chip security version on confirmation; no eFuse operation or security-version policy selected. |
| DC04 | A previous image may physically remain but be ineligible: inactive OTA-data invalidation and image erasure are distinct APIs. Do not infer rollback from file/slot existence. |
| DC05 | NVS page format has its own version field, independent of application record schemas. The public error register includes NEW_VERSION_FOUND for data not recognized by an older implementation. The presence of the error contract is not proof that any particular version pair triggers it. |
| DC06 | Missing record, type mismatch, invalid length, inconsistent state, unsupported format and exhausted pages are distinct conditions. None independently proves that a destructive reset is authorized. |
| DC07 | REMOVE_FAILED explicitly allows a written value and recovery on reinitialization; error status alone cannot establish unchanged contents. Keep outcome, readback and version evidence separate. |
| DC08 | NVS erase APIs remove partition content. Recovery behavior in SDK documentation does not authorize automatically erasing user configuration or safety evidence. |
| DC09 | A retained legacy copy can be structurally readable but semantically stale after a new-generation edit. An old image returning successfully is not evidence that its data is current. |
| DC10 | Separate image identity, backend format, record format, semantic generation and independent integrity/authorization. An atomic update across those layers is not documented by the cited APIs. |

## 3. Original compatibility lattice

The model uses two invented readers (1 and 2), each with an image-eligibility flag and backend-readability flag. Reader 1 recognizes only the old abstract record; reader 2 recognizes the new record and optionally a legacy representation. Each record is absent, damaged, stale or current. The status current is an assumed externally established property, not a checksum or production schema. A current compatible record is eligible only for further independent configuration review; no actuation or automatic re-arm modeled.

All 256 combinations were executed. Independent Boolean oracle checks review eligibility for every case. Five one-predicate omission mutants were evaluated to expose false review eligibility; counts overlap and are not failure probabilities.

| Disposition | Count |
|---|---:|
| blocked_image | 128 |
| blocked_backend | 64 |
| blocked_record | 28 |
| stale_read_only | 17 |
| review_old | 11 |
| review_new | 8 |

| Omitted predicate | False-review counterexamples |
|---|---:|
| ignoreImage | 19 |
| ignoreBackend | 19 |
| ignoreIntegrity | 17 |
| ignoreFreshness | 17 |
| ignoreSchema | 9 |

The receipt retains each case and the first witness for each mutant. All five mutations admit at least one incorrectly eligible record. Model input validity and generation identity are assumed, not established by the code. This does not model faults in a physical storage implementation.

## 4. Completed-boundary migration snapshots

Three invented layouts (overwrite, two copies in shared backend, two copies with separate legacy backend), each with or without a hypothetical incompatible backend-format upgrade, are compared at six completed boundaries: before update, new record staged, backend format changed if requested, new image confirmed, new semantic generation, explicit old-image retirement. Thirty-six snapshots were evaluated. No interrupted physical write, actual migration or transition implementation is modeled.

| Layout | Backend upgrade | Legacy review after staging | Legacy review after format step | Legacy review after new generation |
|---|---|---|---|---|
| overwrite | false | blocked_record | blocked_record | blocked_record |
| overwrite | true | blocked_record | blocked_backend | blocked_backend |
| two_copies_shared_backend | false | review_old | review_old | stale_read_only |
| two_copies_shared_backend | true | review_old | blocked_backend | blocked_backend |
| two_copies_separate_legacy_backend | false | review_old | review_old | stale_read_only |
| two_copies_separate_legacy_backend | true | review_old | review_old | stale_read_only |

The model demonstrates three distinct counterexamples: overwrite removes the old compatible representation before image rollback eligibility disappears; retaining a copy in a shared incompatible backend does not establish legacy readability; preserving a separate readable old copy does not establish semantic freshness after new-generation changes. Even without a backend upgrade the last issue remains. New image confirmation does not by itself retire the legacy image in this model. Retirement is a distinct assumed observation, not a recommendation to erase an image or data.

## 5. Candidate independent evidence objectives

- Establish exact supported reader/writer and SDK backend pairs, separate from OTA security-version eligibility.
- Prove compatibility of retained records and read-only access before any irreversible migration; test unknown, damaged, stale and missing cases without automatic destructive recovery.
- Bind semantic generation and integrity evidence across versions. Independently establish whether conversion is lossless or requires explicit review; do not silently accept stale configuration.
- Capture pre-confirmation reboot, confirmation failure, eligibility changes, rollback failure and post-confirmation updates as distinct cases. No policy to postpone required security updates or manipulate rollback security.
- Treat actual retirement, retention and authorized deletion as separate decisions. Preserve existing safety/re-arm requirements and no automatic energization.
- Actual storage backend, migration transaction, failure injection, product schema, physical safety and independently staffed clean-room admission remain OPEN.

[Original model](R018-compatibility.js), [complete executed receipt](R018-evidence.json). No new OEM decompilation, target build, device operation, actual downgrade, production design selection or standards survey. Independent Clean-Room Firmware remains mandatory.
