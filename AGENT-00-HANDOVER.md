> **Historical record notice (2026-12-29):** This file is Ajan 00's historical research/continuity log, not the current complete software-project takeover. For a new agent taking over all THERMION work, start with [AGENT-TRANSFER-REV588.md](AGENT-TRANSFER-REV588.md), [AGENT-TRANSFER-REV588.json](AGENT-TRANSFER-REV588.json), [AGENTS.md](AGENTS.md), and the live [CURRENT-PROJECT.json](CURRENT-PROJECT.json). Do not treat older stage proposals, role notes or next-action statements in this file as the live execution pointer. Historical research and evidence remain preserved.

---

# THERMION — Ajan 00 continuity / handover

Owner assigned identity Ajan 00 on 24/12/2026. This project identity is retained across new chat windows. Read current main HEAD, this file, research/README.md, research/open-issues.md and spec/requirements.md before continuing. Do not assume the previous chat's HEAD is current; other legitimate research commits may have arrived.

## Current continuation (supersedes earlier status descriptions)

Current baseline: research master Rev10, architecture Rev02.4, workflow Rev04. 342 original tasks, 33 logical modules, 62 runtime binding records, 24 stages and 43 dependency edges. See [current project manifest](CURRENT-PROJECT.json) and [latest workflow receipt](DEVELOPMENT-WORKFLOW-RESEARCH-RECEIPT.json). Independent development admission and all five P0 gates remain open.

Historical Agent 00 analyst ledger, not an exclusive assignment or implementation handoff. Current agent-neutral governance is [AGENTS.md](AGENTS.md); the narrower historical primary lane does not restrict other authorized analysts. Authorized analysts/reviewers use the [task application](spec/RESEARCH-APPLICATION.md) and [content index](spec/RESEARCH-CONTENT-INDEX.md). [Exceptions](spec/research-index/EXCEPTIONS.json) identify 36 uncertain topic routes and 15 weak artifact links; verify relevant ones, not global prerequisites. Independent implementers receive reviewed neutral obligations only.

## Scope and canonical references
- Repository: https://github.com/decopa-eng/THERMION
- Official primary source: https://github.com/bigtreetech/Panda_Breath/tree/2b9596864c24d57048f6ae2f8554dceb617c3241
- Six primary BINs; 7,321,200 bytes, full/embedded SHA-256 and ESP XOR reverified; 36 segment digests and 30 directional IROM overlap counts in primary-fingerprints-evidence.json.
- Target GNU C++23, ESP-IDF v6.1.1 commit 051e4c4eb20346e043cdd47bc388fde75ff8af63. SDK tag verified; target build not yet demonstrated.
- Independent new firmware. Do not consult, include, reuse or modify EmberCore/EmberBase or other replacement firmware implementations. Observational research is not certification of strict independent-team clean-room separation.
- No physical device access, no firmware deployment, no eFuse writes. All P0 hardware/safety gates remain open.

## Latest Ajan 00 work
Stage 17: six button task initialization maps; identical mode-output tables 6/6; event dispatch and read-clear behavior in 1.0.5/04.x; 04.x suppression path. See research/button-mode-cross-version.md and JSON. Prior stage 16 fingerprints and OTA stage 15 are indexed. Physical GPIO load assignments remain candidates.
Other current research records in main (including Bambu stages) should be preserved and read as needed, not overwritten.

## Next useful work, proposed
1. Resolve 04.x BIQU Hub/BLE public compatibility and message lifecycle, avoiding any private credentials or unauthorized device interaction.
2. Trace button event source timing and special GPIO9 path if needed for owner-facing feature parity; verify mode-to-output physical mapping only on an isolated safe bench.
3. Trace network telemetry expiry through auto policy; specify conservative independent behavior and test fixtures.
4. Consolidate independent requirements and verification gaps; do not start deployable implementation or claim release readiness without owner scope and applicable safety evidence.
5. Preserve immutable source hashes, evidence anchors, explicit uncertainty and atomic non-force GitHub updates. Verify committed files by reread.

Handover procedure: continue from current HEAD; use owner-approved Ajan 00 identity. No need to repeat earlier research merely to populate a new conversation. No assertion of background work or full completion.

## Stage 18 — Ajan 00
BLE 04.x service/characteristic table, local RX/TX bounds, GAP lifecycle and host/provisioning task separation documented in research/ble-provisioning-cross-version.md and evidence JSON. Remaining focus: app callback chain, session lifetime/radio shutdown, network telemetry expiry to auto policy and independent requirements consolidation. No live BLE or physical P0 closure. Previous records retained.

## Stage 19 — Ajan 00
Primary 04.x BLE application callback chain and second input bound, distinct TX staging regions and selected initialization-failure cleanup; Bambu mask bits 1/2 directly linked to AUTO temperature inputs. See research/ble-app-auto-cross-version.md and JSON. Timestamp writer found; expiry reader, normal BLE shutdown, alternate telemetry source identity and physical safety remain OPEN. Continue with these gaps, preserve concurrent work. No device operation or P0 closure.

## Stage 20 — Ajan 00
Klipper-associated alternate record identified by serialization and adjacent moonraker_info configuration write; runtime Moonraker support and temperature producer OPEN. Three network timer paths distinguished from telemetry expiry; selected session teardown linked to AUTO state gate. See research/auto-source-freshness.md and JSON. Timestamp consumer and field TTL remain OPEN; no P0 closure. Owner requests status-only chat; detailed findings and evidence belong in GitHub.

## Stage 21 — Ajan 00
Five MQTT events and six event-field offsets matched pinned ESP-MQTT SDK; 424-byte projection reset does not overlap published record; ten numeric mask transfers mapped. Corrected Stage 19 first threshold: BOTH local comparisons consume target temperature x13, actual x28 is snapshot-tracked. See research/mqtt-event-projection.md and JSON. Timestamp expiry reader and per-field TTL still unresolved; no runtime or P0 closure. Status-only chat.

## Stage 22 — Ajan 00
04.x NimBLE init/deinit wrapper and controller enable/disable/deinit candidates corroborated against pinned public SDK; host task run exit and handle clear traced. Direct cleanup callers remain in selected startup-failure path; normal shutdown and measured memory/power savings OPEN. See research/ble-lifecycle.md and JSON. No P0 closure; status-only chat.

## Stage 23 — Ajan 00
Direct sensor status stores and control consumers in 1.0.4/04.x; state-dependent 04.x channel publication; local acquisition-loop timestamp reader and nominal 2-second readiness checks resolved. Not continuous thermal cutoff proof; per-channel success age and second timestamp writer remain open. MQTT expiry remains separate and unresolved. See research/sensor-status-freshness.md and JSON. No physical P0 closure. Status-only chat.

## Stage 24 — Ajan 00
Confirmed routing-associated state values 1/2 feed deferred ntc_bit persistence in 1.0.4 and 04.x; 1.0.4 selected read-back. Second app-loop timestamp writer 0x4200921a linked to readiness, and selected device_not_safe outcome corroborated. Distinguish configuration from fault latch; 04.x restore, write failure handling, continuous interlock and network freshness remain open. See research/thermal-state-persistence.md and JSON. No P0 closure; status-only chat.

## Stage 25 — Ajan 00
04.x ntc_bit read-back at 0x4200a56c resolved. Generic NVS wrappers compared against strict OTA reader; selected old error paths bypass close, 04.x closes after get/set/commit error where open succeeded. Dirty write lacks immediate result check; mode record +6 normalization observed on selected restore/write. See research/nvs-restore-error.md and JSON. All-mode restart, failure retry, runtime durability and physical P0 remain OPEN. Status-only chat.

## Stage 26 — Ajan 00
All six primary images: initial TWDT config 5000 ms, idle CPU0 mask 1, panic false. 04.x direct-call screening and startup/GPIO initialization ordering refined; two output-only records decoded against SDK. No continuous thermal interlock, complete watchdog coverage, reset/ROM/brownout physical safety or runtime proof. See research/startup-watchdog.md and JSON. Status-only chat; P0 open.

## Stage 27 — Ajan 00
04.x SDK reset normalization and getter to recovery diagnostic traced; selected application rollback call at 0x420123ae resolves earlier gap. Distinct 2999/4999/30000 elapsed comparisons documented. Physical reset/ROM/brownout behavior, fallback partition availability, power-loss recovery, actual safe shutdown remain OPEN. See research/reset-recovery.md and JSON. Status-only chat, no P0 closure.

## Stage 28 — Ajan 00
04.x IWDT startup and tick-hook stages structurally matched public SDK; nominal initial 5000/5000 ms and tick-hook 300/600 ms stage values, not measured deadlines. GPIO7 previous-event timestamp bounded reference screen and output mirror/cache stores traced. No independent event-loss cutoff proven; RTC watchdog configuration and physical safety OPEN. See research/interrupt-watchdog-event.md and JSON. Status-only chat, no P0 closure.

## Stage 29 — Ajan 00
04.x RTC watchdog lifecycle: restart inner path and ROM reset/cache calls, distinct panic fallback (nominal 7000 ms), startup disable initializer corroborated by exact CPU0 secondary-stage descriptor. Five direct HAL-init sites screened. Actual brownout configuration, physical bootloader/RTC state, all shutdown handlers, physical safety and event-loss cutoff remain OPEN. See research/rtc-watchdog-lifecycle.md and JSON. Status-only chat; no P0 closure.

## Stage 30 — Ajan 00
04.x registered brownout initializer, five configuration fields, interrupt-driven reset path and SDK HAL corroborated. Shutdown registry five slots; two direct register and one unregister reference identified. Measured voltage, callback semantics, actual power-down and physical heater isolation OPEN. See research/brownout-shutdown.md and JSON. No runtime or P0 closure; status-only chat.

## Stage 31 — Ajan 00
All six primary images: ROM clock query with MHz-to-Hz scaling; 1.0.4/04.x selected APB getter cap and three ROM clock update references each. All five 1.x PS diagnostic references; 1.0.4 candidate argument traced to caller record byte. Actual CPU frequency, DFS, active Wi-Fi PS, 04.x setter, energy savings and physical timing OPEN. See research/clock-power-saving.md and JSON. No P0 closure; status-only chat.

## Stage 32 — Ajan 00
Two-family direct task creation inventory: 22 sites each, known literal stack requests and unknowns distinguished; six-image resource category accounting and UI-size correlation. No runtime peak/heap/stack/CPU or energy measurement; no production sizing decision, P0 remains OPEN. See research/task-resource-inventory.md and JSON. Status-only chat.

## Stage 33 — Ajan 00
04.x two selected MQTT init configurations: Bambu-associated stack/input/output 3072/4096/512 B, outbox limit 0; cloud-associated 4096/3072/1024 B, outbox 8192; both task priority 11. Dynamic create site remains record-driven. SDK allocation and failure/normal selected destroy path traced. No peak heap, TLS/Wi-Fi buffer sizing or actual reclaim measurement; P0 open. See research/mqtt-memory-lifecycle.md and JSON. Status-only chat.

## Stage 34 — Ajan 00
Six images: selected Wi-Fi init 10 static RX, 32 dynamic RX, 16 static TX, 0 dynamic TX, BA window 6; twenty shared fields traced. 04.x outbox 40-byte metadata plus separate payload request, selected nominal 30000-ms expiry and cleanup. Not measured heap or inbound freshness; TLS and active connected PS unresolved. See research/wifi-outbox-resource.md and JSON. P0 open, status-only chat.

## Stage 35 — Ajan 00
Six primary images: selected TCPIP mailbox 32 slots, stack 3584 B, priority 18. 04.x mailbox object 8 B, queue item 4 B and failure free; second six-slot call role unresolved. Generic task wrapper linked to Stage 32. Pinned lwIP/mbedTLS submodules identified; actual TLS buffer sizes, TCP windows and measured heap/CPU remain OPEN. See research/lwip-mailbox-resource.md and JSON. No P0 closure; status-only chat.

## Stage 36 — Ajan 00
04.x six-slot mailbox call attributed to netconn receive queue; selected pbuf free/ref pair, byte ref +14, custom callback and allocation-domain cleanup matched public SDK. Narrow TCP default-literal search yielded no match; actual TCP windows, TLS sizes, fragmentation, runtime heap/CPU and P0 remain OPEN. See research/netconn-pbuf-resource.md and JSON. Status-only chat.

## Stage 37 — Ajan 00
04.x selected TCP PCB initialization: 208-byte object, 5760-byte initial send/receive/advertised windows, MSS 536; 18 memp descriptor sizes; pbuf header 16 B, pool element 1532 B and partial-chain cleanup. Corrected Stage 36 C.LUI omission; 8 literal matches across six images, legacy initial window sizes not proven. Actual TCP/TLS, heap/CPU, physical safety OPEN. See research/tcp-pbuf-allocation.md and JSON. No P0 closure; status-only chat.

## Stage 38 — Ajan 00
Six primary images: selected TLS setup requests 16717/4429 B, matching normal zeroize/free sizes; 04.x conditional handshake requests 220/152/592 B, allocator indirection. Actual TLS peak, compiled resizing options, dispatch target, negotiated crypto and CPU remain OPEN. See research/tls-record-allocation.md and JSON. No P0 closure; status-only chat.

## Stage 39 — Ajan 00
Six-image AES/SHA/RSA/adjacent-region LUI screen; selected 04.x AES DMA and SHA block/DMA calls; 1.0.1 RSA register path; 04.x TLS initial DRAM pointer binding and 2052 internal/8-bit allocation capability. Runtime rebinding, ECC, active cipher, dynamic buffers, measured CPU/heap/power and physical P0 remain OPEN. See research/crypto-allocator-resource.md and JSON. Status-only chat; no implementation or P0 closure.

## Stage 40 — Ajan 00
04.x AES/SHA share lock object 0x3fc9e0a8 and lazy GDMA channel pair. Selected nested HMAC lock candidate; retry 11 attempts/10 delays, RX-failure TX cleanup. Actual lock latency, full DMA release, ECC, runtime CPU/heap/power and physical P0 remain OPEN. See research/crypto-gdma-lock.md and JSON. Status-only chat; no implementation or P0 closure.

## Stage 41 — Ajan 00
Six primary images: 12 identical ECP curve metadata entries, 12-byte stride, zero terminator and executable references; 04.x group list and two lookup helpers resolved. Public C3 dedicated ECC/ECDSA capability not defined, actual ECP/MPI path unproven. GDMA direct delete screen only selected failure call, normal release OPEN. Actual negotiated groups, runtime CPU/heap and physical P0 remain OPEN. See research/ecc-curve-resource.md and JSON. Status-only chat.

## Stage 42 — Ajan 00
04.x capability-aware heap: checked calloc, three priority passes, selected 409600-byte adjusted-size guard (not available RAM), free/minimum counters and four-byte TLSF block overhead; linked TLSF allocation/free paths corroborated. Full coalescing CFG, largest-block helper, runtime fragmentation/CPU/heap/power and physical P0 remain OPEN. See research/heap-tlsf-resource.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 43 — Ajan 00
04.x selected TLSF two-sided coalescing and reinsertion; realloc null/zero, adjacent growth, split and move/failure ownership paths; multi-heap success accounting corroborated. Largest-block helper and full CFG remain unresolved; no measured fragmentation/CPU/heap or physical P0 closure. See research/heap-realloc-coalescing.md and JSON. Status-only chat.

## Stage 44 — Ajan 00
Six images: matching physical SRAM region descriptors, legacy/new stride 16/20; no file-backed IRAM alias/DRAM overlap. 04.x selected static SRAM reservation 130000 B, not heap size. ROM cache reference screen and 04.x selected suspend/resume helpers. Confirmed conditional IRAM callback calls into IROM; cache-off execution not proven, safety-relevant closure concern remains open. See research/sram-cache-boundary.md and JSON. No operation or P0 closure; status-only chat.

## Stage 45 — Ajan 00
04.x runtime ROM reservation via pointer slot 0x3ff1fffc, static range subtraction, region merging, 36-byte heap descriptors and deferred null-handle registration in main task before app_main. Static-only arithmetic 263216 B SRAM remainder, 8164 B RTC remainder before runtime ROM/metadata; actual heap and reclaimed bytes OPEN. See research/startup-heap-reclaim.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 46 — Ajan 00
04.x selected tick increment/wrap, delayed-list swap, pended tick accumulation; ready bitmap CLZ priority selection and equal-priority time slicing; 16-byte stack sentinel check. Full resume replay and interrupt context linkage unresolved; actual CPU, jitter, stack high-watermarks and physical P0 OPEN. See research/scheduler-selection.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 47 — Ajan 00
04.x selected IRAM interrupt enter/exit, nesting counter, ISR stack transition, switch flag and assist-debug stack bounds; nested scheduler suspension and resume pending-ready/tick replay corroborated. Full trap frame, guard violation handling, measured latency/CPU and physical P0 remain OPEN. See research/interrupt-context-resume.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 48 — Ajan 00
Six primary images one exact SYSTIMER base LUI each. 04.x selected 52-bit snapshot, 16 ticks/us, esp_timer counter0/alarm2 one-shot; OS counter1/alarm0 1000-us periodic configuration, hardware ISR catch-up distinct from Stage 47 suspension replay. Actual jitter, oscillator accuracy, CPU cost, legacy tick settings and physical P0 OPEN. See research/systimer-tick.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 49 — Ajan 00
04.x selected ESP Timer 32-byte object, seven named direct creation sites, six periodic-start sites (four fixed periods), 50-us minimum clamp, task dispatch and ordered list, skip vs catch-up, deferred deletion. Actual live timers, callback latency/CPU, two period arguments, full IRQ closure and physical P0 OPEN. See research/esp-timer-dispatch.md and JSON. Status-only chat; no implementation or P0 closure.

## Stage 50 — Ajan 00
04.x selected index-zero notification take/give, TCB +328 count/+332 state, ready/pending routing and yield, one bounded direct caller each (ESP Timer task/ISR), selected stack fill scan. Actual notification latency, queue performance, stack watermark, other notification API callers and physical P0 OPEN. See research/task-notification-resource.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 51 — Ajan 00
04.x selected 84-byte queue control structure, 18 bounded direct dynamic creation transfers, revised core/per-netconn mailbox requests 220/116 B excluding overhead/payloads; selected semaphore/mutex take/give and priority inheritance/restoration. Timeout adjustment body, measured contention, CPU/heap, deadlock analysis and physical P0 OPEN. See research/queue-mutex-resource.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 52 — Ajan 00
04.x selected mutex timeout max(base, remaining waiter), single-held-mutex gate, former-priority bitmap review concern (not reproduced); Event Group 36-byte request, 24 application bits, wait/set/clear/delete, five bounded wait transfers. Thermal/application selected 200 ticks nominally 200 ms per Stage 48; no deadline proof. Independent scheduler invariant tests, latency/CPU/RAM and physical P0 OPEN. See research/mutex-timeout-event-group.md and JSON. No implementation or P0 closure; status-only chat.

## Stage 53 — Ajan 00
04.x selected vTaskDelay, 23 direct transfers (20 local literals), wrap-aware delayed-list and timeout accounting; snapshot-refresh body untraced. Selected application-loop conditional 5 ticks distinct from 200-tick event timeout. Actual timing, complete CFG, deadlock analysis, CPU/RAM and physical P0 OPEN. See research/task-delay-timeout.md and JSON. Status-only chat; no implementation or P0 closure.

## Stage 54 — Ajan 00
04.x selected ADC read lock/critical/release, indirect calibration dispatch; 2 x 28-byte filter records with five samples each, 100-entry bounded lookup, selected both-channel normal path 11 read/10 calibration/10 filter calls; final raw classification distinct from rolling mean. Derived floating helper count not CPU timing. Legacy selected call edges corroborated but filter body not retraced. Actual per-channel success age, calibration internals, physical validity and P0 OPEN. See research/adc-filter-workload.md and JSON. Status-only chat; no implementation or P0 closure.

## Stage 55 — Ajan 00
Six primary tables finite/descending and exact common-prefix words; 1.0.4 rolling mean body now traced (selected stride 60 vs 04.x 28), selected 04.x channel configuration 12-bit/attenuation enum3, curve fitting constructor candidate with two gates. Owner authorizes free standard hosted runners; read-only primary table verifier prepared, execution status separate. Physical P0, runtime performance and calibration internals OPEN. See research/adc-calibration-cross-version.md and JSON. Status-only chat.

Stage 55 CI follow-up: free standard Ubuntu job 159163407332, run 51502243446, verified commit 71cf1f0891218d5d7a983606cb254992a3646390, completed success; six image checks PASS in job logs. See research/agent00-stage55-ci-result.json. No target execution.

## Stage 56 — Ajan 00
04.x selected curve constructor and callback identity resolved, version gate 1, 8+32 B requests per channel, 5 terms for attenuation3, derived 160 B local frame and 50 unsigned divide calls on selected ten-call nonzero batch. Independent host anchor and raw-count envelope tests added to free CI; actual result recorded separately. Physical accuracy, CPU/stack measurements, P0 remain OPEN. No firmware implementation or deployment.

Stage 56 CI follow-up: free standard Ubuntu run 51502931509, job 159165664041, commit 9272b9b6f9bdc4b195073391d19f62fa27ff8bcf, completed success. 6/6 primary images, 12/12 static calibration anchors, 4096/4096 synthetic raw-count cases (not temperature equivalence). See research/agent00-stage56-ci-result.json. Next: sample publication coherency and calibration failure handling, then prioritize remaining project-specific safety evidence over generic SDK review.

## Stage 57 — Ajan 00
04.x five selected error checks converge on abort; independent calibration-ready gates can skip publication while common loop timestamp advances; separate role reads and byte stores, six bounded getter transfers. Independent abstract generation model and static checks added to free CI; no reproduced race/fault or physical safety proof. Next prioritize project-specific fault routing and remaining P0 evidence. No implementation, deployment or P0 closure.

Stage 57 CI follow-up: free standard Ubuntu run 51503618114, job 159167902632, commit fa6db97e15bb5610be76c117756023160e09dd8d, completed success. 12/12 new static publication anchors, 16/16 abstract scenarios (64 cuts, 14 incomplete final snapshots under model assumptions), prior regression checks PASS. See research/agent00-stage57-ci-result.json. Physical P0 remains open.

## Stage 58 — Ajan 00
04.x selected sensor fault branch, conditional mode disable, separate notification word and selected dual-request clear paths. Persistent latch, re-arm, notification consumer, full CFG, physical output timing and P0 OPEN. Stage 57 canonical IDs corrected to THM-SENS-009–012 (Stage 24 retains 005–008). Free CI anchor verifier added; result recorded separately. No implementation or deployment.

Stage 58 CI follow-up: free standard runner run 51504411971, job 159170524549, verified commit ac7b820fbf1a344b9084776b1c1eb26c0e6ee0d8, completed success. 12/12 new static anchors and prior regressions PASS. Next: notification consumer and clear semantics, fault persistence and re-arm evidence; physical P0 open.

## Stage 59 — Ajan 00
04.x selected operation admission increment and guarded decrement, separate busy mask/generation, selected update guard/ack clear and mode-byte clearing. Distinguish from thermal notification/latch. Notification consumer and clear, balanced operation lifetime, actual re-arm and physical P0 OPEN. Free CI anchor checks added; actual result separate. No firmware implementation or deployment.

Stage 59 CI follow-up: free standard runner run 51505079890, job 159172745058, verified commit a5cbebef7ad66d63b288d487f77a39531a123381, completed success. 12/12 new static anchors and prior regressions PASS. Next: notification consumer/clear via wider address dataflow, actual re-arm and persistence, or prioritize unresolved primary P0 static evidence. Physical P0 open.

## Stage 60 — Ajan 00
04.x seven notification wrappers, 17 direct transfers, selected atomic old-value return; startup GP and bytewise literal screen plus bounded constant propagation corroborate limits of notification address search. Consumer/clear, re-arm, complete CFG and physical P0 remain OPEN. Free CI checks transfer inventory and selected anchors, not complete propagation. No implementation or deployment.

Stage 60 CI follow-up: free standard runner run 51505811354, job 159175121607, verified commit 4742fb562d655d7bf810b0a802d5a4f02345e737, completed success. 8/8 new static checks and prior regressions PASS. Notification consumer and clear remain unresolved. Next prioritize remaining primary P0 evidence, especially startup/reset and physical protection boundaries, without repeating bounded negative screens. No physical P0 closure.

## Stage 61 — Ajan 00
Six-image selected BSS zero-fill range verified statically; both prior IRQ request bytes inside range in each version. 04.x additional policy/sensor/notification/guard objects inside, selected RTC zero-span. Physical output polarity, pre-app reset behavior, all later writes, startup validity gate and P0 OPEN. Host CI verifier added; result separate. No target execution or implementation.

Stage 61 CI follow-up: free standard runner run 51506685175, job 159177981357, verified commit d390949bb75c5dbee24441bed61d118a49062d04, completed success. Six startup image groups and prior regressions PASS. Next prioritize application GPIO initialization ordering versus IRQ registration and sensor-validity gates, without assuming physical polarity. All physical P0 open.

## Stage 62 — Ajan 00
Five legacy registered control entries call IRQ setup before two output config helpers; six matching configuration record pairs. Selected 04.x output setup/initial level checks precede IRQ registration; app success flag distinct from per-channel sample validity. Legacy 1.0.1 registered entry/prologue reconfirmed, full function boundary open. Physical polarity, actual timing, first successful sample ordering and P0 remain OPEN. CI verification added; result separate. No implementation or deployment.

Stage 62 CI follow-up: free standard runner run 51507639954, job 159181112142, verified commit be074046732bc2532687d663df29d2435f925e0c, completed success. Six control startup image groups and prior regressions PASS. Next: examine selected GPIO driver output/interrupt configuration implementation and physical protection evidence limits; prioritize nonduplicative P0 evidence and separate startup, IRQ, valid sample and physical inhibit. No P0 closure.

## Stage 63 — Ajan 00
04.x selected GPIO peripheral pointer and level/enable register distinction; 22 x 8 B ISR table request, allocation/rollback, per-pin registration and conditional pending clear around callback. No physical output feedback or event delivery proof. Free CI anchor verifier added; result separate. Physical P0 and implementation remain OPEN.

Stage 63 CI follow-up: free standard runner run 51508409026, job 159183659044, verified commit 7d0a886fcff4740f358e3d65992d9538024e2066, completed success. Ten GPIO service anchor groups and prior regressions PASS (4196 counted checks/cases/groups, not 4196 independent hardware tests). Next prioritize independent physical protection evidence from official hardware documentation and unresolved P0 partition/bootloader boundaries; avoid treating further generic SDK tracing as physical evidence. No P0 closure.

## Stage 64 — Ajan 00
Manufacturer V1.0/V1.1 documentation and software monitor warning classified; no independent cutoff circuit or component proof. Six BIN full-file bytewise partition marker screen (3 raw hits, 0 plausible standard records, 0 MD5 markers); header capacity 4 MiB, divisor 1, simple digest tail only. No actual installed flash, bootloader, eFuse or physical P0 proof. Free CI verifier added; actual result separate. No implementation or deployment.

Stage 64 CI follow-up: free standard runner run 51509068370, job 159185821169, verified commit d2919fd3fdf713ec729aa7a3f9d20c783189f42a, completed success. Six new image groups and prior regressions PASS (4202 counted checks/cases/groups). Manufacturer docs not CI-verified. Actual unit revision, physical protection, installed partition/bootloader/eFuse evidence absent; prioritize remaining primary application-specific evidence or consolidate completed research rather than repeat negative scans. No P0 closure.

## Stage 65 — Ajan 00
04.x selected button timer/list acquisition, integer millisecond timebase and 10 ms window, pending vs published event fields and local dispatch priority; correction: suppression observes update busy generation, not proven mode change. Actual gestures, delivery, partial init failure and physical P0 remain OPEN. Free CI anchor checks added; result separate. No implementation or deployment.

Stage 65 CI follow-up: free standard runner run 51509980327, job 159188798726, verified commit 1dca2fe691f0766b57087f1c3add0a2bb6581f06, completed success. Ten new anchor groups and prior regressions PASS (4212 counted checks/cases/groups). Initial verifier C.LUI width error fixed and preserved in record. Next: unresolved local button action/indicator behavior and implementation-neutral acceptance coverage; actual event delivery, physical mapping and P0 remain OPEN.

## Stage 66 — Ajan 00
04.x selected long-event dirty mask 16 -> marker mismatch -> deferred delay/restart chain, 8 x 76 B bounded record producer, logical previous/current mode output transitions and separate GPIO21 path. Complete reset semantics, event consumer, actual delivery, physical LED roles and P0 remain OPEN. Static CI verifier added; result separate. No implementation or deployment.

Stage 66 CI follow-up: free standard runner run 51510910522, job 159191846236, verified commit 3f983015c20f97170060c613c4263695e9aa8b87, completed success. Ten new anchor groups and prior regressions PASS (4222 counted checks/cases/groups). Next: remaining NVS schema and deferred-write ownership, or local action record consumer if independently resolvable. Actual reset scope, persistence durability, indicator physical behavior and P0 remain OPEN.

## Stage 67 — Ajan 00
04.x 11 selected NVS keys, 1021 B sum of requested record payloads, 11 worker mask checks and 19 direct request-setter transfers. Distinct synchronous Wi-Fi-type path; local non-atomic-looking load/OR/store is not reproduced race. No credential values examined. Actual Flash use, durable writes, caller serialization and P0 OPEN. Free CI verifier added; result separate. No implementation or deployment.

Stage 67 CI follow-up: free standard runner run 51511740680, job 159194534712, verified commit 9ce6e6ac06585db6d6ab7501e94c8460da82ced5, completed success. 18 new counted checks/groups and prior regressions PASS (4240 counted checks/cases/groups, not independent hardware tests). Initial branch update failed; reread current head and non-force retry succeeded. Next: compare legacy NVS metadata and migration boundaries, prioritize nonduplicative research and consolidated evidence. Actual persistence, concurrency, physical P0 OPEN.

## Stage 68 — Ajan 00
Five legacy selected schemas expanded (40 record groups, 120 call-site anchors); 04.x Stage 67 schema cross-linked. Six distinct expected sign markers, mode 16/20/36 B and Bambu MQTT 169/177/169 B requested lengths. Selected payload sums 429/429/565/711/719/1021 B. No migration/ABI compatibility, durable state, actual flash use or P0 proof. CI verifier added; result separate. No implementation or deployment.

Stage 68 CI follow-up: free standard runner run 51512410635, job 159196722220, verified commit 5a56acbc8395a0ba92625c0e1337ad5e971db28a, completed success. 46 new counted groups and all prior regressions PASS (4286 counted checks/cases/groups). Next: examine selected record update consistency and migration failure model using synthetic non-secret data; then consolidate nonduplicative primary evidence. Actual migration, power-loss durability and physical P0 OPEN.

## Stage 69 — Ajan 00
Pinned upstream NVS 5.1.4/5.3.3 per-key contract comparison, 255 directional length cases, 285 abstract interruption prefixes (225 marker-match/incomplete), 570 abstract publication gate scenarios, six nominal entry arithmetic groups. No actual NVS migration, physical power cuts, production design adoption or P0 closure. Host model added; CI result separate.

Stage 69 CI follow-up: free standard runner run 51513093976, job 159198949337, verified commit c8bf6e2c5d20ec7fcece859605508521106a4fec, completed success. 1116 new counted cases/groups and all earlier regressions PASS (5402 counted checks/cases/groups). Initial branch update failed; reread and non-force retry succeeded. Next prioritize consolidation of nonduplicative Ajan 00 primary evidence and identification of residual gaps rather than repetitive model growth. Actual migration, hardware cutoff, flash durability and physical P0 remain OPEN.

## Stage 70 — Ajan 00
Primary analyst catalogue: 68 reports, 12 domains, 276 canonical editorial identifiers, 12 reconciliation records. Stage 64 partition-screen ID corrected to THM-OTA-013 (Stage 27 retains 011); historical 80 MHz header wording corrected to divider-one interpretation. Prior Stage 69 run accounted once: 174 static groups, 5222 synthetic/abstract cases, 6 arithmetic groups (5402 total), zero physical tests. All existing 5 P0/5 P1/1 P2 gates remain open. No new primary CI run or device execution; next prioritize unresolved application-specific evidence and independent acceptance preparation, not repetitive model expansion. See research/agent00-primary-catalogue.md.

## Stage 71 — Ajan 00
Selected record producer one direct incoming transfer; type and optional string bounds, equality-to-eight guard, ring-like insertion using head candidate plus depth, 608 B span and control words contained in verified BSS. Adjacent state helper has one direct incoming transfer, no demonstrated consumer/clear. No actual lost events, complete consumer, hardware state or P0 proof. New host checker added; result separate. No implementation/deployment.

Stage 71 CI follow-up: free standard runner run 51521229598, job 159225286904, verified commit 9d29cfcdecb57ee1cddb62caa72a16ce4f19f339, completed success. 11 new static groups and all prior regressions PASS (5413 counted groups/cases; 185 static, 5222 synthetic/abstract, 6 arithmetic). Consumer unresolved; do not repeat bounded negative scans without a new hypothesis. Next prioritize independently reviewable remaining application behavior and acceptance gaps. Physical P0 OPEN.

## Stage 72 — Ajan 00
New bounded single-register CFG provenance walk: 2685 seeds, 82238 states, 570 step-limit arrivals, eight candidate hits (two addresses, six memory accesses), recovers known depth read/write via preserved x9. No new consumer/clear evidence; no claims of dead code or event loss. Host replay added; CI result separate. Stop repeating this scan; prioritize a distinct application-specific gap or independent acceptance evidence. All physical P0 OPEN.

Stage 72 CI follow-up: free standard runner run 51522157064, job 159228284169, verified commit a78250147a4aabd4bd778644f510e4f1128d73a9, completed success. Nine new counted static replay groups and prior regressions PASS (5422 counted groups/cases; 194 static, 5222 synthetic/abstract, 6 arithmetic). Bounded walk counters independently reproduced; consumer/clear unresolved. Do not repeat equivalent scans. Next focus on distinct application-specific behavior or neutral acceptance criteria. Physical P0 OPEN.

## Stage 73 — Ajan 00
04.x selected drying seconds setter, hours×3600 path, separate 64-bit baseline and remaining counter. Elapsed whole seconds subtracted and baseline rebased to now (fraction not carried locally); completion clamp/report precedes clear of active, enable and intermediate policy, then mask 8 notification. State 2 projection and reporting labels corroborated. No actual timing drift, physical off, full legacy parity or runtime delivery proof. Host checker added; result separate. Physical P0 OPEN.

Stage 73 CI follow-up: free standard runner run 51523764195, job 159233455287, verified commit b37090e3345087291527f56569d96e862004c6a4, completed success. Twelve new static anchor groups and prior regressions PASS (5434 counted groups/cases; 206 static, 5222 synthetic/abstract, 6 arithmetic). Next: investigate legacy drying countdown behavior and duration profile/stop semantics with distinct evidence, not repetitive scans. Physical P0 OPEN.

## Stage 74 — Ajan 00
Five legacy selected hours×3600 setters, separate time baseline and countdown, whole-second decrement and rebase corroborated against 04.x. Legacy terminal clamp/active clear/level-zero/enable clear; disabled route reloads configured duration. Selected preset anchors only. No measured drift, full material attribution, physical off, runtime stop/restart semantics or P0 closure. Host checker added; CI result separate.

Stage 74 CI follow-up: free standard runner run 51525415954, job 159238873669, verified commit 483369871d1f13c3a7233a3f8466de6af86dfbe9, completed success. 22 new static groups and prior regressions PASS (5456 counted groups/cases; 228 static, 5222 synthetic/abstract, 6 arithmetic). Next prioritize distinct unresolved material mapping, cancellation/restart contracts or neutral time-accounting acceptance; avoid duplicate countdown scans. Physical P0 OPEN.

## Stage 75 — Ajan 00
04.x material mapping PLA=1 fallback, PETG_ABS=2, CUSTOM=3; internal lowercase aliases distinct from selected external uppercase parser. Selected preset temperature-like 55/60 with 12 hours, custom loaded fields; explicit start overrides working fields and uses exact seconds, ceil(seconds/3600) separate hours, CUSTOM-only dirty mask 8 before working stores. Stop conditionally attempts disable and reloads configured hours without local success check; distinct reset route invokes stop then mode 1 disabled and PLA setter. No physical off, durable success, exact legacy preset attribution or P0 proof. Host checker added; CI result separate.

Stage 75 CI follow-up: free standard runner run 51527263846, job 159244881234, verified commit 0f336b522c7a0f044b808832cf2aa407269194e9, completed success. 12 new static groups and prior regressions PASS (5468 counted groups/cases; 240 static, 5222 synthetic/abstract, 6 arithmetic). Next prioritize legacy material attribution and independently authored duration accounting/cancel test contracts, without duplicating previous countdown scans. All physical P0 gates OPEN.

## Stage 76 — Ajan 00
Five legacy filament_drying_mode selected branches 1/2/3 map to 55/60 temperature-like literals with 12 hours, or custom byte loads. Common hours setter also reached by direct duration edits and startup restore. Legacy UI label evidence limited to 1.0.3/1.0.4. Five independent synthetic time-accounting examples; not measured drift. Host checker added; CI result separate. Physical P0 OPEN.

Stage 76 CI follow-up: free standard runner run 51528749414, job 159249733252, verified commit 3ebbaadd531e5c1f6214cf7958b6f2c7c689eafc, completed success. 20 new static groups and five synthetic examples, prior regressions PASS (5493 counted groups/cases; 260 static, 5227 synthetic/abstract, 6 arithmetic). Legacy numeric profiles now corroborated across all five; no need to repeat countdown scans. Next prioritize unexamined application behavior or neutral acceptance boundaries, including reset/re-arm and fault recovery. All physical P0 gates OPEN.

## Stage 77 — Ajan 00
04.x selected mode setter returns 0 for guard/bound rejection, 1 for acceptance, with distinct change detection and wake. Two change bytes have selected read/clear and reporting consumers, distinct from unresolved thermal notification word. Selected sensor fault caller does not check disable return; logical clear separately traced. No persistent thermal latch, actual automatic restart, physical off or re-arm proof. Host checker added; CI result separate. All physical P0 OPEN.

Stage 77 CI follow-up: free standard runner run 51530241160, job 159254592728, verified commit 966655ff952f059a29d081830feaaf742b5942cc, completed success. Ten new static groups and prior regressions PASS (5503 counted groups/cases; 270 static, 5227 synthetic/abstract, 6 arithmetic). Two selected reporting flag consumers resolved; separate notification word unresolved. Next prioritize distinct application behavior or independent reset/re-arm acceptance requirements, not redundant scans. All physical P0 gates OPEN.

## Stage 78 — Ajan 00
Six live mode records contained in respective BSS. Five legacy selected direct read/write pointers and offset-zero work-gate loads; derived custom fields and hours setter before saved result branch. 04.x selected 36-byte copy/restore explicitly normalizes drying enable only, separate default initializer clears all three. No actual restored values, automatic physical restart, safe boot, full validation or P0 closure. Host checker added; CI result separate.

Stage 78 CI follow-up: free standard runner run 51531846397, job 159259796988, verified commit dd8b36b2d9abf643aee198636736e2a6f909407b, completed success. 24 new static groups and prior regressions PASS (5527 counted groups/cases; 294 static, 5227 synthetic/abstract, 6 arithmetic). Distinguish configuration persistence from fresh authorization; physical reset/re-arm and all P0 remain open. Next prioritize independently specified startup/fault acceptance boundaries or distinct unresolved behavior; avoid repetitive restore scans.

## Stage 79 — Ajan 00
Five legacy sensor-status branches clear byte zero of the same live persistent mode record used by the selected work gate; each calls two separate literal-one flag helpers. No durable commit, full fault latch, physical off or automatic restart proof. Independent proposed abstract acceptance model 65 reachable states / 1170 edges / 12 named traces; no production policy approval. Host verifier added; CI result separate. All physical P0 OPEN.

Stage 79 CI follow-up: free standard runner run 51533255870, job 159264392145, verified commit 8e9f563be4cd2ebd2b3f12046218c39d8660bcfd, completed success. 5 static groups, 1170 abstract edges and 12 explicit traces newly PASS, prior regressions PASS (6714 counted groups/cases; 299 static, 6409 synthetic/abstract, 6 arithmetic). Proposed acceptance relation only; no production policy approval. Next prioritize unresolved legacy flag consumers/durability and distinct remaining application gaps; all physical P0 OPEN.

## Stage 80 — Ajan 00
Five legacy flag consumer pairs read/clear before projection; first maps live byte zero to work_on, second selects offset 3 ptc_sensor_status first or offset 2 warehouse_sensor_status. Distinct dirty word load/OR/store, mask 8 clear before live-record write, selected wrapper open/set/commit checks and error cleanup boundary. No proven immediate fault-to-dirty link, delivery or durable write. Host checker added; CI result separate. All physical P0 OPEN.

Stage 80 CI follow-up: free standard runner run 51534469052, job 159268335154, verified commit 5413474d4b769a4af2ece168496d96e1a6e566b0, completed success. 25 new static groups and prior regressions PASS (6739 counted groups/cases; 324 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct unresolved dirty producer coupling and reporting lifecycle, not repeated offset scans. All physical P0 OPEN.

## Stage 81 — Ajan 00
158 bounded legacy direct dirty transfers, 65 with literal mode bit (62 exact 8, three 72). Stage 74 provisional dirty_call/target resolved as first reporting flag setter, not NVS. Immediate fault/expiry paths distinct from explicit dirty requests; indirect coupling, durable outcomes unresolved. Host checker added; CI result separate. All physical P0 OPEN.

Stage 81 CI follow-up: free standard runner run 51536304511, job 159274321925, verified commit 6482b2e2ae33262270b691554bc98f3608c8427d, completed success. 20 new static groups and prior regressions PASS (6759 counted groups/cases; 344 static, 6409 synthetic/abstract, 6 arithmetic). Prior expiry attribution corrected. Next prioritize distinct unresolved transport lifetime or remaining application gaps rather than repeat dirty setter scans. All physical P0 OPEN.

## Stage 82 — Ajan 00
Five legacy report dispatchers serialize nonnull root, length, fan-out, delete/free. Per-client 16-byte record plus exact payload copy, queue admission return OR aggregation ignored by selected dispatcher. Callback frame type 1 send then release; no local send-result branch. Queue rejection cleanup and allocation failure handling unresolved; no actual leaks/delivery, physical P0 or target execution. Public SDK v5.1.4 contract correlation. Host checker added; CI separate.

Stage 82 CI follow-up: free standard runner run 51537820591, job 159279251252, verified commit a653eb8a25a11c1c1d7c0916ead5c16da67a9444, completed success. 25 new static groups and prior regressions PASS (6784 counted groups/cases; 369 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize allocator failure policy and pending callback ownership at server shutdown, or distinct 04.x transport path. All physical P0 OPEN.

## Stage 83 — Ajan 00
Five legacy WebSocket allocations request capability 2052 (internal + 8-bit). Common allocator selected null/nonzero size path calls optional hook and returns saved result if hook returns. Queue returns -1/258 on selected failures; distinct stop helper submits 12-byte zero-initialized control message, checks result and waits on state 3 with delay argument 100. SDK source corroboration, no OEM pending-work drain or actual failure proof. Host checker added; CI separate. All physical P0 OPEN.

Stage 83 CI follow-up: free standard runner run 51539099776, job 159283405889, verified commit 677eb7fdc6bd280614637a34c5650f74bfc0724a, completed success. 20 new static groups and prior regressions PASS (6804 counted groups/cases; 389 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct 04.x cloud/transport ownership, or actual OEM control dispatcher and shutdown cleanup; avoid duplicate legacy scans. All physical P0 OPEN.

## Stage 84 — Ajan 00
04.x cloud client init/register/start gates, two QoS 1 subscription requests with selected count threshold 2, disconnect reset and two stop/destroy ownership paths. Generic stop wait uses maximum argument; actual runtime and event correlation unresolved. No private credentials/topics, hardware or P0 closure. Host checker added; CI separate. Next focus actual reconnect timing and authenticated freshness boundaries.

Stage 84 CI follow-up: free standard runner run 51540896765, job 159289335055, verified commit c74c2bada2599432822927d86dd531780d9131d9, completed success. 12 new static groups and prior regressions PASS (6816 counted groups/cases; 401 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize reconnect timing, subscription result correlation and authenticated data freshness; avoid repeating prior scans. All physical P0 OPEN.

## Stage 85 — Ajan 00
04.x both selected MQTT configs keepalive30s, network timeout35000ms, disable SDK auto reconnect1, no selected reconnect/refresh override; consumer defaults10000ms. Abort timestamp/state3/event2; manual reconnect state3 -> clear timeout and bit2; one bounded IROM direct caller Bambu. Task exit closes, deletes outbox, signals stopped bit1 then sets state1. No measured reconnect timing, epoch freshness, delivery or physical P0 closure. Host checker added; CI separate. Next target source freshness and subscription-result correlation or distinct remaining application gaps.

Stage 85 CI follow-up: free standard runner run 51544292747, job 159300525040, verified commit a3396e02f0d438d73ecf3e806eedec40619f7761, completed success. 10 new static groups and prior regressions PASS (6826 counted groups/cases; 411 static, 6409 synthetic/abstract, 6 arithmetic). Next target source freshness and subscription result correlation or distinct remaining application gaps. All physical P0 OPEN.

## Stage 86 — Ajan 00
04.x selected push_status marker at parser+408, return1 callback timestamp precedes field mask. Target bit2 sets 0x3fc9dd54; mapped state bit11 sets 0x3fc9dd55; CONNECTED clears both. Selected AUTO uses state==3 and enable gates, not direct marker reads. Raw signed offset inventory zero loads/five stores, not sound alias analysis. Local subscription branches do not establish correlated acknowledgments. No field TTL, runtime stale-data acceptance or physical P0 closure. Host checker added; CI separate. Next prioritize remaining distinct application gaps, avoid repeated raw-offset scans.

Stage 86 CI follow-up: free standard runner run 51545739099, job 159305322212, verified commit 0e0a24c65106e8e4d4b5ff2b83cee3e1e7b48425, completed success. 10 new static groups and prior regressions PASS (6836 counted groups/cases; 421 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct application gaps and independently reviewed source freshness acceptance, not repeated raw-offset scans. All physical P0 OPEN.

## Stage 87 — Ajan 00
Six selected callbacks reload request after driver call and cache that value without local status branch. 04.x distinct private comparison and public mirror pairs; idle reads requests plus public mirrors, not physical feedback. Checked initial level calls before public mirror clears. No actual mismatch, failed operation, race, hardware or P0 closure. Host checker added; CI separate.

Stage 87 CI follow-up: free standard runner run 51547550018, job 159311320761, verified commit db279bcac2f96a6a3a42428fe8d551d63d9bf455, completed success. 14 new static groups and prior regressions PASS (6850 counted groups/cases; 435 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct unresolved control paths or authentication boundary; no repeated mirror or raw-offset scan. All physical P0 OPEN.

## Stage 88 — Ajan 00
04.x additional GPIO21 intent word written before driver, reread for change notification; four-byte logical idle does not include that word in selected region. Restart coordination byte 0x3fc9dd40 from dirty mask112, four direct getter callers; selected OTA status labels nvs_unavailable/restart_requested/device_not_safe. Stage24 timestamp attribution preserved. No physical state, actual restart or complete admission coverage. Host checker added; CI separate. All physical P0 OPEN.

Stage 88 CI follow-up: free standard runner run 51552509647, job 159327751159, verified commit 9dc6e58f18c13109eb02bc6f9175426d9097512f, completed success. 8 new static groups and prior regressions PASS (6858 counted groups/cases; 443 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct remaining application gaps or authentication boundary, avoiding repeated guard scans. All physical P0 OPEN.

## Stage 89 — Ajan 00
04.x selected MQTT TLS transport and distinct verification construction; cloud callback structurally matches public certificate bundle attach. Seven selected field transfers, no OEM insecure fallback setting or actual peer validation established. No credentials/trust contents or network tests. Host checker added; CI separate. Physical P0 OPEN.

Stage 89 CI follow-up: free standard runner run 51553884084, job 159332240435, verified commit 3a5aad0d35267a82d3769cc3e35edc98fc135629, completed success. 5 new static groups and prior regressions PASS (6863 counted groups/cases; 448 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct application authorization and command admission or other open research, not repeat TLS config scans. All physical P0 OPEN.

## Stage 90 — Ajan 00
04.x BLE application receiver repeats operation-state predicate before parsing and after typed command-field lookup. Selected public cJSON parse/options, object/string type checks, case-sensitive lookup and rejected-object deletion structurally resolved. No authentication, atomic admission, whole-input validation or actual leak proof. Host checker added; CI separate. No credentials, network or physical P0 closure.

Stage 90 CI follow-up: free standard runner run 51555525772, job 159337699698, verified commit 764d8d4a91fd44afb4b9eb946445b76f9e9716ed, completed success. 6 new static groups and prior regressions PASS (6869 counted groups/cases; 454 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct remaining application gaps or consolidation; no proprietary authentication emulation or repeated parser scans. All physical P0 OPEN.

## Stage 91 — Ajan 00
Five legacy reservation tables and count/copy references resolved; six-image SRAM reservations 92624/92640/114544/118128/118320/130000 B; 1.0.5 tail 8 B beyond selected BSS. 04.x vs1.0.4 static +11872 B despite file -114496 B. Pre-ROM remainder only, no runtime free heap or measured gains. Host checker added; CI separate. Physical P0 OPEN.

Stage 91 CI follow-up: free standard runner run 51556965937, job 159342443244, verified commit d83b3f0320bd64961385459dfa2b47d61b2cacde, completed success. 12 new static groups and prior regressions PASS (6881 counted groups/cases; 466 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct resource lifetime gaps and consolidation; avoid duplicate static region scans. All physical P0 OPEN.

## Stage 92 — Ajan 00
04.x heap telemetry: selected free aggregation, 28 B seven-field info record, six summed fields and maximum largest fit, locked per-region block walk and fit adjustment. Resolves Stage42/43 largest helper open question. Per-region minimum sum is not synchronized aggregate minimum. No runtime values, CPU cost, measured gains or P0 closure. Host checker added; CI separate.

Stage 92 CI follow-up: free standard runner run 51558373588, job 159347166767, verified commit 6c0c82dc013cbc9b1cadf6cc3c304ac8dfd31493, completed success. 8 new static groups and prior regressions PASS (6889 counted groups/cases; 474 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct unresolved resource lifetime or consolidation; avoid repeat heap telemetry scans. All physical P0 OPEN.

## Stage 93 — Ajan 00
04.x task delete self -> deferred idle reclamation; non-current -> immediate disposal after critical exit. Ownership byte +333 selects stack+TCB, TCB only or neither. 12 direct deletion calls, two disposal calls, three current-task stack watermark calls. MQTT stop notification precedes self-deletion, not proof of resource recovery. No runtime latency, memory savings, device operation or P0 closure. Host checker added; CI separate.

Stage 93 CI follow-up: free standard runner run 51559912176, job 159352286535, verified commit 2fb94921c2069f11bef20b2870e6f9e7df348b63, completed success. 8 new static groups and prior regressions PASS (6897 counted groups/cases; 482 static, 6409 synthetic/abstract, 6 arithmetic). Next prioritize distinct task creation/stack ownership and resource budget gaps or consolidation; avoid repeat deletion/watermark scans. All physical P0 OPEN.

## Stage 94 — Ajan 00
04.x selected dynamic task creation: stack request passed directly, separate 336 B TCB request, second-failure rollback, zero-init candidate and stack pointer +48 before initialization/ready publication. Conditional site-sum arithmetic only (64,256 B including 16 TCBs), not runtime demand. New pinned-image connector checks 9/9 and independent abstract accounting cases 16/16 PASS; no GitHub Actions result or rerunnable checker for this stage yet. See research/task-creation-rollback-ownership.md. Stage 93 CI total remains 6,897. Next verify distinct helper/target SDK contracts; no target execution, savings or P0 closure.

## Stage 95 — Ajan 00
04.x selected full stack fill, aligned high pointer, 16-byte name bound, priority/list ownership, optional handle publication before ready admission, first-task ready lists and selected strict higher-priority yield. Ten new connector static groups PASS. Stage 94 replay tool now registered in existing free runner workflow together with Stage 95 groups; runner receipt pending. No measured runtime/resource savings, target execution or physical P0 closure. See research/task-initialization-admission.md.

Stage 95 CI follow-up: initial run 51569021569 failed on checker branch operand. Corrected run 51569198524, job 159383415497, exact commit 4cc8936156100f9af4cc9f28cbd711c75b37073f succeeded; 6,932 counted groups/cases (501 static, 6,425 synthetic/abstract, 6 arithmetic). See research/agent00-stage95-ci-result.json.

## Stage 96 — Ajan 00
Selected RISC-V port initial context, alignment, four equal TLS symbol addresses, 160-byte frame reservation and 144-byte zero region. Five new connector static groups PASS; CI pending. No target SDK ABI equivalence, measured savings, or P0 closure. See research/task-context-tls-boundary.md.

Stage 96 CI follow-up: run 51569547153, job 159384557467, verified commit 96e8ad68703a6ecf7e784a078e8d007142cab66c success; 6,937 cumulative cases/groups (506 static, 6,425 synthetic/abstract, 6 arithmetic). See research/agent00-stage96-ci-result.json.

## Stage 97 — Ajan 00
Pinned target SDK source contracts: both RISC-V kernel variants use byte stack units and 16-byte alignment; public frame 148 B/160 B rounded; conditional TLS and configuration allowance arithmetic. 8 source groups, 512 abstract alignment and 16 allowance combinations PASS connector-side; independent runner pending. No target build, measured stack, savings or P0 closure. See research/task-stack-target-contract.md. Prioritize independent target measurement and consolidation rather than repeat scans.

Stage 97 CI follow-up: run 51570228640, job 159386853538, commit 685a36bd2b884b8eec98030127ec310c2b42cbbf success. 7473 cumulative groups/cases (506 OEM static, 8 public source, 6953 synthetic/abstract, 6 arithmetic). See research/agent00-stage97-ci-result.json.

## Stage 98 — Ajan 00
Integrated six-image Flash/SRAM baseline, conditional MQTT/TLS ownership ledger, Wi-Fi/outbox accounting and CPU workload boundaries. Existing evidence reconciled, no new OEM binary anchors or measured savings. See research/primary-resource-ledger.md and evidence JSON. Prioritize independent target build/measurements and distinct gaps; all physical P0 remain open.

## Stage 99 — Ajan 00
Cross-agent compile evidence reviewed; distinct original C++23 TLS object experiment registered (global, zero, constinit, combined, dynamic/destructor profiles), exact SDK/Picolibc generated commands and ET_REL only. Runner pending; no actual target object result yet. See research/task-cpp23-tls-object-experiment.md. Prior CI 7473 unchanged. All physical P0 open.

Stage 99 initial run 51571093213/job 159389722814 FAILED on deprecated volatile increment under strict C++23. Fixture corrected without warning suppression; full rerun pending.

## Stage 100 — Ajan 00
Selected 04.x TLSP pre-delete hook: callback presence, range branch structure, index/data dispatch, null/rejection paths. 4/4 new static connector groups PASS; registered replay pending. Target SDK language TLS, runtime TLS, TLSP and pthread lifetime distinctions reviewed. C++ destructor provider/execution and linked TLS extent remain open. See research/task-tls-cleanup-lifetime.md. CI 7473 unchanged; all physical P0 open.

Stage 100 CI follow-up: run 51571791065, job 159392016466, commit 1095cec2ce863ce233ef33b31d7d952d1c9d03d5 SUCCESS; 4/4 new TLSP groups, 7477 cumulative counted groups/cases. See research/agent00-stage100-ci-result.json.

## Stage 101 — Ajan 00
Exact Espressif GCC tag/commit and upstream-equal selected destructor source confirmed; conditional fallback node ownership, unchecked selected key-operation status review, SDK linker policy and official raw FreeRTOS task destructor test intent identified. Source only, no reproduced leak or target provider/lifetime proof. Stage 99 corrected run last observed in progress. See research/task-cpp23-destructor-provider.md. No new binary anchor/test counts or P0 closure.

Stage 99 closure: corrected run 51571791195, job 159392016720, exact commit 1095cec2ce863ce233ef33b31d7d952d1c9d03d5 SUCCESS, 5/5 original ET_REL profiles. Actual dynamic TLS 5 B, executable section subtotal 118 B, __cxa_thread_atexit unresolved. See research/agent00-stage99-tls-ci-result.json. Count separately from 7477 primary static/source/abstract records; no full link/runtime or physical closure.

## Stage 102 — Ajan 00
Exact target TLS archive attribution experiment registered: recompile only Stage 99 dynamic root, inspect generated C++ macros and candidate archive definitions, explicitly extract one provider member and ET_REL partial link. No final SDK link, runtime or provider result claimed; runner pending. See research/task-tls-archive-attribution.md. Prior 7477 static/source/abstract records and five ET_REL profiles unchanged. All physical P0 open.

Stage 102 closure: run 51572855506/job 159395540529, exact commit 0e754c527c8b008e9a17b152d5ccd3b0695b3a92 SUCCESS. Root SHA matches Stage 99; both C++ archives export registration in atexit_thread.o, explicit libstdc++ member resolves it; root/provider/partial executable input 118/378/496 B. 17 remaining undefined symbols; no final link. See research/agent00-stage102-provider-ci-result.json.

## Stage 103 — Ajan 00
Pinned target linker TLS adjacency, initialized vs NOLOAD zero storage, Picolibc compatibility stub 16/4 B and conditional getreent ABI limitation reviewed. Eight illustrative alignment examples, not added to historic test count. Stage 102 actual receipt recorded. No production settings, measured savings or physical P0 closure. See research/task-tls-placement-compatibility.md.

## Stage 104 — Ajan 00
Stage 102 residual 17 symbols classified exactly once; target guards, conditional unwind wrappers, pthread key/once, GCC allocation candidates, unresolved atexit and fixture callbacks. THM-A00-FIND-104-01: selected pthread_once source publication order; independent abstract 10 interleavings, six first-claim cases, three early-return and one early-use witness. No reproduced race, runtime or product patch. See research/task-tls-residual-dependencies.md and evidence JSON. Prior CI counts unchanged; all physical P0 open.

## Stage 105 — Ajan 00
Pinned C3 single-core CAS boundary and returning allocation failure source audit. THM-A00-FIND-104-01 refined; THM-A00-FIND-105-01 conditional cleanup-node publication ownership. 24 abstract Cartesian combinations executed connector-side, 10 conditional nonpublication witnesses; not reachable-path counts or reproduced leak. Standalone replay not run by CI. Upstream stress and repeated-destructor test intent reviewed, not executed. See research/task-tls-first-use-publication.md and evidence. Prior CI 7477, five ET_REL objects and one partial link unchanged. No P0 closure.

## Stage 106 — Ajan 00
Reread actual Stage 99/102 relocation logs: TLS guard/store and initializer registration dependency, provider once/get/allocate/set and key initializer calls. New focused archive-hash/member identity and bounded fallthrough return-register inspection plus Stage 105 model replay workflow registered; no repeat compile or firmware build. Runner pending, prior 7477/five ET_REL/one partial link unchanged. See research/task-tls-return-flow.md. No P0 closure.

## Stage 107 — Ajan 00
Editorial reconciliation of stages 71–106: 36 distinct stage reports indexed by snapshot blob, supplements Stage70's 68 reports (104 report files total). Stage106 run 51574677122 last observed in progress. No new scan or test counts, all acceptance gates preserved. See research/agent00-primary-supplement.md; prioritize distinct evidence rather than equivalent scans.

Stage 106 CI closure: run 51574677122/job 159401622076, exact head 24b6dbe07467fb4b2dd0bca6235158e87b4624eb SUCCESS. 24/24 independent abstract replay; both provider members byte-identical, three immediate return-register overwrite observations. See research/agent00-stage106-ci-result.json. Bounded TLS desk scope closed; actual runtime/final link and all physical P0 remain open. Primary suite 7477 unchanged; separate replay and archive observations not double counted.

## Stage 108 — Ajan 00
Selected 04.x MQTT fragment reset-and-tail vs direct result-2 rejection, feed return-3 branch, progress/completion and active clear before finalization. Six connector static groups PASS, partly corroborate Stage21; pinned-input CI replay pending. See research/mqtt-fragment-lifecycle.md. No private payloads, runtime, measured savings, or P0 closure. Historical counts unchanged.

Stage 108 CI closure: run 51575607780/job 159404763692, head c72c990e94991757a2c2b053d8127153d23c42b1 SUCCESS; 7483 cumulative primary groups/cases. See research/agent00-stage108-ci-result.json.

## Stage 109 — Ajan 00
Selected common rejection helper returns 3 and clears 64 B; finalizer prior rejection, conditional completion, structural predicate, completion marker and return-1 vs return-2 publication boundary. Six connector static groups PASS; existing checker extended, runner pending. No payload, target operation, complete CFG, measured saving or physical P0 closure. See research/mqtt-finalization-lifecycle.md.

Stage109 CI closure: run 51576197693/job 159406693733 SUCCESS; six new static groups, cumulative primary 7489. See research/agent00-stage109-ci-result.json.

## Stage 110 — Ajan 00
Independent proposed observation acceptance oracle: 256 gate combinations, 10 synthetic age/epoch cases, 64 publication combinations executed connector-side; 330 total, hosted replay pending. No new OEM scan, no production policy/timeouts, no actual runtime or P0 closure. See research/auto-observation-acceptance.md. Prior primary 7489 unchanged.

Stage 110 CI closure: run 51576666298/job 159408247279 SUCCESS, 330 abstract cases separately tracked. See research/agent00-stage110-ci-result.json.

## Stage 111 — Ajan 00
Original order-only partial-field/epoch model, 744 schedules and 2232 policy evaluations connector-side. Avoided Agent98 R024 shared-memory snapshot duplication. Final per-field maximum oracle distinguished arrival/global/field watermarks under synthetic nonwrap assumptions, no production design or protocol sequence assumed. Host replay pending. Primary 7489 unchanged; no physical P0 closure. See research/auto-observation-order.md.

Stage111 CI closure: run 51577335720/job 159410503037 SUCCESS, 744 schedules/2232 policy evaluations, separate from primary. See research/agent00-stage111-ci-result.json.

## Stage 112 — Ajan 00
Pinned heap diagnostic accounting source audit: conditional poison/owner overhead and THM-A00-FIND-112-01 owner deduction aggregation arithmetic. 128 synthetic combinations executed connector-side, no real API/heap defect or measured cost proven. Host replay pending. See research/heap-diagnostic-accounting.md. Primary 7489 unchanged; no physical P0 closure.

Stage 112 CI closure: run 51578329593/job 159413810845 SUCCESS, 128 abstract cases separately tracked. See research/agent00-stage112-ci-result.json.

## Stage 113 — Ajan 00
Pinned SDK local minimum monitor allocation, repeated-start documentation discrepancy, stop lifecycle and region-head insertion identity concern THM-A00-FIND-113-01. 48 abstract cases executed connector-side; no actual SDK defect, measured heap or patch. Host replay pending. See research/heap-monitor-lifetime.md. Primary 7489 unchanged; no P0 closure.

Stage 113 CI closure: run 51579175131/job 159416641331 SUCCESS, 48/48 identity cases. See research/agent00-stage113-ci-result.json.

## Stage 114 — Ajan 00
Multi-region heap metric recurrence refined; THM-A00-FIND-114-01 for repeated owner deduction on largest-free aggregation. Synthetic combinations 726 connector-side, host replay pending. Summed free/minimum deductions remain semantic comparison, not proven bug. See research/heap-aggregate-accounting.md. Primary suite 7489 unchanged; no P0 closure.

Stage 114 initial CI run 51579991463/job 159419398240 FAILED solely at generated combination row-order equality. Fixed checker loop order; evidence/model values unchanged. Rerun pending. See research/agent00-stage114-initial-ci-result.json.

## Stage 115 — Ajan 00
Conditional free metric semantics: heap_caps_get_free_size sums raw multi_heap_free_size, while heap_caps_get_info.total_free_bytes deducts owner size once per matching region. With task tracking and RV32 owner width 4 B, illustrative difference 4N. API intent may differ; not proven defect. See research/heap-api-cross-metric.md. Stage114 checker ordering corrected, rerun pending. No target measurement or P0 closure.

**Stage 114 CI closure:** initial row-order mismatch and subsequent escaped-line-ending SyntaxError are retained in [receipt](agent00-stage114-ci-result.json). Corrected [run 51580943461](https://github.com/decopa-eng/THERMION/actions/runs/51580943461), job 159422554947, commit 3a7e052de98808e66977256559b619b49c34fe13 SUCCESS: 726/726 largest-free combinations and 12/12 summed-metric cases. Findings and source evidence unchanged; historical primary 7,489 unchanged.

## Stage 116 — Ajan 00
Selected 04.x OTA journal writer magic/version/CRC extent and 2288-byte storage-helper request, distinct 64-bit sequence RAM update and subsequent journal-writer call; read-side CRC invalidation clears RAM 2288 B. Eight static groups connector-side PASS, pinned-input CI pending. Exact storage API/provider commit, atomicity and sequence/journal relation remain unresolved. See research/ota-journal-write-order.md. No flash/eFuse/runtime operation or P0 closure.

## Stage 116 — Ajan 00
Selected OTA journal writer builds magic/version, computes CRC over 2280 B, stores CRC, calls shared 2288-B persistence candidate; separate two-word sequence RAM increment/store occurs before journal writer invocation. Read-side CRC failure invokes 2288-B RAM clear. Eight new primary static groups PASS in run 51582023736; first run failed due checker AUIPC/JALR entry offset, fixed and retained. Actual NVS API, durable commit, journal/sequence atomicity unresolved. See research/ota-journal-write-order.md. Primary count 7497. No flash write, eFuse, target execution or P0 closure.


**Stage 116 CI closure:** first run 51581891018/job 159425723493 failed because checker began a ROM AUIPC/JALR call pair at the JALR half; corrected entry address and [run 51582023736](https://github.com/decopa-eng/THERMION/actions/runs/51582023736), job 159426180349, commit 93d8c096626114ab94ff88891b6be6e8880d9a99 SUCCESS, with 8/8 OTA journal order groups and prior primary regressions. [Receipt](agent00-stage116-ci-result.json). Primary suite now 7,497 (530 OEM static, 8 public SDK source, 6,953 synthetic/abstract, 6 arithmetic). No target/flash operation or durability proof.

## Stage 117 — Ajan 00
Pinned ESP-IDF 6.1.1 NVS source: nvs_set_blob writes through Storage::writeItem; nvs_commit implementation is no-op in this backend. BLOB update writes new BLOB_DATA chunks, then BLOB_INDEX, then removes old value; failure cleanup plus startup mismatched-index/orphan-data repair. Corrects generic R006 commit assumption. Mapping Panda 04.x helper 0x4200a1f4 to nvs_set_blob is conditional/unresolved. See research/ota-nvs-blob-transaction.md. No physical power-cut, target flash, or P0 closure; CI pending.

Stage 117 source checker is being refined to assert the exact pinned NVS page geometry and to test the final partial-chunk cleanup branch rather than an earlier error guard. This is a verifier correction only; no source finding or cut-point assumption changed.

Stage 117 refinement: NVS initialization recovery helpers attempt to erase mismatched blob indexes/orphan chunks but discard/contain erase errors and then continue toward ACTIVE. Classified THM-A00-OTA-117-01 as best-effort cleanup under successful storage operations, not a guarantee under repeated erase failure. No corrupted-data reproduction or flash test. See research/ota-nvs-blob-transaction.md.

Stage 117 CI status at handoff: first run 51583043545 failed on the checker selecting an earlier error guard instead of the final chunk-cleanup branch. Checker was corrected to use the final error branch, geometry assertions and best-effort recovery checks were added. Runs 51583318798 and 51583467428 were both in progress at last poll; do not mark CI closed until one completes successfully. These are verifier corrections only; SDK source findings unchanged.

**Stage 117 CI receipt:** [run 51583318798](https://github.com/decopa-eng/THERMION/actions/runs/51583318798), job 159430488980, exact checker commit 2d06b93967578195f0d724676a7e6a5a9d6460e5 SUCCESS: 12/12 pinned NVS source-contract groups and 7/7 abstract cut-point classifications. [Receipt](agent00-stage117-ci-result.json). First run 51583043545 failed due checker branch selection; retained. A later extension adds the best-effort cleanup status assertion; [run 51583467428](https://github.com/decopa-eng/THERMION/actions/runs/51583467428) was still in progress at handoff. Do not attribute the later assertion to the successful 12/12 run.

## Stage 118 — Ajan 00
Pinned 04.00.00.02 helper 0x4200a1f4 has 25 direct JAL xrefs. Two OTA callsites pass exact first-argument key strings ota_journal_v2 (0x3c0f48ec) and ota_status_seq (0x3c0f48fc) to the same helper; distinct other callers use payload lengths 228/290. Shared persistence wrapper is established; final API/provider identity unresolved. Stage117 core CI 51583318798 passed 12/12 + 7/7; later extension 51583467428 failed due missing checker block declarations, now defined. Stage118 pinned-image replay pending. See research/ota-journal-helper-xrefs.md. No flash/power test or P0 closure.

Stage 117 extension CI closure: run 51585030705/job 159436211682 SUCCESS, 13/13 pinned NVS source-contract groups and 7/7 abstract cut-point classifications. The prior 12/12 core run 51583318798 also passed; run 51583467428 failed on missing checker local block declarations, now fixed. See research/agent00-stage117-extension-ci-result.json.

Stage 118 extension: app_nvs namespace is reconstructed for both read/write wrappers; legacy ota_journal lookup precedes ota_journal_v2 read; both versioned keys share read helper 0x4200fe34. Exact NVS API symbol still unresolved. See research/ota-journal-helper-xrefs.md.

## Stage 119 — target SDK version correction
Panda Breath 04.00.00.02 manifest reports ESP-IDF 5.3.3-dirty. Pinned signed upstream tag v5.3.3 (verified tag object 93b06e4ddc4fe7654ab53ad901ade1b6ac954051; commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e) confirms write-through set_blob, no-op commit, versioned BLOB_DATA/BLOB_INDEX replacement, partial chunk cleanup, and best-effort startup repair in the matching release baseline. The dirty build may differ; no exact binary API mapping. See research/ota-nvs-533-target-contract.md.

## Stage 119 CI closure

Signed upstream v5.3.3 pinned-source checker succeeded: run 51586624038/job 159441514552, 16/16 groups. See research/agent00-stage119-ci-result.json. It is not exact 5.3.3-dirty binary equivalence.

## Stage 120 — Ajan 00

v5.3.3 PageManager source explicitly documents power loss after new item write before old delete; latest sequence page chosen and prior duplicate removal attempted. BLOB_INDEX has legacy BLOB fallback; same-page duplicates evict earlier item; interrupted FREEING-page recovery copies then erases. Eight additional source-contract assertions were added to the v5.3.3 checker; CI pending. Source-backed only, no real power cut. See research/ota-nvs-page-manager-recovery.md. No P0 closure.

## Stage 120 CI closure

[Run 51587085855](https://github.com/decopa-eng/THERMION/actions/runs/51587085855), job 159443060637, checker commit 8ba4103ace921004dc7bab7ad4b9593ce0540a06 SUCCESS: 24/24 ESP-IDF v5.3.3 NVS source-contract and power-recovery groups. [Receipt](research/agent00-stage120-ci-result.json). These are pinned public-source checks, not physical power-cut tests or proof of the dirty SDK tree.

## Stage 120 CI closure

[Run 51587085855](https://github.com/decopa-eng/THERMION/actions/runs/51587085855), job 159443060637, checker commit 8ba4103ace921004dc7bab7ad4b9593ce0540a06 SUCCESS: 24/24 ESP-IDF v5.3.3 NVS source-contract and power-recovery groups. Receipt: research/agent00-stage120-ci-result.json.

## Stage 121 — Ajan 00

Conditional one-chunk geometry for a hypothetical 2,288-byte NVS BLOB: 72 payload entries plus BLOB_DATA header and BLOB_INDEX = 74 entries; 52 remain in an empty page. Single-page source-call shape: four partition payload writes / 2,368 B plus 8–9 4-byte raw entry-state writes; total 12–13 abstraction calls / 2,400–2,404 B. These values are strictly conditional on the opaque OTA helper passing exact length 2,288 into NVS; mapping remains unresolved. Includes 53 start-slot and 8 fragmentation model checks. CI pending. See research/ota-nvs-2288-entry-budget.md. No physical flash or P0 closure.

Stage 121 CI closure: [run 51587899156](https://github.com/decopa-eng/THERMION/actions/runs/51587899156), job 159445741856, checker commit 9f3a062cd9815b3f7e7e6e2292b525ff4dfb97bc SUCCESS: 29/29 source/recovery groups, 53/53 conditional one-chunk placement cases and 8/8 fragmentation metadata cases. See research/agent00-stage121-ci-result.json. All entry/write totals remain conditional on an unproven exact 2,288-byte NVS payload mapping.

## Stage 122 — Ajan 00: OTA NVS API ABI binding

Resolved the generic OTA persistence helper to NVS BLOB APIs with strong static evidence. Writer 0x4200a1f4: nvs_open(default partition "nvs", namespace "app_nvs", NVS_READWRITE) → nvs_set_blob → conditional nvs_commit → nvs_close; app-level operation guard brackets the whole open/write/close path. Journal BLOB length is exactly 2,288 bytes; ota_status_seq is 8 bytes. Reader 0x4200fe34: open read-only → nvs_get_blob (ItemType 0x41 bridge) → close. Both keys share the read helper. Legacy ota_journal is erased by nvs_erase_key; commit attempted only after erase success; handle always closed; then ota_journal_v2 is read. Prior Stage 118 "legacy read/migration" wording is incorrect and superseded by this evidence. NVS internal lock wrappers at 0x4204d8a0/8b0 use shared global 0x3fc9e0cc and correlate with v5.3.3 Lock::_lock acquire/release; separate outer application guard primitive remains unresolved. CI run 51592081577/job 159459664069 success. See research/ota-nvs-api-abi-binding.md and research/agent00-stage122-ci-result.json. Vendor dirty SDK equivalence and physical power loss remain untested.

## Stage 123 — Ajan 00: OTA journal format and CRC integrity

High-confidence ESP32-C3 identification from two ROM fingerprints: firmware calls 0x40000354 as memset and 0x40000628 as CRC32-LE, matching pinned ESP-IDF v5.3.3 ESP32-C3 ROM linker maps. ota_journal_v2 is a 2,288-byte BLOB: magic 0x4f544131 at offset 0, format version 2 at offset 4, four 568-byte fixed slots, state byte +564 and progress +565. CRC32-LE seed zero covers bytes [0,2280), expected CRC at 2280; last 4 bytes remain unexplained. Missing NVS key 0x1102 zero-fills and continues fresh; other read errors/header/version/CRC failures zero-fill and clear a separate validation flag. Slot state 0 skips; nonzero states up to 7, progress <=100; states 1–5 counted, 6–7 not. A per-journal count threshold of 1 changes the validation path; semantic label unresolved. ota_status_seq is 8 bytes, local default {1,0}; NOT_FOUND accepted only if scan-derived s6==0. CI run 51597394655/job 159477418159 success; checks 3/3 + 5/5 + 6/6 + 3/3 + 8/8. See research/ota-journal-schema-integrity.md and research/agent00-stage123-ci-result.json. No physical power-cut or target run.

## Stage 124 — Ajan 00: 64-ID OTA status sequence reservation

Resolved 0x4200ff08 as a persistent high-water allocator for the exact 8-byte ota_status_seq NVS BLOB. Two 64-bit mirrors: persisted exclusive boundary at globals -560/-556; volatile next-ID cursor at -552/-548. When cursor is below boundary, allocate RAM-only. At boundary, persist cursor+64 with low-word carry into high word; only after NVS success publish the new persisted bound, increment cursor by1 and return the prior cursor. High word must stay below 0x00200000, giving an exclusive 2^53 value-space ceiling. Logical NVS set_blob frequency is once per64 IDs (98.4375% fewer set calls vs hypothetical per-ID persistence, not measured physical wear). Reboot loads exclusive boundary and skips unused IDs from prior window (up to64 if reset before first return), preventing intentional ID reuse. Three direct OTA coordinator call sites: 0x420123e2, 0x42012422, 0x42012574; exact consumer business semantics unresolved. CI run 51599270920/job 159483694702 success; 4/4 mirrors,3/3 compare/fallback,5/5 +64/carry/ceiling,7/7 NVS/cursor,3/3 callers. See research/ota-sequence-reservation.md and research/agent00-stage124-ci-result.json. No physical power-cut test.

## Stage 125 — Ajan 00: OTA sequence ID → JSON status event

The three direct calls to allocator 0x4200ff08 pass the same stack output pair sp+24/sp+28. The common report path reloads it and calls ESP32-C3 ROM libgcc `__floatundidf` at 0x40000804. The resulting double is inserted into the JSON object under exact key `sequence` at 0x3c0f4290 via wrapper 0x42047102 (numeric-node factory 0x4204707a, object insertion 0x42046406). The same object is passed to event-builder 0x4200c9f2 with event-name string `ota_device_status` at 0x3c0f429c. Stage 124's exclusive high-water ceiling keeps every returned integer below 2^53, so conversion to IEEE-754 double preserves exact sequence values. CI run 51600782377/job 159488734454 success: 3/3 allocator slots, 2/2 strings, 1/1 ROM conversion, 7/7 JSON numeric ABI, 5/5 event-builder flow. See research/ota-sequence-event-trace.md and research/agent00-stage125-ci-result.json. Transport and backend schema remain unresolved.

## Stage 126 — Ajan 00: OTA JSON event discriminators and field types

The event validator at 0x4200c9f2 uses ESP32-C3 ROM strcmp 0x4000036c to distinguish `ota_upgrade` (0x3c0f4278) from `ota_device_status` (0x3c0f429c). JSON type checks read a one-byte tag at node offset +12: Number=8 (0x42047214), String=16 (0x42047226), Object=64 (0x42047238). The `ota_upgrade` path validates cmd_id:String, status:String, biz_code:Number, message:String. The `ota_device_status` path validates sequence:Number, release_version:String, and nested components.hw0003:String. Another event branch references stage/task_id/progress/error_code/message but is not yet named or fully specified. CI run 51603047999/job 159496300733 success: 8/8 strings, 2/2 strcmp, 6/6 lookups, 3/3 type helpers, 4/4 ota_upgrade, 2/2 ota_device_status, 4/4 nested component checks. See research/ota-event-schema-validation.md and research/agent00-stage126-ci-result.json. No server or device runtime test.

## Stage 127 — Ajan 00: archived OTA protocol generation delta

Compared pinned Panda Breath images 1.0.1–1.0.5 against 04.00.00.02. All five 1.x images contain legacy /ota, ota_fw, ota_img, ota_get_img and generic pushall/sequence_id strings, while none contains ota_device_status, ota_status_seq, ota_journal, ota_journal_v2 or ota_upgrade. 04.00.00.02 has the new OTA journal/event marker family, lacks the archived /ota image-fetch marker family, but still retains generic pushall/sequence_id. These are separate sequence mechanisms: pushall sequence_id versus the 8-byte NVS ota_status_seq and numeric ota_device_status.sequence. The literal ota_journal key erased in 04.00 is absent from all five archived 1.x images; its source generation is unresolved and must not be attributed to them. CI run 51603255869/job 159497002478 success: 5/5 old marker families, 5/5 pushall, 5/5 absence of new markers, 1/1 new firmware marker presence, 1/1 pushall retained, 1/1 old route absent. See research/ota-generation-delta.md and research/agent00-stage127-ci-result.json. Image SHA-256 inventory is recorded in evidence.

## Stage 128 — Ajan 00: OTA task-result fallback schema

The third validator branch after rejecting event names ota_upgrade and ota_device_status has no third event-name strcmp, so its product-level name remains unknown. It requires stage:String, task_id:Number, cmd_id:String, progress:Number. When stage=="FAILED", error_code must be String and match one of 22 immutable error codes in pointer table 0x3c100d20; message is optional String. component_code is optional but if present must be String "hw0003"; if component_sn lookup returns a node the branch rejects. When stage=="CONFIRMED", validation reuses release_version:String + components:Object + components.hw0003:String checks. CI run 51605593309/job 159504784949 success: 13/13 strings,3/3 ROM strcmp,4/4 required field types,6/6 FAILED flow,22/22 code table,4/4 optional component/message guards,2/2 CONFIRMED reuse. See research/ota-task-result-schema.md and research/agent00-stage128-ci-result.json. No backend or device runtime validation.

## Stage 129 — Ajan 00: OTA envelope, RNG-register-backed message ID and timestamp

OTA status caller 0x4200cc0c calls envelope builder 0x4200c36a with type=ack and sub_type=ota_device_status, plus serial context and optional reply_to/payload. The builder inserts ver=1.0, ten-iteration local msg_id, ts, sn, type, sub_type and conditional payload/reply_to. The msg_id helper 0x40387c2c reads ESP32-C3 SYSCON_RND_DATA_REG at 0x600260B0 (sites 0x40387c58/0x40387c68) and calls ets_get_cpu_frequency ROM 0x40000584. Hardware RNG register use is established; entropy readiness, alphabet, collision properties and CSPRNG security are not. The timestamp path obtains signed i64, divides by1000 (__divdi3) and converts to double (__floatdidf); source epoch/unit is unresolved. CI run 51611386246/job 159524253609 success: 11/11 strings,5/5 caller ABI,8/8 JSON branches,4/4 timestamp,4/4 msg_id loop,7/7 RNG/ROM. See research/ota-envelope-builder.md and research/agent00-stage129-ci-result.json. No transport/backend/device runtime evidence.

## Stage 130 — Ajan 00: MQTT topic namespace and source provenance

Firmware 04.00.00.02 contains shared topic template device/%s/%s/%s at 0x3c0f7030; formatter 0x420454fc and topic-set wrapper 0x42045530 (caller 0x4200ddd2) build 7 fixed topics. Exact direction/channel map from LUI/ADDI effective addresses: down/cmd (0x42045574), down/config (0x4204558c), down/reply (0x420455a4), up/state (0x420455c0), up/telemetry (0x420455d8), up/event (0x420455f0), up/ack (0x42045608). config and reply are downlink. Separate literals device/%s/report at 0x3c0f4148 and device/%s/request at 0x3c0f415c remain a distinct legacy/topic family. Image has cloud_mqtt, bambu_mqtt, MQTT_EVENTS, mqtt_task and URI fragment %.*s?%.*s. ESP-IDF v5.3.3 commit 6db3dc25df7325c1c81b7cd7d4e42babff7a818e pins exact esp-mqtt submodule commit cac1552e62b0474c162547b7cce345d7cd1aecfe; upstream source has MQTT_EVENTS, esp_mqtt_task, publish/enqueue APIs, outbox and published event machinery. Generic upstream QoS/retry semantics are not proof of firmware config. 04.00.00.02 readme explicitly says Web UI/HA/Klipper binding unsupported in this release despite some strings remaining. CI 51616546191/job 159541558370 success: 20/20 markers,1/1 formatter,7/7 topic callsites,2/2 legacy report/request markers,2/2 wrapper,3/3 submodule provenance,7/7 MQTT source contracts. See research/mqtt-topic-namespace.md and research/agent00-stage130-ci-result.json. OTA envelope-to-concrete MQTT publish/client/QoS route still unresolved; no packet capture/device runtime.

## Stage 131 — Ajan 00: OTA payload to outbound up/ack staging queue

OTA caller 0x4200ccce constructs route key 0x3fc96000+1453 (0x3fc965ad), passes payload pointer s1, a2=0 and metadata s2 to common staging function 0x4200c67c. Stage 130 independently established the seven topic outputs in order: down/cmd, down/config, down/reply, up/state, up/telemetry, up/event, up/ack; output slots are global offsets 877,973,1069,1165,1261,1357,1453. Thus OTA uses topic output 7 = up/ack. Dispatcher matches four outbound slots and sets channel index 3 for base+1453. It computes strlen(payload)+1, rejects >2048 bytes, checks max four pending records and 6144-byte aggregate extent, copies via ROM memcpy to buffer base+1552 (0x3fc96610), and stores length/channel/aux metadata at record offsets 816/818/820. CI run 51619067401/job 159550058801 success: 4/4 OTA caller ABI,7/7 topic-slot assignment/order,4/4 channel comparisons,4/4 length bound,7/7 staging bounds/copy/metadata,2/2 ROM symbols. See research/ota-ack-queue-trace.md and research/agent00-stage131-ci-result.json. This closes application queue routing, not downstream MQTT publish, QoS, PUBACK or server delivery.

## Stage 132 — Ajan 00: OTA up/ack to MQTT publish boundary

The OTA queue worker loads its client handle from worker context. Channel index 3 selects topic slot 0x3fc96000+1453 = device/<serial>/up/ack. At 0x4200db9a it calls 0x42016f24 with a0 client, a1 up/ack topic, a2 staging payload 0x3fc96610, a3 queued length minus one (NUL excluded), a4 QoS=1, a5 retain=0. The callee preserves all six args and matches the public ESP-MQTT esp_mqtt_client_publish control/data flow, including len fallback to ROM strlen and packet/outbox helper. Pinned ESP-MQTT revision cac1552e62b0474c162547b7cce345d7cd1aecfe. QoS1 pending/outbox, connected transport write and PUBACK event path exist in upstream source; no actual broker acceptance/PUBACK/server processing is proven. CI 51621981483/job 159559825603 success: 3/3 queue metadata,4/4 client/route,6/6 publish ABI,6/6 callee path,3/3 publish-vs-enqueue,2/2 ROM,7/7 pinned source. See research/ota-mqtt-publish.md and research/agent00-stage132-ci-result.json.

## 2026-12-25 — Resume THERMION after separate device recovery

Owner reports the separate ESP32-C3 bootloader recovery problem resolved and explicitly directs a return to THERMION development. This closes the immediate owner-reported recovery incident for scheduling purposes only. The actual recovery commands, final firmware identity and readback are not provided; DragonBreath was the last reported installed firmware before recovery closure. Do not infer a successful THERMION deployment, a new physical safety receipt, or closure of THM-OPEN-005 from this report. No new device operation is requested in this resumption.

Repository reviewed at main f35a85b0f73250a53756eaa27060922ee22635a4. Unified catalogue Rev 07 records targeted desk research complete and Stage 143 cross-check; it is the cross-agent navigation point. Agent 01 targeted source discovery complete, actual interoperability unverified; Agent 02 R026 bounded desk package complete, 25 acceptance domains open; Agent 99 R015 12/12 bounded packages reviewed; Agent 98 R062 8/8 bounded desk checkpoints complete, 8/16 total optimization evidence checkpoints, eight product receipts open. No independent target application tree exists at this reviewed snapshot. Historical source records and experiment receipts remain distinct from admitted requirements.

Next work is the transition to independently reviewed implementation-neutral specifications and a genuinely separated clean-room implementation lane, not more indiscriminate reference audits. The owner's request to resume development establishes priority, not an attestation of independent staffing or waiver of review/safety gates. Prepare an independent SDK/C++23 build baseline and original host-test plan through the admitted lane; then establish matched Flash/RAM/CPU/Wi-Fi baselines and the required product receipts. All 14 SAF requirements remain draft; THM-OPEN-001 through 005 remain open for deployment, and 009/010 remain open for product build and clean-room admission. No flash, heater operation, eFuse change or product acceptance in this update. Preserve existing evidence and avoid repeating closed desk research.

## 2026-12-25 — Owner assigns development responsibility to Ajan 00

Owner directive (verbatim): "tüm geliştirmeyi sen yapacaksın" (the assistant is responsible for all development). Ajan 00 owns planning, implementation coordination, requirements preparation, repository maintenance, automated testing, optimization and delivery, minimizing owner intervention. Do not require the owner to perform ordinary coding, CI or documentation tasks. Physical operations remain separate and require appropriate access and safety evidence.

This responsibility assignment does not expressly revoke the 2026-12-24 mandatory Independent Clean-Room Firmware policy. Ajan 00 has prior reference research exposure and cannot attest to being an unexposed independent implementer or independent reviewer of the same material. Separate chat windows or self-review alone are not evidence of genuine separation. No independent implementation/review lane is currently demonstrated by this assignment. THM-OPEN-010 remains open. Continue permissible requirements drafting, public-SDK-only non-actuating feasibility work, test planning and provenance preparation; do not represent an unadmitted implementation as strict clean-room compliant. If a genuinely independent lane cannot be established, an explicit owner policy decision would be needed to replace strict role separation with a differently named independent original-development process, without permitting reference-code copying or relaxing safety gates. No change to P0 gates or authorization to flash/energize hardware.

## 2026-12-25 — Agent-neutral continuity (latest owner clarification)

Owner may use other agents or hand over without advance notice. Earlier Ajan 00 responsibility is not exclusive. Incoming agents start at [AGENTS.md](AGENTS.md), [PROJECT-STATE.md](PROJECT-STATE.md), [DEVELOPMENT-BACKLOG.md](DEVELOPMENT-BACKLOG.md). Maintain durable evidence/status at each material checkpoint. Historical analyst handover is retained, not an approved implementation handoff. Clean-room role separation, source provenance and physical safety remain controlling.

## 2026-12-25 — Portable takeover, research master and modular architecture

Owner requests standalone Markdown takeover and fully modular firmware. See [AGENT-HANDOVER.md](AGENT-HANDOVER.md), [research master Rev 08](research/CONSOLIDATED-RESEARCH.md), [modular architecture contract](spec/MODULAR-ARCHITECTURE.md) and [PROJECT-STATE.md](PROJECT-STATE.md). Historical analyst material remains restricted from independent implementation lane. No code, build or physical closure claimed. New agents may take over without notice.
