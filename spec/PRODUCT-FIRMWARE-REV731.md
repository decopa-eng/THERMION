# THERMION — Rev731 / S12 PF-10 local safety and ownership regression

**PENDING_EXACT_CI**. Input main `3b2ff1a7f380685ede7e2ab0c14a308f01f18ca9`; S10 and S11 verified; S03 preflight reconciled. [Candidate receipt](review/CANDIDATE-PRODUCT-LOCAL-SAFETY-REV731.json).

## Software-only scope

The existing non-actuating selected root observes a mock denial, not actual board/output status. The previous native and actual SDK Linux owner fixtures already exercised STOP, stale report refusal, terminal retirement and no automatic rearm. Add one shared test-only four-phase observation inventory: missing, observed mock denial, STOP-invalidated evidence, retired owner. Thirteen checks per native profile and SDK Linux, including the actual mock STOP delivery witness. It reads the existing root's full mock-denial predicate (which requires inhibited gate and no applied mock outputs), without introducing a new provider, mode, permit or production code. It must preserve all earlier negative status/one-use/retirement cases. The SDK runner requires the added exact marker once.

Re-execute existing host-only sensor, safety, gate, chain, mode-chain and local-UI test groups in both exact native sanitizer profiles. Local normal: 1868/1868 across six groups. Local LeakSanitizer unavailable under ptrace; local repeat with LSan disabled: 1868/1868 ASan/UBSan checks; hosted profile unchanged. No changes to original fixture semantics, electrical behavior, configuration or thermal controls.

## Explicit independent evidence trace

[14 SAF rows](review/S12-SAFETY-EVIDENCE-TRACE-REV731.json) retain original stable safety IDs, task IDs and acceptance domain crosswalk; every row names still-required qualified independent evidence and applicable gates. Five automated trace test groups reject missing/duplicate/mismatched IDs, false qualification, missing independent gates and substitution of mock evidence. Existing simulated observations are context only; SAF-013 and SAF-014 have no physical substitute. No gate completion, board-level safety, watchdog timing, independent protection or output observation is inferred.

G-P0-01–05, G-PHYSICAL and G-INDEPENDENT remain OPEN; formal product tasks 0/342 and optimization 8/16. The existing selected C3 artifact is link-only; no actual device, actuation, tuning, flashing/write/OTA, USB Flasher, independent review, product acceptance or release. Stop after verified Rev731; Rev732 not started.
