# Stage 83 — Legacy WebSocket allocation failure and shutdown boundary

Ajan 00 / 2026-12-24. Five official primary images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](legacy-websocket-shutdown-evidence.json). Extends [Stage 82](legacy-websocket-lifetime.md). No vendor code, executable bytes or disassembly distributed.

## THM-RES-025A — Internal byte-addressable allocation

All five selected per-client allocation wrappers call a common capability allocator through one intermediate wrapper. The latter supplies mask 2052 (0x804), matching MALLOC_CAP_INTERNAL (bit 11) plus MALLOC_CAP_8BIT (bit 2) in the public [ESP-IDF v5.1.4 header](https://github.com/espressif/esp-idf/blob/v5.1.4/components/heap/include/esp_heap_caps.h#L31-L41). The 16-byte metadata and exact length payload allocations in Stage 82 therefore request this capability domain, not an unconstrained default allocation. No measured internal heap pressure or actual allocation placement.

## THM-RES-026A — Allocation failure can return null locally

In all five images the selected common allocator saves the base allocation result. On null and nonzero size it calls a failure helper. The helper reads a global function-pointer candidate, returns immediately if null, or calls it indirectly and returns if the callback returns. The allocator then returns the saved result. This is consistent with the public [heap failure contract](https://github.com/espressif/esp-idf/blob/v5.1.4/components/heap/heap_caps.c#L87-L105) and [allocation wrapper](https://github.com/espressif/esp-idf/blob/v5.1.4/components/heap/heap_caps.c#L195-L205). The selected helper does not show an unconditional abort; actual hook registration, callback behavior and all failure paths are not established. A null result is therefore a meaningful conditional case for the unchecked local stores/copy in Stage 82. No actual crash, restart, or leak reproduced.

## THM-NET-017A — Queue admission and stop are different contracts

The selected queue wrapper returns -1 after the negative control-send route and 258 on either null-argument route. The selected stop helper uses the same control-send candidate with a separate zero-initialized 12-byte message. It checks the result, returns -1 on the selected failure route, or waits for state 3 with repeated delay argument 100. The public [httpd_stop contract](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_http_server/src/httpd_main.c#L534-L580) corroborates the identity and milliseconds interpretation; no measured duration or upper bound. The public [control dispatcher](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_http_server/src/httpd_main.c#L221-L235) invokes work callbacks for work messages and transitions to stopping for shutdown. The [server thread exit](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_http_server/src/httpd_main.c#L319-L341) closes control sockets and sessions and marks stopped. Those public regions do not explicitly promise to drain all pending work or destroy arbitrary work arguments. Actual OEM receive/stop ordering, complete cleanup and concurrent producer coordination remain unverified. Stop success is not a delivery acknowledgement.

| Version | Intermediate allocation | Stop control-send call | Stop wait literal |
|---|---|---|---|
| 1.0.1 | 0x4200de82 | 0x42051b16 | 0x42051b4e |
| 1.0.2 | 0x4200ddbc | 0x42051a50 | 0x42051a88 |
| 1.0.3 | 0x42009396 | 0x42057664 | 0x4205769c |
| 1.0.4 | 0x4200941e | 0x420592bc | 0x420592f4 |
| 1.0.5 | 0x4200941e | 0x42058fa4 | 0x42058fdc |

## Independent acceptance boundary

Proposed review requirements, not production policy: allocation failure leaves no orphaned partial ownership; queue rejection leaves producer responsible for cleanup; accepted work has exactly one completion or explicit cancellation owner; shutdown fences new producers and resolves accepted work before releasing its resources; report receipt remains separate from fault inhibition and deliberate re-arm. No specific implementation selected. The selected static anchors cannot prove a leak, correct shutdown, physical behavior or safety. All physical P0 remain open.

Host-only replay checks four selected groups per primary image; no execution of firmware. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**CI execution follow-up:** [run 51539099776](https://github.com/decopa-eng/THERMION/actions/runs/51539099776), job 159283405889, exact commit 677eb7fdc6bd280614637a34c5650f74bfc0724a. Success; 20/20 new selected static groups and all 39 prior PASS summary lines verified. [CI result](agent00-stage83-ci-result.json). No actual allocation failure or shutdown behavior measured.
