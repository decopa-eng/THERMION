# Selected application feature manifest — RM-03 / RM-04 / RM-05

Profile: `non_actuating_unconfigured`; manifest schema 1; selected read-only status schema 1.
The compiled source of truth is [selected_application.hpp](../firmware/candidate_signed_exchange/main/selected_application.hpp).
The actual selected application publishes that manifest once after the successful existing
startup and steady local handoff. A failed or contradictory publication does not demonstrate
availability. Required means a needed software journey, not full product acceptance.

| Feature | Required software journey | Disposition | Admitted surface |
|---|---|---|---|
| Identity | Yes | Selected | THERMION/profile/schema identity; physical device and firmware observations unknown |
| Status | Yes | Selected | Owner-local read-only GET/HEAD, no network route |
| Diagnostics | Yes | Selected | Console, bounded mock observation; unavailable/stale explicit |
| Local presentation | Yes | Selected | Default overview in selected console; four-page navigation in fixture |
| Embedded web | Yes | Selected | Actual static asset in selected image; Chromium loopback fixture |
| Connectivity readiness | Yes | Selected | Read-only unconfigured/unavailable status, not connection |
| Preferences | Yes | Conditional | Provider unavailable in selected application; existing two passive settings in MockConfig fixture only |
| Printer advisory | No | Conditional | No selected provider, no external credentials or peers |
| External transport | No | Gated | No listener, credential or external producer admission |
| Physical input/indicator | No | Gated | Unavailable |
| Device control | No | Gated | Not admitted |
| Flash/OTA | No | Gated | Not admitted |
| USB Flasher | No | Omitted | Owner-excluded |

The selected owner composition and shared application view preserve the same status disposition
for local overview, identity, diagnostics, settings and static preview metadata.
Only observed mock denial permits preview metadata, and stale or never-observed status
does not imply a measurement or a working preview. Invalid status/page refuses projection.
The application model cannot be supplied with a mock persistence port; fixture preference
tests remain separate from actual selected composition. The boot/steady selected status JSON
is unchanged; RM-04 expands the actual web asset with truthful connectivity and printer details. Browser qualification remains synthetic loopback.

Existing requirement trace: THM-NR-20-02/03, THM-NR-21-01/02/04,
THM-NR-23-01/02/03, THM-NR-24-01/02/03 and THM-NR-25-03
([neutral specification](neutral/BEHAVIORAL-SPECIFICATION.md)).
The change is scoped to INT-344-B / WF-12 / WF-15; no original task denominator or
physical/independent/product/release disposition changes. Selected C3 compile/link/fit is
not actual device execution. RM-04 extends only the read-only presentation as specified below.


## RM-04 — Connectivity and optional advisory presentation

The selected application reports Wi-Fi unconfigured, transport/API unavailable,
external trust not admitted, printer unconfigured and advisory unavailable.
Console publication derives the readiness from the same valid selected status;
the actual embedded asset uses its existing schema-1 status and clears the
network/printer details on absent or invalid responses. No new routes or
requests, connection claims, credentials or external listeners are admitted.

The existing isolated synthetic Moonraker fixture is the only advisory provider
in this slice. Its read-only presentation requires explicit configured fixture
model/firmware IDs, matching network/source/session and HTTP lane, validated
activity and progress (integer permille, 0–1000), and local monotonic receipt
age in microseconds (not printer measurement time). Unknown, missing, stale,
invalid and unsupported fields cannot masquerade as measurements; chamber is
unsupported, and loss clears identity and values. The synthetic fixture IDs
are not real printer identity, compatibility, live trust or selected provider
evidence. The view cannot supply control authority. Other protocols remain
optional and unselected. See NR-12-01/02/03, NR-16-01, NR-17-01 and NR-21-02.


## RM-05 — Passive presentation hardening

The real embedded asset clears every accepted status field after an eight-second
browser-local display lifetime, on offline/pagehide, or when the page becomes
hidden; the current request and prior expiry are cancelled together. A hidden
or offline refresh does not issue a request. Manual refresh or a visible
restored page requests the existing read-only status route; no periodic polling.
This lifetime bounds retained UI evidence, not source freshness or device timing.
The optional fixture rejects nonzero field revisions without corresponding
fields, and rejects structurally invalid fields even if the snapshot is already
expired. Valid absent fields remain unavailable and valid expired values are
suppressed. Neither path creates a provider, connection or operational grant.
