# Rev688: browser projection of selected status

Read-only, host-only qualification fixture. The Linux SDK job captures the
three real Rev687 status projections and passes their original compact JSON
bytes to the loopback server and Chromium. Negative responses are test-only
variants. The selected firmware's immutable static asset, route registration,
transport admission and device/physical gates are unchanged.

The browser validates the exact scoped schema and bounded no-store response,
projects unknown/missing/invalid/stale states without retaining old values,
and cancels superseded or timed-out reads. There are no write controls or
device routes. The observation is mock logical denial, not physical evidence.

Run with Node 22+ and an installed Chromium/Chrome executable:
`CHROME_BIN=/path/to/chrome node test_browser_status.mjs /path/to/exact-sdk-runtime.log`.
The SDK log must contain all three actual projection lines and the exact
SDK projection/runtime success markers. `--model-only` verifies the response
decoder without a browser and is not browser qualification. The CI step
requires actual Chromium and reports individually named cases and payload
SHA-256 values.
