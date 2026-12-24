# THERMION — Agent 98 R057 | Final transition recheck and upstream VFS ownership follow-up

**Date:** 2026-12-24  
**Pinned THERMION baseline:** 72af97a691ca18fbc646c18f131e753a1383b9ba  
**Status:** SPECIFIC SOURCE FOLLOW-UP COMPLETE / PRODUCT EVIDENCE BLOCKED

## 1. Admission recheck

R056 closed the bounded desk/static phase. A fresh recursive repository tree and branch-list inspection establishes that the current baseline remains research-only: main is the only returned branch, the tree is not truncated, and no root-level independent product build tree or new qualifying linked/runtime receipt is evident. The fixed progress index remains 8/16 (50%); all eight desk/static checkpoints are evidenced. No repeated benchmark can substitute for the eight remaining product checkpoints.

## 2. Specific outstanding source concern

R054-FIND-001 and R055 identified a possible ownership omission in the mixed VFS select path when a later allocation fails after creating a locally owned semaphore. This round performs a targeted upstream source-history comparison rather than repeating the abstract model. Nine path-specific commits were returned by the GitHub default-branch history query; the latest returned path commit is dated 2026-12-16. This does not establish the latest SDK release.

| Source snapshot | Local creation line | Later allocation line | Failure return line | Explicit local release in that failure branch |
|---|---:|---:|---:|---|
| [4814f062833a](https://github.com/espressif/esp-idf/blob/4814f062833a8fbb7e290f319e7410a9f6dd6be6/components/vfs/vfs_calls.c#L622-L636) | 622 | 630 | 636 | Not present |
| [051e4c4eb203](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs_calls.c#L638-L652) | 638 | 646 | 652 | Not present |
| [12b3828f266f](https://github.com/espressif/esp-idf/blob/12b3828f266f2795727cac57ddfeb5e142ebd4ce/components/vfs/vfs_calls.c#L633-L645) | 633 | 640 | 645 | Not present |

All three inspected revisions contain the relevant ownership pattern. In the newer path revision, the early return uses the [error-return macro](https://github.com/espressif/esp-idf/blob/12b3828f266f2795727cac57ddfeb5e142ebd4ce/components/vfs/private_include/esp_vfs_utils.h#L12-L16); its definition sets errno and returns, without resource cleanup. The initial direct-return line finder did not handle this macro; full-source readback corrected the line before the evidence record was written. The normal/later error paths contain explicit local release. This is static corroboration across three snapshots, not proof of runtime leakage, all-version coverage, or product reachability. No upstream issue was submitted and no SDK implementation was patched.

## 3. Existing upstream test screen

The pinned SDK contains VFS test apps for UART and socket select/poll, concurrent calls, concurrent mount, timeout and eventfd behavior. Three files were read and screened; 24 named cases were identified, with no explicit allocation-failure case found by the selected name/keyword screen.

- [components/vfs/test_apps/main/test_vfs_select.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/test_apps/main/test_vfs_select.c) — e54d91547b58182a6a401777ab89876c8a40db81; named case lines 244, 319, 387, 489, 551, 612, 639, 682, 726, 778, 809
- [components/vfs/test_apps/main/test_vfs_lwip.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/test_apps/main/test_vfs_lwip.c) — d496648d83b3bc615b833761e4b2d825b3446cc1; named case lines 15
- [components/vfs/test_apps/main/test_vfs_eventfd.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/test_apps/main/test_vfs_eventfd.c) — 7ff417cf3cc4bd3d54947a43412a73efc3e8da9a; named case lines 15, 29, 44, 62, 77, 92, 114, 167, 222, 278, 326, 378

This does not prove absence of fault-injection coverage in other files or differently named tests. None of the test apps were executed. The existing R055 ownership witness remains abstract.

## 4. Final admission boundary

Keep R054-FIND-001 within RAM-04. When an independently admitted target profile exists and the mixed-select path is relevant, use an isolated, controlled allocator-failure test to verify owned/borrowed semaphore accounting, returned status, descriptor and callback cleanup, and resource recovery; distinguish failure before resource acquisition from failure afterward. No actual injection, leak measurement, exploit test or hardware access was performed. No automatic change to VFS settings or SDK version is justified.

No further generic desk iteration is required absent a concrete decision or new qualifying evidence. The eight open checkpoints remain exactly FW-03/04, RAM-03/04, CPU-03/04 and WIFI-03/04. The controlling P0 gates, all draft safety requirements, independent clean-room admission, product build and hardware authorization are unchanged. No production savings claimed. See [R056 closeout](R056-optimization-closeout.md), [fixed progress index](OPTIMIZATION-PROGRESS.md), and [R057 structured evidence](R057-transition-evidence.json). Independent Clean-Room Firmware mandatory.
