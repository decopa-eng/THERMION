# Rev716 / PF-01 — scoped product-facing UI and PF-00 selection proposal

Baseline plan commit `2b4344a6365b0bef8b3ce42c765ae7d04943aa52`; [exact roadmap](../PRODUCT-FIRMWARE-ROADMAP.md), [candidate receipt](review/CANDIDATE-PRODUCT-UI-REV716.json). **VERIFIED_SCOPED** ([exact verified receipt](review/CANDIDATE-PRODUCT-UI-REV716-VERIFIED.json)); no product admission. SDK owner reads: 28; Chromium: 32/32; asset raw/gzip: 16340/7035 B.

## PF-00 — proposed composition (not an admitted configuration)

The current selected `non_actuating_unconfigured` root remains immutable: MockBoard/MockHal, unconfigured storage/trust/radio/maintenance, no real provider, no listener. The SDK-hosted fixture obtains actual local-owner read-only outcomes; its loopback HTTP harness is not device HTTP. The proposal for later product composition requires explicit board/sensor/safety, persistence, transport and provider qualification before actual use. No provider or operational values selected. Scope for every original feature, keeping the approved draft decision routes:

| Feature | Proposed applicability (plan 01) | Packet | Rev716 admission |
| --- | --- | --- | --- |
| CORE | REQUIRED_PRODUCT_DESIGN | PF-11 | Not admitted |
| MODES | PLANNED_REVIEW_REQUIRED | PF-10 | Not admitted |
| RADIO | PLANNED_REVIEW_REQUIRED | PF-04 | Not admitted |
| WEB | PLANNED_REVIEW_REQUIRED | PF-01 | Embedded read-only UI, SDK fixture only |
| PRINTER-BAMBU | CONDITIONAL_PROVIDER | PF-05 | Not admitted |
| PRINTER-KLIPPER | CONDITIONAL_PROVIDER | PF-05 | Not admitted |
| PRINTER-SNAPMAKER | CONDITIONAL_PROVIDER | PF-05 | Not admitted |
| PRINTER-PRUSA | CONDITIONAL_PROVIDER | PF-05 | Not admitted |
| NET-TRANSPORT | CONDITIONAL_SELECTION | PF-03 | Not admitted |
| BLE | CONDITIONAL_SELECTION | PF-16 | Not admitted |
| FAN-VARIABLE | CONDITIONAL_HARDWARE | PF-10 | Not admitted |
| AUTO-MATERIAL | UNSELECTED | PF-16 | Not admitted |
| HA | UNSELECTED | PF-16 | Not admitted |
| PEER | FUTURE_NOT_ADMITTED | PF-16 | Not admitted |
| SAFETY-MCU | FUTURE_NOT_ADMITTED | PF-16 | Not admitted |
| DEVBOARD | CONDITIONAL_SELECTION | PF-16 | Not admitted |
| OTA-USB | PLANNED_REVIEW_REQUIRED_SUBSCOPE | PF-07 | Not admitted |
| POST-PRINT-HEAT | UNSELECTED | PF-16 | Not admitted |

## PF-01 acceptance boundaries

- Actual packaged HTML uses exact approved original emblem crop; [derivation](../assets/branding/embedded-emblem-rev716.json). No raw/gzip limit increase. Native and C3 link remain exact-source gates.
- The only active status interaction is read-only refresh: browser GET to loopback fixture, per-request fresh Linux SDK owner grant/turn/synchronous sink, replay refused, local overview/settings parity. All fixture responses are explicitly simulated dispositions, not measurements. Keyboard and responsive layout, errors/cache/loss/stale and history are checked by actual Chromium. No target listener.
- Status schema 1 remains byte-compatible. History holds only up to three response categories in browser-session memory, never actual temperature, durable settings or fault journal. Unavailable control/temperature chart/provisioning/printer/maintenance actions are shown as unavailable, with no active write controls. PF-02 owns persistence.
- Asset packing and owner read are separate; the compiled gzip is served verbatim by test harness. Hosted source CI must verify actual browser/SDK and exact C3 link/fit. No physical, field, flash, USB Flasher, release or independent/product admission.

## Original task crosswalk (no product task closed)

| Task | Title | Scoped Rev716 disposition |
| --- | --- | --- |
| THM-WP-FWO-09 | Compress web assets | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-01 | Import approved original logo | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-02 | Palette and design system | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-03 | Responsive web interface | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-04 | Main dashboard | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-05 | Live temperature charts | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-06 | Setpoint control | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-07 | Fan panel | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-08 | Mode selector | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-09 | Printer connection screen | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-10 | Wi-Fi settings | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-11 | Drying and timer screen | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-12 | System information | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-13 | RAM CPU Wi-Fi diagnostics | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-14 | Fault and safety notifications | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-15 | Firmware update screen | Truthful unavailable/partial presentation; actual data/control/service and final acceptance remain open |
| THM-WP-UI-16 | Mobile compatibility | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-17 | Accessibility and small screens | Scoped fixture evidence verified; final product remains open |
| THM-WP-UI-18 | Web asset resource optimization | Scoped fixture evidence verified; final product remains open |
| THM-WP-LOC-06 | Local/web synchronization | Scoped fixture evidence verified; final product remains open |
