# Stage 98 — Integrated primary resource ledger and optimization measurement plan

Agent 00 / 2026-12-24. Starting snapshot 72af97a691ca18fbc646c18f131e753a1383b9ba. Official primary source 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured reconciliation](primary-resource-ledger-evidence.json). This stage consolidates selected prior observations, calculates new conditional subtotals, and defines independent measurement gates; no new OEM instruction scan or vendor implementation transfer. Do not conflate a request, a static reservation, a runtime measurement, or a product target.

## 1. Six-image comparable resource baseline (bytes)

| Image | BIN | Mapped flash | IRAM | DRAM | BSS | Static SRAM reservation | Pre-ROM SRAM remainder |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1.0.1 | 1123136 | 1056152 | 55688 | 11172 | 25632 | 92624 | 300592 |
| 1.0.2 | 1122560 | 1055576 | 55688 | 11172 | 25648 | 92640 | 300576 |
| 1.0.3 | 1318176 | 1251120 | 55756 | 11180 | 47552 | 114544 | 278672 |
| 1.0.4 | 1347680 | 1280596 | 55756 | 11204 | 51104 | 118128 | 275088 |
| 1.0.5 | 1176464 | 1109380 | 55756 | 11204 | 51288 | 118320 | 274896 |
| 04.00.00.02 | 1233184 | 1153300 | 65756 | 14016 | 49936 | 130000 | 263216 |

Sources: [Stage 32](task-resource-inventory.md), [Stage 91](static-sram-budget-cross-version.md). All six file-size identities and static reservation identities reconcile; each selected physical SRAM region totals 393216 B before ROM/heap adjustments. The file-backed segments and BSS are constituents of static SRAM reservations, not additional allocations. The remainder is not free heap. Compared with 1.0.4, 04.x BIN is 114496 B smaller (8.50%), but static SRAM reservation is 11872 B larger (10.05%). Compared with 1.0.5, 04.x BIN is 56720 B larger and static SRAM reservation 11680 B larger. Feature equivalence is not established. No THERMION savings inferred.

## 2. Conditional MQTT resource requests — ownership ledger

Sources: [Stage 33](mqtt-memory-lifecycle.md), [Stage 38](tls-record-allocation.md), [Stage 94](task-creation-rollback-ownership.md). The selected client metadata requests sum to 432 B. If a selected client successfully creates one dynamic worker and one TLS context with the observed record sizes, the following distinct requested payloads can be added. This is a conditional arithmetic example, not actual coexistence or peak heap.

| Selected client | Worker stack | TCB | MQTT I/O | Selected MQTT objects | TLS records | Conditional subtotal |
|---|---:|---:|---:|---:|---:|---:|
| Bambu-associated | 3072 | 336 | 4608 | 432 | 21146 | 29594 |
| cloud-associated | 4096 | 336 | 4096 | 432 | 21146 | 30106 |

Both selected examples together: 59700 B, or 61628 B if both additionally allocate the three selected handshake objects (964 B each). Neither is a measured budget or an upper bound. Not included: allocator overhead, certificates, crypto temporaries, socket/transport, locks, queues, Wi-Fi, actual outbox, separate cloud application worker, fragmentation, and other tasks. The 160 B initial context is inside the stack allocation; never add it again. Stage 32's known stack site sum excludes dynamic MQTT wrapper arguments but already includes the separate cloud application worker; do not add it twice. The TCPIP wrapper is also one dynamic site, not another separate task: Stage 35/51 selected core mailbox+queue request 220 B plus conditional 3584 B stack and 336 B TCB = 4140 B; message payloads excluded. Do not add that subtotal to a ledger that already resolved the same wrapper instance.

## 3. Wi-Fi and outbound queue budgets

[Stage 34](wifi-outbox-resource.md) records 10 static RX, 16 static TX, dynamic RX limit 32, BA window 6 in all six versions. 26 static buffers × approximately 1600 decimal bytes = approximately 41600 B, not measured driver heap. Do not convert dynamic RX count to a fixed cost without actual lengths and residency. Connected power-save mode remains unverified ([Stage 31](clock-power-saving.md)).

For the selected cloud outbox configured 8192-byte accounting limit, holding exactly 8192 bytes of accounted data split over different numbers of items illustrates why payload limits cannot cap total heap:

| Synthetic items | Accounted bytes | Selected metadata bytes | Conditional subtotal |
|---:|---:|---:|---:|
| 1 | 8192 | 40 | 8232 |
| 8 | 8192 | 320 | 8512 |
| 32 | 8192 | 1280 | 9472 |
| 64 | 8192 | 2560 | 10752 |

These are arithmetic examples only; actual MQTT item lengths, admission and queue reachability not tested. Include allocator overhead, metadata and number limits, and disconnect/expiry/reclaim observations in independent tests. The zero configured limit in the other selected client is not infinite available memory. Outbox expiry is not inbound freshness.

## 4. CPU workload ledger

[Stage 49](esp-timer-dispatch.md) has four fixed selected period sites: ota_guard 1 Hz, button_irq 1000 Hz, mdns_timer 10 Hz, phy-track-pll-timer 1 Hz. Conditional sum 1012 nominal deadlines/s if each is active once and periodic; two period arguments unresolved. Neither actual callback rate nor WCET, and skip/catch-up can alter delivered callbacks. [Stage 54](adc-filter-workload.md) gives up to 230+2 selected floating helper calls per completed populated two-channel batch, excluding ADC calibration internals and synchronization. Relative delay is not an exact batch frequency. No inferred CPU percentage. Do not sum deadline rates and helper calls as if equivalent units.

## 5. Independent measurement and decision gates

| Work package | Required matched-profile evidence | Admission boundary |
|---|---|---|
| Flash | ELF/map by component and section, independently authored compressed UI size and feature parity; partition fit | No asset reuse or feature removal disguised as savings |
| RAM | Static IRAM/DRAM/BSS, capability-specific free/minimum/largest block, allocation lifetimes, stack high-watermarks | No duplicate accounting, stack cuts, or protection removal based on OEM sizes |
| CPU | Per-task execution, acquisition/callback/ISR latency, queue backlog, worst-case control jitter under reconnect and OTA | Deadline and fault response remain independent acceptance gates |
| Wi-Fi | Buffer allocations, reconnect bursts, loss/retry and latency, active PS/clock policy, heap and power | No insecure TLS fallback, stale-source admission or uncontrolled power-policy change |

Measurement matrix: compare boot, disconnected idle, associated idle, printer telemetry, reconnect burst, provisioning, OTA staging, and safe isolated fault-injection profiles; test mutually allowed combinations and cleanup separately. Record exact SDK/compiler/flags, feature set, sample interval, count and min/max/distribution. Use a separately reviewed nondeployable build, never the reference implementation. No physical P0 closure, runtime measurements, target build or approved numerical product budget.

## 6. Verification and CI receipt

Six-image reconciliation and selected Wi-Fi invariants checked against current pinned structured records; conditional client/outbox/timer arithmetic recalculated. No new OEM binary anchors claimed. Stage 97 [run 51570228640](https://github.com/decopa-eng/THERMION/actions/runs/51570228640), job 159386853538, exact commit 685a36bd2b884b8eec98030127ec310c2b42cbbf: success, 8 source contract groups + 512 alignment + 16 allowance cases. Cumulative 7473 counted groups/cases (506 OEM static, 8 public source groups, 6953 synthetic/abstract, 6 arithmetic). Stage 98 is a derived ledger; not added to that count. Next prioritize actual independent target build/measurement evidence and distinct primary gaps rather than repeating established arithmetic.
