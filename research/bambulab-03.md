# Bambu Lab stage 03 — readiness semantics, compatibility flags and diagnostic resource cost

Date 2026-12-24. [Pinned source facts and observations](bambulab-03-evidence.json). No primary Breath binary reanalysis, closed networking plugin inspection, printer connection or vendor code copied.

## Significant static finding: readiness elapsed-time sign and unit

In both historical tags v01.10.02.64 and v02.00.00.95 and pinned snapshot 9d78c04efd9d0bb9354c1b7ee547a291c5d9f50e, MachineObject::is_info_ready computes a signed duration in microseconds with last push minus current time and compares it to a positive 15000 constant documented in milliseconds. With the other gates assumed true, any past timestamp satisfies that isolated comparison; a timestamp 15 ms into the future fails. This is a static logic-error candidate reproduced arithmetically, not a demonstrated whole-application bug: other disconnect and version gates may change behavior. No claim of exploitability or vendor issue confirmation. The separate parse_json path updates online/receipt timestamps before payload validation, so receipt is not proof of valid data. Independent design: use monotonic time and same-unit, nonnegative age; distinguish authenticated transport, valid full baseline, accepted observation, per-field age, and connection epoch. No imported code.

## Selected capability flags

Observed 8 model records and selected explicit firmware overrides: X1/X1C AMS humidity changes at 01.01.01.00, MQTT alive flag at 01.05.06.05, tunnel flag at 01.05.06.06; P1P/P1S both MQTT flags at 01.03.50.01; X1E and A-series selected base MQTT flags true. These are desktop compatibility metadata, not actual firmware feature or authorized access guarantees. Config loader accumulates records through reported version; other static helpers use only base. Preserve unknown versus false and don't infer authentication from flags. No generic version rules beyond strict synthetic fixed-width version tests.

## HMS resource inventory

378 files / 214,358,669 bytes: 149 JSON (168,530,806 B), 228 PNG (45,795,466 B), 1 JPG (32,397 B). 9 action JSON files, 9 English dictionaries; 9 model code groups. One Turkish dictionary (331, 1,081,282 B) observed. Three actual JSON files parsed for metadata/shape only; no dictionary text copied or code mapping asserted. Do not embed desktop dictionaries/images in firmware. Keep numeric diagnostics and explicit unknown/stale state locally; optional external localization separated from thermal supervisor. Actual RAM/flash benefit requires target build.

## Independent experiments

69/69 checks passed in connector JS. [Results](bambulab-03-tests.json). Time predicate replay uses vendor constant only as historical comparison; 10/30 synthetic lifecycle units are not production limits. Generated ASCII payloads with irrelevant extension 0–16384 chars: serialized full message 100–16484 bytes, projected JSON 29 bytes; not parser heap measurement or real printer message size. UTF-8 byte counting includes a non-ASCII test. Model does not implement actual MQTT/TLS, duplicate-key rejection, streaming parsing, authentication or heater policy. CI separately verifies identical result.

## Boundaries and next decision

Public source review now covers main high-value protocol/config/lifecycle/diagnostic areas. No supported authorized read-only transport established for owner's physical X1C yet. Actual packet capture and target resource measurements remain open; do not mistake metadata for physical compatibility. No hardware, settings, protection or other firmware project changes. No paid runner.

## Verified public hosted CI
[Run 51466683807](https://github.com/decopa-eng/THERMION/actions/runs/51466683807) succeeded on Ubuntu 24.04 with 221/221 independent synthetic model checks and exact JSON evidence comparison; zero warning lines in job logs. [CI evidence](bambulab-03-ci.json). No physical or network validation.
