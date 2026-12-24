# Stage 32 — Task creation inventory and resource accounting

Ajan 00 / 2026-12-24. Primary source 2b9596864c24d57048f6ae2f8554dceb617c3241. [Structured evidence](task-resource-inventory-evidence.json). New direct task-creation screening on 1.0.4 and 04.00.00.02; resource accounting derived from existing verified six-image fingerprints and manifest. No vendor implementation or firmware bytes copied.

## THM-RES-001 — expanded bounded task inventory
Prior Stage 08 verified three selected thermal/button task calls per image. This pass targets the same creation candidates in 1.0.4 and 04.x, finding 22 direct call/tail sites each. Mixed-width linear constant propagation, limited to 100 bytes from last definition, invalidates caller-clobbered registers on calls and resets tracking at branches. Names resolved from file-backed NUL-terminated strings. Unknowns retained. Full 44-site inventory in JSON.

| Version | Direct sites | Known stack arguments | Unknown stack arguments | Sum of known site arguments (bytes) |
|---|---:|---:|---:|---:|
| 1.0.4 | 22 | 14 | 8 | 47616 |
| 04.00.00.02 | 22 | 16 | 6 | 58880 |

These sums are not concurrent tasks, peak RAM or lower bounds on runtime allocation. Call conditions, lifecycles, duplication and failures are not fully resolved. Some sites are SDK wrappers. Dynamic arguments and indirect calls not assumed. The 1.0.4 btt_mqtt stack expression remains unknown because its base register was unresolved; both selected mqtt_task calls load stack/priority from record fields. The selected 1.0.4 nvs call contains priority 24 (0x420086c0); 04.x selected nvs call carries 1. Not evidence of starvation or scheduling behavior.

## THM-RES-002 — independently separable resource candidates
04.x selected cloud_mqtt stack request 7168 B, OTA manager 4096 B and app_ota 6144 B, provisioning 3072 B and nimble_host 4096 B. OTA selected request sum 10240 B; BLE selected sum 7168 B. Neither set is proven simultaneously allocated or reclaimable. Existing thermal/button subtotal changes from 16384 to 8192 B. This does not imply total RAM reduction. Candidate priorities and call addresses retained. SDK task.h byte-unit contract is referenced in Stage 08.

## THM-RES-003 — precise file-backed category deltas
Existing verified image segments grouped into mapped flash (IROM+DROM) and file-backed internal RAM (IRAM+DRAM); RTC/other and overhead separate.

| Version | File bytes | Mapped flash bytes | File-backed internal RAM bytes | Other + overhead |
|---|---:|---:|---:|---:|
| 1.0.1 | 1123136 | 1056152 | 66860 | 124 |
| 1.0.2 | 1122560 | 1055576 | 66860 | 124 |
| 1.0.3 | 1318176 | 1251120 | 66936 | 120 |
| 1.0.4 | 1347680 | 1280596 | 66960 | 124 |
| 1.0.5 | 1176464 | 1109380 | 66960 | 124 |
| 04.00.00.02 | 1233184 | 1153300 | 79772 | 112 |

1.0.4 to 1.0.5 file delta -171216 B; DROM -170424 B; IROM -792 B. Earlier manifest plaintext UI length (212139) versus gzip length (41504) differs by -170635 B, close to the DROM delta; arithmetic residual 211 B. Correlation only, not exact attribution or feature equivalence. 1.0.4 to 04.x file delta -114496 B, mapped flash delta -127296 B, file-backed internal RAM delta 12812 B. BSS, heap, TCB, allocator overhead, cache/MMU reservation and live buffers not measured. Validation initially incorrectly assumed constant 120-byte image overhead; corrected to per-image accounting (120/120/116/120/120/108 bytes), consistent with verified fingerprints.

## THM-RES-004 — independent measurement acceptance boundary
Prioritize task lifecycle and transient OTA/BLE/cloud allocations, then network buffer/queue sizing and compressed independent UI assets if required. Establish build map and section baselines, stack high-water marks under worst-case load, min-ever/largest-free heap by capability, allocation-failure tests and maximum control-loop latency. Compare like-for-like feature configurations. No production stack/buffer reduction authorized by this evidence; preserve thermal safety and independent hardware inhibition. No runtime measurement or P0 closure. GNU C++23 / ESP-IDF 6.1.1 unchanged.
