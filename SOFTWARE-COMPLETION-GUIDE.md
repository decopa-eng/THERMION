# THERMION — Software completion guide

**Rev645 baseline; planning aid, not a new firmware revision or owner authorization.** The owner pause persists until explicit resume. Live GitHub `main` and [CURRENT-PROJECT.json](CURRENT-PROJECT.json) govern any later state.

## Remaining route (software only)

| Order / workflow | Deliverable and stop condition | Estimated bundles |
|---|---|---:|
| 1. WF-10/11/15, INT-344-B | First: retained isolated ESP32-C3 bridge link/resource evidence and trusted local startup/wake admission. Then close concrete scheduled network/STOP, transport/trust, printer-adapter and selected-composition gaps with exact non-actuating link and applicable host/SDK tests. INT-344-C secure external transport software and field acceptance remain distinct. | 4–7 |
| 2. WF-12/15 | Integrated local/web and API presentation; truthful unavailable/stale capabilities, bounded ownership, STOP/cleanup and fault tests; no unauthorized selected activation. | 3–5 |
| 3. WF-13/19 | Necessary passive instrumentation, matched build/host Flash/RAM/CPU/network evidence, justified optimizations without functional or safety regression. Actual device metrics deferred. | 3–6 |
| 4. WF-20 | Offline exact quarantined candidate build, permissible BIN/OTA package preparation, SHA-256 manifest, SBOM/licenses, user/recovery instructions and remaining disposition. No upload, installation or release authorization implied. | 2–4 |

**12–22 coherent bundles (indicative Rev657–667 if no major new gap).** Engineering estimate only; replan from evidence, not a mandatory count/deadline. Do not manufacture revisions or unnecessary tests. Scope denominators at Rev645 are independent: scoped offline software 25/25; optimization evidence 8/16 (some missing evidence needs devices); formal product 0/342; five physical P0 gates unverified. No aggregate completion percentage.

## Owner-directed execution cadence (2026-12-31)

On each new takeover, complete **three consecutive verified firmware revisions** from the live latest verified revision, then stop and reassess. At the checkpoint, summarize only concrete results, outstanding gaps and the highest-value next revision. Thereafter, proceed **one revision per explicit continuation instruction** (3 → 1 → 1 → 1 …), reassessing and stopping after each. Do not count failed attempts, corrective commits, documentation-only changes or artificial micro-revisions as completed firmware revisions. Do not create unnecessary revisions to meet the cadence; stop earlier if all feasible work is complete or genuinely blocked. A later explicit owner limit overrides the default cadence. Within a revision, handle routine engineering choices autonomously; no repeated approvals or other-agent dependency.

## Minimal-token execution protocol

1. **Read once, reconcile live.** Inspect live GitHub HEAD, local branch/status and concurrent changes (never overwrite). Read [AGENTS.md](AGENTS.md), [transfer MD](AGENT-TRANSFER-REV588.md), [transfer JSON](AGENT-TRANSFER-REV588.json), [owner directive MD](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.md) and [JSON](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.json). Reconcile source and evidence IDs with GitHub. Extract only current fields from [CURRENT-PROJECT.json](CURRENT-PROJECT.json), latest candidate/verified receipt and relevant current sections of [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md), [workflow MD](DEVELOPMENT-WORKFLOW.md) and [JSON](DEVELOPMENT-WORKFLOW.json). Use targeted search, call sites, diffs and relevant contracts; do not paste full historical ledgers or reread unchanged material. Read deeper history/research only for a concrete gap.
2. **Choose → implement.** Resolve the highest-impact ready gap using a concrete acceptance condition, dependencies and risk. Batch causally related changes under one meaningful revision; preserve modular contracts and original authorship. No cosmetic churn, speculative features or duplicative experiments. Keep ordinary decisions autonomous; no other/previous-agent dependency.
3. **Verify → correct.** Self-review changes and failure paths. Run focused local checks, mandatory integration/target regressions and applicable CI; confirm trigger paths. For each required job verify exact checkout, run/job ID, conclusion and actual counts. Use existing evidence only when scope and unchanged exact inputs are provable and permitted by the current guard. Fix genuine failures; retry only failed/affected work, retain earlier failed/incomplete outcomes. If a job stalls, establish its actual state and use bounded diagnosis/retry; never fabricate a conclusion or silently promote a candidate lacking required evidence. An older unresolved run is not a pass.
4. **Record → publish.** Stage scoped changes; use `git diff --cached --check` and relevant consistency checkers (including `node tools/check_documentation_consistency.cjs`; workflow checker on plan changes). Update the three canonical live files in the same logical commit, with exact input/tested commit/tree, receipt, IDs, outcomes, limitations and next executable action. Distinguish source, record and main CI; verify expected remote HEAD and branch ancestry immediately before non-force promotion. Preserve concurrent work, required CI and failed receipts. Record main confirmation; avoid repeating successful unaffected jobs manually. Free CI/tools only.
5. **Continue → stop truthfully.** Report concise changes/evidence/next action once per bundle; batch reads and inspect compact result markers, not entire successful logs. Continue other software when a physical/external task is blocked. Stop at the three-revision or subsequent one-revision checkpoint, an explicit owner limit, when all feasible authorized software is verified with remaining gates dispositioned, or no authorized software path remains; report any actual blocker and associated evidence. No fictitious success, guaranteed revision count or future/background work.

## Non-negotiable scope

THM-POL-001/002 and the sole-agent directive remain controlling: original, source-exposed development; technical self-review is not independent acceptance. No reference firmware copying/adaptation. No physical/field operation, heater/fan/actuator energization, flash/OTA writes, eFuse, live external credentials/peers, independent/product acceptance or release without separate explicit authorization and evidence. Keep USB Flasher entirely excluded (no development, testing, maintenance or packaging). CPU/heap/stack/radio measurements and target execution are not inferred from compilation, link, simulator or SDK Linux results. Preserve the distinction among host/SDK Linux runtime, target compile/link and device/field evidence.

## Copy/paste owner commands (Turkish)

- **First three revisions:** THERMION: SOFTWARE-COMPLETION-GUIDE.md ve canlı main/indeksi izle. Sıradaki 3 gerçek revizyonu kesintisiz tamamla; geliştir, doğrula, hataları gider, GitHub'a kaydet. Fiziksel/saha/USB Flasher kapsam dışı; güvenlik sınırlarını koru. Rutin onay/başka ajan bekleme. Üçüncü doğrulanmış revizyonda dur; kalan somut işi ve sıradaki tek revizyonu bildir.
- **One revision after checkpoint:** THERMION: kılavuza göre son doğrulanmış revizyondan bir sonraki gerçek revizyonu tamamla ve doğrula; GitHub'a kaydet, dur. Kalan işi değerlendir ve sonraki tek revizyonu belirt.
- **Explicit owner limit:** THERMION: kılavuza göre Rev<N> dahil ilerle; ilgili kanıtları doğrula, kontrollü main'e al, sonucu kaydet, sınırda dur.
- **Efficient takeover only:** THERMION: canlı HEAD ve son kanıtı doğrula; kılavuzu izle, kalan somut işleri sırala. Devir kaydını güncelle; yeni geliştirme başlatma.

## Technical self-review (three passes)

1. Scope: tied four bundles to live workflow/INT-344; made estimates nonbinding; preserved authority, historical denominators, pause and excluded work.
2. Efficiency: replaced expansive history reading and serial micro-revisions with exact current-field extraction, targeted evidence, related changes, affected tests and short owner commands.
3. Integrity: clarified required CI/checkout and failure handling, non-force promotion, record vs source/main evidence, actual stop conditions and no device/release claims. No independent acceptance or firmware work asserted. Owner cadence correction: replaced the earlier open-ended command with three verified revisions followed by one-per-continuation checkpoints; reviewed the stop rules and all command variants for consistency.
