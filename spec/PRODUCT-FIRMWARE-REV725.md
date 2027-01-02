# THERMION — Rev725 / PF-08 S06 boundary admission hardening

Status: **VERIFIED_SCOPED; PAUSED_BY_OWNER**. Exact plan `spec/POST-REV724-EXECUTION-PLAN.json`, S06. Input main `5f93a60f73e761e1622bf67d015040a0578ed294`, prior verified Rev724 source `2ddaf1e47bf49770b60e4da6041013fc611ddf94`.

## Scope and evidence prerequisites

[Scoped preflight](review/POST-REV724-S06-PREFLIGHT.json) reconciles previous exact source/record/main CI, existing feature/decision/safety trace, retained prior provenance, seven security risks, regression floor and promotion procedure. No actual gate, product identity, physical evidence or independent decision is promoted. Only isolated read-only SDK fixture, no external service, real credentials, selected device listener, mutation, writes, physical operation, USB Flasher or release.

## Changes

- Immutable 2,000,000 us accept-time deadline; gateway and SDK request-local sticky monotonic sample tracking. A missing, backwards, elapsed or out-of-budget observation prevents any renewed admission. Test-only faults chosen by the local test harness, never HTTP/peer input.
- SDK records actual posts, sink calls, one-shot replay refusals and successful private replies separately; pre-post, sink-start/sink-end and reply expiry fail closed. Actual owner must remain inhibited and retire.
- Gateway sends bounded 64-byte chunks, checking original budget before and after each write. Bytes accepted by the TLS stack cannot be retracted; an incomplete response is terminal, not retried, and the GET decoder rejects incomplete bodies (HEAD remains bodyless). No hard real-world latency guarantee.
- Preserve 37 prior actual cases; eleven new named cases test stalled handshake, successful mTLS followed by injected exact expiry/missing/rollback, partial response and next fresh connection, and five actual SDK clock/owner/sink boundaries. Test-only injected samples are deterministic; actual withheld handshake waits for server timeout, not a wall-clock performance threshold. Runner scheduling failure remains a failure, no silent weakening or retry to hide it. Case markers and owner post/sink/replay/success plus retirement evidence mandatory.

Related original NR-16-01, NR-18-01/02/03, NET/SEC/TST task crosswalk retained in [candidate receipt](review/CANDIDATE-PRODUCT-SERVICE-BOUNDARY-REV725.json). No actual original task/product acceptance. Local strict C++ 15/15; real local mTLS gateway 6/6 with stub, not actual SDK. Hosted exact 48/48, prior SDK/native/browser/selected C3 evidence required. Stop after Rev725, no S07/Rev726.

## Exact verification

**2027-01-02 — Rev725 / S06 PF-08 VERIFIED_SCOPED; PAUSED_BY_OWNER.** Exact source `827071e880143db8b2bb7c9a4b400fe8edaefdbb` / tree `4f95b7cf376b4c24be4830d63656b877462af70a`: 6/6 workflows and 8/8 exact jobs. Actual mutual TLS and SDK read-only owner 48/48 (all 37 prior plus 11 new boundary cases), post/sink/replay counts 11/11/11, successful private responses 8/28 attempts, 8 retired inhibited owners; invalid/rollback/expiry sticky failure, actual stalled handshake, post-handshake injection, partial response terminal/no retry. SDK 9/9, Moonraker 3/3, native 11,030/11,030; Chromium status 32/32, preferences 20/20, Wi-Fi 23/23, printer 50/50, diagnostic 19/19, maintenance 26/26 and premium UI 12/12. Selected non-actuating C3 695120 B (delta 0 B), generated slot remaining 353456 B; 10/10 clean outputs equal and exact offline recovery; asset 16340/7631 B unchanged. See [verified receipt](review/CANDIDATE-PRODUCT-SERVICE-BOUNDARY-REV725-VERIFIED.json). Actual PF-08 admission remains open; formal product 0/342 and optimization 8/16. No physical/external/device operation, independent/product acceptance, write, USB Flasher or release. Rev725 only; S07/Rev726 not started.
