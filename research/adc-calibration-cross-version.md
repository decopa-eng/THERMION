# Stage 55 — ADC configuration and cross-version filter evidence

Ajan 00 / 2026-12-24. Pinned public Panda Breath snapshot 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](adc-calibration-cross-version-evidence.json). No proprietary code, lookup values or executable bytes distributed.

## THM-RES-093 — six-image table invariants
All six selected float32 tables were reread. All values are finite and strictly descending; each legacy table matches all 116 reference words, while the selected 04.x table matches the first 100 words. Bounded LUI followed within 24 bytes by matching ADDI yielded two candidates in each legacy image and one in 04.x. These corroborate selected table use, not full control-flow coverage. No raw table values published. This is an independently repeatable check of prior table observations rather than a new claim of thermistor accuracy.

## THM-RES-094 — legacy rolling filter layout
The 1.0.4 selected filter at 0x4200c9ce uses channel-index arithmetic equivalent to 60-byte stride, base 0x3fc96b84, sample offset +8, index +28 and populated count +32. Modulo five and count saturation at five are followed by a summation loop with ROM floating addition, count conversion and division. This corroborates the same five-sample arithmetic mean as 04.x, but not the same layout (04.x selected stride 28). The legacy lookup initializes upper index 115, versus 99 in 04.x. Complete legacy record layout, allocation and other four legacy filter bodies remain unresolved.

## THM-RES-095 — selected ADC configuration and calibration gates
The selected 04.x initializer 0x4200847c passes unit enumeration zero, configures channel arguments 0 and 1 with attenuation enum 3 and bitwidth enum 12, and makes two calibration creation calls with selected four-word configurations [0,0,3,0] and [0,1,3,0]. Public [ADC enums](https://github.com/espressif/esp-idf/blob/v5.3.3/components/hal/include/hal/adc_types.h) and [curve fitting config](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_adc/include/esp_adc/adc_cali_scheme.h) identify 12 dB attenuation, 12-bit channel configuration and default calibration bitwidth; constructor target 0x4206da24 is a strong configuration-based candidate, not a traced body. The selected handle stores and zero-result-to-ready flag stores corroborate separate calibration gates. Actual eFuse coefficients, constructor internals, callback identity, analog range and physical accuracy remain unverified.

## THM-RES-096 — repeatable primary-input validation
Owner authorized free standard GitHub-hosted runners on 2026-12-24. Public repository status verified. The independent host verifier checks pinned manifest sizes/hashes, selected table word equality, finite/strictly descending order, and bounded reference inventory. The proposed isolated standard Ubuntu workflow uses read-only contents access, a five-minute job timeout, exact checkout action SHA, fixed public source commit and allowed paths; downloads only temporary data and never executes vendor firmware or uploads binaries. CI execution status is recorded separately from this static evidence; no runner PASS is claimed until a completed job is observed. No changes to other agent workflows, production firmware or physical P0 gates.

Independent acceptance: prove calibrated error, sample age, filter response and fault propagation using safe isolated inputs. Do not infer physical sensor mapping or adopt vendor lookup values as production requirements. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51502243446](https://github.com/decopa-eng/THERMION/actions/runs/51502243446), job 159163407332, exact input commit 71cf1f0891218d5d7a983606cb254992a3646390. Completed successfully; job logs report Ubuntu 24.04 and all six image checks PASS. [CI result](agent00-stage55-ci-result.json). No target execution or runtime validation.

**Stage 56 follow-up:** [THM-RES-097–100](adc-calibration-arithmetic.md) resolves selected constructor and callback, allocation sizes and derived term workload; no physical calibration accuracy or runtime timing proved.
