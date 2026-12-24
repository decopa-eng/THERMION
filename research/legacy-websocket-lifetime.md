# Stage 82 — Legacy WebSocket report ownership and asynchronous delivery boundary

Ajan 00 / 2026-12-24. Official five legacy images pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](legacy-websocket-lifetime-evidence.json). Extends Stages 80–81. Distinct from Agent 98 R026 abstract notification-loss model: new primary static evidence, no duplicated model. No vendor implementation, executable bytes or disassembly distributed.

## THM-NET-014A — Selected report serialization lifetime

All five selected report dispatchers gate on a nonzero list-head candidate and initialize a root pointer slot to zero. Stage 80 flag consumers pass the address of that slot into the projection helpers. At the selected end of the dispatcher, a null root skips serialization. Otherwise the root is serialized through a wrapper with format argument 1 and an allocator-hook address. The returned pointer is immediately used by the ROM string-length candidate without a local null branch. The length and pointer feed a fan-out helper. After return the root deletion candidate and serialized-buffer free candidate are invoked. No local fan-out return test precedes cleanup. These are selected static ownership observations, not proof of successful allocation, actual serialization content, or all failure handling.

## THM-NET-015A — Per-client copy and asynchronous queue admission

All five fan-out helpers traverse a linked list (head +0, connection candidates +0/+4, next +8), invoke the same per-client helper for each node, OR the returned result into an accumulator and return that value. The per-client helper requests 16 bytes for a work record, saves two connection fields and the length, then requests exactly the serialized length for a separate payload. The payload copy precedes queue submission. Neither allocation result is locally checked before the selected store/copy. The selected queue call receives the connection handle, callback address and work-record pointer, and its return is forwarded through the helper. No local cleanup on queue rejection is visible in that helper. At the report dispatcher the aggregate result is not locally used.

| Version | Report fan-out | Queue candidate | Work callback |
|---|---|---|---|
| 1.0.1 | 0x420098b0 | 0x420519be | 0x42009798 |
| 1.0.2 | 0x420098b0 | 0x420518f8 | 0x42009798 |
| 1.0.3 | 0x4200a55c | 0x4205750c | 0x4200a444 |
| 1.0.4 | 0x4200a5e4 | 0x42059164 | 0x4200a4cc |
| 1.0.5 | 0x4200a5fa | 0x42058e4c | 0x4200a4e2 |

Selected queue implementation checks null handle/work arguments, builds a 12-byte control message, calls the control-send candidate and branches on a negative result; success returns zero. This agrees with the public [ESP-IDF v5.1.4 httpd_queue_work contract](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_http_server/src/httpd_main.c#L138-L168). SDK reference blob db1500039e9aacd81cb076efc466db1944e91697. Queue admission is distinct from callback execution and peer delivery. If an allocation or queue failure occurs, selected local paths warrant independent fault-injection and ownership testing; no actual leak/crash measured. Allocator wrapper internal policy and complete server shutdown cleanup remain open.

## THM-NET-016A — Callback send and release boundary

The callback clears its 16-byte local frame record, loads the private payload/length, sets type 1 and calls the frame-send candidate with the stored handle and descriptor. The selected path then releases payload and work record through the same free wrapper, without a local send-result branch. This matches the role of the public [httpd_ws_send_frame_async contract](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_http_server/src/httpd_ws.c#L375-L414), blob 01e16b62b630ef3a88ec81cec538cea60319694a, and the selected frame fields. The dirty SDK build prevents symbol-exact attribution. No peer acknowledgement or retry is demonstrated by this path. Do not conflate this WebSocket route with MQTT publish or physical fault resolution.

For a serialized length L, the selected per-client allocation requests total 16+L bytes, before allocator overhead and other objects. For N independently queued copies the nominal sum is N*(16+L), conditional on simultaneous residency. No measured heap occupancy, number of clients, or runtime peak inferred. Independent acceptance should distinguish report creation, queue admission, execution, socket send, peer acknowledgement, cleanup on failed admission, and bounded memory. No vendor layout or policy adopted. All physical P0 gates remain open; no device execution or deployment.

GNU C++23 / ESP-IDF 6.1.1 unchanged. Host-only replay of selected anchors; CI result recorded separately.

**CI execution follow-up:** [run 51537820591](https://github.com/decopa-eng/THERMION/actions/runs/51537820591), job 159279251252, exact commit a653eb8a25a11c1c1d7c0916ead5c16da67a9444. Success; 25/25 new selected static groups and all 38 prior PASS summary lines verified. [CI result](agent00-stage82-ci-result.json). No actual queue or transport behavior measured.

**Stage 83 follow-up:** [allocation failure and shutdown boundary](legacy-websocket-shutdown.md) identifies selected capability mask and conditional null-return path, plus selected stop request/result/wait. Pending-work ownership remains unresolved.
