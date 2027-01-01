# Rev710: exact embedded product UI browser qualification

The loopback fixture serves the selected firmware HTML directly from `firmware/web_ui/assets/index.html`, including its exact inline CSP hashes. Actual SDK Linux projection bytes are used for observed, unavailable and stale inputs; negative variants are test-only. The fixture verifies the responsive product information architecture, explicit unknown/unavailable settings and identity, 25 named cases (including desktop and mobile navigation), and no operational controls or non-GET status requests. It does not register a device listener or establish device/field/product acceptance. The existing separate Rev688 fixture files are retained as historical reference and are not the browser page under test.

Run with Node 22+ and an installed Chromium/Chrome executable:
`CHROME_BIN=/path/to/chrome node test_browser_status.mjs /path/to/exact-sdk-runtime.log`.
The SDK log must contain all three actual projection lines and the exact SDK projection/runtime success markers. `--model-only` is not browser qualification. CI requires actual Chromium and reports named cases and exact asset/payload SHA-256 values.
