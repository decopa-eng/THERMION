# THERMION — Rev728 / S09 PF-05 provider-neutral advisory readiness

**VERIFIED_SCOPED; PAUSED_BY_OWNER**. Input main `4d13785a0f904ae357a1097ebdcabb4113ce81b6`; [Rev727 exact receipt](review/CANDIDATE-PRODUCT-SETUP-RECONNECT-REV727-VERIFIED.json). Prior main/record 40/40 workflows and 75/75 exact jobs; only S09 authorized.

## Findings and acceptance

- The four existing original adapters supply exactly one paired complete report (activity and progress, including explicit unknowns) at the same local clock tick and operation revision. The prior provider-neutral projection accepted independently mixed stamps/revisions or progress from a nonactive/unknown job; now reject both, one-sided observations, backward evaluation, unexpected chamber and expired contradictions. Valid paired unknowns stay unknown, existing metadata-only expiry and retirement remain intact. No retained prior field values in the presentation.
- Existing duplicate/foreign operation test checked the prior report but emitted an empty view, contradicting the real local read-only owner. Emit the still-fresh actual retained report instead, proving both field revisions, original ticks and values unchanged. New reordered-operation witness after paused state checks the same. No new receipt from a refusal; old session or malformed consumed report still invalidates/retire as before.
- All 12 prior projection checks, 41 SDK cases and 50 Chromium checks remain. Add 10 projection, 16 SDK (four per provider) and 20 browser (16 SDK payloads plus four hostile wire contradictions). Same source/profile/dialect and same captured ages, explicit unknown vs real zero, no current progress outside an active or paused job, unsupported chamber remains unsupported. Local dashboard parity and STOP/no output/application admission at every owner turn. Retain old Wi-Fi, TLS/API, diagnostics and maintenance tests.

## Generated fixture compatibility and negative witness matrix

| Family / selection | Ambiguous with nonzero supplied progress | Inactive with nonzero supplied progress | Explicit paused | Reordered / malformed |
|---|---|---|---|---|
| Bambu 101/201, QoS0 report | PREPARE -> both unknown | IDLE -> idle, progress unknown | PAUSE, 21% -> 210 permille | Old local operation rejected, prior receipt unchanged; duplicate key retires |
| Klipper 102/202, closed Moonraker query | startup webhook -> both unknown | complete -> idle, progress unknown | ready/paused, 0.375 -> 375 permille | Old local operation rejected; older eventtime in fresh session retires |
| Prusa 103/203, PrusaLink status | health `ok:false` -> both unknown | FINISHED -> idle, progress unknown | PAUSED, 42.5% -> 425 permille | Old local operation rejected; duplicate progress key retires |
| Snapmaker 104/204, legacy printing only | generic RUNNING, absent printStatus -> both unknown | IDLE/Idle -> idle, progress unknown | PAUSED/Printing, 0.625 -> 625 permille | Old local operation rejected; duplicate progress key retires |

Model/firmware values are synthetic local profile references. External vendor chronology is not inferred from local operation order. Moonraker's selected dialect uses eventtime only within the fixture session. No live printer, real credentials or endpoint, actual model compatibility, control or thermal authority. Actual product selection and qualification remain open. The fixture-only projection and browser do not change the selected embedded firmware's admitted unavailable provider profile.

Local strict C++ projection 22/22, ASan/UBSan 22/22 (local leak detection disabled under ptrace), actual original decoder parse checks 27/27, local JS decoder 10/10. Exact source CI 6/6 workflows and 8/8 jobs on `d24007cbedb6a69e0911eb91fcc86f7e31d28cfa`; 22/22 actual SDK projection, 57/57 SDK printer and 70/70 Chromium, 57 payload hashes verified, native 5515/5515 on both profiles, C3 static link 695216 B. [Verified receipt](review/CANDIDATE-PRODUCT-ADVISORY-READINESS-REV728-VERIFIED.json). [Candidate receipt](review/CANDIDATE-PRODUCT-ADVISORY-READINESS-REV728.json).

Stop at verified Rev728; S10 / proposed Rev729 board, sensor and identity evidence contract not started. Formal product acceptance remains 0/342.
