# Stage 89 — MQTT TLS verification configuration and certificate-bundle attachment

Agent 00 / 2026-12-24. Official 04.00.00.02 image pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](mqtt-tls-verification-evidence.json). Extends Stages 33, 38, 84–86. Selected static behavior only. No vendor implementation, binary bytes, disassembly, hostnames, credential values or trust-anchor contents distributed.

## THM-NET-027A — Separate transport and broker-verification domains

The two selected MQTT constructors initialize their configuration prefixes to zero and select transport enum 2, consistent with MQTT over TLS in the [pinned SDK header](https://github.com/espressif/esp-mqtt/blob/cac1552e62b0474c162547b7cce345d7cd1aecfe/include/mqtt_client.h#L128-L132). The header's verification subrecord begins at offset 20 in the RV32 layout. The selected Bambu construction has no direct SP-relative write overlapping this subrecord after initialization; the selected cloud construction has one, a callback at offset 24. Neither selected construction writes the skip-name-check byte in that window. This is a bounded construction inventory, not a guarantee of all later configuration state, transport selection after URI processing, server verification or authentication outcome. No identity or credential contents examined.

## THM-NET-028A — Certificate bundle callback provenance

The selected cloud callback address resolves to a routine checking a cached bundle pointer, conditionally initializing the bundle, checking initialization result, then installing a CA-chain candidate and certificate verification callback on nonnull configuration. This agrees structurally with [esp_crt_bundle_attach](https://github.com/espressif/esp-idf/blob/v5.3.3/components/mbedtls/esp_crt_bundle/esp_crt_bundle.c#L201-L224). The selected MQTT configuration consumer copies the global CA flag, callback, CA pointer/length, PSK pointer, skip-name flag and expected-name pointer into distinct internal fields. The routine is identified by public SDK contract correlation, not a recovered OEM symbol. No embedded trust-anchor data or callback internals extracted. No proof of actual certificate chain acceptance or rejection.

## THM-NET-029A — Fail-closed verification and independent acceptance

The public ESP-TLS [client setup contract](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp-tls/esp_tls_mbedtls.c#L681-L790) distinguishes expected hostname, certificate bundle, global CA, explicit CA, PSK and optional resumed session. The public missing-verification branch depends on a compile-time option; the corresponding [Kconfig](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp-tls/Kconfig#L84-L98) identifies the insecure-mode dependency. No actual OEM setting or runtime fallback established. TLS transport alone is not authenticated identity, and neither a successful subscription nor a current socket establishes source data authority.

Independent review requirements: explicit peer trust policy, verified identity, protected credentials, no silent verification downgrade, independent authorization for control actions, and distinct current-session and per-field validity. Validate intended trust, wrong peer, expired or invalid certificate, unavailable trust material, callback failure and reconnect with revoked identity on isolated synthetic peers. Do not adopt the vendor's observed trust configuration. No network tests, credentials, actual TLS verification outcome, hardware operation, production code or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host replay checks five selected groups. CI separately recorded.

**CI execution follow-up:** [run 51553884084](https://github.com/decopa-eng/THERMION/actions/runs/51553884084), job 159332240435, exact commit 3a5aad0d35267a82d3769cc3e35edc98fc135629. Success; 5/5 new selected static groups and all 45 prior PASS summary lines verified. [CI result](agent00-stage89-ci-result.json). No actual TLS peer authentication measured.
