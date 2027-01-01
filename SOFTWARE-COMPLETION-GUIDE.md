# THERMION — Software completion guide

**Execution update — 2027-01-01:** Rev712/RM-03 explicitly resumed; [candidate](spec/review/CANDIDATE-SELECTED-APPLICATION-REV712.json) pending exact CI. Stop after verified Rev712.

**Execution checkpoint 2027-01-01:** Rev711/RM-02 verified scoped, paused by owner. Next single Rev712/RM-03 on explicit resume; see [verified receipt](spec/review/CANDIDATE-SELECTED-LOCAL-PRESENTATION-REV711-VERIFIED.json).

**Owner-directed product-function route adopted 2027-01-01 at verified Rev709. Planning aid only; no new firmware revision or operational authorization.** The active roadmap is [PRODUCT-SOFTWARE-ROADMAP.md](PRODUCT-SOFTWARE-ROADMAP.md). The owner pause persists until explicit resume. Live GitHub `main` and [CURRENT-PROJECT.json](CURRENT-PROJECT.json) govern any later state.

## Remaining route (software only; supersedes Rev645 ordering)

The verified Rev709 qualification image and offline packaging evidence are retained, not mistaken for a finished product. Use the roadmap's source-grounded functional gap matrix and milestone acceptance criteria. Focus first on the real permitted user experience and selected application, not more layers of validation of an unchanged fixture.

| Order | Coherent deliverable |
|---|---|
| RM-01 / Rev710 | Actual embedded original responsive read-only product-facing interface, identity, capability/status, diagnostics and truthful settings overview. |
| RM-02 | Software-only local presentation and approved non-operational preferences. |
| RM-03 | Integrated non-actuating selected application and explicit feature manifest. |
| RM-04 | Read-only connectivity and explicitly selected optional advisory presentation; external/field gates remain separate. |
| RM-05 | Fix real feature defects and fit/resource blockers; no standalone micro-optimization churn. |
| RM-06 | Freeze and document the exact, locally verifiable offline software-ready candidate. |

The old Rev710 linker-map replay task is **DEFERRED_NOT_CLOSED**, not cancelled or accepted. Revisit only for a material delivery/acceptance blocker or real inconsistency. Do not silently waive required checks. No estimate based on the prior evidence-only route is authoritative; milestone count is not firmware revision count. No overall completion percentage. All physical/control-chain work remains separately gated qualified specialist scope; independent/legal/product acceptance and release remain separate. No source or control test changes under this planning decision.

## Owner-directed execution cadence (2026-12-31)

On each new takeover, complete **three consecutive verified firmware revisions** from the live latest verified revision, then stop and reassess. At the checkpoint, summarize only concrete results, outstanding gaps and the highest-value next revision. Thereafter, proceed **one revision per explicit continuation instruction** (3 → 1 → 1 → 1 …), reassessing and stopping after each. Do not count failed attempts, corrective commits, documentation-only changes or artificial micro-revisions as completed firmware revisions. Do not create unnecessary revisions to meet the cadence; stop earlier if all feasible work is complete or genuinely blocked. A later explicit owner limit overrides the default cadence. Within a revision, handle routine engineering choices autonomously; no repeated approvals or other-agent dependency.

## Minimal-token execution protocol

1. **Read once, reconcile live.** Inspect live GitHub HEAD, local branch/status and concurrent changes (never overwrite). Read [AGENTS.md](AGENTS.md), [transfer MD](AGENT-TRANSFER-REV588.md), [transfer JSON](AGENT-TRANSFER-REV588.json), [owner directive MD](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.md) and [JSON](OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.json). Reconcile source and evidence IDs with GitHub. Extract only current fields from [CURRENT-PROJECT.json](CURRENT-PROJECT.json), latest candidate/verified receipt and relevant current sections of [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md), [workflow MD](DEVELOPMENT-WORKFLOW.md) and [JSON](DEVELOPMENT-WORKFLOW.json). Use targeted search, call sites, diffs and relevant contracts; do not paste full historical ledgers or reread unchanged material. Read deeper history/research only for a concrete gap.
2. **Choose → implement.** Follow the active product-function milestone; resolve the highest-impact actual user-visible gap using existing requirement IDs, concrete acceptance, dependencies and risk. Prioritize permitted coherent product functionality over evidence-only or minor static optimization work. Batch causally related changes under one meaningful revision; preserve modular contracts and original authorship. No cosmetic churn, speculative features or duplicative experiments. Keep ordinary decisions autonomous; no other/previous-agent dependency.
3. **Verify → correct.** Self-review changes and failure paths. Run focused feature checks, mandatory affected integration/target regressions and applicable CI; verify the actual selected user-facing artifact when it changes. Confirm trigger paths. Do not add repetitive proof layers absent decision-relevant need. For each required job verify exact checkout, run/job ID, conclusion and actual counts. Use existing evidence only when scope and unchanged exact inputs are provable and permitted by the current guard. Fix genuine failures; retry only failed/affected work, retain earlier failed/incomplete outcomes. If a job stalls, establish its actual state and use bounded diagnosis/retry; never fabricate a conclusion or silently promote a candidate lacking required evidence. An older unresolved run is not a pass.
4. **Record → publish.** Stage scoped changes; use `git diff --cached --check` and relevant consistency checkers (including `node tools/check_documentation_consistency.cjs`; workflow checker on plan changes). Update the three canonical live files in the same logical commit, with exact input/tested commit/tree, receipt, IDs, outcomes, limitations and next executable action. Distinguish source, record and main CI; verify expected remote HEAD and branch ancestry immediately before non-force promotion. Preserve concurrent work, required CI and failed receipts. Record main confirmation; avoid repeating successful unaffected jobs manually. Free CI/tools only.
5. **Continue → stop truthfully.** Report concise changes/evidence/next action once per bundle; batch reads and inspect compact result markers, not entire successful logs. Continue other software when a physical/external task is blocked. Stop at the three-revision or subsequent one-revision checkpoint, an explicit owner limit, when all feasible authorized software is verified with remaining gates dispositioned, or no authorized software path remains; report any actual blocker and associated evidence. No fictitious success, guaranteed revision count or future/background work.

## Non-negotiable scope

THM-POL-001/002 and the sole-agent directive remain controlling: original, source-exposed development; technical self-review is not independent acceptance. No reference firmware copying/adaptation. No physical/field operation, heater/fan/actuator energization, flash/OTA writes, eFuse, live external credentials/peers, independent/product acceptance or release without separate explicit authorization and evidence. Keep USB Flasher entirely excluded (no development, testing, maintenance or packaging). CPU/heap/stack/radio measurements and target execution are not inferred from compilation, link, simulator or SDK Linux results. Preserve the distinction among host/SDK Linux runtime, target compile/link and device/field evidence.

## Copy/paste owner commands (Turkish)

- **First three revisions:** THERMION: SOFTWARE-COMPLETION-GUIDE.md ve canlı main/indeksi izle. Sıradaki 3 gerçek revizyonu kesintisiz tamamla; geliştir, doğrula, hataları gider, GitHub'a kaydet. Fiziksel/saha/USB Flasher kapsam dışı; güvenlik sınırlarını koru. Rutin onay/başka ajan bekleme. Üçüncü doğrulanmış revizyonda dur; kalan somut işi ve sıradaki tek revizyonu bildir.
- **One revision after checkpoint:** THERMION: kılavuza göre son doğrulanmış revizyondan bir sonraki gerçek revizyonu tamamla ve doğrula; GitHub'a kaydet, dur. Kalan işi değerlendir ve sonraki tek revizyonu belirt.
- **Explicit owner limit:** THERMION: kılavuza göre Rev<N> dahil ilerle; ilgili kanıtları doğrula, kontrollü main'e al, sonucu kaydet, sınırda dur.
- **Efficient takeover only:** THERMION: canlı HEAD ve son kanıtı doğrula; kılavuzu izle, kalan somut işleri sırala. Devir kaydını güncelle; yeni geliştirme başlatma.

## Technical self-review (three passes; 2027-01-01 roadmap adoption)

1. **Scope and grounding:** checked the exact Rev709 baseline, real embedded asset versus the separate browser fixture, selected unavailable-provider profile, representative source contracts and existing requirement/feature inventory. The six roadmap milestones are planning labels, not task-denominator changes or firmware revisions.
2. **Value and economy:** prioritize admitted user-visible outcomes and coherent selected composition. Defer the former map replay and evidence-only/micro-optimization work until a concrete material blocker; retain existing evidence and mandatory applicable verification.
3. **Integrity and stop:** synchronize the roadmap, live index, project state and backlog without changing candidate/source identity or verified evidence. Preserve owner pause, provenance and all independent, external, physical/control-chain specialist, legal and release gates. No Rev710 start or firmware tests claimed.
