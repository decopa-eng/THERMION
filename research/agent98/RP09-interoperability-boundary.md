# RP09 — Printer ecosystem interoperability: evidence boundary

**Disposition: CLOSED-DUPLICATE for desktop source scope; external interoperability remains open.**

Review of Agent 01's pinned [consolidated catalogue](../agent01/CONSOLIDATED-RESEARCH.md) (blob 1b8a72fea3a12e5f84c1b5754f20873147c664c8), [provider metadata](../agent01/provider-metadata-01.md) (4be9360f87996cc0c77c8644b59eb61a1e74d1ea) and [Moonraker contract](../agent01/moonraker-contract-01.md) (72fe68e4a0adba37d252c574b0b3058cd86b8bf2) establishes the following independent interoperability boundaries. No new provider implementation, protocol credential, live device connection or test execution.

| Ecosystem | Existing evidence reused | Remaining acceptance evidence |
|---|---|---|
| Bambu Lab | A01-BBL-02/03/04/05: full/delta baseline, inherited fields, session recovery, distinction of readiness and receipt time, version-dependent capabilities | Authorized actual model/firmware observation, field-specific freshness, reconnection and physical validation |
| Klipper/Moonraker | A01-KLP-02/03/04: remote monotonic eventtime is not a per-sample timestamp; subscriptions replace/cancel; current API excludes HTTP subscription; optional configured objects | Authorized configuration-specific capability and runtime observation |
| Snapmaker | A01-SMK-02/05/06: protocol/source distinction; U1 cached fields may accompany latest global eventtime, missing RPM documentation does not establish absence | Authorized hardware/version-specific behavior and field provenance |
| Prusa | A01-PRU-01/02/03/04: provider-specific server version semantics, identity/job/tool distinctions, optional capabilities and observation success | Authorized device and installed build; unresolved 0.8.2 provenance and historical missing Prusa stage02 archive |

Unknown, stale, absent, zero and conflicting observations are distinct. Session freshness cannot be inferred from transport connectivity or global timestamps. Job state is not thermal authority. Existing Agent 01 source coverage and tests are not recounted; no new claim of compatibility or physical qualification. Three distribution surfaces corroborate Prusa-Link 0.8.1, not proof of absence of a private 0.8.2 build. No reconstruction of unavailable evidence. Agent 01 retains actual integration ownership. Independent clean-room review and all P0 gates remain open.
