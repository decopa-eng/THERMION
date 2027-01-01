# Rev720 / PF-05 — read-only printer advisory experience

Input main `e2c7052eff126ce7a707adf5657d8fd161f3db6b`; [candidate](review/CANDIDATE-PRODUCT-PRINTER-REV720.json). **VERIFIED_SCOPED** ([exact receipt](review/CANDIDATE-PRODUCT-PRINTER-REV720-VERIFIED.json)) — projection 12/12, SDK four provider journeys 41/41, Chromium 50/50, native 5515/5515 per profile, C3 link-only 695120 B. No product acceptance.

## Root cause and implementation

Previously only the explicit synthetic Moonraker fixture projection exposed identity and local receipt age; the actual candidate view correctly removed expired values AND revisions, so absence alone could not distinguish previously observed expired data from missing data. Existing owner semantics remain intact. A provider-neutral, bounded presentation binds the exact configured synthetic source, lane, network and session. It retains only original receipt tick and revision (not activity/progress value), rejects regressing or contradictory stamps, malformed source/field identity and unexpected chamber fields; it never resurrects expired values. An empty/retired owner result clears metadata and permanently retires that presentation; a new explicit session requires a fresh presentation. A current unknown is distinct from unavailable and stale.

Actual original CandidateApplication/CandidatePrinter and NetworkStatusOwner with SDK Linux notification owner, selected local dashboard and caller-owned generated frames (no actual printer, device or radio). Each root selects one family separately, no automatic fallback. Each journey covers waiting, current, duplicate/foreign/lane refusal without fresh receipt, accepted missing progress (unknown), real monotonic expiry, new observation with explicit zero, network loss, late old session refusal, explicitly started newer link/session, invalid/out-of-order frame retirement. Local dashboard remains enabled and values match passive projection; STOP asserted, no thermal output or service admission. Refusal/error is not an observation. Existing actual SDK PrusaLink/Moonraker isolated TLS transport cases remain regression tests; new Bambu and Snapmaker frames traverse their original ingress owners, **not** live broker or remote HTTP transport.

The isolated read-only Chromium page presents exact SDK-generated snapshots, profile/dialect/fixture IDs and units, stale/missing/error, unsupported chamber, local continuity and trust denial. It validates canonical JSON, field/current-age semantics, fixture profile and bounds; clears previous data on missing, malformed, contradictory, foreign, duplicate-key or oversized input. No mutation route, external peer, credential, product listener or selected embedded asset change.

## Proposed conditional compatibility matrix (fixture dialects only)

| Provider | Explicit generated fixture selection | Activity and progress semantics | Unselected/unsupported or remaining gates |
|---|---|---|---|
| Bambu | Synthetic model/firmware IDs 101/201; exact QoS0 MQTT device/FIXTURE1/report, push_status | RUNNING/PAUSE active print state, integer percent ×10 to permille; missing progress unknown | No actual serial/model/firmware, broker, auth or discovery. QoS0 fixture receipt/operation ordering not vendor-side chronology. |
| Klipper / Moonraker | 102/202; closed selected-field query response, ready webhook and print_stats, monotonic eventtime | Printing/paused activity; virtual_sdcard file-position fraction ×1000 (rounded) | Actual model/firmware not inferred, no external peer. Older eventtime rejected. |
| PrusaLink | 103/203; status response and explicit printer.state | Active job percent ×10 (rounded); missing job progress unknown, health denial does not imply idle | Actual firmware/API compatibility and authentication not proven. No vendor timestamp ordering inferred. |
| Snapmaker | 104/204; locally assumed legacy printing-only profile, matching RUNNING + Printing | Fraction ×1000 (rounded); generic machine state alone is not print state; null/absent unknown | Unconfirmed profile refused by root; no laser/CNC inference, no token or network request. |

Fixture model/firmware IDs are local configuration references, **not** real printer identities or capability claims. All four have software fixture evidence on verification, none is an admitted product provider; actual approved family/model/firmware/dialect, transport/trust and credentials require PF-08/PF-11 and owner decisions. Chamber is unsupported for all four; printer advisory never grants start, thermal authority, mode or safety clearance. Real receipt chronology is local monotonic time; no synchronized printer measurement timestamp inferred. No actual peer, network listener, device operation, firmware writes, USB Flasher, independent/product acceptance or release.

## Original task crosswalk (product tasks remain open)

| Task | Objective | Scoped disposition |
|---|---|---|
| THM-WP-INT-01 | Common adapter architecture | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-02 | Bambu Lab adapter | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-03 | Klipper/Moonraker adapter | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-04 | Snapmaker adapter | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-05 | Prusa adapter | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-06 | Model/firmware identification | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-07 | Print-state recognition | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-08 | Temperature acquisition | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-09 | Freshness and validity | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-10 | Printer-associated policy | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
| THM-WP-INT-11 | Model compatibility matrix | Existing original owners and explicitly provisional generated fixture dialects; actual applicable product evidence remains required |
