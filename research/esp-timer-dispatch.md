# Stage 49 — ESP Timer task dispatch and periodic backlog

Ajan 00 / 2026-12-24. Official 04.00.00.02 BIN pinned at 2b9596864c24d57048f6ae2f8554dceb617c3241, blob 5ec0b14457892932d9faf7d2a1d7c184c2e8513e. [Structured evidence](esp-timer-dispatch-evidence.json). Selected binary operands and public [ESP-IDF timer implementation](https://github.com/espressif/esp-idf/blob/v5.3.3/components/esp_timer/src/esp_timer.c). No proprietary implementation or binary bytes distributed.

## THM-RES-069 — timer object and direct creation inventory

Selected create entry 0x4204ba5e checks initialization and the arguments, rejects nonzero dispatch argument, then requests calloc(1,32,2052) at 0x4204ba94. This matches the previously identified internal/8-bit heap capability. Selected callback/argument stores are +16/+20, flags +15, list links +24/+28. The selected 56-bit period and flags packing matches the public timer structure. The 32-byte request excludes allocator overhead; neither profiling configuration across other images nor total runtime timer RAM is inferred.

| Selected name | Direct create site | Selected literal period |
|---|---|---:|
| ota_guard | 0x42011acc | 1000000 us |
| button_irq | 0x42015058 | 1000 us |
| mdns_timer | 0x4201e57c | 100000 us |
| btSlp | 0x420237a2 | Unresolved |
| nimble_timer | 0x4202e358 | Unresolved |
| ETSTimer | 0x4204bbf8 | Unresolved |
| phy-track-pll-timer | 0x4204f82e | 1000000 us |

Seven selected direct creation sites and four fixed-period starts are corroborated by DROM names and local operand flow. Two additional direct periodic-start sites have unresolved period arguments. Names are labels, not physical roles; no simultaneous instance count or actual callback rate inferred. The ota_guard create argument includes skip-unhandled byte 1 at the selected stack-relative argument location.

## THM-RES-070 — task context dispatch and ordered list

Selected task creation at 0x4204bb7e uses stack 4096 and priority 22, corroborating Stage 32. The task entry 0x4204b92c waits with clear-count argument 1 and indefinite tick argument, takes the selected lock, loads the task-list head and reads current microsecond time. It removes due entries, loads callback and argument, releases the lock before invoking the indirect callback and reacquires afterward. The selected ISR-side handler at 0x40387d12 calls the notification candidate and conditionally requests yield. The selected task path is corroborated by public timer_task and timer_alarm_handler; full interrupt registration and all callback paths are not traced.

The selected list insertion at 0x40387c90 compares two-word deadlines, walks the next pointer and links before a later deadline or at the tail. Insertion updates the hardware alarm if the inserted item is the head and alarm update was not suppressed. Removal clears the alarm/period and reprograms the next deadline or all-ones sentinel if the list becomes empty. This is selected sorted-list behavior, not constant-time insertion or a measured critical-section duration.

## THM-RES-071 — periodic clamp and two backlog policies

The selected periodic-start helper 0x40387e48 compares the requested 64-bit period with the helper at 0x403817b8, which returns 50 us. It clamps smaller requests before computing current time plus period, checks armed state under lock, stores alarm/period and inserts. 50 us is an accepted minimum request, not a guaranteed scheduling deadline.

The task dispatch loop reads the packed period, checks skip-unhandled flag bit 1 and, on the selected skip path, divides elapsed lateness by period through ROM unsigned division. When the low-word quotient comparison exceeds 1, it sets the next alarm to now plus period; otherwise it adds the period to the previous deadline. Periodic entries are reinserted before callback; one-shot entries clear the alarm. This matches the selected public timer_process_alarm behavior. The old-deadline path may process multiple overdue callbacks; no worst-case catch-up bound or measured overload is established. Distinguish this from the Stage 47 scheduler resume replay and Stage 48 hardware OS tick catch-up.

## THM-RES-072 — deferred deletion and independent acceptance

The selected delete entry 0x4204bace tests armed state, marks an inactive timer with event ID 0xf0de1e1e, clears the period and inserts it in the task list. The task loop compares the marker and invokes free at 0x4204b9a8 instead of a callback. This corroborates selected deferred destruction in task context, not universal lifetime safety. A bounded direct-target sweep found seven create and six periodic-start sites; indirect calls and runtime counts remain unknown.

Independent acceptance: measure timer task stack high-watermark, list length, callback duration, latency and backlog under reconnect/OTA and isolated simulated thermal workloads. Preserve independent safety protections and do not adopt vendor timer settings as production requirements. No physical operation, deployment, firmware modification or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.

**Stage 50 follow-up:** [THM-RES-073–076](task-notification-resource.md) resolves selected direct notification take/give entries and ready/pending routing, and distinguishes notification count from callback count. Runtime latency remains unmeasured.
