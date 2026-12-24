# THERMION — Agent 98 R046 | Wi-Fi scan admission and result ownership

**Date:** 2026-12-24  
**Baseline:** 3cce1ec237bd8b1ffc83a1e86c279e8fb6fd0afe  
**Status:** PINNED SDK CONTRACT AND EXECUTED ABSTRACT MODEL COMPLETE / RUNTIME ACCEPTANCE OPEN

## Scope

R038 addressed buffers and TCP windows; R045 addressed PM constraints. This round isolates scanning versus reconnect contention and scan-result ownership. Prior MQTT and network lifetime research was screened, not repeated.

- [research/mqtt-reconnect-lifetime.md](https://github.com/decopa-eng/THERMION/blob/3cce1ec237bd8b1ffc83a1e86c279e8fb6fd0afe/research/mqtt-reconnect-lifetime.md) — 2220aeda2d1e09021fe491b9cbfcc18b6fd01ab4
- [research/agent99/R005-network-lifetime.md](https://github.com/decopa-eng/THERMION/blob/3cce1ec237bd8b1ffc83a1e86c279e8fb6fd0afe/research/agent99/R005-network-lifetime.md) — aa0f0190c3309b96ee3da7d10cef85f69f1033e2
- [research/agent98/R038-wifi-resource-baseline.md](https://github.com/decopa-eng/THERMION/blob/3cce1ec237bd8b1ffc83a1e86c279e8fb6fd0afe/research/agent98/R038-wifi-resource-baseline.md) — 42b231726efd034e9053e02eb26c1a8b00c8195f
- [research/agent98/R045-pm-lock-residency.md](https://github.com/decopa-eng/THERMION/blob/3cce1ec237bd8b1ffc83a1e86c279e8fb6fd0afe/research/agent98/R045-pm-lock-residency.md) — c3735cd81fa734780a03efdc5967b0d9f7f19d42

## Pinned public SDK evidence

- [components/esp_wifi/include/esp_wifi.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi.h) — d37c9da0e6e1c111f3b564fb677e27defbeea7a7, lines 498–515,556–607,634–706
- [components/esp_wifi/include/esp_wifi_types_generic.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi_types_generic.h) — 29c57e5f656cdd2a6361e3323dde334de116bc24, lines 193–202,215–230,255–270,572–587
- [docs/en/api-guides/wifi-driver/station-scenarios.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/wifi-driver/station-scenarios.rst) — 8063481c337a2c87672a5ee9d0d8580d8c78d048, lines 248–270,307,350–386,443–444,887

Two initially guessed guide paths were absent; the pinned tree locates the actual station-scenarios guide. The public contracts state that connection takes priority over an application scan, a scan may fail while connecting, concurrent scans are not adequately supported, and continuous reconnect attempts may starve application scans. A blocked scan and connection-internal scan do not generate the ordinary scan-done event. Scan settings used for connection scans and explicit scans may interact. Default active maximum 120 ms, passive 360 ms and home dwell 30 ms are SDK settings, not measured completion time or production settings. A successful bulk result retrieval releases the driver list; single-record retrieval frees one result and residual results require explicit cleanup if not all retrieved. Counting results alone does not release them. The cleanup return status matters; no assumed successful cleanup after failure. Driver list size and application result-array size are distinct memory demands.

## Executed finite models

[Original JS model](R046-scan-model.js), [evidence](R046-evidence.json). The first run exposed an incorrect model oracle for a scan length exceeding the total horizon. The horizon count was corrected to max(0,H-L+1), and the final published study ran successfully. This was an analyst-model correction, not a discovered product defect.

For busy=1..8, gap=0..8 and contiguous scan duration L=1..8, evaluate every candidate start in four repeating busy/gap periods. A hypothetical scan succeeds only if its entire interval lies in idle slots. Independent count is 4*max(0,gap-L+1); earliest start is busy if gap>=L, otherwise none. 576 profiles; 288 have at least one feasible opportunity, 288 have none, including 64 zero-gap profiles. Three checks per profile. No actual driver scheduling, scan duration, radio traffic, AP success, CPU or physical deadline is modeled. These are not probabilities.

Separately enumerate a single completed scan with n=0..32 records and k=0..n successful single-record reads. A record array model matches n-k residual records in each of 561 cases. Without successful cleanup, 528 cases have a nonempty residual, aggregate 5984 record units; a confirmed clear-success abstraction leaves zero in all 561 cases. A failed cleanup leaves the model ownership unresolved for the 528 nonempty cases; actual failed API side effects are unknown. Counts are record units, not bytes or a leak measurement. No later scan behavior assumed. Combined checks: 2289. This is an ownership and scheduling witness only.

## Acceptance objectives

Record scan/connection admission, completion mode, result generation and release outcomes separately; verify no result ownership remains unresolved on every admitted exit path. Measure actual scan-list and caller-array residency, matching capability heap, CPU time, reconnect/scan completion latency, failed starts, useful throughput and application freshness under equivalent RF and offered load. Do not change retry, channel, security, or timing policies without evidence. No production settings or firmware, actual target run, physical validation, new OEM decoding or P0 closure. Independent Clean-Room Firmware mandatory.
