# THERMION — Agent 98 R015 | Measured feature-subset and shared helper costs

**Date:** 2026-12-24  
**Executed revision:** [dbbfc7ddf942336bc4fecbbf07d76c7106c39fa4](https://github.com/decopa-eng/THERMION/tree/dbbfc7ddf942336bc4fecbbf07d76c7106c39fa4)  
**Status:** R014 CI PASS / 16 INPUT PROFILES / 32 PARTIAL LINKS / FINAL SDK LINK AND PHYSICAL ACCEPTANCE OPEN

## 1. Evidence and scope

[Run 51503868032, job 159168724314](https://github.com/decopa-eng/THERMION/actions/runs/51503868032/job/159168724314) completed successfully on the owner-authorized free standard public Ubuntu runner. Live metadata and complete log were read, JSON receipt extracted, all sixteen profile completion markers and final PASS marker checked. Original probe and harness blob identities match executed revision. All four archive SHA256 values match R013's recorded values (receipt blob 51bb6358145e22cf33d5ba33b5c130f1dcfb3504). Exact SDK6.1.1, Picolibc, GCC15.2.0, GNU C++23 and generated configuration are recorded. Sixteen input compilations and thirty-two ET_REL links passed the harness header checks, forty-eight artifact checks. No new run in R015. Logged hashes are retained, not independently computed from downloaded binaries.

Feature bits: 1 wide unsigned division, 2 atomic32, 4 atomic64, 8 dynamic local static. Original nondeployable fixtures differ intentionally across masks. The extract and root_gc modes for a given mask share input and archive identities; the latter applies explicit relocatable section GC with research_root as root. Not final SDK application links.

## 2. Full measured matrix (bytes)

| Mask | Input TEXT | Extract TEXT | Root GC TEXT | TEXT removed | Extract BSS | Root GC BSS |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 6 | 6 | 6 | 0 | 0 | 0 |
| 1 | 42 | 1116 | 1116 | 0 | 0 | 0 |
| 2 | 36 | 6732 | 84 | 6648 | 0 | 0 |
| 3 | 76 | 7846 | 1198 | 6648 | 0 | 0 |
| 4 | 40 | 6736 | 120 | 6616 | 0 | 0 |
| 5 | 78 | 7848 | 1232 | 6616 | 0 | 0 |
| 6 | 72 | 6768 | 200 | 6568 | 0 | 0 |
| 7 | 138 | 7908 | 1340 | 6568 | 0 | 0 |
| 8 | 82 | 2497 | 2086 | 411 | 32 | 28 |
| 9 | 122 | 3611 | 3200 | 411 | 32 | 28 |
| 10 | 108 | 9007 | 2160 | 6847 | 32 | 28 |
| 11 | 152 | 10125 | 3278 | 6847 | 32 | 28 |
| 12 | 122 | 9021 | 2206 | 6815 | 32 | 28 |
| 13 | 164 | 10137 | 3322 | 6815 | 32 | 28 |
| 14 | 150 | 9049 | 2282 | 6767 | 32 | 28 |
| 15 | 196 | 10169 | 3402 | 6767 | 32 | 28 |

All 32 linked DATA values are zero. All-feature TEXT falls from 10169 to 3402, a 6767 B (66.55%) difference; BSS 32 to 28 B. This is not a firmware saving prediction. GNU size TEXT includes some read-only data; disk length includes metadata and debug data. No timing, allocation or physical memory placement measured.

## 3. Marginal and interaction costs

For each mode and size category compute C(S+i)-C(S) over eight contexts per feature, and C(S+i+j)-C(S+i)-C(S+j)+C(S) over four contexts per pair. 64 marginal and 48 pair comparisons per category across both modes, 192 and 144 across three categories, respectively. Arithmetic from same measured profiles, not additional compilation tests. Marginals include caller code changes.

| Feature | Extract standalone delta | Extract range | Root GC standalone delta | Root GC range |
|---|---:|---|---:|---|
| Wide division | 1110 | 1110 to 1140 | 1110 | 1110 to 1140 |
| Atomic32 | 6726 | 28 to 6730 | 78 | 74 to 108 |
| Atomic64 | 6730 | 36 to 6732 | 114 | 114 to 142 |
| Dynamic static | 2491 | 2261 to 2495 | 2080 | 2062 to 2090 |

| Pair | Extract interaction range | Root GC interaction range |
|---|---|---|
| Wide division / Atomic32 | 4 to 28 | 4 to 28 |
| Wide division / Atomic64 | 2 to 26 | 2 to 26 |
| Wide division / Dynamic static | -20 to 4 | -20 to 4 |
| Atomic32 / Atomic64 | -6694 to -6482 | 2 to 26 |
| Atomic32 / Dynamic static | -216 to -4 | -28 to -4 |
| Atomic64 / Dynamic static | -206 to 6 | -18 to 6 |

Negative interaction means combined increment smaller than separate increments in the same context; positive means larger. Atomic widths show strongly negative ordinary-extraction interaction (-6694 to -6482 B), compared with +2 to +26 B under root GC. Single-width and dual-width profiles select the same three members. Do not add standalone costs or assume the interaction measures only library sections.

### Optional order-averaged accounting

Average marginals over all 24 addition orders (Shapley allocation, exact numerator / 24). This is arithmetic allocation of measured all-feature minus empty baseline, not intrinsic helper size. All six sum checks (three categories/two modes) passed.

| Feature | Extract allocated TEXT B | Root GC allocated TEXT B |
|---|---:|---:|
| Wide division | 1117.00 | 1117.00 |
| Atomic32 | 3345.67 | 81.00 |
| Atomic64 | 3353.67 | 121.00 |
| Dynamic static | 2346.67 | 2077.00 |
| Total above baseline | 10163 | 3396 |

Exact rational values in receipt. BSS attributed only to dynamic-static bit (32 B / 28 B); actual task, mutex and semaphore allocations unmeasured.

## 4. New provider and retention evidence

- Atomic32 alone: 6732 to 84 B TEXT. Atomic64 alone: 6736 to 120 B. Both: 6768 to 200 B. Same three extracted members: stdatomic.c.obj, memcpy.c.obj, memcmp.c.obj.
- In eight single-width masks (2, 3, 4, 5, 10, 11, 12, 13), ordinary extraction defines both atomic helpers, but root GC retains only the requested width. Initial post-run review incorrectly required exact helper equality for ordinary extraction; the assertion failed before any write. Corrected to check requested subset in extract mode and exact equality in root_gc. This is a review-harness correction, not a runner failure.
- Wide division: 1116 B TEXT in both modes. Explicit archive path does not model final SDK ROM selection. Dynamic static: 2497 to 2086 B TEXT, 32 to 28 B BSS. No flag or synchronization change recommended.
- All sixteen reported extraction arrays and nm undefined-symbol arrays are identical between modes, despite retained size and helper definition differences. Undefined-symbol names do not establish retained relocation reachability. R014 host counterexample remains relevant; RISC-V per-relocation evidence not captured in this run.
- All requested helpers defined in applicable links, intentional seed remains unresolved only in guard profiles. No missing runtime provider stubbed.

## 5. Disposition

[Machine-readable measured matrix and derivations](R015-evidence.json). Preserve R014 launch snapshot. Next distinct objective: retain relocation records and classify actual referenced undefined symbols, separate from symbol table entries and archive extraction. No need to repeat successful matrix without new evidence. Actual final SDK map, ROM selection, timing, dynamic allocation, physical validation and independent clean-room admission remain open.

No new OEM decompilation, product application link, device execution, deployment, code transfer, production flag change, standards survey or P0 closure. Independent Clean-Room Firmware remains mandatory.
