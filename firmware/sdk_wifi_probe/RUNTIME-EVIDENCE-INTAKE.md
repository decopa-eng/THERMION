# Wi-Fi diagnostic runtime evidence intake (Rev63)

**Status: offline intake only; runtime admission blocked.** No command in
this procedure runs on a device, enables profiling, links an image, or
authorizes radio, heater, flash, OTA or physical operations.

## Pinned source findings

ESP-IDF `051e4c4eb20346e043cdd47bc388fde75ff8af63`.

- [esp_event.c 999–1044](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L999-L1044):
  invalid arguments, deleting loop and event payload allocation failure
  return before the queue-drop increment.
- [esp_event.c 1056–1095 and 1134–1147](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L1056-L1095):
  profiling counters cover unsuccessful queue sends and successful posts,
  not complete producer emission or dispatch.
- [esp_event.c 1153–1224](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L1153-L1224):
  public dump uses an allocation, a global critical section while formatting,
  and FILE output. With profiling disabled it is a no-op returning ESP_OK.
  It is not an allocation-free, deadline-bounded, atomic observation.
- [default_event_loop.c 92–114](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/default_event_loop.c#L92-L114):
  default task name is sys_evt. Name/address are not immutable identity.
- [wifi_default.c 44–83](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/src/wifi_default.c#L44-L83):
  default start handler may return early after SDK errors; raw STA start
  delivery does not prove default netif action success.

## Offline check

Run from the repo root:
```sh
python3 firmware/sdk_wifi_probe/event_loss_audit.py --selftest
python3 firmware/sdk_wifi_probe/event_loss_audit.py --audit /path/to/local-evidence.json
```

The input format is a strict JSON object with schema
`thm.event-drop-observations.v1`, sdk_commit (above), positive boot_tag
(uint64), profiling_enabled (true), positive max_window_us and max_sample_us
(uint64), and 2–64 snapshots. Each snapshot has consecutive sequence (from 1),
matching boot_tag, began_us and ended_us in the same timer domain, complete
(true), sdk_status (integer 0), and dump (unaltered ASCII output with final
newline). Budgets are externally selected diagnostic bounds, not measured
deadline guarantees. Maximum dump 65536 characters; maximum input 5 MiB.
The checker rejects malformed/empty dumps, ambiguous default loop,
counter regression, changed address, overlap, incomplete sample and budget
failure. It never emits pointer values or the raw dump. Nonzero default-loop
drop count at any observation is a conservative rejection for the entire boot.
Zero observed counts yield only NO_COUNTED_DROP_OBSERVED_NOT_QUALIFIED.
Exit 0 means syntax/counter checks passed with no counted drop observed,
1 means counted drop, 2 means invalid evidence. **None means admission.**
Keep raw dumps local; do not publish raw addresses or confidential payloads.

## Remaining hard gates, not satisfied by a dump

1. Before any separately authorized diagnostic run: an exact linked artifact
   and source/config hash, non-actuating isolated hardware, independent
   power/output isolation and recovery plan, exclusive boot/lifecycle owner,
   explicit operator approval and bounded diagnostic task.
2. Establish actual boot and loop lifetime, source attribution and no wrap,
   full ordered producer accounting (including allocation/post failures
   and producer omissions), pending-event and callback quiescence.
   The closed Wi-Fi implementation does not expose this complete ledger
   through the inspected public interfaces. This remains a blocker.
3. Establish actual association/IP/default-action evidence independently
   of raw start. A successful queue post, marker or handler count is not
   a readiness lease.
4. Use fresh matched runs, only the five approved configuration deltas,
   identical workload, diagnostic overhead, loss and latency observations;
   no overlapping heap sums. Keep runtime CPU accounting distinct from
   wall-time duration and exact cycles. No product admission on this evidence.

The audit is intentionally not connected to the diagnostic qualifier:
no combination of these observations can set upstream_loss_qualified or
runtime_admission true. Host fixtures exercise parser/decision logic only.
Normal and bounded SDK configurations remain unchanged; do not enable
event-loop profiling merely to satisfy an incomplete proof.

Same-agent original development/review, not independent acceptance.

## Rev262 — bounded local evidence file intake

The offline audit previously opened the supplied path without a file-type check, so a writerless FIFO could block before the byte limit was applied. The reader now checks that the path denotes a regular file, rejects final links/reparse points, verifies opened identity, enforces the nonempty size bound and checks size/modification/change timestamps before and after reading. Nonblocking and no-follow open flags are used where available. Run only in a trusted local directory; timestamp and file identity checks do not prove immutable provenance or eliminate every filesystem race, and platforms without those flags have weaker race protection. The Linux helper reproduction passed one valid and five invalid file cases; the committed full selftest including these cases is connected to development consistency CI, pending. No device access, measurement, product admission or upstream-loss qualification follows from this change.

## Rev263 — Rev262 verified

Exact Rev262 4cf67323873840fbeb1c2b2815da021b6f790119 passed all six workflows. Development job 160756072024 and host jobs 160756072382/160756072619 each passed 39 audit cases (four positive/29 negative semantic and one positive/five negative file cases). Both host profiles passed 113 CTest cases; isolated network target job 160756072096 passed. No actual Wi-Fi runtime data or product admission follows. Issue #2 remains open.
