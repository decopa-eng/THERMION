# THERMION — Neutral risk and threat model

Revision 01 | Draft; no assessed residual-risk acceptance or physical test authority. Assets: human/physical safety, local control availability, sensor and state integrity, credential confidentiality, firmware integrity, recoverability, resource budgets. Trust boundaries: hardware to acquisition, safety/authority to output gate, untrusted network to authenticated application, advisory providers, persistent storage, maintenance/boot, UI and build supply chain. Treat missing evidence as unresolved. Threats include faults and misuse, not only hostile actors. No exploit procedures or physical operating instructions.

| Risk | Hazard | Asset / boundary | Acceptance areas | Open decisions | Required mitigation evidence |
|---|---|---|---|---|---|
| R01 | Unverified board or pre-application output state | Safety/physical integrity; Unknown board binding, reset or partial power | AC01, AC02 | D01, D02 | Independent board/protection qualification; no output admission |
| R02 | Sensor error including shared bias, stale or swapped observations | Safety; Measurement chain to supervisor | AC04, AC05, AC06, AC07 | D02, D04 | Independent metrology and fault evidence |
| R03 | Fan/airflow failure or residual heat | Safety; Load, cooling, feedback and supervisor | AC07, AC08 | D02, D05 | Qualified cooling/interlock and independent protection |
| R04 | Stuck switch or lost independent protection | Safety; Electrical load and physical protection | AC02, AC07, AC08 | D02 | Qualified single-fault and independent cutoff evidence |
| R05 | Deadline starvation or obsolete asynchronous work | Safety/availability; Clock, scheduler, queues, flash/radio and output | AC03, AC08, AC18 | D02, D03, D14 | Independent revoke and measured adverse-load regression |
| R06 | Unauthorized remote heating or replay | Safety/authenticity; External command to application intent | AC08, AC11, AC16 | D08, D11 | Scoped authorization, generation and STOP precedence |
| R07 | Untrusted or stale printer telemetry | Safety/data integrity; Provider advisory boundary | AC11, AC12, AC24 | D09 | Per-field validity, no provider authority |
| R08 | Malicious/oversized input and resource exhaustion | Availability/integrity; Untrusted transport/parser/session | AC16, AC18, AC19 | D11, D14, D15 | Bounded parse, lifetime and allocation failure evidence |
| R09 | Credential disclosure or impersonation | Confidentiality/authenticity; Provisioning, storage, network and diagnostics | AC16, AC20 | D10, D11 | Trust validation, credential isolation and redaction |
| R10 | Interrupted config migration or restored transient intent | Safety/integrity; Persistent store to live control | AC13, AC14 | D10 | Transactional recovery and no intent restore |
| R11 | Unauthorized image, incompatible layout or invalid boot confirmation | Integrity/recoverability; Maintenance, package and boot chain | AC15, AC22 | D07, D12 | Exact identity/authentication, rollback and isolated recovery qualification |
| R12 | Test interface exposed in product | Safety/integrity; Build profile to production runtime | AC08, AC23 | D07 | Artifact/interface exclusion |
| R13 | False UI success, cached schema or capability confusion | Safety/accuracy; UI status and command boundaries | AC12, AC21 | D08, D16 | State truth and negative cache/capability tests |
| R14 | Supply chain/source contamination or unverifiable dependencies | Integrity/licensing; External input to implementation/release | AC22, AC25 | D07, D17 | Independent input manifest, license and actual final build/SBOM |
| R15 | Optimization changes degrade control or trust | Safety/performance; Build/resource configuration to runtime | AC03, AC10, AC17, AC19, AC22 | D03, D07, D15 | Matched comparisons with protection/security regression |
| R16 | Unapproved optional feature or scope creep | Safety/scope; Feature selection and external services | AC24, AC25 | D09, D17 | Explicit scope, omission rationale and independent review |

All risks OPEN. Reassess severity, likelihood, residual risk and controls only with actual selected board/profile, reviewed constraints, and qualified evidence. Do not assign numerical risk ratings without a qualified context. No software-only mitigation substitutes for independent protection.
