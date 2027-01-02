# THERMION — Rev724 / PF-08 partial software readiness

Status: **PENDING_EXACT_CI**. Previous Rev723 verified source `347d678d267b4e7bf68fbda7ad1018809cf7d29e`, live input main `74d04f4a5c0961db5124f749dfe38fc0b8fdafd3`.

## Owner authority and limits

Owner 2027-01-02: “PF-08–PF-15 ayrı yetkilendirmeye tabi. ayrı yetkilendirmeyi kaldır, işi sen yap”. Separate routine owner authorization is superseded for in-scope original software implementation, technical self-review and evidence preparation in PF-08–PF-15. Qualified physical/external/independent evidence, release, operation and safety gates remain substantive requirements, not procedural owner approvals. No actual operational admission, device credentials or physical execution claimed. Rev724 only; stop after verified Rev724.

The original plan JSON, acceptance matrix, original task/requirement counts and substantive gates remain intact for auditability. G-EXTERNAL, G-PHYSICAL and G-INDEPENDENT require real qualified evidence for actual PF-08 acceptance. Neither an isolated loopback nor technical self-review is equivalent to actual radio, real credentials, selected product listener, throughput, installed device or independent acceptance. PF-09–PF-15 can likewise proceed with original software and evidence preparation without additional routine owner approval, but no formal packet acceptance is inferred.

## Concrete implementation

Previously the isolated gateway began its two-second request timeout only after handshake and used a minimum renewed send timeout even after expiration; its private SDK owner had no associated deadline. Start the monotonic budget on connection accept; restrict TLS handshake, bounded request/response and closure to its remaining time. Carry the unchanged 16-digit lowercase hex monotonic deadline in the private pipe; refuse expired, zero or overextended values before dispatch, recheck while formatting read-only response and before returning, and drop a late public response. Do not expand any route, listener, credential or mutation authority. Existing one-shot owner checks remain mandatory.

## Evidence / crosswalk

- THM-NR-16-01, THM-NR-18-01/02/03: partial isolation/trust and bounded read-only owner admission evidence; no final original requirement/task acceptance.
- NET-05/08/11/13/14, SEC-04/05/06/12, TST-15: related implementation/verification preparation only.
- Strict host C++ arithmetic 8/8; Python compile and whitespace checks passed. Hosted exact source must verify 37/37 actual mTLS/private SDK loopback checks (three new private deadline denials, two boundary expiry cases), unchanged SDK 9/9 and prior browser/native/target guards.
- Exact receipt: `spec/review/CANDIDATE-PRODUCT-SERVICE-DEADLINE-REV724.json`. Stop after verified Rev724; no next revision started.
