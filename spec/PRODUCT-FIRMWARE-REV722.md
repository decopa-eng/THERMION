# Rev722 / PF-07 — Maintenance and offline recovery preparation

**VERIFIED_SCOPED / PAUSED_BY_OWNER** — exact source `0ca035074b6d437ce6085fc792e249ed3e8caa89`, tree `efc708bf7bf1087956c560ec1c397a9478f2d5ca`. [Verified receipt](review/CANDIDATE-PRODUCT-MAINTENANCE-REV722-VERIFIED.json). SDK 17/17, Chromium 26/26, native 11,030/11,030; selected C3 static 695120 B, delta 0 B, remaining 353456 B. Two clean builds 10/10 identical, offline local archive 4042879 B with SHA-256 `30b7a6775a909e25369baeb3db07f6b0b3d742638476a05335ea429258a6e4c2`. Rev721 and Rev722 completed within scoped evidence; no Rev723 authorized.

**Scope:** existing original software owners, isolated SDK Linux and Chromium fixture; no physical device, installed image assertion, credentials, update provider or write authority.

## User-facing lifecycle

One read-only maintenance view distinguishes unavailable/refused, previously verified transfer with a held software lease, draining and drained release, normal lease release, exact synthetic selection, pending candidate boot, rejected candidate boot, confirmation and observed predecessor recovery. The actual ConfiguredUpdateOwner, UpdateRequestOwner, MaintenanceSession, FlashLeaseOwner, FlashCompletionWitness and MaintenanceStatusReader are used within an isolated software harness. Injected transfer/boot/selection evidence is synthetic; it is not evidence that a real archive was staged on a device, actual secure boot is enabled, a slot was selected, or a physical rollback occurred. Unknown or inconsistent identity clears step indicators. Duplicate requests, corrupt, incompatible and unauthorized transfer witnesses, revocation and clock loss do not grant any operation. The page has GET-only refresh; no file upload or mutation endpoint.

## Offline service handover (no installation)

Use the existing exact receipt-bound tooling instead of introducing a second verifier. Obtain the exact verified receipt for this revision and its SHA-256 via a trusted independent channel. A digest derived from an untrusted receipt or neighboring file is not an independent trust anchor. Use an exact source checkout matching the receipt's tested_commit/tree. Preserve a trusted, pre-provisioned pinned toolchain/container and exact resolved dependency cache; recovery is offline and refuses missing inputs or nonempty output directories. For a local archive and optional notice sidecar:

```sh
python3 -B firmware/candidate_signed_exchange/selected_receipt.py \
  --receipt "$RECEIPT" --expected-receipt-sha256 "$TRUSTED_RECEIPT_SHA256" \
  --archive "$LOCAL_ARCHIVE"
```

When a notice sidecar is available, add `--notices "$LOCAL_NOTICES"`. If an archive is absent, recover exact bytes using the original trusted dependency project/cache and a new workspace, with the existing public CLI:

```sh
python3 -B firmware/candidate_signed_exchange/selected_build.py recover-receipt \
  --receipt "$RECEIPT" --expected-receipt-sha256 "$TRUSTED_RECEIPT_SHA256" \
  --dependency-project "$CACHE" --workspace "$NEW_WORKSPACE"
```

Verify the recovered ZIP again with the first command using its explicit local path. Exact expected archive, application, ELF, generated partition table, dependency inventory, partial SPDX and observed license-notice identities are recorded in the verified receipt. Keep the source and receipt together with their verified identifiers. A mismatch, corrupt archive, wrong scope, missing cache, ambiguous identity or failed verifier is a stop condition; retain original evidence, do not substitute another source/image, bypass verification, or infer installation compatibility. This is a local quarantined evidence archive, not an uploaded firmware binary, OTA distribution, manufacturer-equivalent image or release. See [existing recovery documentation](../firmware/candidate_signed_exchange/README.md) for environment prerequisites and existing commands. No flash, reboot, boot selection, eFuse, erase, physical acceptance or USB Flasher task is included.

## Original task crosswalk (product tasks remain open)

| Task | Objective | Scoped disposition |
|---|---|---|
| THM-WP-SDK-09 | Bootloader configuration | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-SDK-10 | Flash partition design | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-01 | Independent OTA architecture | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-02 | Image identity and integrity | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-03 | Target compatibility | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-04 | Active/inactive slots | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-05 | Progress reporting | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-06 | Rollback | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-07 | Boot verification | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-08 | Power interruption scenarios | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-09 | Reject unauthorized/incompatible images | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-10 | Safe thermal state during update | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-11 | Update history | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-OTA-12 | Repeated/stale update command handling | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-SEC-10 | Secure Boot and Flash Encryption product policy | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |
| THM-WP-TST-09 | OTA tests | Original lifecycle/receipt recovery or static evidence retained; actual qualified compatible product/admission/installation and acceptance remain separately gated |

PF-09, PF-13 and PF-14 physical/update/production admission remain separate; no product task accepted or release authorized. PF-16 is selection-driven only. Formal product task progress remains 0/342; scoped software evidence is not a substitute for independent or physical qualification.
