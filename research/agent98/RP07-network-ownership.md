# THERMION — Agent 98 RP07 | Cross-transport authority and HTTP asynchronous ownership

**Date:** 2026-12-24
**Baseline:** e030d3657503d8bb53ec3c56508bda152ba5572b
**Disposition:** CLOSED-EVIDENCED for bounded source-contract and cross-transport matrix; actual network, identity policy and target validation open.

## New exact target source findings

- [components/esp_http_server/include/esp_http_server.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/include/esp_http_server.h) — f03a5cf95f30b57fc029162c1ea8f824fd69ad67, lines 870–907,1750–1773
- [components/esp_http_server/src/httpd_main.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_main.c) — a273b3bab0fcb4ee2aa0a8cf44bfbd3810effbb0, lines 147–180,212–270,331–350,531–552,581–633
- [components/esp_http_server/src/httpd_txrx.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_txrx.c) — ae2b42e8be4484188386c0b7e776cfe00573993f, lines 657–759
- [components/esp_http_server/src/httpd_sess.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_sess.c) — 351c5ed3c5ee053e476cfa6abbfb7b59f347a488, lines 83–119
- [components/esp_http_server/Kconfig](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/Kconfig) — f606cfb3caeb9b648e41dbc123f0efe99e623ed3, lines 72–89

RP07-FIND-001: Target HTTPD queue-work now uses a counting semaphore sized by LWIP_UDP_RECVMBOX_SIZE, unlike the older selected OEM control-send evidence. Default queue-work is nonblocking on capacity; the configurable blocking path waits with portMAX_DELAY. Send failure returns a slot; normal dispatch returns its slot after the callback, not merely on dequeuing. Shutdown and async-completion wake paths also reserve slots with an indefinite wait argument. This is a configuration- and context-dependent progress boundary: a callback must not depend on its own blocked consumer's progress. No bound established for callback, teardown or wait. Do not treat nonblocking queue-work as implying nonblocking stop/completion. The receive-error branch gives a slot even when no packet was consumed; the source comment acknowledges unbalanced accounting and cites saturation. Saturation alone does not establish exact credit conservation in a partially used mailbox. This is a conditional source concern, not a reproduced drop, deadlock or exploit; actual reachable error paths and lifetime accounting require controlled validation if used.

RP07-FIND-002: async request begin creates a request and auxiliary copy, conditionally copies scratch storage and allocates/copies response headers; selected acquisition failures release previously acquired allocations. memcpy of structures is not recursive ownership of every referenced object. The session is marked busy after successful allocations; normal session processing and LRU selection exclude busy async sessions. The public header requires completion on success and error. In the pinned completion implementation the busy flag is cleared and the request allocations freed BEFORE reserving a control mailbox slot and sending the wake message. A subsequent wake failure returns ESP_FAIL after ownership has already ended. A generic retry-on-error policy using the same request pointer is therefore not a valid inference from the return status. Need separate consumed-ownership, notification and teardown outcomes, and independent server/session lifetime exclusion. No actual failure injected, resource measurements or product defect reproduced. No direct SDK patch proposed.

## Cross-transport matrix

- [legacy-websocket-shutdown.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/legacy-websocket-shutdown.md) — 9c95949c7b6786a2bd876e6eddb1374c5d007c64
- [ble-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/ble-lifecycle.md) — f22af2b2965a1ee56957fff2c8758264a1313052
- [cloud-mqtt-session-lifetime.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/cloud-mqtt-session-lifetime.md) — c658882f839a6a7d001c61d092532abc231d1971
- [mqtt-finalization-lifecycle.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/mqtt-finalization-lifecycle.md) — 34f5a45801fa7c9c7d62a8466f25859574d46148
- [auto-observation-order.md](https://github.com/decopa-eng/THERMION/blob/e030d3657503d8bb53ec3c56508bda152ba5572b/research/auto-observation-order.md) — 66e1342d212eb059fb37c933e893106d2828b1e2

| Boundary | Independent evidence needed |
|---|---|
| HTTP / WebSocket | Current server and session identity, request/work argument ownership, queue result, completion and teardown; numeric descriptor reuse is not identity proof |
| MQTT | Current broker/source/session authority, distinct subscription acceptance, complete validated publication, per-field age/order and cleanup on interruption |
| BLE | Setup authority, host/controller and worker retirement separately established; no assumption of permanent reclaim or thermal authority |
| Cross-transport | Explicit source identity and authority scope; sequence values and transport-local epochs cannot be compared across unrelated sources without an independently defined contract |
| Local override / safety | Independent local safety evidence and revocation/retirement of pending remote work; RP04 stale completion witness remains relevant |
| Diagnostics | Reported connection, admission, completion, error and physical state separately; no stale or incomplete observation used as fresh permission |

Stage 111 already supplies a semantic partial-field ordering model, distinct from R024 memory-snapshot evidence. No duplicate model or count. This source audit adds actual target HTTPD lifetime distinctions and closes the scoped cross-transport review, not THM-OPEN-008 or product security/runtime acceptance. No credentials, private protocol/schema, exploit, copied code, production setting or live-device test. RP08 follows.
