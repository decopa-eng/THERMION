# RP11 — Coupled optimization and resource lifetime

**Disposition: CLOSED-EVIDENCED for the bounded analytical question.** Product optimization acceptance remains 8/16 (50%), separately from this research plan.

## Distinct question

Earlier R004 peak accounting, R038 Wi-Fi source baseline and R056 closure remain controlling evidence. RP07/RP10 expose coupled queue capacity and lifetime effects. The additional question is whether retiring a previous operation before admitting its replacement can trade conditional peak residency for completion delay even when useful work is unchanged.

## Executed original witness

[Model](RP11-lifetime-model.js), blob 512c5885cb7b89b0538e6ac561fc5ec0f9065d04; [receipt](RP11-lifetime-evidence.json), blob 8b9aac892fecde629d589824bce72b253de57fdd. Explicit equivalent JS loops executed in the research tool isolate; the stored script was read back but not separately executed. No new runner or target execution.

Independent dimensionless quantities: fixed occupancy b=0..3, old/new occupancy o,n=1..4, old release delay d=0..4, new duration h=1..4, capacity 1..12, completion deadline 1..8. Old occupancy persists on [0,d); replacement starts immediately or at d. New work and duration are identical between alternatives. The model assumes coexistence is permitted and ignores resource contention, cancellation failure, RF, scheduler, allocation fragmentation and CPU overhead. Capacity and deadline are invented evaluation parameters, not product limits.

| Result | Count |
|---|---:|
| Finite cases | 122880 |
| Executed assertion checks | 245761 |
| Strict peak increase with overlap | 98304 |
| Strict completion-delay increase with serialization | 98304 |
| Both meet invented constraints | 41600 |
| Only overlap meets constraints | 16640 |
| Only serialization meets constraints | 7680 |
| Neither meets constraints | 56960 |

Enumerated peaks agree with b+(d>0 ? o+n : n) for overlap and b+max(d>0 ? o : 0,n) for serialization. Completion is h versus d+h. Equal work does not imply equal peak or elapsed time. Neither policy universally dominates both dimensions. Counts are not probabilities or measured device behavior.

## Cross-resource decision ledger

| Domain | Required future comparison |
|---|---|
| Flash | Matched full images, placement, link map and dependencies; do not add archive input sizes as final footprint |
| RAM | Separately count fixed reservations, overlapping live operation ownership and allocator overhead; observe actual peaks and largest available blocks |
| CPU | Same useful work, validated measurement interval, completion/deadline distribution and measurement overhead |
| Wi-Fi | Same authorized traffic, successful useful payload, loss, retries, reassembly, reconnect and session freshness; account for HTTPD/lwIP capacity coupling |

A lower configured buffer count or earlier free is not automatically equivalent service. No production selection or numeric improvement claimed. Existing [R004](R004-resource-measurement.md), [R038](R038-wifi-resource-baseline.md), [R056](R056-optimization-closeout.md) and [RP10](RP10-sdk-integration.md) are retained without double counting. Actual combined workload, hardware, firmware build and independent acceptance are external.
