# THERMION — Rev730 / S11 PF-09 offline boot and recovery evidence prerequisites

**PENDING_EXACT_CI**. Input main `660086850643b5af6900c3297eec8d60a3a78eb6`; S10 verified. [Candidate receipt](review/CANDIDATE-PRODUCT-OFFLINE-RECOVERY-REV730.json).

## Existing evidence and concrete change

The existing selected app receipt verifier binds exact source/CI, quarantined image and recovery archive but its anchor does not expose a partition/board/boot/local identity prerequisite correlation. The new offline check consumes the same trusted receipt byte snapshot, cross-binds generated app identity to the package and image descriptor, and cross-binds the generated partition-table digest and size to both clean build observations. It requires separately supplied expected board variant and hardware revision, expected boot generation, a complete read-only record with exact matching source/image/partition/receipt identities, mutually consistent boot/local identity and qualified-evidence document references. Incomplete, contradictory, future or expired metadata is refused.

A structurally consistent generated record is not authentic device evidence. The returned state explicitly leaves installed image null; actual board, boot, security or recovery verification false. The existing maintenance fixture remains read-only and synthetic. No firmware deployment, provider, hardware I/O or security-state change.

## G-P0-05 conditional evidence checklist (all qualified items OPEN)

| Evidence item | Offline scope | Remaining qualified evidence |
|---|---|---|
| Selected exact image and generated partition table | Digest-bound receipt, exact package and two clean build observations; capacity only | Board-bound actual installed image and actual partition identity; no inference |
| Board and local identity | Explicit consistent synthetic identifiers and reference records | Independently qualified board/variant, boot generation and local read-only identity |
| Boot and security | Required matching reference identities; metadata only | Qualified bootloader, secure boot and security-state evidence with explicit unknown/conflict handling |
| Recovery/rollback | Retain historical offline archive recovery and synthetic maintenance refusal/regressions | Independently reviewed recovery/rollback evidence for actual selected hardware; no physical procedure in this scope |
| P0 disposition | G-P0-05 OPEN_NOT_AUTHORIZED | Qualified specialist evidence and separate acceptance; no operational authorization |

Formal product tasks remain 0/342, optimization 8/16 and all five physical P0 gates unverified. No USB Flasher, real device write, flash, OTA, eFuse action, physical operation, independent/product acceptance or release.

## Local focused verification

Four Python test groups cover the exact historical Rev728 receipt, source/image/partition/reference identity mutations, missing and expired metadata, conflicting boot and local records, and no inferred installed state. Exact CI on the S11 candidate commit will be required; Rev731 is not authorized.
