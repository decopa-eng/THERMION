# Ajan 99 — R004: measurement-chain integrity and resource evidence

Date: 2026-12-24. Previous [R003](R003-thermal-authority.md). Comparative analyst quarantine; Independent Clean-Room Firmware objective retained. No private code or product parameters are admitted to implementation.

## Scope and source receipt

Unchanged pinned private snapshots from R002; recursive inventories complete. Six EmberCore files fetched: sensor acquisition implementation/header, board identification, application runtime, build defaults and health observation tool. Source review bounded to returned excerpts and selected runtime markers; not exhaustive. Four EmberBase records reviewed: fixed toolchain comparison, dependency graph/lock, artifact verification and serialization resource accounting. Four THERMION records reviewed at [226d284222a5b71800867d2cb45541e3537bdb51](https://github.com/decopa-eng/THERMION/tree/226d284222a5b71800867d2cb45541e3537bdb51), including Ajan 02 SDK research to avoid duplicate claims. No copied code, board constants, calibration lookup tables, proprietary configuration, private paths or fixtures published. The private source review is not a reproducible public source receipt. No device operation, target build or binary reverse engineering performed by Ajan 99 in this round.

## Independently supportable public evidence

Version-specific Espressif documentation retrieved 2026-12-24:

- [ESP32-C3 ADC oneshot, IDF 6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_oneshot.html), sections Resource Allocation, Read Conversion Result, Hardware Limitations, IRAM Safe, Thread Safety: allocation and configuration can fail; timeout invalidates the raw result; normal read is not ISR-safe; ADC operating modes share hardware; default cache-disabled execution is not supported. Driver thread-safety is not an application-level coherent two-sensor transaction or a hard deadline guarantee.
- [ESP32-C3 ADC calibration, IDF 6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-reference/peripherals/adc/adc_calibration.html), Introduction: chip-to-chip reference variation motivates ADC calibration. Converting a raw code to calibrated voltage is distinct from calibrating the complete thermistor circuit.
- [ESP32-C3 RAM guide, IDF 6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32c3/api-guides/performance/ram-usage.html), Background and Measuring Static Memory Usage: distinguish static allocations, stack and heap, and retain headroom. Actual compiled and runtime metrics are necessary; no inherited byte budget.

Existing independent primary evidence: [Stage 07](../stage-07-thermal-timing.md) corroborates generic divider arithmetic and configuration selection, not measured component values; [Stage 23](../sensor-status-freshness.md) establishes logical routing and separate loop progress, not actual channel role or freshness of successful individual observations. [Ajan 02 SDK R006](../agent02/sdk-r006.md) already records exact compiler and default language/libc distinction; [R013](../agent02/sdk-r013.md) already addresses persistent config/OTA evidence reconciliation. No duplicate discovery count attributed to Ajan 99.

## Independent analytical experiment — generic divider conditioning

Assumption for a textbook ideal resistive divider only: lower resistance R, upper reference resistance R0, normalized voltage x = Vout/Vs with 0 < x < 1. Kirchhoff's law gives R/R0 = x/(1-x). Therefore d ln(R/R0)/dx = 1/[x(1-x)]. This algebra is independent of any private lookup table, implementation, hardware parameters or sensor placement. It does not determine the actual Panda Breath circuit.

Executed a local Python double-precision central-difference check, h = 0.000001, relative tolerance 0.0000001, against that analytic derivative at six arbitrary dimensionless points:

| x | Analytic | Numerical |
|---:|---:|---:|
| 0.10 | 11.111111 | 11.111111 |
| 0.25 | 5.333333 | 5.333333 |
| 0.50 | 4.000000 | 4.000000 |
| 0.75 | 5.333333 | 5.333333 |
| 0.90 | 11.111111 | 11.111111 |
| 0.99 | 101.010101 | 101.010101 |

Reproduction: for each x evaluate f(z)=ln(z/(1-z)); compare (f(x+h)-f(x-h))/(2h) with 1/(x(1-x)), using the stated relative tolerance. All 6/6 checks passed. This confirms the sensitivity expression, not ADC accuracy or a product operating range. Near either rail, a small absolute normalized-voltage error can induce a much larger relative resistance error. The actual uncertainty budget needs independent measured supply, reference resistor tolerance, ADC conversion error, sensor curve tolerance, self-heating, thermal gradients and sensor placement. Do not adopt a rail cutoff, thermistor model, temperature limit or production parameter from this experiment.

## New analyst questions — all OPEN

Each is a proposed original verification scenario, not a private-derived implementation prescription. Existing THERMION requirements remain draft; no gate is closed.

| ID | Question | Independent validation design | Existing relation |
|---|---|---|---|
| A99-062 | ADC resource allocation only partially completes | Fail each allocation/configuration stage in a mock environment; account for owned resources and readiness separately; verify repeat initialization without assuming an actual leak. | SAF-007/008, OPEN-009 |
| A99-063 | ADC timeout or conversion failure is mistaken for a valid observation | Return success, timeout, invalid argument, calibration failure independently; only current valid measurement evidence can justify a valid observation. | SAF-002/003/007 |
| A99-064 | Configured driver resources or execution context differ from assumptions | Inspect actual SDK configuration, API ownership and timing context; distinguish task read, ISR and cache-disabled operation. No private ISR strategy. | SAF-008, OPEN-006/009 |
| A99-065 | ADC calibration is mistaken for complete system calibration | Establish traceable input voltage and independent colocated temperature reference; report separate residuals and uncertainties. No energized device test here. | OPEN-003 |
| A99-066 | Divider conditioning magnifies uncertainty at extreme voltage ratios | Use generic analytical experiment above; vary independent uncertainty inputs; no production threshold inferred. | SAF-007, OPEN-003 |
| A99-067 | Board identification is ambiguous or inconsistent across restarts | Compare independent board identity evidence; model unknown and contradictory identification; no inferred physical mapping or reference value. | OPEN-001/003 |
| A99-068 | Conversion range limits mask out-of-range observations | Test a generic model outside its independently validated domain; report uncertainty distinctly from in-domain endpoints. | SAF-002/003/007 |
| A99-069 | Display smoothing survives a sensor failure and obscures invalidity | Feed good, invalid and recovered observations; preserve status, measurement time and smoothing provenance. No filter design inherited. | SAF-007 |
| A99-070 | Calibration changes while data are being sampled or published | Use an abstract versioned measurement trace; test which calibration belongs to each observation and distinguish raw electrical data from derived values. | SAF-007, OPEN-003 |
| A99-071 | Separate individually valid channel reads are treated as simultaneous | Inject acquisition skew and independently varying timestamps; verify timing assumptions before a cross-channel inference. | SAF-006/007 |
| A99-072 | Calibration storage reports an uncertain outcome | Simulate missing records, failed writes and restart; distinguish live value, durable value, source and validity, without copying private storage schema. | SAF-007/012 |
| A99-073 | Watchdog feed is mistaken for deadline or hardware safety proof | Model task progress without valid measurements or verified output effect; define separate evidence for all three. | SAF-001/008 |
| A99-074 | Static RAM and largest allocatable block are conflated | Compare static sections, free heap, minimum free heap and largest free block with actual allocation outcomes; same build and workload. | OPEN-009 |
| A99-075 | Stack sizing inferred from normal rather than adverse workloads | Record per-task stack measurement coverage in startup, reconnect, error and combined-load scenarios; no inherited stack values. | OPEN-006/009 |
| A99-076 | Resource cost of diagnostics alters observed timing | Compare instrumented and normal profiles with explicit measurement overhead; distinguish a sampling gap from actual deadline miss. | OPEN-006/009 |
| A99-077 | Post-serialization length checks mistaken for allocation bounds | In an independent benign serialization workload measure peak allocation, bounded output and error cleanup separately; no private payloads or corpus. | OPEN-008/009 |
| A99-078 | Declared dependency graph mistaken for actual linked image | Independently collect manifest, resolved lock, configured graph, compilation, linker map and SBOM as distinct evidence. | OPEN-009 |
| A99-079 | Config flag mistaken for selected compiler/libc | Require actual toolchain, effective compilation options and linked archive evidence; coordinate with existing Ajan 02 record rather than reassert SDK discovery. | OPEN-009 |
| A99-080 | A self-consistent evidence archive mistaken for independent execution attestation | Verify hashes, provenance, actual execution witness and completeness separately; preserve historical failures and unexecuted cases. | OPEN-009/010 |
| A99-081 | Optimization removes margin needed under concurrent network and safety workload | Define identical representative and adverse workloads, boot identity and capability-specific memory measures; compare latency distributions and worst observed gaps, not unqualified maxima. | SAF-008/011, OPEN-006/009 |

## Next priority and accounting

20 new questions (A99-062 through 081), 81 cumulative. Six private source/config/tool files, four private research records, four public THERMION records and three public SDK guides consulted; bounded source inspection. One independent analytical experiment, six numerical checks passed; zero firmware tests, zero new independently accepted requirements, zero imported source, zero target builds, zero physical actions, zero safety closures. No claim of strictly independently staffed clean-room compliance. Next comparative focus: network task/resource lifetimes, reconnect and request processing, then recovery transaction semantics with existing Ajan 01/02 coverage checked first. Maintain reference confidentiality and do not change project policy without owner/reviewer disposition.
