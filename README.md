# THERMION

**New-agent takeover:** [Complete Rev588 agent transfer](AGENT-TRANSFER-REV588.md) · [Machine-readable handoff snapshot](AGENT-TRANSFER-REV588.json). Always reconcile live `main` and `CURRENT-PROJECT.json`; do not rely on stale historical handover text.


**Current owner policy (25 December 2026):** [THM-POL-001](DEVELOPMENT-ROLE-POLICY.md) supersedes the separate-agent staffing gate for original software development. The same agent may switch functional roles; same-agent review is not independent review. Historical clean-room records remain unapproved. WF-04 was the historical starting stage. THM-POL-002 governs active software-first execution; use [the live execution index](CURRENT-PROJECT.json) (`active_software_first.current_execution`) and `next` for current readiness. No product or physical acceptance.

**Precision Thermal Intelligence**

Original firmware research and development for the BIGTREETECH / BIQU Panda Breath chamber heater and filter.

## Project baseline

- Target: ESP32-C3 (RISC-V), subject to physical board verification.
- Required language: C++23.
- Required SDK target: ESP-IDF 6.1.1 (official commit/tag 051e4c4eb20346e043cdd47bc388fde75ff8af63). Rev588 has an exact non-actuating selected ESP32-C3 target link using the recorded GNU C++23/toolchain/container. This is not full product-profile qualification, hardware compatibility, device runtime or physical acceptance.
- Research source: [official Panda_Breath repository](https://github.com/bigtreetech/Panda_Breath).
- Reference-implementation and provenance restriction: do not copy, adapt, derive from or incorporate Panda Breath, EmberCore, EmberBase, DragonBreath or other replacement-firmware implementation source, decompiled code, private schemas, vendor UI/assets, calibration tables or firmware binaries. THM-POL-001 supersedes the separate-agent staffing requirement for the active owner-authorized original-software lane; source-exposed original development is allowed, but it is not an independently staffed clean-room implementation and same-agent review is not independent. Use neutral behavioral obligations, public hardware/protocol/language/SDK contracts and original code. Official SDK and independently reviewed, licensed general-purpose dependencies remain a separate category. Preserve provenance, licenses, confidentiality, and actual independent acceptance where claimed.
- Do not distribute reference firmware binaries, extracted vendor UI, disassembly listings, copied implementation code, confidential material or credentials. Authorized research does not grant publication rights.
- Separate analyst evidence from implementation inputs. Source-exposed agents may implement original code under THM-POL-001, but cannot claim to be unexposed independent implementers. Preserve source provenance, licensing, test evidence and all applicable physical/product acceptance gates.
- Approved visual identity: brushed-metal hexagon, cyan and amber thermal accents, silver T, power-symbol O; tagline PRECISION THERMAL INTELLIGENCE. Logo asset not yet imported.

## Historical baseline (2026-12-25) — current status is indexed separately

The fixed planning baseline is research master Rev10, architecture Rev02.4, workflow Rev04: 342 original tasks, 33 logical modules, 62 runtime binding records, 24 stages and 43 dependency edges. For live execution use [CURRENT-PROJECT.json](CURRENT-PROJECT.json) and the [complete Rev588 agent transfer](AGENT-TRANSFER-REV588.md). THM-POL-001 authorizes original software development with source exposure; it does not assert independent review. All five physical gates and product acceptance remain unverified.

Current analyst classification: 36/36 historical topic routes and 15/15 historical supporting links; independent disposition pending. See [classified source review](spec/review/TARGETED-SOURCE-REVIEW.md) (analyst/reviewer only) and [review packet](spec/review/README.md). Historical exception inventory remains immutable; no global reread, automatic acceptance, or implementer export. WF-03 bounded SDK feasibility is complete; do not repeat it without a concrete new requirement. Historical critical path: WF-02 independent review and permitted handoff; superseded for active development by THM-POL-001. Historical starting stage: WF-04 host foundation. Current execution is indexed in [CURRENT-PROJECT.json](CURRENT-PROJECT.json), not this historical snapshot.

Historical note: bounded desk research was completed. The Rev588 selected profile has a non-actuating ESP32-C3 target link, but it has not been flashed or run on a device and is not a product build/acceptance. Hardware mappings, thermal protection, boot/reset behavior and independent thermal cutoff remain open. Do not use research observations as deployable GPIO or safety settings.

See `research/` for evidence and `spec/` for independent requirements as these are added.

## Windows USB firmware flasher

A standalone Windows x64 desktop utility is available at [tools/thermion_usb_flasher](tools/thermion_usb_flasher/README.md). It uses Qt (no Tkinter/Python runtime required), discovers USB serial ports, supports multiple BIN images with explicit offsets, checks alignment/overlap, and does not expose a full-chip erase action. The Windows EXE is built and smoke-tested by the free `windows-latest` GitHub Actions job: [latest validated build](https://github.com/decopa-eng/THERMION/actions/runs/51658859112). Physical ESP32-C3 USB/flash validation remains separate.

## Development continuity (start here)

- [AGENTS.md](AGENTS.md) — instructions for any incoming agent, including unannounced takeover.
- [PROJECT-STATE.md](PROJECT-STATE.md) — current state, blockers, evidence and next actions.
- [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md) — 342 enumerated development and acceptance entries across 27 packages.

The owner may assign or replace agents without notice; no permanent single-agent exclusivity. THM-POL-001 permits same-agent development; provenance and physical safety requirements remain in force.

## Portable takeover and modular firmware

- [AGENT-HANDOVER.md](AGENT-HANDOVER.md) — standalone handover directive for any agent.
- [Modular architecture contract](spec/MODULAR-ARCHITECTURE.md) — owner-mandated component isolation, explicit contracts and regression rules; not yet implemented.
- [Unified research master Rev10](research/CONSOLIDATED-RESEARCH.md) — authorized analyst/reviewer catalogue, including complete pinned research inventory and added thematic coverage. Not an approved implementation input.


Historical modularity update: [Rev 02 design](spec/MODULAR-ARCHITECTURE.md) proposes 33 logical components; [graph](spec/MODULE-GRAPH.json) and [review](spec/MODULAR-ARCHITECTURE-REVIEW.md) are machine-checkable design evidence, not implemented product firmware.

Rev 02.1 adds [explicit runtime port and capability bindings](spec/MODULE-PORTS.md) and a second design checker; no product implementation yet.

Rev 02.2 adds a reviewed dependency/profile and essential-port guard. All architecture checks are design-only; actual generated dependency and product validation remain open.

Rev 02.3: [research-aligned modular design crosswalk](spec/MODULAR-RESEARCH-CROSSWALK.md), 33 logical modules and 62 runtime records. No product implementation/acceptance implied.

Rev 02.4: [selective composition](spec/MODULAR-SELECTION.md) checks optional module subsets without treating them as measured or deployable products.

## Execution workflow

[DEVELOPMENT-WORKFLOW.md](DEVELOPMENT-WORKFLOW.md) — 24 stages covering the existing 342 backlog entries, dependency/parallel lanes, review gates and continuous handover. [Historical Rev02 plan receipt](DEVELOPMENT-WORKFLOW-RECEIPT.json). This is a plan, not product acceptance.

Workflow Rev 02 adds [evidence and handover contract](WORKFLOW-EVIDENCE.md), explicit issue dispositions, early optimization and exact candidate identity rules.

Workflow Rev03 and master Rev09: [research register](research/RESEARCH-TO-WORKFLOW.md), [Dragon structural audit](research/agent02/dragon-structure-r027.md), [verified CI receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json).

Workflow Rev04 / research master Rev10: [task application](spec/RESEARCH-APPLICATION.md), [verified content index](spec/RESEARCH-CONTENT-INDEX.md), [CI receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json).


## WF-01 — Neutral specification draft submitted for independent review (2026-12-25)

[Behavioral specification Rev02](spec/neutral/BEHAVIORAL-SPECIFICATION.md), [risk and threat register](spec/neutral/RISK-REGISTER.md), [reviewer verification plan](spec/neutral/VERIFICATION-PLAN.md), [analyst-only source trace](spec/WF01-SOURCE-TRACE.md), [independent review submission](spec/WF02-REVIEW-SUBMISSION.md). 89 behavioral requirements in 25 domains; unchanged 14 SAF; 17 open decisions, 18 feature dispositions, 16 open risks, 342 task objectives, 89 requirement-level test objectives, 33 module roles, 62 binding records and 98 source package pointers. No product code, executed firmware test, approved parameter, actual independent review or P0 closure. WF-01 draft milestone submitted, seven primary task dispositions remain partial/review-required, not checkbox completion. WF-02 is the next review step; no product coding before actual admission. Read [receipt](WF01-RECEIPT.json); run `node tools/check_neutral_specification.cjs`. Scope remains conditional, no exclusive agent. Prior historical next-action statements are superseded by current manifest.


## WF-02 — Review preparation (2026-12-25)

[Review packet](spec/review/README.md), [manifest](spec/review/MANIFEST.json), [decision inventory](spec/review/DECISIONS.json), [preparation receipt](WF02-PREPARATION-RECEIPT.json). All six prior WF-01 pinned blobs checked; 249 decision rows cover the existing 89 requirements, 14 SAF, 18 features, 17 open decisions, 16 risks, 33 modules and 62 bindings. This is not a new task denominator. Role-gated reading order corrects earlier broad repository reading directions; an unexposed implementer must receive only separately approved exact neutral inputs and allowed public contracts, not this repo or reviewer material. Product-candidate profile is a design superset, not feature selection or physical permission. CR-04/CR-08 and WF-02 remain open, no actual independent reviewer or approved export. Existing WF-03 bounded receipts reusable, no duplicate compile or measured product claim. Run `node tools/check_review_preparation.cjs`; current manifest controls continuity.
