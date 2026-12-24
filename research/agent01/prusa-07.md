# AJAN 01 — Prusa stage 07: public field reports and release-evidence gaps

2026-12-24. [Evidence](prusa-07-evidence.json). Nine issue bodies, selected comments from six issue threads, three PR metadata records.

- [prusa3d/Prusa-Firmware-Buddy #4459](https://github.com/prusa3d/Prusa-Firmware-Buddy/issues/4459) (open): CORE One chamber status and measured/target temperature exposure requested. Recent comments still describe missing data; not proof for every firmware version.
- [prusa3d/Prusa-Firmware-Buddy #5313](https://github.com/prusa3d/Prusa-Firmware-Buddy/issues/5313) (open): CORE One L chamber and filtration fan observation requested; absence must not be interpreted as stopped fan.
- [prusa3d/Prusa-Firmware-Buddy #5570](https://github.com/prusa3d/Prusa-Firmware-Buddy/issues/5570) (open): CORE One+ INDX firmware 8.0.0 reporter describes single active-nozzle-style status without per-tool identity. Consistent with selected status renderer reviewed in stage 04; not a device test.
- [prusa3d/Prusa-Firmware-Buddy #5555](https://github.com/prusa3d/Prusa-Firmware-Buddy/issues/5555) (open): Two models on different firmware reportedly lose application connectivity while printing continues. Reachability indicators do not establish fresh printer observations.
- [prusa3d/Prusa-Firmware-Buddy #5193](https://github.com/prusa3d/Prusa-Firmware-Buddy/issues/5193) (open): Reported network association with application unavailable. Separate network metadata and application availability.
- [prusa3d/Prusa-Link #1044](https://github.com/prusa3d/Prusa-Link/issues/1044) (closed): Chamber and filtration telemetry request redirected to Buddy issues in 2026-12-04 comment; closure is routing, not evidence of implementation.
- [prusa3d/Prusa-Link #1032](https://github.com/prusa3d/Prusa-Link/issues/1032) (closed): Legacy bridge BUSY and delayed telemetry reported with specific firmware combination. 2026-12-10 comment distinguishes changes merged to master from 0.8.1 and prospective release; later release availability not verified.
- [prusa3d/Prusa-Link #1024](https://github.com/prusa3d/Prusa-Link/issues/1024) (closed): Reporter describes missing temperatures on self-built MK2.5S firmware; local change reported effective in follow-up. Closure does not establish released fix.
- [prusa3d/Prusa-Link #1036](https://github.com/prusa3d/Prusa-Link/issues/1036) (closed): Legacy accessory recognition discussion; 2026-12-03 comment describes unit coverage and lack of physical MK2.5S accessory test. No hardware compatibility claim.

## PR metadata
- [prusa3d/Prusa-Firmware-Buddy #5194](https://github.com/prusa3d/Prusa-Firmware-Buddy/pull/5194): Proposed chamber status addition; no merge at observation time. No shipped support inferred.
- [prusa3d/Prusa-Link #1009](https://github.com/prusa3d/Prusa-Link/pull/1009): Merged legacy accessory compatibility change; no release membership independently established.
- [prusa3d/Prusa-Link #1080](https://github.com/prusa3d/Prusa-Link/pull/1080): Merged bridge status behavior change; release membership not independently established.

## Evidence classification
Issue closure is not a shipped fix. A merge is not a tested installation. Do not infer chamber or per-tool observation support from a proposal, and do not infer fresh data or job outcome from connection state. No manufacturer implementation copied, no configuration changes or physical tests performed. This pass adds primary public evidence rather than redundant synthetic tests; prior CI [868/868](prusa-06-ci.json) remains the latest verified result. Stage 02 write gap and real device validation remain open.
