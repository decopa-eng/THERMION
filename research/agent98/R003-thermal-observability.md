# THERMION — Agent 98 R003 | Unobservable thermal states and diagnostic sampling blind spots

**Date:** 2026-12-24  
**Baseline:** [511fd2a0b67005abbe18b65eafd8d3031e7795b7](https://github.com/decopa-eng/THERMION/tree/511fd2a0b67005abbe18b65eafd8d3031e7795b7)  
**Status:** ORIGINAL DIMENSIONLESS MODEL PASS / PRODUCT IDENTIFICATION AND PHYSICAL VALIDATION OPEN

## 1. Incremental question

Agent 02 AC04–AC10 already document sensor identity, common-mode bias, residual heat, independent supervision and a prior dimensionless matched-plant sweep. Agent 00 Stage 48 addresses the OEM timer hardware. R003 does not repeat these investigations or claim a new OEM disassembly. Instead it asks whether two accurate observed temperatures and unchanged heater demand can fail to identify another thermal state, and whether periodic diagnostics can conceal short events. These complement A98-006/007, AC04/05/07/10/19/20 and THM-OPEN-002–004/006. No standards or certification research.

Public background: EnergyPlus [inside heat balance, 25.2](https://bigladdersoftware.com/epx/docs/25-2/engineering-reference/inside-heat-balance.html) treats surface exchange and mixing as coupled phenomena, while [internal gains, 25.1](https://bigladdersoftware.com/epx/docs/25-1/engineering-reference/zone-internal-gains.html) distinguishes other equipment heat sources and surface heat storage. These are general modeling references, not printer or heater specifications. No implementation or parameter copied.

## 2. Three-node original heat-balance model

Use dimensionless nonnegative excess-temperature states H (heater-associated body), A (observed air), S (another thermal mass or location). Positive heat capacities C_H, C_A, C_S; positive exchange coefficients k_HA and k_SA, positive ambient loss coefficients g_H, g_A, g_S. Independent abstract heat inputs p and q. The equations are original conservation balances, not an inferred OEM topology:

- C_H dH/dt = p - g_H H - k_HA(H-A)
- C_A dA/dt = k_HA(H-A) + k_SA(S-A) - g_A A
- C_S dS/dt = q - g_S S - k_SA(S-A)

The sum of storage changes equals external inputs minus external losses; internal exchange cancels. An actual device may have nonlinear PTC behavior, multiple surfaces, radiation, airflow transients, thermal contact changes, heterogeneous materials and independent protection. This model is intentionally not a product calibration, controller, gain selection or operating limit.

### 2.1 Exact steady-state non-identifiability

Construct five analytically balanced synthetic states with H=2, A=1, p=3, g_H=g_S=k_HA=1, g_A=2. Let k_SA vary, S=1+1/k_SA, q=1+S. Both observed states and heater input stay identical, while hidden state and independent heat input differ. The three balance residuals are checked directly.

| k_SA | Observed H | Observed A | Observed heater input | Hidden S | Independent input q |
|---:|---:|---:|---:|---:|---:|
| 0.25 | 2 | 1 | 3 | 5 | 6 |
| 0.5 | 2 | 1 | 3 | 3 | 4 |
| 1 | 2 | 1 | 3 | 2 | 3 |
| 2 | 2 | 1 | 3 | 1.5 | 2.5 |
| 4 | 2 | 1 | 3 | 1.25 | 2.25 |

All five residual checks passed. These are exact counterexamples to identifying an unobserved state solely from the two steady measurements and the one observed input when exchange and other heat input are unknown. They do **not** assert that Panda Breath has these states, that the chosen parameters are plausible for it, that the hidden node is at a hazardous temperature, or that a dynamic experiment with additional independent measurements cannot identify a fitted plant.

Consequences for independent validation: separate printer-generated heat, heater command and independently measured effect, air mixing, placement and wall/surface measurements. A controller comparison must not conflate a change in plant/independent input with a change in firmware. Neither successful printing nor agreement of two sensors establishes that every location is acceptable. Verify representative locations and installation states through a separately qualified test plan; do not infer a safe limit from this demonstration.

## 3. Transient interaction sweep

Set the abstract heater input to zero for the entire simulation; vary other input q, coupling k_SA, ambient loss g_A, initial stored energy state and hidden heat capacity over three levels each (3^5). Other constants fixed in the original executable research script. Two forward-Euler resolutions (1/64 and 1/128 normalized time step over 24 normalized time units). Positivity, finite state, discrete energy ledger, endpoint and peak resolution differences checked. No output-control algorithm is simulated.

| Actual metric | Result |
|---|---:|
| Distinct parameter cases | 243 |
| Integration steps across both resolutions | 1119744 |
| Cases with at least one positive observed-air increment | 206 |
| Cases with positive analytical initial air slope | 144 |
| Cases with hidden-node peak exceeding both other node peaks | 108 |
| Maximum absolute discrete energy residual | 1.136868e-13 |
| Maximum endpoint difference between resolutions | 2.015282e-4 |
| Maximum peak difference between resolutions | 6.240423e-3 |

The repeated-resolution checks are numerical sensitivity checks, not proof of convergence everywhere or model validity. Counts refer only to the selected grid; no probabilities, risk frequencies, real watts, degrees, seconds, or validated hardware parameters are inferred. The result adds an independent heat-source and spatial ambiguity witness to previous residual-energy research. No physical cutoff, fan configuration, calibration, protection threshold or control strategy is selected.

## 4. Diagnostic periodic sampling ambiguity

An abstract 16-slot periodic signal contains a contiguous event occupying width 1–8 slots; event phase takes each of 16 positions. One instantaneous diagnostic sample is taken at a fixed phase in each period. Exact Boolean event construction compared against a separately written phase oracle.

| Event width (slots) | Phases captured | Phases missed |
|---:|---:|---:|
| 1 | 1 | 15 |
| 2 | 2 | 14 |
| 3 | 3 | 13 |
| 4 | 4 | 12 |
| 5 | 5 | 11 |
| 6 | 6 | 10 |
| 7 | 7 | 9 |
| 8 | 8 | 8 |

128 phase/width combinations checked; 92 missed the event. Repeating the same sample phase does not repair this deterministic aliasing example. Counts are not statistical field failure rates. An additional 16-slot example contains 3 event slots; sampling every fourth slot observes a sum of 1. A diagnostic observer must distinguish measured point samples from independently accumulated event counts, latched extrema, lost records, reset epochs and unknown coverage. Such telemetry is still not proof of protective action or actual deadline satisfaction.

## 5. Candidate cross-domain evidence matrix (not admitted requirements)

| ID | Blind spot | Independent evidence objective |
|---|---|---|
| A98-R003-01 | Secondary heating confounds apparent heater performance | Identify and record independent printer heat sources and measurement intervals in matched tests. |
| A98-R003-02 | Sparse observations fail to identify a hidden thermal state | Document observable locations, independent reference measurements and uncertainty, including thermal contact/mixing and relevant surfaces. |
| A98-R003-03 | One configuration does not represent installation variability | Separate supported mounting/airflow/material configurations and unknowns before generalizing a result. |
| A98-R003-04 | Transient storage and secondary input may persist beyond heater demand | Establish independent output/plant observations and qualified physical protection; do not treat command off as total heat input zero. |
| A98-R003-05 | Point-sampled monitoring hides short periodic events | Distinguish periodic snapshots from event-aware capture, sample gaps and explicit loss. |
| A98-R003-06 | Long-run diagnostics can mislead after reset or missing records | Preserve epoch, cumulative count semantics, interval extrema and actual observation coverage; verify under resource stress independently. |
| A98-R003-07 | Numerical model success mistaken for acceptance | Separate numerical energy bookkeeping, model calibration, test coverage and real product/physical evidence. |

Potential further investigation: quantify observability with independently measured plant data; investigate per-interval diagnostic completeness and bounded telemetry costs; only run real tests when a qualified profile and applicable authorization exist. No product change.

## 6. Reproduction and disposition

[Original executable model](R003-observation-model.js) and [machine-readable evidence](R003-evidence.json). Executed in connector JavaScript; exact model function is preserved. This is an independent analytical/numerical research artifact, not a THERMION module or transferred reference implementation. A98-006 advances to model evidence; A98-007 gains a distinct sampling witness. Actual plant identification, spatial mapping, matched workload, target runtime and physical P0 evidence remain OPEN. All original draft SAF requirements and Independent Clean-Room Firmware policy unchanged. No physical operation, firmware build, standards survey or new acceptance claim.
