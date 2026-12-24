# THERMION — Agent 98 R010 | Persistent-write demand, storage ageing and recovery evidence

**Date:** 2026-12-24  
**Baseline:** [b71010f8e6d92639d94bec71d83ec12c9e435379](https://github.com/decopa-eng/THERMION/tree/b71010f8e6d92639d94bec71d83ec12c9e435379)  
**SDK:** [ESP-IDF 6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)  
**Status:** PINNED PUBLIC CONTRACT REVIEW / ORIGINAL ABSTRACT WRITE-DEMAND MODEL PASS / REAL STORAGE AND ENDURANCE OPEN

## 1. Incremental scope

Agent 02 AC13/14 already separate runtime intent, persisted configuration, commit/readback and non-destructive recovery, and Agent 00 records OEM NVS restoration behavior. R010 does not repeat those state-machine studies or claim new OEM disassembly. It investigates the distinct resource lifecycle: logical entry demand, replacement headroom, write amplification uncertainty, stale-data confidentiality, aged-partition startup behavior, and measurement of physical writes. All prior safety and clean-room requirements remain mandatory. No standards/certification survey or product implementation.

## 2. Pinned public source register

- [docs/en/api-reference/storage/nvs_flash.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/storage/nvs_flash.rst) — blob `9f8e041c42c95393e0f8456713727c70f8ab5b1c`.
- [components/nvs_flash/include/nvs.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/include/nvs.h) — blob `c6c50f61a05dc4ba7b994ac60a32d7496d3b5dda`.
- [components/nvs_flash/include/nvs_flash.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/include/nvs_flash.h) — blob `5dba3797a4d60b375efaa20f5e16f97e3e068744`.
- [components/nvs_flash/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/Kconfig) — blob `9c024b3ac51728686132759d5f8ddab6a92b21f8`.
- [docs/en/api-reference/storage/wear-levelling.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/storage/wear-levelling.rst) — blob `67d01488c9a763184400ca292edbefc20c670a0f`.
- [components/wear_levelling/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/wear_levelling/Kconfig) — blob `e778dc486771c2e0fa59c47331581a0c81b2f5a4`.
- [components/wear_levelling/README.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/wear_levelling/README.rst) — blob `a6c870ebd99b531b05f7516240b9685c5e822285`.

## 3. Contract findings

| ID | Evidence / independent implication |
|---|---|
| ST01 | NVS appends updates and invalidates older values; the guide gives a factor of 126 for the reduction of erase-to-write frequency for one-entry data. This is an explanatory organization property, not a universal erase-count formula, chip endurance rating or service-life guarantee. |
| ST02 | String storage requires one metadata entry plus rounded-up payload including terminator, all contiguous on one page. Blob demand is one index plus one header per chunk plus rounded-up payload entries; multi-chunk storage can require more overhead. Aggregate available entries do not establish placement or success. |
| ST03 | On string/blob replacement, space for the new value is required while the old value is still occupied. Reclaim comes later. A steady-state occupancy calculation is insufficient for update headroom. |
| ST04 | nvs_get_stats distinguishes free entries (including reserved entries) from available entries for data. An invalid-state return may leave partial statistics, and uninitialized returns zero values. Always retain result status and scope; zero is not proof of an empty healthy partition. Namespace entries also consume storage. |
| ST05 | The commit contract allows implementation writes before commit, while successful commit is the required durability boundary. Reducing commit calls alone does not establish fewer flash writes. Coalescing noncritical data before issuing set requests is a separate question. |
| ST06 | Standard deletion/update marks prior values deleted without immediately physically removing them. Continuous purge and explicit historical purge are distinct. The guide warns that continuous purge does not retroactively purge prior erased items, and purge adds flash write cycles. No credential retention or purge operation authorized here. |
| ST07 | NVS encryption and physical deletion are different. Documentation notes that erase remains possible even with encryption. Preserve independent confidentiality, recovery and authorization evidence. No keys or encryption settings examined or changed. |
| ST08 | SDK guide gives rough NVS heap estimates of 22 KB per MB of partition and 5.5 KB per 1000 keys; typical initialization estimate 0.5 seconds per 1000 keys. These are upstream estimates, not C3 measurements or bounded deadlines. The guide explicitly warns initialization may grow with update history and recommends testing aged/populated partitions. |
| ST09 | Unstable power can leave incomplete erase and exhaust available pages, producing NO_FREE_PAGES. Optional erase readback verification defaults off in selected Kconfig; if enabled, total attempts default to 2 and range 1–10. Verify actual config and measure latency/failure results; neither retries nor successful verification replace physical protection. |
| ST10 | Writable NVS recovery may erase/rewrite pages; upstream recommends separating vital defaults in read-only storage under unstable power conditions. This is a candidate design question, not authority to erase, recreate, or repartition actual data. |
| ST11 | Separate wear-levelling component provides 4096-byte and 512-byte logical sector modes, with performance/safety alternatives for 512 bytes. Performance-mode power loss can lose the physical sector; safety-mode recovery has different overhead. Do not infer whole-filesystem transactional guarantees from per-sector behavior, and do not confuse this component with NVS's own log organization. |
| ST12 | **Documentation conflict:** pinned wear_levelling README describes 512-byte Performance as default. Pinned Kconfig instead defaults to 4096-byte sectors and, conditional on 512-byte selection, Safety mode. The guide includes this README. Record the effective generated configuration, not the stale prose default. No sdkconfig generated in this pass. |

## 4. Entry-demand arithmetic

For payload bytes N in the selected public header, ordinary string entries are 1 + ceil((N+1)/32), with N excluding the terminator. Blob entries are 1 + k + ceil(N/32), where k denotes chunks/pages and one index entry is included. The blob column examples use the stated header formula only, not an implementation or allocator simulation. Actual chunking, entry packing, page metadata, reserve, namespace, GC and reclamation may constrain success. Selected entries from the full arithmetic table:

| Payload bytes | String entries | Blob, one chunk | Blob, two chunks where selected |
|---:|---:|---:|---:|
| 1 | 2 | 3 | n/a |
| 31 | 2 | 3 | n/a |
| 32 | 3 | 3 | n/a |
| 33 | 3 | 4 | 5 |
| 63 | 3 | 4 | 5 |
| 64 | 4 | 4 | 5 |
| 65 | 4 | 5 | 6 |
| 127 | 5 | 6 | 7 |
| 128 | 6 | 6 | 7 |
| 129 | 6 | 7 | 8 |
| 255 | 9 | 10 | 11 |
| 256 | 10 | 10 | 11 |
| 257 | 10 | 11 | 12 |
| 1023 | 33 | 34 | 35 |
| 1024 | 34 | 34 | 35 |
| 3999 | 126 | 127 | 128 |

Example replacement: an invented 256-byte one-chunk blob consumes 10 entries. If a new same-size blob needs at least 10 entries but only nine are available, the current old value's 10 occupied entries cannot be counted as immediate write space. This is a necessary capacity counterexample; having 10 available does not prove success.

## 5. Original noncritical-preference coalescing experiment

Enumerate all 3^8 = 6561 eight-observation histories with values 0,1,2 and initial durable value 0. Compare five policies for a single invented noncritical preference: persist every observation; persist only on changed value; coalesce before issuing a write every two, four or eight observations, skipping unchanged persisted values. All have a scheduled final boundary at observation eight. Storage is an abstract infallible synchronous operation, not NVS. After each completed interval, compare durable value with independent latest-flush oracle and check whether it equals the latest observed preference. A separate boundary-sequence count checks write totals. The mismatch count describes cuts between completed observation intervals, not an interrupted physical flash operation or a frequency of power failures. No elapsed time unit is assigned.

| Policy | Histories | Abstract writes across histories | Cut observations | Durable/latest mismatch | Max lag (observation intervals) | Final matches |
|---|---:|---:|---:|---:|---:|---:|
| every_observation | 6561 | 52488 | 52488 | 0 | 0 | 6561 |
| changed_only | 6561 | 34992 | 52488 | 0 | 0 | 6561 |
| coalesced_2 | 6561 | 17496 | 52488 | 17496 | 1 | 6561 |
| coalesced_4 | 6561 | 8748 | 52488 | 26244 | 3 | 6561 |
| coalesced_8 | 6561 | 4374 | 52488 | 30618 | 7 | 6561 |

All 32805 policy/history runs passed the boundary and write-count checks; 262440 cut observations checked. Distinct histories number 6561, not the sum across policies. The changed-only policy removes redundant logical writes in this invented history set; coalescing lowers logical demand further while allowing bounded stale preference observations under the stated assumptions. A different workload or storage failure invalidates the numeric results. **Do not apply delayed persistence to fault evidence, safety state, credentials, authorization, re-arm intent or other critical records based on this experiment.** No product policy is chosen. Actual write failures, resets during write, persistent-generation semantics, deadlines and physical recovery are out of scope.

## 6. Workload sensitivity rather than a lifetime prediction

For an artificial continuous workload with one requested set every I seconds, the arithmetic request count is 86400/I per day. Multiply by assumed entry demand per request to estimate *logical entry demand*, not physical program/erase operations. Selected unit-entry cases:

| Request interval (s) | Requests/day | Requests per 365 days |
|---:|---:|---:|
| 1 | 86400 | 31536000 |
| 10 | 8640 | 3153600 |
| 60 | 1440 | 525600 |
| 300 | 288 | 105120 |
| 900 | 96 | 35040 |
| 3600 | 24 | 8760 |

The full evidence records 18 combinations with 1, 4 or 10 assumed entries. No request interval is approved. An endurance estimate would need actual chip identity, vendor qualified erase-cycle and temperature/retention conditions, actual per-sector erase counts or conservative measured bounds, live data and reclaim amplification, power-interruption retries and workload. A simple conceptual budget is measured worst-sector erase rate versus applicable endurance; do not substitute logical entry demand / 126, total partition bytes, or a generic flash rating for that evidence. No service life, failure probability or product write reduction claimed.

## 7. Candidate independent evidence objectives

| ID | Objective |
|---|---|
| A98-R010-01 | Separate logical observations, requested set/commit calls, successful persisted generations, readback and actual flash program/erase events; measure per-sector maxima and workload. |
| A98-R010-02 | Use effective generated NVS/WL configuration and exact component identities, explicitly resolve prose-versus-Kconfig differences. |
| A98-R010-03 | Compare fresh and aged/populated storage under matched boot/reconnect workload; record initialization duration, heap, watchdog and failure status. |
| A98-R010-04 | Test replacement headroom, variable-length fragmentation and invalid or partial statistics; preserve data on errors. |
| A98-R010-05 | Distinguish normal logical deletion, historical remnants, authorized purge, encryption and retention; record actual extra work with synthetic data only. |
| A98-R010-06 | Evaluate qualified interruption/recovery and erase-verification behavior independently of any protective action; no physical test or automatic erase authorization in this pass. |
| A98-R010-07 | Classify noncritical versus critical records before considering any coalescing; verify required durability separately. No product buffering or storage layout selected. |

## 8. Reproduction and disposition

[Original model](R010-storage-demand.js) and [machine-readable evidence](R010-evidence.json). The exact function was executed in connector JavaScript. Seven pinned SDK source identities, twelve contract findings, one documented default discrepancy, five abstract policies, sixteen size examples and eighteen workload arithmetic combinations. No SDK storage implementation, OEM source, target executable, device operation, flash erase/write, actual endurance, physical power interruption or measured resource gains. All physical safety, clean-room admission, actual NVS/OTA recovery and product acceptance gates remain OPEN. A98-001 excluded.
