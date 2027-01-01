# Rev710: exact embedded product UI browser qualification

The loopback fixture serves the selected firmware HTML directly from `firmware/web_ui/assets/index.html`, including its exact inline CSP hashes. Actual SDK Linux projection bytes are used for observed, unavailable and stale inputs; negative variants are test-only. The fixture verifies the responsive product information architecture, explicit unknown/unavailable settings and identity, 25 named cases (including desktop and mobile navigation), and no operational controls or non-GET status requests. It does not register a device listener or establish device/field/product acceptance. The existing separate Rev688 fixture files are retained as historical reference and are not the browser page under test.

Run with Node 22+ and an installed Chromium/Chrome executable:
`CHROME_BIN=/path/to/chrome node test_browser_status.mjs /path/to/exact-sdk-runtime.log`.
The SDK log must contain all three actual projection lines and the exact SDK projection/runtime success markers. `--model-only` is not browser qualification. CI requires actual Chromium and reports named cases and exact asset/payload SHA-256 values.

## Selected software delivery: read-only user journey (Rev715)

Use the actual SDK log from the frozen source identified in the
[delivery guide](../../../../SOFTWARE-DELIVERY.md), not an arbitrary prior
test payload. The test harness opens only its isolated loopback page and
closes it; it is not a device server. Review the Overview, Identity,
Capabilities, Connectivity, History, Diagnostics and Settings surfaces. An
unconfigured provider or missing observation is unavailable, not a zero
measurement; stale/unsupported advisory data is never a control input.
Accepted status is cleared after the bounded eight-second browser-local
display lease, on offline/pagehide/hidden events, or on failed refresh.
Return to the page and use the existing read-only refresh; no polling or
automatic network setup is required. A restored page may show unavailable
until fresh fixture data is accepted. The Settings view is read-only;
non-operational preference persistence elsewhere is a synthetic local
fixture, not selected device storage. The frozen candidate has no selected
external transport, printer provider, device listener or physical control.
Use the actual Chromium result for UX qualification (31 cases at Rev714);
do not substitute model-only output or launch a server on a physical device.
