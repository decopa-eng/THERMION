# Rev717 / PF-02 — scoped passive preference persistence

Input main `2d9e91153fb267700687a84f8c39aa5d5bd4f920`; [candidate](review/CANDIDATE-PRODUCT-PREFERENCES-REV717.json). **VERIFIED_SCOPED** ([exact verified receipt](review/CANDIDATE-PRODUCT-PREFERENCES-REV717-VERIFIED.json)). No product acceptance. Real Chromium preference cases: 20/20; native PF-01 regression 5515/5515 each; SDK TLS 9/9; exact C3 link-only 695120 B. Actual local console deliveries 11/20.

- SDK Linux only isolated flash-emulated `thm_local/records` namespace, pre-seeded canonical THP1 schema 1 and THF1 records. Existing `NvsLocalStorage`, `MockConfig`, `SelectedLocalPanel`: exact generation CAS and complete-record readback. Fresh owner and NVS deinit/init for every operation; this is owner/partition restart, not physical power-cut or process restart.
- A closed loopback browser harness only relays bounded, canonical preference JSON to the serialized SDK fixture. It cannot address a real device. Explicit fixture URL shows an enabled mock display detail level (0–3); the default embedded page is read-only, target has no route, credential or active storage. No localStorage, retry, safety state, reset, heater/fan/mode, provisioned identity, external endpoint or update authority.
- Accepted = typed owner accepted edit, durable = a complete confirmed NVS snapshot (not necessarily a new write), notified = local projection delivery; browser receipt is separate. Unknown interruption clears displayed record; lost notification disables edits until reread; old generation refuses. Real NVS commit and reopen tests plus test-only before/after callback interruption, missing provider, foreign domain and invalid persisted schema; no automatic repair. Fault history remains bounded and unmodified, not live safety evidence. Actual device fault reporting/qualified persistence remain open.
- No device writes, physical/field, USB Flasher, independent or product acceptance or release. Original task closure remains 0/342.

## Original task crosswalk (all product work remains open)

| Task | Objective | Scoped disposition |
|---|---|---|
| THM-WP-NVS-01 | Independent configuration model | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-02 | Versioned schema | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-03 | Defaults | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-04 | Validation | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-05 | Atomic updates | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-06 | Reduce Flash write frequency | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-07 | Wear management | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-08 | Power-loss resilience | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-09 | Schema migration | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-10 | Factory reset | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-11 | Backup and restore | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-NVS-12 | Separate persistent faults from transient intent | PF-02 fixture evidence only; applicable product evidence remains required |
| THM-WP-TST-08 | NVS tests | PF-02 fixture evidence only; applicable product evidence remains required |
