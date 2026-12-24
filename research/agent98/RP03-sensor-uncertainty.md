# THERMION — Agent 98 RP03 | Correlated sensor uncertainty and nonlinear filter equivalence

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** CLOSED-EVIDENCED for the bounded analytical question; actual sensor topology, calibration and physical limits remain external.

## Distinct research question

Agent 02 PAD-08 covers normalized divider sensitivity; Agent 00 Stages 54–57 cover selected conversion, filter and publication behavior; Agent 98 R003 covers hidden thermal state and sampling. The new question is whether shared measurement bias cancels after nonlinear conversion and whether moving an average across that conversion can be justified as a CPU optimization. These are independent mathematical witnesses, not an attempt to identify the OEM circuit, temperature transfer function or real sensor accuracy.

- [research/adc-calibration-arithmetic.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/adc-calibration-arithmetic.md) — 4de720e874d6a7344e456310f0b2d9fbea246d7e
- [research/adc-calibration-cross-version.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/adc-calibration-cross-version.md) — e52f3b435135b6f76f46f515abeb6f5e1ec66
- [research/sensor-publication-coherency.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/sensor-publication-coherency.md) — 3fa4b19057c7ee01e8a9d78af512b93ed13d064a
- [research/adc-filter-workload.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/adc-filter-workload.md) — 0a9e197fc4778c9160efd5e342c28d36a6bb242c
- [research/agent98/R003-thermal-observability.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent98/R003-thermal-observability.md) — 91b0a54ef9da1180ae1575658a2491e86e2ad9d2
- [research/agent02/pin-audit-02.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/agent02/pin-audit-02.md) — 11fc992bf0798b65445a789324f2aee06cbabc7d

## Executed evidence

[Original model](RP03-uncertainty-model.js), [receipt](RP03-uncertainty-evidence.json), blob 257dbb2b99a7114fbd671efc802821f5882826dd. The original JavaScript function was actually executed. Define an invented normalized divider coordinate x/64 and a strictly increasing convex conversion f(x)=x/(64-x), no actual NTC constants. For each ordered pair a,b from {8,10,...,56}, examine common shifts {-4,-2,0,2,4}; compare the resulting differential with f(a)-f(b), and compare the finite shared-shift envelope with the envelope permitting independent shifts. Also enumerate independent channel perturbations {-1,0,1} around each shared shift.

| Metric | Count/value |
|---|---:|
| pairs | 625 |
| commonCases | 3125 |
| unequalCommonDiffChanged | 2400 |
| unequalCommonOrderChanged | 0 |
| equalCommonNonzeroBias | 100 |
| sharedIntervalStrictlyNarrower | 625 |
| sharedIntervalEqual | 0 |
| independentNoiseCases | 28125 |
| noiseOrderOrTieChanged | 990 |
| maxSharedWidth | 10.502564102564104 |
| maxIndependentWidth | 21.333333333333336 |

All 625 shared-shift envelopes are proper narrower-width subsets of the independent-shift envelopes in this selected grid. This is a finite example, not a universal strictness claim. A common monotone shift preserves ordering without independent errors, but changes the differential in all 2400 unequal-input, nonzero-shift cases. Equal channels can agree exactly while both converted values are biased (100 selected cases). With independent perturbations, 990 of 28125 cases change ordering or tie classification; this includes true ties becoming unequal, not just reversals. No physical failure rate inferred.

For the separate nonlinear-average witness, enumerate every ordered five-element tuple drawn from seven invented coordinates 8,16,...,56. Compare average(f(x)) with f(average(x)). Strict convexity follows from f''(x)=128/(64-x)^3 > 0 on the domain. Actual evaluation: 16807 tuples, 7 constant/equal, 16800 strict positive gaps. Maximum selected gap 2.992207792207792; witness 56,56,56,56,8 gives 5.628571428571428 versus 2.6363636363636362. Therefore exact integer raw summation alone does not establish conversion/filter equivalence. The expression is not a thermistor temperature curve and no vendor averaging policy is adopted.

## Independent evidence requirements

Establish physical routing and reference topology; quantify shared and independent error separately, propagate correlated uncertainty through the actual independently validated conversion, and include calibration residuals, placement, time skew, age/epoch and invalid-sample status. Raw safety evidence must not be replaced by a smoothed value or sensor agreement. Compare any lower-cost averaging/conversion arrangement under equivalent accuracy, transient response, validity and protection requirements. Stage 57's coherent publication and R003's hidden-state/aliasing limits remain distinct. No temperature threshold, calibration table, filter design, gain, target resource saving, device execution or P0 closure. RP04 follows.
