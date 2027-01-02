# THERMION — Rev730 / S11 PF-09 offline boot and recovery evidence prerequisites

**VERIFIED_SCOPED**. Input main `660086850643b5af6900c3297eec8d60a3a78eb6`; S10 verified. [Candidate receipt](review/CANDIDATE-PRODUCT-OFFLINE-RECOVERY-REV730.json).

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

Four Python test groups cover the exact historical Rev728 receipt, source/image/partition/reference identity mutations, missing and expired metadata, conflicting boot and local records, and no inferred installed state. Exact CI on the S11 candidate commit passed; Rev731 is not authorized.

**2027-01-02 — Rev730 / S11 PF-09 VERIFIED_SCOPED.** Exact source `599b6324e3d8b7ec72cedbeabb81a6ce8f01adf1` / tree `4fe3f4d4dffa1f4588ac7894ac4c9d4404dee869`, 6/6 workflows and 8/8 exact checkout jobs. Native 5515/5515 each plus board/sensor 33/33 each and SDK 33/33; SDK TLS 9/9, printer 57/57 and Chromium 70/70, Wi-Fi 25/25 and Chromium 34/34, API 68/68, maintenance 17/17, Chromium 26/26. Selected C3 non-actuating link only 695216 B; 10/10 clean outputs equal. [Verified receipt](review/CANDIDATE-PRODUCT-OFFLINE-RECOVERY-REV730-VERIFIED.json), [scope](spec/PRODUCT-FIRMWARE-REV730.md). PAUSED_BY_OWNER after verified Rev730 S11 / PF-09; next S12 / proposed Rev731 only on explicit resume. No actual qualified board, physical, device write, independent or product acceptance or release.

Rev729 main/record re-confirmation: 10/10 workflows, 12/12 exact checkout jobs. Rev730 new offline recovery test marker: 4/4 PASS. Owner stop is effective; no Rev731 started.
