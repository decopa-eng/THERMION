# AJAN 01 — Outstanding verification triage

2026-12-24. [Evidence](blocker-triage-01-evidence.json). Owner requested resolution of four outstanding gaps. The previous broad target-verification wording is corrected: isolated target compilation evidence exists, but full validation remains open.

## Prusa stage 02 archival gap — OPEN

Use existing admitted records as references; stage 02 was blocked and is absent. Do not retry or bypass a security denial, reconstruct blocked material, or falsely label stage 02 complete. Any permitted recovery requires review through the applicable authorized control path.

References: [research/agent01/HANDOFF.md](../../research/agent01/HANDOFF.md), [research/agent01/prusa-01.md](../../research/agent01/prusa-01.md), [research/agent01/prusa-05.md](../../research/agent01/prusa-05.md), [research/agent01/prusa-07.md](../../research/agent01/prusa-07.md).

## Actual printer interoperability — UNVERIFIED

Targeted public-source study is complete, not device compatibility. Need authorized device/provider-specific observation evidence and independent review; no actual printer connection available in this session.

References: [research/agent01/prusa-10-evidence.json](../../research/agent01/prusa-10-evidence.json), [research/agent01/traceability-01-evidence.json](../../research/agent01/traceability-01-evidence.json).

## ESP32 target evidence — PARTIAL

R006 verified isolated cross object, R018 verified SDK-managed MQTT component compilation. R019 and R020 relocatable comparison runs failed. Full target application build/link, actual runtime and measured resources remain unverified. Keep the Agent02 workflow owner informed through this record; do not edit its concurrent work.

References: [research/agent02/sdk-r006-ci.json](../../research/agent02/sdk-r006-ci.json), [research/agent02/resource-r018-evidence.json](../../research/agent02/resource-r018-evidence.json), [research/agent02/libc-r020.md](../../research/agent02/libc-r020.md).

## Physical safety — OPEN_P0

THM-OPEN-001 through 005 remain open under existing policy. No instrumented hardware evidence or authorized bench access here. Physical acceptance cannot be inferred from synthetic checks or waived.

References: [research/open-issues.md](../../research/open-issues.md), [spec/requirements.md](../../spec/requirements.md).

## Newly checked results

- [R019 run](https://github.com/decopa-eng/THERMION/actions/runs/51485127033): completed failure, same libc archive chosen for both profiles.
- [R020 run](https://github.com/decopa-eng/THERMION/actions/runs/51485615813): completed failure, Picolibc linker-script location-counter error. Existing Agent02 experiment ownership preserved.
- [Existing research CI](prusa-06-ci.json): 868/868 prior model cases, not rerun.

No security control bypass, no device operation, no physical gate closure or safety-policy change. The stage 02 write gap remains open. No claim of a validated firmware.
