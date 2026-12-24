# Stage 50 — Direct task notifications and stack watermark boundary

Ajan 00 / 2026-12-24. Official 04.00.00.02 BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](task-notification-resource-evidence.json). Selected static operands and branch/call checks against public ESP-IDF v5.3.3. No proprietary implementation or executable bytes distributed.

## THM-RES-073 — direct notification take and TCB fields

The Stage 49 timer task calls 0x420e746e with index zero, clear-count flag 1 and indefinite wait. The selected entry rejects nonzero index, enters a critical section, and reads the current TCB word at +328. Only when zero does it store waiting state 1 at byte +332 and, for a nonzero timeout, call the delayed-list helper and yield. After reentering the critical section it reads the count, clears it if requested or decrements it by one, stores state zero, and returns the original count. This strongly matches public [ulTaskGenericNotifyTake](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L5725-L5798). The selected fields are a 32-bit value and an 8-bit state in the TCB, not separately allocated queue payloads or a measured five-byte incremental cost.

## THM-RES-074 — ISR notification and ready/pending routing

The Stage 49 ISR handler directly calls 0x4038b4fe. The selected entry checks nonnull TCB and zero index, enters its interrupt critical-section candidate, reads the old state, writes state 2, increments the 32-bit value, and considers unblocking only if the original state was 1. The scheduler-suspended branch chooses between unlinking the state-list item and inserting into the ready list (including bitmap and count update), or inserting the event-list item into the pending-ready list at 0x3fc93930. This matches the public [vTaskGenericNotifyGiveFromISR](https://github.com/espressif/esp-idf/blob/v5.3.3/components/freertos/FreeRTOS-Kernel/tasks.c#L6160-L6250) and connects to Stage 47 pending-ready migration. A strict priority comparison can set both the optional higher-priority-woken output and the global yield-pending word. No measured ISR latency, complete interrupt-priority validation or universal no-loss guarantee is inferred. The local count increment has no observed saturation check.

## THM-RES-075 — bounded caller inventory and queue distinction

A mixed-width linear scan of IROM/IRAM direct JAL, C.J/C.JAL and adjacent AUIPC/JALR transfers found one direct transfer to each selected notification entry: timer task 0x4204b95c and timer ISR handler 0x40387d24. This resolves Stage 49's notification candidates. It does not inventory all task-notification APIs or indirect callers. These selected paths use an in-TCB count and state, unlike the separately allocated lwIP mailbox queue objects established in Stages 35–36. Clearing the count on take coalesces the wakeup count; the timer task independently walks due deadlines, so notification count is not a count of callbacks. No queue-to-notification replacement is adopted; payload ownership, ordering, multiplicity and backpressure requirements must be separately assessed.

## THM-RES-076 — stack fill scan and measurement boundary

Selected IROM helper 0x420e7526 substitutes current TCB when the input is null, loads stack base at +48, starts a count at zero and scans consecutive bytes equal to 165 (0xA5), incrementing until a different byte appears. This matches the public FreeRTOS stack high-watermark fill scan and is distinct from Stage 46's fixed 16-byte sentinel and Stage 47 hardware stack bounds. Caller attribution and actual measured watermark remain open. The scan is proportional to consecutive untouched fill bytes, not a fixed-time metric or guarantee of future stack safety.

Independent acceptance: measure notification-to-ready and ready-to-run latency, notification bursts, timer backlog, queue ownership and stack watermarks under isolated representative workloads. Keep safety-critical control deadlines and independent protections separate from network performance optimization. No measured CPU/RAM improvement, firmware changes, deployment, energized hardware or physical P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 93 follow-up:** [Task termination and reclamation](task-termination-reclaim.md) resolves three selected watermark callsites and deferred/immediate cleanup paths. No runtime measurements.
