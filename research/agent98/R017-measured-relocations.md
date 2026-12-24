# THERMION — Agent 98 R017 | Measured retained undefined-reference inventory

**Date:** 2026-12-24  
**Executed revision:** [4be4275274ed002b28c68fb716f264fcb55000db](https://github.com/decopa-eng/THERMION/tree/4be4275274ed002b28c68fb716f264fcb55000db)  
**Status:** R016 CI PASS / EXACT MATCHED ARTIFACT RECEIPTS / FINAL SDK LINK AND PHYSICAL ACCEPTANCE OPEN

## 1. Provenance and scope

[Run 51506176310, job 159176309999](https://github.com/decopa-eng/THERMION/actions/runs/51506176310/job/159176309999) completed successfully on the owner-authorized standard free public Ubuntu runner. Live metadata, completed job steps and full log were read. All seven profile completion markers and final R016_RELOCATION_PASS were verified. Three logged source blob identities match the executed revision; all four SDK/library archive SHA256 values match the R015 receipt (blob 7c3f073df525b9dd8c48f18f8f56ebd668d8a308). The generated config selects Picolibc, GCCLIB float library and FreeRTOS unicore. No new CI execution dispatched in R017; this report extracts and analyzes completed R016 evidence.

Seven original input objects and fourteen ET_REL partial links passed their header checks and fourteen relocation inventories. **All 21 object SHA256 values, 14 map SHA256 values, object sizes, selected helpers, undefined symbol arrays and extraction rows match the corresponding R015 profiles.** This verifies reproducibility of logged artifact receipts across two runs for the selected subset, not independent binary download or hash recalculation. It does not establish reproducibility of a final application. The prior R016 launch snapshot is retained.

## 2. Actual record inventory

| Mask | Mode | Raw | Alloc-section | Nonalloc-section | RELAX | Undefined names | Named alloc references |
|---:|---|---:|---:|---:|---:|---:|---:|
| 0 | extract | 51 | 0 | 51 | 0 | 0 | 0 |
| 0 | root_gc | 51 | 0 | 51 | 0 | 0 | 0 |
| 1 | extract | 2194 | 66 | 2128 | 5 | 0 | 0 |
| 1 | root_gc | 2193 | 66 | 2127 | 5 | 0 | 0 |
| 2 | extract | 10392 | 509 | 9883 | 232 | 2 | 188 |
| 2 | root_gc | 1986 | 6 | 1980 | 3 | 2 | 2 |
| 4 | extract | 10390 | 509 | 9881 | 232 | 2 | 188 |
| 4 | root_gc | 1970 | 6 | 1964 | 3 | 2 | 2 |
| 6 | extract | 10411 | 511 | 9900 | 233 | 2 | 188 |
| 6 | root_gc | 2068 | 12 | 2056 | 6 | 2 | 4 |
| 8 | extract | 2984 | 391 | 2593 | 158 | 10 | 21 |
| 8 | root_gc | 2666 | 324 | 2342 | 129 | 10 | 18 |
| 15 | extract | 15128 | 955 | 14173 | 396 | 12 | 209 |
| 15 | root_gc | 6775 | 402 | 6373 | 140 | 12 | 22 |

Across fourteen objects the scanner processed 69259 raw relocation records (3757 in SHF_ALLOC sections, 65502 in nonallocated sections, 1542 RELAX markers included in those totals). These are repeated profiles and both link modes; the totals are not independent tests, unique call sites across firmware, or runtime event counts. Named allocated-section undefined references sum to 842. All names in all fourteen nm -u lists have at least one tracked nonmarker relocation in allocated sections. No nonalloc-only name, no unreferenced undefined name, no NONE or nonmarker null-symbol record was observed. The historical GNU host counterexample remains valid; it simply does not occur among the selected SDK objects.

## 3. Atomic helper evidence

The single-width ordinary extraction contains 94 named references to each of xPortSetInterruptMaskFromISR and vPortClearInterruptMaskFromISR: 188 total. Root GC leaves one reference to each in the selected __atomic_fetch_add_4 or __atomic_fetch_add_8 section: two total. The dual-width profile retains two references per platform symbol, four total. The two distinct platform names do not disappear. All observed named undefined reference records in these inventories are relocation type 19 (R_RISCV_CALL_PLT). This confirms the source-level interrupt masking/restoration dependency in actual retained sections. It does not prove that every invocation executes all listed paths or that those paths meet interrupt context constraints or timing.

| Atomic profile | Ordinary named refs | Root GC named refs | Names after GC |
|---|---:|---:|---:|
| 32-bit only | 188 | 2 | 2 |
| 64-bit only | 188 | 2 | 2 |
| Both widths | 188 | 4 | 2 |

R015's corresponding TEXT reductions remain byte-identical. The observed ordinary-extraction count is a consequence of retaining other provider sections, not a per-call overhead. No replacement or synchronization change proposed.

## 4. Guard and combined dependency evidence

Guard-only ordinary extraction contains 21 named allocated references to ten undefined names. Root GC contains 18 references to the same ten names. The removed three records correspond to xQueueGenericSend, xQueueSemaphoreTake and xTaskGetSchedulerState references from the discarded __cxa_guard_abort section. The remaining acquire/release paths still retain these names. This is not a recommendation to eliminate abort support in an application. Runtime behavior remains configuration- and context-dependent.

All-feature ordinary extraction has 209 named allocated references and 12 undefined names; root GC has 22 references and the same 12 names. The twelve retained names are:

| Undefined symbol | Root GC reference count |
|---|---:|
| esp_system_abort | 2 |
| seed | 1 |
| spi_flash_cache_enabled | 1 |
| vPortClearInterruptMaskFromISR | 2 |
| vPortEnterCritical | 1 |
| vPortExitCritical | 1 |
| xPortSetInterruptMaskFromISR | 2 |
| xQueueCreateCountingSemaphore | 1 |
| xQueueCreateMutex | 1 |
| xQueueGenericSend | 4 |
| xQueueSemaphoreTake | 4 |
| xTaskGetSchedulerState | 2 |

The deliberate seed input remains. All eleven other names are actual named allocated-section references in this partial object; they cannot be dismissed as unused symbol-table residue in this particular experiment. Their final provider selection, placement, ABI, timing and dynamic behavior are still unverified. The scanner does not establish complete control-flow reachability, weak binding behavior, or final-image semantics. No final SDK ROM script or application link was applied.

## 5. Disposition

[Complete machine-readable receipt](R017-evidence.json) preserves exact inventories, per-section/type reference counts, hashes, comparison results and all seven profile pairs. No new target or OEM executable, no application implementation, device execution, physical safety validation, deployment, standards survey or policy change. R016's target relocation classification gap is closed only for these fourteen ET_REL objects. Independent Clean-Room Firmware and all physical P0 conditions remain mandatory.
