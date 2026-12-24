# THM-A02-R008 — Dragon family release provenance and regression cross-audit
24/12/2026 | Ajan 02 | Independent clean-room research, no implementation import.

## Scope and evidence
Owner requested continued detailed DragonCore and DragonBreath research. THERMION starting main d31b2695060256b777a2f3a0c20b70f351d68a94; Agent 00 stage 27 reset/recovery and Agent 01 Snapmaker stage 09 handoffs reviewed. Upstream main identities unchanged from R007/R002: DragonCore cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee (151 tree entries), DragonBreath 274acfdf8c6f62ed824bed2ef599a38176dcf3dc (207 entries). Evidence retrieved 24/12/2026. All conclusions are from metadata, dependency declarations, public documentation, PR bodies and upstream CI logs; no implementation file or diff opened for adaptation, no firmware binary downloaded, no raw log/identifier copied. The GitHub comparison/commit API can contain patches; only filenames, identities and commit titles were projected and retained. No new printer-specific protocol implementation or Prusa upstream research. Strict independent-team clean-room attestation remains open.

[Machine-readable evidence](dragon-family-02-evidence.json), commit f12ea315b79f044bcd8c6ed09054b3c3b33f4a1b.

## 1. Exact version identity (resolves R007 tag access gap, for selected versions)
The bulk tags listing remained unavailable in R007, but exact Git refs/commit lookup worked in this pass.
- [v0.35.2 commit](https://api.github.com/repos/justinh-rahb/dragon-core/commits/v0.35.2): 13fb3dba9f9f2ee8edf97e9d92dbafd3b9ee447b; tree e4fe1ad4a3285083293e939c32ddcc374a395ca4, 141 entries.
- [v0.36.0 annotated ref](https://api.github.com/repos/justinh-rahb/dragon-core/git/ref/tags/v0.36.0): tag object dd8282205077013c7c25c7284b974396c27d1a4c; [commit lookup](https://api.github.com/repos/justinh-rahb/dragon-core/commits/v0.36.0): underlying commit 309a2451f53c5f7aa67bda18274625847352b3cc; tree a3c22094a63aaeb8c700ce1082f67fae7b7c49c6, 149 entries. Tag object and commit identity must not be confused. Cryptographic tag signature not verified.
- December 11 selection 4b24f79e9da316813a1da54388ea16170c2de68b, tree 1601a6c202ee6c0f58c1f959666635e701e070d7, 150 entries.
- December 23 main cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee, tree 39b6aa9e96dcec03254cd94ca4a36b998092671e, 151 entries.
- [Comparison](https://api.github.com/repos/justinh-rahb/dragon-core/compare/v0.36.0...cc66dfaccc3b62a1ab08ab130a49c5a3b249cdee): ahead 35, behind 0, fourteen changed paths reported; 35 commit titles reviewed. All four recursive trees untruncated. All fourteen component subtree identities recorded at four snapshots (56 comparisons inputs). This is content identity, not behavioral or binary equivalence.

## 2. DragonBreath selected dependencies and actual build evidence
Release tag commit lookups and main/idf_component.yml at exact commit; all have eleven DragonCore component declarations.

| DragonBreath | Core selection | Source commit | Successful upstream release run |
|---|---|---|---|
| v1.1.19 | 11 at v0.35.2 | f311a22c39a3e3aef92d10f0f6c3f2d5d63e02b9 | [35872979136](https://github.com/plastikman/DragonBreath/actions/runs/35872979136); log HTTP 410 |
| v1.1.20 | 11 at v0.36.0 | 40f2d9f8cda35ade95b8fa81d8aeac7eb2a3b7f2 | [41102629152](https://github.com/plastikman/DragonBreath/actions/runs/41102629152) |
| v1.1.21 | 9 at v0.36.0; Bambu/UI at 4b24f79e… | 1a3dd048d76492f5db6d35525b307b228f0a0471 | [48799156731](https://github.com/plastikman/DragonBreath/actions/runs/48799156731) |
| v1.1.22 | 9 at v0.36.0; Bambu/UI at cc66dfac… | a5d9414a3cbf49f934ad9ec0305f592f07643291 | [51387252589](https://github.com/plastikman/DragonBreath/actions/runs/51387252589) |

v1.1.22 manifest blob 28eeedc00d4cf80e35dfd84d078ab56cbc9c44ce matches inspected DragonBreath main. Job 158772224047 log confirms all eleven pin identities (nine logged as annotated tag object dd828220…, two as cc66dfac…), IDF 5.3.5, managed websocket client 1.9.0 and mDNS 1.16.1. Older successful release job logs 124222927166 / 150032205731 confirm selected Bambu/UI/evlog/PID references and IDF 5.3.5. No released binary hash re-computation; log evidence is upstream execution, not independent reproduction.

Between v0.36.0 and Core main exactly three of fourteen component trees differ: Bambu, UI, event log. Of the eleven selected v1.1.22 component trees, ten match current Core main, one (event log) differs. Three other Core components not selected by that manifest. Crucial: mixed revision manifest is not automatically a broken build; upstream released build succeeded. Root README preference for aligned pins and actual consumer exception should be tracked explicitly. THERMION must use its own independent dependency policy, not import these dependencies.

The generic PID component tree 98881fed5c2ab3b62ea8e7e6b6cf77e955340768 is identical in all four inspected Core snapshots. Consequently these comparisons give no evidence of a PID component source change between these four points. Product-level tuning, sensor conversion, regulation selection, timing, dependency/toolchain flags and policy may differ. No claim of identical linked PID machine code, and no upstream controller implementation reviewed.

## 3. Actual released app-size trend (upstream build logs)
All available logs report the same app partition 0x1e0000 = 1,966,080 bytes and bootloader binary size 0x5420 = 21,536 bytes.
| Version | App binary bytes | Delta from previous observed | Partition free bytes |
|---|---:|---:|---:|
| v1.1.19 | unavailable | — | — |
| v1.1.20 | 1,168,768 | — | 797,312 |
| v1.1.21 | 1,170,512 | +1,744 | 795,568 |
| v1.1.22 | 1,181,056 | +10,544 | 785,024 |

Overall +12,288 bytes (+12 KiB, about 1.05% of v1.1.20 app size). No attribution of those bytes to specific components without link maps and matched build conditions. App image size is not flash installed total or measured RAM/CPU. No THERMION target size comparison or performance claim. Three later v1.1.20 workflow runs failed exclusively at Publish GitHub Release, while earlier build/release succeeded: 44444354533, 44434248858, 44412229854. No root cause assigned from step conclusions alone. Build success and publish success separate.

## 4. Upstream test evidence versus PR assertions
Core main [run 51383870359](https://github.com/justinh-rahb/dragon-core/actions/runs/51383870359) on cc66dfac… completed successfully; jobs 158760421950 all-component ESP-IDF 5.3 ESP32-C3 build and 158760422552 host tests. Host step conclusions explicitly success for Bambu parser, freshness/material parsers, Moonraker slot selection, credential bounds, console stream, PID, peer wire contract, SPA syntax/capability, whitespace. This verifies workflow conclusions; individual assertions/test counts and actual hardware behavior not independently audited. It upgrades the earlier PR #79 body statement (no tests run at that report stage) to a later exact-commit upstream CI observation, not a field-validation claim. DragonBreath release job 158772224047 build, packaging, publication all succeeded. No THERMION build in this pass.

## 5. Follow-up public documentation / regression records
Pinned [DragonBreath VENDORING.md](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/VENDORING.md), blob df26fae0506a02f56de84389d0e3b2ad0b8b4ac1, explicitly documents shared extraction lineage; product owns pin, sensor, actuator and safety layers. This lineage limits independence of DragonCore and DragonBreath as secondary evidence. No consultation of additional replacement projects required.
Four proposed DragonBreath RFCs read in bounded excerpts: [integration planes](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0001-dragon-integration-planes.md), blob 6cb36427b9c9d1efb2f93870d89ae2692e5c4540; [wired safety spine](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0002-wired-safety-spine.md), bf0ae74f429b2866267d9a7158878a6aa87915f9; [peripheral fabric](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0003-esp-now-peripheral-fabric.md), 087721f7cd70383071eea6255a8833dc94cdfca9; [peer capabilities](https://github.com/plastikman/DragonBreath/blob/274acfdf8c6f62ed824bed2ef599a38176dcf3dc/plans/rfcs/0004-peer-capability-plane.md), 2ab2c74c85d819b23e0d19d698abc364172ea09c. All explicitly proposals, not proof current Panda board has independent MCU, radio authentication or extra physical protection.

| ID | Priority | Independent research consequence |
|---|---|---|
| DF02-01 | P1 | Resolve annotated tags to commit and track component content identity, not version strings alone. |
| DF02-02 | P1 | Verify consumer manifest AND build resolution, especially mixed pins; do not equate Core head with shipped product dependencies. |
| DF02-03 | P1 | [Core #68](https://github.com/justinh-rahb/dragon-core/pull/68) describes log-truncation framing and atomicity per formatting call. It is later than the v0.36.0 event-log tree selected in v1.1.22. That specific changed subtree is not selected; product-side mitigation/actual symptom remains unproven. Independently test bounded log records, truncation marker, concurrent capture and no network lock holding. |
| DF02-04 | P1 | [Core #69](https://github.com/justinh-rahb/dragon-core/pull/69) is open, with claimed candidate CI. Cursor/generation/lost-data accounting is a useful independent diagnostic requirement, not proof this feature shipped. No borrowed algorithm or API. |
| DF02-05 | P0 | [Core #75](https://github.com/justinh-rahb/dragon-core/pull/75) addresses mutable stop intent. Merge/title history and selected newer UI tree corroborate provenance; independently verify stop/start distinction under state changes, authorization failure and stale data. |
| DF02-06 | P0 | [Core #79](https://github.com/justinh-rahb/dragon-core/pull/79) and [DragonBreath #131](https://github.com/plastikman/DragonBreath/issues/131) establish split-status/material mismatch as reported user problem. Later upstream CI exists, physical P2S validation remains unverified. Delegate protocol-specific verification to Agent 01; generic epoch/coherence and missing-field properties retained. |
| DF02-07 | P1 | PID subtree identical at four points; compare product regulation changes and instrumentation separately, no unsupported PID optimization or performance claim. |
| DF02-08 | P1 | App footprint increased 12 KiB across observed successful release logs. Need independent matched toolchain/link map and on-target RAM/stack/CPU timing for THERMION; upstream image bytes cannot estimate them. |
| DF02-09 | P1 | Release publication failures distinct from compiler failures; acceptance should preserve exact build and publication evidence, artifact identity and failure location. |
| DF02-10 | P0 | Four architectural RFCs explicitly distinguish advisory observations, remote intent and physical authority. Future wired MCU is not current hardware; local independent cutoff and safe reset remain unresolved. No RF-controlled heater or hardware redesign adopted. |
| DF02-11 | P0 | Bridged sensor freshness cannot be reset merely by gateway heartbeat; remote observations must not replace verified local protection. No numeric upstream freshness settings adopted. |
| DF02-12 | P1 | Upstream CI verified at exact commits, but uses ESP-IDF 5.3/5.3.5. THERMION's 6.1.1 C++23/Picolibc link, resource budgets and hardware tests remain separate. No reuse of upstream code, build workflows or tests. |

## 6. Closure / next useful questions
Twelve follow-up records, 101 cumulative overlapping findings/follow-ups (not 101 unique defects). R007 exact tag lookup gap partly resolved, full history not enumerated. Six issue/PR bodies reviewed this pass (#68/#69/#75/#79 and Breath #131/#137); #137 recovery procedure claim not independently executed or adopted. No direct primary BIN decoding, source transfer, hardware or local/new runner execution; real historical upstream logs and subtree comparisons provide stronger evidence than another illustrative synthetic truth table. No P0 closure. Next: bounded targeted release/issue evidence for PID/thermal behavior, independent SDK 6.1.1 component compile-only and measurable RAM/Flash/CPU baseline, qualified physical mapping/thermal cutoff separately. Preserve Agent 00 and Agent 01 scopes. No asynchronous completion claim.
