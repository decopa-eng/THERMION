# Bambu Lab stage 02 — model capabilities and thermal telemetry evolution

2026-12-24. [Structured source evidence](bambulab-02-evidence.json). No Panda Breath binary reanalysis, no networking plugin decompilation, no printer connection, no commands or vendor code copied.

## Model capability matrix
18 distinct model IDs / 42 version-keyed records; base configuration at 00.00.00.00 only. 13 declare chamber, 12 infer/declare display (desktop fallback to chamber if absent), 8 declare edit. N8 has missing flags. Two H2C IDs remain distinct. Labels are repository labels, not proof of release/availability. Do not equate fan support with chamber or physical safety. Overrides may depend on firmware; no final per-firmware matrix or runtime verification.

| ID | Label | Chamber | Display inferred | Edit | Chamber fan | Aux fan |
|---|---|---|---|---|---|---|---|
| BL-P001 | X1 Carbon | true | true | false | true | true |
| BL-P002 | X1 | true | true | false | true | true |
| C11 | P1P | false | false | false | true | true |
| C12 | P1S | true | false | false | true | true |
| C13 | X1E | true | true | true | true | true |
| N1 | A1 mini | false | false | false | false | false |
| N10 | H3C | true | true | true | true | true |
| N11 | P3C | true | true | false | true | true |
| N2S | A1 | false | false | false | false | false |
| N6 | X2D | true | true | true | true | true |
| N7 | P2S | true | true | false | true | true |
| N8 | N8 | unknown | unknown | unknown | unknown | unknown |
| N9 | A2L | false | false | false | false | false |
| O1C | H2C | true | true | true | true | true |
| O1C2 | H2C | true | true | true | true | true |
| O1D | H2D | true | true | true | true | true |
| O1E | H2D Pro | true | true | true | true | true |
| O1S | H2S | true | true | true | true | true |

## Cross-version observations
Read DeviceManager.cpp from v01.10.02.64 and v02.00.00.95, compared with pinned current tree's separate DeviceCore parsers. Eleven quoted legacy field markers in both historical files, including chamber, bed/nozzle, fan, state and progress. Presence is not semantic equivalence. Current source decouples chamber, bed, extruder, fan, job and HMS; packed bed_temp and chamber info temp use low 16 current / high 16 target. Extruder V2 records per-extruder ID and packed temp; preserve identity rather than conflating nozzles. Fan gear uses low three bytes (part, first big fan, second big fan); legacy string gear is quantized by desktop code; newer airduct has per-part type/id/function/state/range. None prove physical RPM or hardware compatibility.

Job state 0–11 is optional on old firmware; separate idle/slicing/prepare/starting/running/pause/pausing/resuming/finish/failed/finishing/stopping. Desktop folds finishing into finish; independent context model deliberately preserves distinction. Legacy desktop groups PAUSE/RUNNING/SLICING/PREPARE as printing and FINISH/FAILED as finished; not a heater policy. Unknown, stale, disagreement, transition and error must not become heat authority.

HMS attr is four bytes (module/instance/part/reserved); code upper 16 severity, lower 16 message. Severity labels unknown/fatal/serious/common/info; unknown values stay unknown. Independent dryer telemetry includes current/target, humidity level/raw, duration, state and prohibition reasons; do not copy dryer temperature settings to Breath.

## Executed model checks
61/61 independent connector-JS checks passed. [Results](bambulab-02-tests.json); [offline runner](../tools/test_bambulab_schema_model.cjs). Includes bit-pattern sentinels and context disagreement; sentinels are not valid physical temperatures. No actual MQTT/TLS, USB, field freshness implementation, parser hardening, ESP-IDF build or target validation here. Earlier stage models remain separate. No authorized physical test yet.

## CI policy
Public repository verified. Standard hosted Ubuntu only, read-only checkout with pinned action, short timeout, no paid/larger/self-hosted runners, secrets, artifact uploads, caches or deployments. Workflow runs three independent synthetic models, no vendor downloads. CI outcome must be verified separately, not inferred from connector test PASS. [GitHub pricing](https://docs.github.com/en/actions/concepts/billing-and-usage).

## Remaining
Authorized actual X1 Carbon telemetry, model/firmware capability overrides, LAN discovery and selected official field-report verification remain open. No need for desktop geometry libraries or closed networking plugin bypass. No heat enable, physical P0 gate change or deployment.

## Verified hosted runner result
[Initial run](https://github.com/decopa-eng/THERMION/actions/runs/51465166835) and [updated Node24 checkout run](https://github.com/decopa-eng/THERMION/actions/runs/51465371342) completed successfully. Both runs independently executed 56 + 35 + 61 = 152 model tests and compared complete JSON output to checked-in evidence. Initial Node20 deprecation warning resolved by updating to pinned checkout v6; no warning lines in follow-up job log. [CI evidence](bambulab-02-ci.json). Synthetic checks only; no physical, production or actual network tests.

## Field-report cross-check
[Five selected reports and independent validation targets](bambulab-02-field-reports.json). Distinguish discovery, authenticated connection, valid baseline, current per-field data and video availability. Reported failures are not reproduced. No printer commands, diagnostic uploads or security changes. Official vendor announcements are historical policy context, not a verified current per-firmware compatibility matrix.
