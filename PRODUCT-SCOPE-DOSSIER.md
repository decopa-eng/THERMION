# THERMION — WF-15/16 draft product scope dossier

2026-12-26 | Rev251 | Source-exposed original development / same-agent technical review. Not a product admission, owner-approved feature selection or physical permission.

The [machine-readable dossier](PRODUCT-SCOPE-DOSSIER.json) is derived from ten pinned neutral, architecture, policy, workflow, review and bounded mock input records. It preserves all 18 feature dispositions, 17 open decisions, 33 module roles, nine actual-board evidence tasks and 249 pending independent dispositions. Every decision is routed to at least one feature; the feature/module/decision links are same-agent planning routes, not approved obligations or a selected provider. All actual product selections and identities remain null.

## Proposed review order

| Design-only proposal | Modules | Compile edges | Runtime ports | Purpose |
|---|---:|---:|---:|---|
| CORE-FIRST | 19 | 43 | 36 | First offline core review: necessary local control, protection, configuration, maintenance and diagnostics contracts. |
| WEB-NEXT | 25 | 58 | 47 | Subsequent planned radio and web review; explicit example HTTP/TLS/auth/API design, not an approved SDK or transport choice. |

CORE-FIRST is a staged engineering recommendation, not a product feature removal decision. It does not authorize the physical actuator module, heater/fan operation or a product link. Radio, web and printer features are not silently dropped from the product scope. All four printer provider dispositions remain conditional; the selected model, dialect, protocol, credentials and actual compatibility need reviewed evidence. BLE, variable fan capability, optional helper/HA and future peer/hardware/HIL features retain their exact original neutral dispositions. No unreviewed calibration, limits, settings or hardware values are specified.

## Product-build admission blockers

- WF-15: exact owner-approved feature manifest with reviewed applicable scope, actual provider identities, versioned contracts and generated composition; neither projection establishes these.
- WF-05: nine qualified actual-unit evidence tasks remain awaiting evidence; actual unit identity, resource map, lifecycle, variants, sensing and uncertainty remain unresolved. Refer to [existing intake](spec/review/WF05-EVIDENCE-INTAKE.md). No live probing, heating or flashing to fill gaps.
- WF-16: independent exact-scope admission, qualified board and recovery context, effective product toolchain and full linked artifacts. All five P0 remain open. Do not bypass them with source-exposed self-review or mock evidence.
- WF-19: eight matched product/runtime optimization receipts remain open. Use the verified [intake](OPTIMIZATION-INTAKE.md) for byte integrity, not semantic approval.

Run `node tools/check_product_scope_dossier.cjs` to check pinned input byte identities, recomputed projections, exact saved dossier and ten negative mutations. Local same-agent evaluation of the stored source reproduced both projections, all rows and 10/10 rejected mutations; actual Node CI pending. A later real decision or input change requires explicit dossier revision and review; no automatic feature admission. The existing 16-point optimization denominator and 342-task register are unchanged.

Next actionable step: resolve the actual product admission prerequisites, starting with the WF-05 existing qualified evidence inventory and D07/D12 toolchain/boot/recovery inputs. Prepare a scoped independent-review submission for CORE-FIRST using exact artifact identities and actual qualified inputs; do not invent missing evidence. If those inputs remain absent, mark product link blocked and pursue only independently useful authorized non-actuating engineering, not another redundant planning layer.
