# Rev718 / PF-03 — versioned read-only application API and isolated secure service

Input main `e731d8d254610df47e917bf726917e718e05b727`; [candidate](review/CANDIDATE-PRODUCT-API-REV718.json). **VERIFIED_SCOPED** ([exact verified receipt](review/CANDIDATE-PRODUCT-API-REV718-VERIFIED.json)) — no product acceptance. Exact SDK API 32/32, SDK TLS 9/9, native 5515/5515 per profile, browser status 32/32, preference 20/20; selected C3 link-only 695120 B.

## Exact scope and API contract

- Actual ESP-IDF Linux selected root startup-to-steady owner handoff, one serialized SDK owner per synthetic boot process. Existing selected status parser method contract and synchronous one-shot owner sink supply the real status JSON; no duplicated physical measurement model.
- `GET /api/v1/capabilities` and `HEAD /api/v1/capabilities`: schema 1, scope isolated_sdk_linux, generated per-process fixture boot ID and observed startup sequence 1, configured generation **null** / unavailable, read-only routes and no product listener, mutation or physical acceptance.
- `GET /api/v1/status` and `HEAD /api/v1/status`: canonical Host thermion.local and exact quoted If-Match value `<fixture_id>-config-unavailable`. Identical schema/boot/config envelope plus borrowed selected status rendered during its exact owner turn. HEAD returns the GET representation length without transmitting the body. Cache-Control no-store; status returns null temperature, unobserved outputs, unconfigured Wi-Fi and API/transport unavailable. Actual mock STOP invalidates prior thermal witness; same boot/config identity, stale state. Restart changes fixture ID, previous identity denied.
- 192-byte request limit plus overflow detection. One canonical uppercase method, exact version/route/host, exact status precondition; malformed/extra headers, body, query, same-buffer pipelining, wrong version/config refused (400); unsupported canonical methods (405); stale fixture (412); overflow (413); unauthorized (403). One HTTP response per TLS connection; **no** second dispatch for delayed pipelined data. No operational command routing. Identity is synthetic fixture provenance, not a device or authenticated product configuration.
- Host-only test gateway binds a fresh ephemeral IPv4 127.0.0.1 listener, admits one active connection with bounded TLS handshake/intake and a pinned ephemeral client certificate (mutual verification of client CA and server CA/name); scoped leaf denial and failed trust have no SDK handoff. Private inherited process pipes reach the actual SDK Linux owner, never another listening socket. Bounded read and response buffers, one-shot owner proof/replay refusal, no retry; interrupted intake, queued connection, injected pre-dispatch allocation failure and process/owner release tested. No credential or device data in logs/responses. Local test-only STOP/quit frames are not HTTP routes.
- New gateway uses host Python/OpenSSL TLS, **not** an ESP-TLS server or target listener. Existing SDK TLS client and isolated signed exchange remain distinct actual exact-CI regressions, not claims that those protocols were installed as the versioned service. The selected C3 app is linked only; new Linux fixture code is not compiled/retained/invoked on C3. No radio, external endpoint, NVS/device write, flash, eFuse, physical/safety actuation, USB Flasher, independent/product acceptance or release.

## Selected service integration plan (PF-08/PF-11 gated)

Actual selected transport must be explicitly admitted by qualified radio/board/trust and owner approval; reuse the existing SDK TLS trust/name/time contract, signed session/auth exchange and bounded asynchronous worker/owner lifecycle as separate providers. Bind scoped read authority to actual boot/config/session generation and exact versioned request, retire on trust/credential/config/network change, STOP/input loss, timeout and owner cancellation. Keep status presentation owner-local and passive; validate lifetime, concurrent backlog/allocator fault, no second dispatch, privacy/redacted logs, real device resource budget and teardown on the qualified target. Select service protocol/credential lifecycle under D11 before any real listener; never treat fixture mTLS trust, synthetic IDs, PF-02 emulated NVS or compile/link as actual product authorization.

## Original task crosswalk (all product work remains open)

| Task | Objective | Scoped disposition |
|---|---|---|
| THM-WP-NET-01 | HTTP server | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-02 | REST API | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-03 | WebSocket server/client | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-04 | MQTT client | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-05 | TLS | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-06 | mDNS discovery | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-08 | Session lifecycle | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-09 | Fragment reassembly | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-10 | Message queues | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-11 | Timeouts | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-12 | Reject stale messages | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-13 | Authentication | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-14 | Authorization | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-15 | Teardown and resource reclamation | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-NET-16 | Reject malformed and oversized inputs | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-02 | Network interface security review | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-03 | Credential storage | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-04 | Secure sessions | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-05 | API access control | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-06 | TLS certificate verification | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-07 | Input validation | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-08 | Buffer overflow checks | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-09 | Dependency security scan | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-SEC-12 | Security regression tests | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-TST-10 | Protocol tests | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-TST-14 | Fuzzing | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
| THM-WP-TST-15 | Security tests | PF-03 fixture or existing protocol regression only; actual applicable product evidence remains required |
