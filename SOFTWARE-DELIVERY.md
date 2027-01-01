# THERMION — RM-06 offline software-ready delivery

**Scope:** selected `non_actuating_unconfigured` software candidate only.
The frozen identity and actual qualification are recorded in
`spec/review/SOFTWARE-DELIVERY-REV715.json` after successful exact CI.
The manifest pins the source commit/tree, verified receipt and SHA-256,
SDK/dependency identity, package/member and separate notice evidence.
The GitHub source and records constitute delivery; no binary or notice
archive upload, device installation, release, or product acceptance is made.

## User guide

The [feature manifest](spec/SELECTED-APPLICATION-FEATURES.md) identifies
the 13 selected, conditional, omitted and gated capabilities.

- Use the read-only browser workspace for Overview, Identity, capabilities,
  connectivity, history, diagnostics and settings information. The embedded
  asset is qualified with SDK loopback payloads by the
  [browser fixture](firmware/candidate_signed_exchange/tls_linux/browser_fixture/README.md);
  it is **not** a deployed device web service.
- Read unknown, unavailable and stale states literally. Missing measurements
  are not zeros; a browser display lease is not measurement freshness.
  Offline, hidden or expired views clear previous observations; restore
  the page and request the existing read-only refresh. No polling.
- The selected console emits status/identity and default overview after
  successful selected startup; the four-page navigation and two passive
  preference persistence outcomes are exercised in the synthetic local
  fixture only. No physical display/input or selected persistent provider
  is qualified. A missing printer provider/trust is unavailable, not a
  live connection; Moonraker is a synthetic read-only advisory trial only.

## Exact source and local evidence recovery

Use a trusted Linux/POSIX local host, Python 3, Git, a local Docker daemon
and trusted absolute paths outside the checkout. The
[existing build/recovery contract](firmware/candidate_signed_exchange/README.md)
is authoritative for cache and pinned SDK prerequisites. Obtain the frozen
source and receipt SHA separately from the trusted GitHub delivery record.
Validate source/tree against that record, not a floating branch head.
Copy the exact verified receipt from the evidence commit to a trusted
regular file outside the frozen source checkout. In the shell below,
set SOURCE, TREE, RECEIPT and TRUSTED_RECEIPT_SHA256 from that record;
CACHE_WORKSPACE and RECOVERY_WORKSPACE must be fresh absolute paths.

```sh
git worktree add --detach "$FROZEN_CHECKOUT" "$SOURCE"
cd "$FROZEN_CHECKOUT"
test "$(git rev-parse HEAD)" = "$SOURCE"
test "$(git rev-parse 'HEAD^{tree}')" = "$TREE"
python3 -B firmware/candidate_signed_exchange/selected_receipt.py \
  --receipt "$RECEIPT" --expected-receipt-sha256 "$TRUSTED_RECEIPT_SHA256"
```

A successful receipt inspection binds the identity and exact CI evidence,
not archive bytes or independent authenticity. If the pinned SDK image
and exact cache have not already been prepared locally, the **separate
initial acquisition** step needs access to those pinned dependencies:

```sh
python3 -B firmware/candidate_signed_exchange/selected_build.py prepare \
  --expected-source "$SOURCE" --workspace "$CACHE_WORKSPACE"
```

With the prepared local image and cache, run the existing **offline**
receipt-bound recovery (no device interaction or network acquisition):

```sh
python3 -B firmware/candidate_signed_exchange/selected_build.py recover-receipt \
  --receipt "$RECEIPT" --expected-receipt-sha256 "$TRUSTED_RECEIPT_SHA256" \
  --dependency-project "$CACHE_WORKSPACE/resolver/firmware/candidate_signed_exchange" \
  --workspace "$RECOVERY_WORKSPACE"
```

The resulting local evidence archive is
`$RECOVERY_WORKSPACE/selected-quarantine-evidence.zip`. The separately
observed license-file sidecar is retained under the private selected build
directory as `selected-observed-license-notices.json`. Use
`THERMION_SELECTED_RECEIPT_RECOVERY` with `archive_verified:true` and
`notices_verified:true` as successful local recovery evidence, and compare
the archive/sidecar SHA-256 to the delivery record. The verifier can also
inspect existing local bytes with `--archive` and `--notices` in the pinned
SDK Python environment (see the existing recovery contract).
The archive is quarantine evidence only, not a deployable product package.

## Troubleshooting

| Symptom | Safe disposition |
|---|---|
| Receipt digest/source/tree mismatch or unexpected CI grouping | Stop; obtain exact trusted identifiers and receipt again. Never bypass a failed check. |
| Cache or pinned SDK image unavailable | Keep recovery offline; prepare separately on a trusted host with permitted dependency acquisition, then retry in a fresh path. |
| Archive/notice identity, semantic or observation mismatch | Reject output; retain logs locally, inspect source/cache identities; do not use partial output or replace a prior verified archive. |
| Browser status unavailable, offline or stale | Review the fixture log and restore/read-only refresh; do not assume physical state or enable a listener, transport or control. |
| Actual setup or device action needed | Stop at the relevant separate owner/safety gate. This delivery does not authorize device, field, installation or release operations. |

## Outstanding work and authority

See the [roadmap](PRODUCT-SOFTWARE-ROADMAP.md), live
[project index](CURRENT-PROJECT.json), and [backlog](DEVELOPMENT-BACKLOG.md).
RM-01–06 close only the scoped software-ready candidate; no original
formal product task or acceptance is closed by this delivery. Preserve
all five physical P0 gates and separate qualified specialist review and
physical authorization. Actual board/radio/field compatibility,
selected persistent provider, authenticated external transport/credentials
and selected optional printer provider require separate scope/admission.
Unselected BLE/HA/provider extensions are not automatically required.
Observed license bytes and partial SPDX are not legal conclusions or
complete attribution; 25 unresolved LOAD archives and exact linker-map
replay remain deferred, not waived. Optimization evidence is not physical
measurement. Device flash/OTA/eFuse, USB Flasher, and release/distribution
are excluded or gated. Technical self-review is source-exposed, never
independent acceptance. No next roadmap software revision is automatic
after verified RM-06; new work requires explicit owner scope.
