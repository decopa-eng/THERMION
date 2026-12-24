# Stage 93 — Task termination, deferred reclamation and stack watermark callers

Agent 00 / 2026-12-24. Official 04.00.00.02 application pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](task-termination-reclaim-evidence.json). Extends Stages 32, 47, 50, 85 and 92. Public [FreeRTOS task deletion](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L1319-L1430), [idle cleanup](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L4563-L4630), [stack watermark and allocation ownership](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L4864-L4943) corroborate selected roles. No OEM implementation, executable bytes or disassembly distributed.

## THM-RES-063A — Deferred and immediate task deletion

The selected deletion entry resolves a null task handle to the current TCB, removes the state-list item, conditionally removes the event-list item and compares the target with current TCB. The self-delete route inserts its state item into the termination list and increments the pending-cleanup counter; the other selected route decrements the current task count, refreshes the unblock-time candidate, exits the critical section and invokes the TCB disposal helper. The idle-loop candidate reads the pending count, removes a termination-list item, decrements both current-task and pending-cleanup counts, leaves the critical section and calls the same disposal helper. This is a selected single-core path consistent with public FreeRTOS. No measured delay between deletion request and memory recovery or guarantee of idle service.

## THM-RES-064A — Allocation ownership and teardown boundaries

The disposal helper calls a cleanup hook and a candidate associated with task TLS storage, then reads the allocation ownership byte at TCB +333. Value 0 selects both stack and TCB release; value 1 selects TCB release only; value 2 selects neither of those frees. The selected release wrapper transfers to the established capability free entry. Two incoming direct transfers to disposal were identified. Twelve bounded direct transfers to task deletion were identified across selected executable regions, including the MQTT worker exit. Stage 85's stopped event and state write precede the worker's null-handle deletion call. The stopped event therefore cannot alone establish that the worker stack/TCB has already been reclaimed. This is not evidence of a runtime leak, resource race or a complete application-level ownership contract.

## THM-RES-065A — Stack watermark caller attribution

The previously resolved watermark helper reads stack base and scans consecutive untouched 0xA5 fill bytes. A bounded direct-transfer screen now identifies three incoming callsites, all with a locally constructed null argument (current task). One selected application site lies in the cloud task region; two further sites remain identified by address only. The metric is a scan of untouched fill, not an observed instantaneous stack pointer or a guarantee of future margin. No actual watermark sample, execution frequency or latency inferred.

Independent acceptance: record task termination request, worker exit acknowledgement and observed resource reclamation separately. Verify stack and TCB ownership, cleanup of application buffers and locks, idle service under load and repeated connect/disconnect lifetimes on an isolated independent target. Compare matched-capability heap snapshots and stack watermarks using representative peak workloads. No stack reduction or scheduling policy adopted. No runtime measurements, firmware execution, deployment or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

Host replay verifies selected groups; CI recorded separately.

**CI execution follow-up:** [run 51559912176](https://github.com/decopa-eng/THERMION/actions/runs/51559912176), job 159352286535, exact commit 2fb94921c2069f11bef20b2870e6f9e7df348b63. Success; 8/8 new selected static groups and all 49 prior PASS summary lines verified. [CI result](agent00-stage93-ci-result.json). No runtime resource reclamation or stack measurement.
