# Stage 23 — Sensor status dataflow and local sample-age readiness gate

Ajan 00 / 2026-12-24. Pinned official Panda_Breath 2b9596864c24d57048f6ae2f8554dceb617c3241, versions 1.0.4 and 04.00.00.02. [Structured evidence](sensor-status-freshness-evidence.json). Selected RV32IMC operands, branch targets and RAM addresses reread from original BINs. No proprietary source, raw binary or disassembly published. No physical device operation.

## THM-SENS-001 — direct status producer/consumer linkage in 1.0.4
ADC channel 0 read and classifier call at 0x4200cc70/7a reach byte store +2 at 0x4200cc86; ADC channel 1 loop read and classifier at 0x4200cdee/f8 reach +3 store at 0x4200ce04. Both refer to record 0x3fc9ca80. Existing raw classifier evidence establishes three numerical classes, not physical open/short assignment. Calibration calls and error branches are separate from those stores. Control reads the same two status offsets at 0x4200d442/448; either nonzero selects the branch at 0x4200d44e and helper calls. Selected local arguments are then cleared; full control-flow dominance and actual output-off timing not established. The previously tentative status-store anchors are now directly confirmed.

## THM-SENS-002 — 04.x state-dependent sensor publication
Record getter 0x42008472 returns 0x3fc9dcbc. Each channel loop has five filter iterations and a local three-way raw classifier. Temperature/status pairs at record +0/+2 and +1/+3 are assigned according to a word at 0x3fc9dcb4. Value 1 routes ADC0 to +1/+3, ADC1 to +0/+2; other selected branch routes ADC0 to +0/+2, ADC1 to +1/+3. This directly corroborates a logical routing distinction and prevents unqualified fixed physical-role attribution. No board-level physical assignment inferred. The control bridge reads status bytes at 0x420152ce/da; a nonzero branch invokes three helpers and clears local arguments, with a downstream zero request store. No proof of physical polarity, all-path shutdown, or independent cutoff.

## THM-SENS-003 — local sample-loop timestamp reader identified
The sample task writes a 32-bit nominal millisecond timestamp at 0x3fc9dcac (0x4200889c) after timer retrieval and unsigned divide by 1000. Getter/predicate 0x4200856a reads that exact word at 0x42008578, rejects zero, obtains the same time base, subtracts and tests unsigned elapsed less than 2000 at 0x4200859c. The timestamp is local acquisition-loop progress, not proof of a newly valid sample from both channels; a per-channel success timestamp is not established. This is distinct from the prior MQTT timestamp at 0x3fc9dd50, whose expiry consumer remains unresolved.

## THM-SENS-004 — scope of readiness gate
Helper 0x42008ade calls that predicate at 0x42008b12, requires a separate nonzero timestamp-like word at 0x3fc9dcf0 and a second elapsed comparison against 1999. It then calls 0x420150ea, which returns true only when four request/mirror bytes at 0x3fc9de84/83/82/81 are zero. Direct call screening found readiness-helper callers at 0x4200928e and 0x420101f0. The first is in the app loop and sets a readiness-related flag at 0x4200929e on selected success; the second selects a status outcome. The writer and exact purpose of the other timestamp are unresolved. This proves a bounded readiness check including local sample age and logical idle conditions; it does NOT prove continuous thermal cut-off on expiry, physical off, all-path safety, or a measured two-second shutdown deadline.

## Independent research requirements
Preserve separate raw validity, calibration result, per-channel successful-sample age, logical role and physical mapping. Define independent stale-sample and fail-safe tests, with isolated actuators and qualified physical verification; do not transplant vendor limits or use the readiness predicate as evidence of a safety certification. Keep network freshness separate. No P0 closed. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 54 follow-up:** [THM-RES-089–092](adc-filter-workload.md) corroborates selected ADC lock/conversion and calibration dispatch, two-channel rolling mean, lookup workload and the distinction between final raw classification and filtered temperature. No physical validity or timing guarantee.

**Stage 57 follow-up:** [THM-SENS-009–012](sensor-publication-coherency.md) corroborates selected abort paths, calibration-gate publication skips, separate role reads and field stores. The shared loop stamp does not prove per-channel valid success. Model counterexamples are not reproduced hardware faults.

**Stage 87 follow-up:** [GPIO request mirror provenance](gpio-request-mirror.md) resolves selected post-call request reloads and distinguishes private comparison caches from public logical idle mirrors. No physical feedback or runtime mismatch demonstrated.
