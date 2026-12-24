# Stage 69 — NVS durability boundaries and independent migration fault model

Ajan 00 / 2026-12-24. [Structured evidence](nvs-migration-fault-model-evidence.json). Primary basis: [Stage 68](nvs-cross-version-migration.md), [Stage 67](nvs-schema-deferred-write.md), [Stage 25](nvs-restore-error.md). Public upstream SDK comparison and independent synthetic models; no vendor implementation, stored values or target execution.

## THM-NVS-016 — upstream per-key durability contract

The clean upstream ESP-IDF v5.1.4 and v5.3.3 snapshots were inspected at their resolved commits. In both, the public get-blob implementation reports required length for a short destination, otherwise supplies the stored length to the typed read. A successful shorter blob read does not establish a complete destination record. Both simple handle implementations route blob writes to storage during set; the commit method checks handle validity and returns success without an intermediate write cache in these snapshots. The public API nevertheless requires commit, and production code must honor that contract. Neither the API lock nor commit establishes a transaction spanning independently written keys. Storage paths compare unchanged blobs and can avoid rewriting them; changed blobs write a new version before attempting removal of the previous one. Removal failure can have an ambiguous durable outcome under the public contract. These are clean upstream observations, not exact vendor dirty-build equivalence or a reproduced power-loss outcome.

Pinned sources: [5.1.4 API](https://github.com/espressif/esp-idf/blob/d7b0a45ddbddbac53afb4fc28168f9f9259dbb79/components/nvs_flash/src/nvs_api.cpp#L394-L510), [5.1.4 storage](https://github.com/espressif/esp-idf/blob/d7b0a45ddbddbac53afb4fc28168f9f9259dbb79/components/nvs_flash/src/nvs_storage.cpp#L375-L430), [5.3.3 API](https://github.com/espressif/esp-idf/blob/6db3dc25df7325c1c81b7cd7d4e42babff7a818e/components/nvs_flash/src/nvs_api.cpp#L408-L525), [5.3.3 storage](https://github.com/espressif/esp-idf/blob/6db3dc25df7325c1c81b7cd7d4e42babff7a818e/components/nvs_flash/src/nvs_storage.cpp#L400-L454), [5.3.3 public API](https://github.com/espressif/esp-idf/blob/6db3dc25df7325c1c81b7cd7d4e42babff7a818e/components/nvs_flash/include/nvs.h). Blob IDs and additional handle anchors in JSON.

## THM-NVS-017 — directional compatibility matrix

For all 30 ordered distinct version pairs, enumerate every selected destination key. Of 255 cases, 196 have equal requested lengths, 16 have a shorter source, 16 have a longer source, and 27 source keys are not demonstrated in the selected source schema. The latter are modeled as missing, not proven absent on real devices. Synthetic byte buffers distinguish exact copy, successful short copy with untouched tail, insufficient destination, and missing input. Equal length alone admits zero semantic compatibility claims. This is an API-contract model, not an execution of NVS or vendor firmware.

## THM-NVS-018 — marker-first interrupted initialization model

Stage 68 observes the marker write before selected defaults. Model a successful whole-key durable prefix followed by an interruption, for every source/destination pair. Use generation labels only; enumerate the remaining keys in the evidence order, not a claim about exact runtime order. Across 285 cut boundaries including before any write and after all writes, 225 have a destination marker and incomplete destination-generation records; 30 precede marker publication, 30 are complete. This is a counterexample to marker equality as a sufficient proof of whole-schema completion under the specified assumptions. No measured cut timing, actual stale record, runtime fault or guarantee that particular OTA paths behave this way.

An independent abstract publication gate evaluates both publication-flag states at each cut (570 cases). Unpublished candidates retain the prior generation for recovery only; published incomplete candidates are rejected; published complete candidates are admitted as configuration only. All 570 cases deny automatic actuation. This is a requirements-level test oracle, not a decision to implement double-buffer storage or a guarantee of atomic pointer writes, hardware inhibit or real durability. Fresh validated sensor state and explicit re-arm are separate prerequisites.

## THM-NVS-019 — nominal storage entry budget and wear boundary

Using the v5.3.3 public blob accounting description (two overhead entries plus one entry per 32 bytes, assuming a single data chunk per record), the selected per-version estimates are:

| Version | Entries | Entry bytes |
|---|---:|---:|
| 1.0.1 | 33 | 1056 |
| 1.0.2 | 33 | 1056 |
| 1.0.3 | 40 | 1280 |
| 1.0.4 | 47 | 1504 |
| 1.0.5 | 47 | 1504 |
| 04.00.00.02 | 63 | 2016 |

This excludes namespace records, page headers/bitmaps, free page reserve, chunk fragmentation, transient replacement entries, other keys, and garbage collection. It is neither partition sizing nor measured write amplification. Same-value suppression is observed in clean upstream; actual vendor writes/erase count and endurance cannot be inferred from the worker period. Independent acceptance should measure changed-write frequency, dirty coalescing, failure/retry behavior, recovery and bounded wear without dropping required durable intent.

Host-only verifier executes 255 length cases, 285 prefix cases, 570 publication scenarios and six arithmetic entry groups. No production migration or safety policy adopted; no actual power cuts, device data, flash operation, physical P0 closure or deployment. GNU C++23 / ESP-IDF 6.1.1 unchanged. CI result recorded separately.

**CI execution follow-up:** [run 51513093976](https://github.com/decopa-eng/THERMION/actions/runs/51513093976), job 159198949337, exact commit c8bf6e2c5d20ec7fcece859605508521106a4fec. Completed successfully; 1116 new counted synthetic cases/arithmetic groups and all prior regression groups passed. [CI result](agent00-stage69-ci-result.json). No actual NVS execution or physical safety acceptance.
