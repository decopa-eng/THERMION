# WF-02 — Independent review packet

Status: REVIEW PREPARATION ONLY. No actual reviewer, independent attestation, approved export or product admission. This is for the authorized reviewer, not an implementation assignment.

## Review order

1. Establish the reviewer's actual independent status and exposure before reviewing the candidate. Record any conflicts. The source-exposed preparer cannot supply the independent decision.
2. Verify the pinned input and exact candidate hashes. Review [behavioral specification](../neutral/BEHAVIORAL-SPECIFICATION.md), [risk register](../neutral/RISK-REGISTER.md), and [contract candidate](CONTRACT-CANDIDATE.json). The [decision inventory](DECISIONS.json) has 249 review rows, not new tasks. Cross-check against reviewer-only material as permitted; never forward raw source or the whole repository to the implementer.
3. Review each applicable requirement, original SAF, feature, unknown, risk, module and binding. Group rationale where sensible; explicitly reject or defer unresolved scope. A reviewed unknown stays unknown. No numeric values, board map, algorithm parameters or product evidence are admitted by this packet.
4. Establish a separate implementer exposure/role statement and approved exact neutral subset. Include only independently approved neutral requirements, contracts and test objectives; explicit public SDK and dependency allowlist with versions/licenses. Hash the actual exported files. Do not forward reviewer-only trace, task plan, research history, or the full candidate indiscriminately.
5. Record actual independent decision with exact scope, evidence, rationale, reviewer identity/role, date, and receipt. CR-04 and CR-08 remain OPEN until this occurs. Independent development admission is not physical authorization. No checker can generate or substitute for the attestation.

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

[Manifest](MANIFEST.json) pins prior WF-01 files and records reviewer-only boundaries. [Existing review submission](../WF02-REVIEW-SUBMISSION.md) remains controlling. All 25 acceptance domains, 14 SAF and five P0 gates remain open. WF-03 existing component-only evidence is reusable; no new product link or runtime evidence claimed.

The product-candidate profile lists the design superset; its hardware-output capability is not operational permission. Review only selected dependency-closed features. The automated preparation check records SHA-256 for exact candidate and reviewer-only files and validates negative cases. This is not an automated approval mechanism.
