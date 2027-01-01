# Selected application feature manifest — RM-03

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
and the actual web asset are unchanged, and browser qualification remains synthetic loopback.

Existing requirement trace: THM-NR-20-02/03, THM-NR-21-01/02/04,
THM-NR-23-01/02/03, THM-NR-24-01/02/03 and THM-NR-25-03
([neutral specification](neutral/BEHAVIORAL-SPECIFICATION.md)).
The change is scoped to INT-344-B / WF-12 / WF-15; no original task denominator or
physical/independent/product/release disposition changes. Selected C3 compile/link/fit is
not actual device execution. RM-04 remains separately scoped.
