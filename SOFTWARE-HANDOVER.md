# THERMION — S20 reproducible local software handover

This is a **non-actuating, unconfigured ESP32-C3 evidence package**, not a
product installer, OTA image, approved distribution or release. No device
write, USB Flasher, external provider, physical/field or product/independent
acceptance is authorized. The historical [Rev715 delivery](SOFTWARE-DELIVERY.md)
remains immutable; use the source/tree and receipt for the exact S20 record,
not historical artifact digests or a floating branch.

## Evidence and support

The exact qualification driver produces `selected-handover-manifest.json`
locally after the two independent clean builds and offline archive recovery.
The verified receipt binds its canonical SHA-256 and exact source/tree.
The manifest lists **all ten** output SHA-256 and sizes (including ELF, MAP,
BIN, partition table, build JSON, partial SPDX, notices and ZIP), compiler,
dependency lock/tree, SDK/container, staged input/configuration and committed
support document identities. It does not contain binary or notice contents.
No evidence archive or binary is uploaded. The record is a technical
self-review, not independent authentication or legal clearance.

Use the [feature guide](spec/SELECTED-APPLICATION-FEATURES.md),
[read-only workspace and troubleshooting guidance](SOFTWARE-DELIVERY.md),
[build/recovery contract](firmware/candidate_signed_exchange/README.md) and
[acceptance matrix](spec/PRODUCT-FIRMWARE-ACCEPTANCE-MATRIX.md).
Read unknown/unavailable/stale literally; nothing here proves a live web
listener, sensor, actuator, Wi-Fi or installed firmware. Legal notice
observations and SPDX cover partial build inputs; unresolved retention
attribution and exact linker-map replay remain open/deferred. Actual legal
disposition, product package, device and release gates remain separate.

## Offline recovery and verification

Obtain the exact source, tree, trusted receipt SHA-256 and canonical manifest
from the verified GitHub record, separately from any untrusted local package.
Keep the receipt and manifest as trusted regular files outside the frozen
checkout. Follow the existing pinned SDK/cache acquisition and
`recover-receipt` commands in SOFTWARE-DELIVERY.md with the **current exact
S20 source**, not its Rev715 identifiers. Use fresh absolute local
workspaces. Initial dependency acquisition is separate from network-disabled
recovery. No device access is needed.

After recovery, verify all ten local outputs, the configuration and published
archive against the manifest/receipt (from the exact source checkout):

```sh
python3 -B firmware/candidate_signed_exchange/selected_handover.py \
  --receipt "$RECEIPT" --expected-receipt-sha256 "$TRUSTED_RECEIPT_SHA256" \
  --manifest "$HANDOVER_MANIFEST" --recovery-workspace "$RECOVERY_WORKSPACE"
```

Without `--recovery-workspace` this checks the record, exact committed
document identities and manifest only, **not local binary bytes**. Local
hash verification is distinct from semantic archive/notice verification in
the pinned SDK; require the successful receipt-bound recovery proof too.
Never bypass a wrong identity, missing member, stale receipt, incomplete
workspace or corrupt output. After process interruption retry in a fresh
workspace; do not overwrite prior verified outputs or reuse orphan files.
Process-interruption handling is not a physical power-loss proof.
