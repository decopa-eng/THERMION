# THERMION — Agent 98 R027 | Boot identity reuse and retained evidence boundaries

**Date:** 2026-12-24  
**Baseline:** [c38daa669e9ff9c04bb9cb2fde1483015b603bb1](https://github.com/decopa-eng/THERMION/tree/c38daa669e9ff9c04bb9cb2fde1483015b603bb1)  
**Status:** PINNED CONTRACT REVIEW AND EXECUTED ABSTRACT MODEL COMPLETE / ACTUAL RESET AND PRODUCT ACCEPTANCE OPEN

## 1. Incremental scope

Agent 00 Stages 27 and 60 examine selected reset normalization, orderly shutdown and brownout paths; R018 separates image rollback from storage/schema compatibility; R026 includes a single cross-epoch acknowledgement counterexample. R027 isolates issuance of an apparently new boot identity after interrupted recording, historical counter regression or modular reuse, and the independent distinction between retained bytes and current-epoch evidence. Five existing project records were screened. No vendor record, calibration, reset policy, command schema or implementation adopted.

## 2. Pinned public SDK contract review

- [components/esp_system/include/esp_system.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_system/include/esp_system.h) — blob c1c90362e45f941c7b3a12f9731d903771b0619c, lines 22–39,49–79.
- [components/esp_common/include/esp_attr.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_common/include/esp_attr.h) — blob 5c799e533d9ecd258826331e6f9a3c3c115976f7, lines 94–104,152–163.
- [docs/en/api-guides/memory-types.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/memory-types.rst) — blob 844c33c479e2c13fc44857a5783f721b83e2311b, lines 40–51,153–161.
- [docs/en/api-reference/system/random.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-reference/system/random.rst) — blob a03df57eb7f38ff51f7129135c9428dfaed1c3f1, lines 41–51,72–96,105.
- [components/nvs_flash/include/nvs.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/nvs_flash/include/nvs.h) — blob c6c50f61a05dc4ba7b994ac60a32d7496d3b5dda, lines 230–250.

- The reset reason enum includes an unknown case; a reset category is not proof of previous operation completion or a unique boot identity.
- The shutdown handler contract applies to application restart through esp_restart; registration may fail when slots are unavailable. No all-reset callback guarantee is established.
- The SDK attribute and memory documentation distinguish non-initialized DRAM and RTC memory retention across applicable restart/sleep paths. The retention contract is conditional on the actual target and reset path; it is not proof of integrity, freshness, provenance or power-loss persistence.
- The NVS error contract includes a failure outcome in which the value may already have been written and the update completed after reinitialization if flash operations succeed. A return code alone does not establish a unique durable generation.
- The pinned RNG documentation distinguishes hardware entropy availability from pseudo-random output when the requisite sources are not active. Bootloader entropy initialization does not establish continuous application entropy. The non-RF entropy source has documented resource restrictions involving ADC and RF. In particular, no entropy-source change is proposed for a thermal sensing application. No physical entropy sample, RNG collision test, boot nonce generation or cryptographic protocol is admitted.
- A cryptographically suitable random source would still not turn a sampled value into a mathematical uniqueness guarantee. If randomness is considered in a future identity design, distinguish collision risk, actual entropy, rollback, replay protection and authentication. None is established here.

## 3. Executed abstract identity issuance lattice

The [original JS model](R027-boot-identity-model.js) assumes an external history H of all exposed generation identities, a recorded counter D, and a historical high-water generation G. Select 0 <= D <= G <= 3; the historical identities form an invented prefix 0 through G, optionally mapped through modulus 2, 4 or 8. Modulus zero means unbounded arithmetic. The candidate is D+1 under the selected modulus. A status of ok/error and abstract readback of old/new/unknown are varied independently, deliberately including potentially impossible tuples. "New" means the candidate was observed, not that persistence is proven. Exposure means making an identity available for hypothetical independent review, not authorizing any command.

Three policies are compared: status-only, readback-only, and a conservative abstract conjunction of successful status, candidate readback and non-membership in the externally assumed history. The last policy uses an oracle that is deliberately not implemented or assumed available in product storage.

| Policy | Evaluations | Exposed | Reused exposures | Unverified readback exposures | Union of incorrect evidence exposures |
|---|---:|---:|---:|---:|---:|
| status_only | 240 | 120 | 84 | 80 | 108 |
| readback_only | 240 | 80 | 56 | 0 | 56 |
| checked_readback_and_history | 240 | 12 | 0 | 0 | 0 |

The two error categories overlap. Separate arithmetic verification: 40 counter/high-water/modulus combinations, 28 candidate identities already in the history. A second count uses candidate <= G for the prefix history and independently reproduces all five aggregate columns. The results are conditional counterexamples, not probabilities or proof that all tuples are reachable.

| Modulus | Counter/history combinations | Reused candidate | New candidate |
|---:|---:|---:|---:|
| 2 | 10 | 9 | 1 |
| 4 | 10 | 7 | 3 |
| 8 | 10 | 6 | 4 |
| unbounded | 10 | 6 | 4 |

A status-only witness has modulus 2, recorded 0, high-water 0, candidate 1, ok status, old readback. A readback-only witness has recorded 0, high-water 1, candidate 1, successful status and candidate readback, yet identity 1 was already exposed. Even an unbounded counter can repeat if its recorded value regresses. Modular wrap adds a separate collision path. Neither readback nor unique identity alone guarantees storage durability, authentication or freshness. No actual generation width, persistent history, transaction or issuance mechanism chosen.

## 4. Retained evidence model

Separately vary memory outcome (lost/retained/unknown), epoch (old/current/unknown), integrity (good/bad/unknown), fresh flag and explicit-review flag. The 108 input combinations are examined under four predicates, 432 predicate evaluations. The reference criterion is retained + current epoch + good integrity + fresh + explicit review. It only describes evidence eligible for further review; a current epoch after reset cannot be inferred from the retained bytes themselves. The flags are assumed independent truth inputs.

| Predicate | Eligible | Falsely eligible against reference |
|---|---:|---:|
| retention_only | 36 | 35 |
| integrity_only | 12 | 11 |
| ignore_epoch | 3 | 2 |
| all_evidence | 1 | 0 |

All counts match independent product-of-domain-size arithmetic. Retention alone admits 35 false cases; integrity alone admits 11; omitting epoch from the other checks admits two. The all-evidence reference admits one by definition. This is not a production authorization policy or a reset/re-arm implementation.

## 5. Independent acceptance objectives

- Establish a new, independently qualified boot/session identity and evidence of its uniqueness scope before accepting any previous-session observation. Test counter regression, wrap, unknown storage state, reset and delayed messages separately.
- Distinguish actual durable operation completion from returned status and immediate readback. Do not silently interpret unknown history as empty or trusted.
- Treat retained bytes as data requiring independent validation. An old request or report must not be promoted to current permission by retention, matching generation token, integrity success, or restart classification alone.
- Qualify entropy availability and resource interactions only if an independently reviewed future design requires randomness. No ADC/RF changes or actual RNG use in this study.
- Maintain existing safe startup, explicit re-arm and independent physical protection requirements. An eligible evidence record does not authorize energization.

[Machine-readable receipt](R027-evidence.json). 720 identity policy evaluations plus 108 retained-state combinations evaluated under four predicates (432 comparisons), total 1,152 policy evaluations. Synthetic counts, not physical tests. No new OEM decompilation, actual reset, storage operation, firmware, device execution, deployment, standards/certification survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
