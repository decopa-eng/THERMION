# WF-02 — Independent review packet

Status: REVIEW PREPARATION ONLY. No actual reviewer, independent attestation, approved export or product admission. This is for the authorized reviewer, not an implementation assignment.

## Review order

1. Establish the reviewer's actual independent status and exposure before reviewing the candidate. Record any conflicts. The source-exposed preparer cannot supply the independent decision.
2. Verify the pinned input and exact candidate hashes. Review [behavioral specification](../neutral/BEHAVIORAL-SPECIFICATION.md), [risk register](../neutral/RISK-REGISTER.md), and [contract candidate](CONTRACT-CANDIDATE.json). The [decision inventory](DECISIONS.json) has 249 review rows, not new tasks. Manifest Rev08 retains the workflow routing and adds a targeted analyst-only source review; Rev05 connects the safety-specific supplement to existing workflow milestones, retaining Rev02 SDK evidence and the same decision rows and pinned neutral candidate. Cross-check against reviewer-only material as permitted; never forward raw source or the whole repository to the implementer.
3. Review each applicable requirement, original SAF, feature, unknown, risk, module and binding. Group rationale where sensible; explicitly reject or defer unresolved scope. A reviewed unknown stays unknown. No numeric values, board map, algorithm parameters or product evidence are admitted by this packet.
4. Establish a separate implementer exposure/role statement and approved exact neutral subset. Include only independently approved neutral requirements, contracts and test objectives; explicit public SDK and dependency allowlist with versions/licenses. Hash the actual exported files. Do not forward reviewer-only trace, task plan, research history, or the full candidate indiscriminately.
5. Record actual independent decision with exact scope, evidence, rationale, reviewer identity/role, date, and receipt. CR-04 and CR-08 remain OPEN until this occurs. Independent development admission is not physical authorization. No checker can generate or substitute for the attestation.

## Safety-specific review supplement

Review [SAFETY-TRACE.md](SAFETY-TRACE.md) and its [machine-readable trace](SAFETY-TRACE.json) alongside the 14 existing SAF decisions. Direct requirement links distinguish open/short circuit, independent element/chamber limits, watchdog progress and physical protection evidence. 31 scenario objectives are not executed tests or new backlog tasks. The 31 objectives now have 103 explicit scenario/evidence pairs, all NOT_COLLECTED; row summaries are their union. Missing or substituted required tiers and omitted linked decisions are rejected. All 103 pairs have explicit first evidence stage, required follow-up, change-impact and final review routes. WF-17 is non-actuating; WF-18 separately authorized thermal scope only; no stage route grants permission. Review all open decisions and qualified evidence tiers; no host-only replacement for physical acceptance.

## Scope counts

| Review type | Rows |
|---|---:|
| REQUIREMENT | 89 |
| SAFETY | 14 |
| FEATURE | 18 |
| OPEN_DECISION | 17 |
| RISK | 16 |
| MODULE | 33 |
| PORT | 62 |

[Manifest](MANIFEST.json) pins prior WF-01 files and records reviewer-only boundaries. [Existing review submission](../WF02-REVIEW-SUBMISSION.md) remains controlling. All 25 acceptance domains, 14 SAF and five P0 gates remain open. WF-03 bounded public-SDK feasibility is complete: [final-link receipt](../../WF03-LINK-RECEIPT.json) and [reproducibility receipt](../../WF03-REPRO-RECEIPT.json) supplement the historical archive evidence. The same original fixture linked under GNU C++23 with both libc providers. The observed copied-ELF pairs match within one runner and fixed paths; the corrected read-only parser passed 12 host checks, but raw original linker byte equality has not been observed. Neither receipt is an admitted product build, selected dependency license/ABI approval, product resource saving, or physical acceptance. Both are reviewer-only context. Do not schedule another baseline compile.

The product-candidate profile lists the design superset; its hardware-output capability is not operational permission. Review only selected dependency-closed features. The automated preparation check records SHA-256 for exact candidate and reviewer-only files and validates negative cases. This is not an automated approval mechanism.

## Targeted source review (analyst/reviewer only)

[Targeted source review](TARGETED-SOURCE-REVIEW.md) classifies all 36 historical uncertain topic routes at the pinned snapshot and records specific existing requirement/task destinations and evidence limits. All 15 weak supporting links are also classified: one navigation record, four historically rechecked CI receipts, six structured report companions and four integrity batches. No original tests or binary digests rerun. Classification inventory complete; actual independent disposition and product evidence remain open. This is not direct product evidence or an implementer input; no independent approval. Original exception inventory and pinned neutral files unchanged.
