# THERMION — Product preflight and optimization critical path

2026-12-26 | Rev249 | Original development, same-agent technical review under THM-POL-001.

## Verified intake

Input commit: `2766507e308ad1798d9b520b1990e7df622d302c`. Rev248 all ten workflows successful. The retained full bounded mock links 57 first-party compilation units; its 169872-byte packed image is not a product image. The product catalogue has 33 modules. The existing *design-only* offline-core projection has 19 modules, 43 edges and 36 runtime ports; no feature selection or provider admission follows from using this projection as an audit witness.

Run `node tools/check_product_preflight.cjs` for a machine-readable per-module gap inventory. It uses the existing selection checker, exact Rev231 recorded dependency reference, workflow, authority and physical issue register. The local same-agent JavaScript check returned 33 rows and rejected eight invalid mutations. CI checks the actual committed CLI. `--require-admitted` intentionally exits 2: no product build is admitted. The inventory is not an acceptance or artifact verification tool.

| Evidence class | All catalogue | Mandatory design core |
|---|---:|---:|
| Direct mock compilation units | 19 | 12 |
| Direct mock header inputs only | 2 | 2 |
| Unavailable-provider mock | 3 | 3 |
| Grouped fixture only | 7 | 1 |
| No linked evidence | 2 | 1 |

The grouped fixture count is not seven separately compiled or qualified providers. The two missing linked roles are thm_actuator_hal and thm_provisioning; provisioning is optional. The three unavailable providers are thm_board, thm_hal and thm_storage. The first required transition is an admitted product composition, not an expansion of mock test counts.

## Critical path and stop conditions

1. WF-15: prepare exact feature dispositions (including optional radio, printer, web and provisioning choices), versioned contracts and generated dependency/composition manifest. The catalogue and offline-core projection are not owner-approved feature selections. Preserve all existing verified software evidence and known resource limits.
2. WF-05/WF-16: obtain qualified board identity, protection, acquisition/feedback and boot/partition/recovery evidence and actual independent product admission. No guessed pin, polarity, sensor constants, limits or positive output authority. The existing non-actuating development lane may continue offline; it cannot admit product code, flash, or physical execution. All five P0 gates remain open.
3. FW-03/FW-04: after admission, produce exact immutable paired feature-equivalent product ELF/MAP/BIN and SDK/configuration/partition receipts, attributable section/provider deltas, repeat builds and relevant functional/safety evidence. Store exact run/commit and hashes; reject unexplained dependency or feature drift. Mock image sizes are not substitutes.
4. WF-17/WF-19: prepare the offline ingestion and workload schemas for capability-specific heap/largest block/task high-water, allocation failure and cleanup, validated counters, cycle/deadline distributions and controlled network measurements. Target measurements require exact authorized non-actuating artifact and reviewed context. WF-18 and additional qualification are prerequisites to final thermal acceptance. No device operation is authorized by this plan.

## Progress accounting

Keep the fixed 16-checkpoint R046 index: 8/16 evidenced, eight open. The bounded desk/static criteria are complete. Report static mock savings separately and do not add repeated micro-optimization or CI results to the numerator. A future update to this inventory requires real qualifying evidence, not denominator modification. No product tasks closed. No independent review or physical authority claimed.

Next executable software task: create an offline paired-build/measurement intake contract that rejects unmatched profiles and incomplete raw evidence, and map each obligation to the exact WF-15/16/17/19 receipt. Keep the mock resource guard stable; do not schedule further micro-optimizations unless they directly address a measured product bottleneck or regression.

## Rev250 follow-up

Rev249 all seven workflows passed. Actual product-preflight CLI verified in run 51983386770 job 160724814357. [Paired optimization evidence intake](OPTIMIZATION-INTAKE.md) implemented; CI pending. Product admission and qualified inputs remain open. Next: feature/provider disposition dossier from the neutral registers for WF-15/16.

## Rev251 follow-up

[Draft product scope dossier](PRODUCT-SCOPE-DOSSIER.md) now maps every neutral feature and decision to candidate modules and evidence routes, with two unadmitted design projections. The next dependency is actual qualified evidence and independent admission, not another planning layer.
