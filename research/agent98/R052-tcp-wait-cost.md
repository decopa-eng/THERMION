# THERMION — Agent 98 R052 | Measured host TCP waiting cost and latency trade-offs

**Date:** 2026-12-24  
**Baseline:** 34d9ce64491960ba56876fb478e0447afa2f842a  
**Status:** ACTUAL HOST MEASUREMENT COMPLETE / MATCHED TARGET ACCEPTANCE OPEN

## Scope and source evidence

R051 exercised readiness and directional EOF without measuring CPU consumption. R047 addressed runtime measurement validity. R052 measures receiver-thread CPU time and observation latency under matched useful loopback payloads and three wait strategies. This is a distinct host experiment, not another abstract schedule and not an actual C3 Wi-Fi benchmark. No OEM implementation examined or adopted in this round.

Pinned public SDK references:
- [docs/en/api-guides/lwip.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/lwip.rst) — blob 22a4d1c0019847de6f7e121937fb396b33163159, lines 114,417,582
- [components/vfs/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/Kconfig) — blob 7b874a35bc3fa646a108094fb93ac6c331bd2106, lines 41–69
- [components/vfs/vfs.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/vfs/vfs.c) — blob e0ffc7c4dbb6e73c03f321e0b3eb735ea0a685e7, lines 26,168–182

The IDF guide recommends direct select over poll where possible because poll uses select internally. The guide also states a conditional socket-only select performance opportunity when VFS select support is disabled. The VFS Kconfig and implementation establish the option and conditional socket-select dispatch members. No effective product descriptor inventory, configuration change or actual C3 timing test establishes that disabling VFS support is safe or beneficial for THERMION. Existing task-lifetime restrictions while waiting remain mandatory.

## Actual paired host experiment

[Original fixture](R052-wait-cost.py), [complete compact receipt](R052-evidence.json) blob 6eb1e595b04997769d7d92cbd4d6113a18a0765d. Actual Linux 6.18.64, Python 3.13.5, local IPv4 loopback only. The fixture runs one producer thread and one receiving thread in the same process. Producer waits for start, requests a 20 or 50 ms sleep, timestamps immediately before sendall, sends 64 or 4096 deterministic payload bytes, and orderly half-closes. Receiver validates all bytes and EOF. Three modes: immediate retry on would-block; retry with a requested 1 ms sleep; select with requested 5 ms wait cap. Four matched delay/size cells per mode, five repeats per cell; fixed shuffled order seed 5201. Each mode receives exactly 41,600 bytes, all 60 sessions complete and all payload checks pass. No remote contact.

Receiver thread CPU time uses thread_time_ns; elapsed time uses perf_counter_ns. The first-payload observation interval begins immediately before the producer's sendall, not at packet arrival, so it is not a network RTT or isolated receive-dispatch latency. It includes producer execution and scheduling. The elapsed and CPU intervals include loop, validation and socket handling; the CPU measurement excludes producer-thread CPU and does not include all asynchronous system costs.

| Mode | Sessions | Receiver CPU total ms | Elapsed total ms | CPU/elapsed | Receive calls | Would-block | Select calls | Select timeouts | Sleep calls | First observation median ms | First observation maximum ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| busy | 20 | 722.076 | 726.310 | 99.42% | 430759 | 430719 | 0 | 0 | 0 | 0.080 | 0.291 |
| sleep | 20 | 48.392 | 737.977 | 6.56% | 629 | 589 | 0 | 0 | 589 | 0.903 | 1.868 |
| select | 20 | 22.289 | 716.753 | 3.11% | 40 | 0 | 160 | 120 | 0 | 0.339 | 1.441 |

For this exact host workload, select reduces summed receiver-thread CPU time by 96.91% relative to busy retry, with equal received bytes. Sleep retry reduces it by 93.30%. Busy retry has the lowest observed first-observation median, demonstrating that CPU cost and observation latency must be evaluated separately. Select gives zero would-block receive returns in this sample; that is not a general readiness guarantee. All 120 select timeouts are actual observed timeout outcomes, not a latency measurement of the 5 ms request. The CPU/elapsed ratio is for the receiving thread's measured interval, not system utilization, device CPU load, or energy.

### Matched cells

| Requested delay ms | Payload B | Busy CPU ms | Sleep CPU ms | Select CPU ms | Busy first median ms | Sleep first median ms | Select first median ms |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 20 | 64 | 105.539 | 9.049 | 5.405 | 0.080 | 0.896 | 0.260 |
| 20 | 4096 | 106.056 | 5.653 | 2.245 | 0.080 | 0.275 | 0.311 |
| 50 | 64 | 256.019 | 18.913 | 7.508 | 0.077 | 0.927 | 0.593 |
| 50 | 4096 | 254.462 | 14.777 | 7.130 | 0.089 | 1.135 | 0.426 |

All four matched cells exhibit lower receiver-thread CPU totals in the select variant. Full 60 numeric rows and hashes are retained; source Git blob matches the executed file, and independent sums match the actual local output. No statistical confidence intervals, CPU affinity, controlled host clock, kernel tracing or independent GIL/scheduler isolation. The timing figures are descriptive only, not a worst-case bound. The sleep and select values are fixture choices, not proposed production constants.

## Target acceptance and remaining work

For OPT-CPU and OPT-WIFI, compare equivalent target useful traffic and deadlines with independent local thermal control, actual scheduler/cycle observations and calibrated measurement overhead. Include empty waits, bursts, timeouts, cancellation, error paths, reconnect, and real descriptor ownership/lifetime. Measure target heap, stack and final image costs; inspect actual descriptor requirements before considering a VFS change. Do not copy the host timings, choose a polling policy or claim firmware, RAM, CPU or RF savings on the product based on this experiment. No actual target execution, OEM decoding, firmware modification, deployment, safety waiver or P0 closure. Fixed [optimization progress index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%); measured host evidence strengthens CPU/WIFI research but no new matched target checkpoint closed. Independent Clean-Room Firmware mandatory.
