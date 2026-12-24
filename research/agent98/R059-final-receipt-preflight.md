# THERMION — Agent 98 R059 | Final receipt preflight and cross-agent TLS evidence update

**Date:** 2026-12-24  
**Pinned baseline:** 0e754c527c8b008e9a17b152d5ccd3b0695b3a92  
**Status:** BOUNDED DESK RESEARCH CLOSED / NON-ADMITTING RECEIPT PREFLIGHT COMPLETE / PRODUCT EVIDENCE OPEN

## 1. New cross-agent evidence

R058 treated Agent 00 Stage 99 as pending. At this new pinned baseline, [Stage 99 receipt](../agent00-stage99-tls-ci-result.json) and [Stage 100 receipt](../agent00-stage100-ci-result.json) exist. Both official jobs were queried anew and returned completed/success: [Stage 99 run 51571791195](https://github.com/decopa-eng/THERMION/actions/runs/51571791195), job 159392016720; [Stage 100 run 51571791065](https://github.com/decopa-eng/THERMION/actions/runs/51571791065), job 159392016466. The live job response omitted head SHA; the recorded head is preserved from the prior receipts. No new compilation or historical log replay is claimed.

All five Stage 99 section totals were independently recomputed from the stored section records and matched the recorded values. Maximum local frame values were extracted from the stored compiler reports.

| Profile | Initialized TLS input B | Zero TLS input B | Executable input B | Max reported local frame B |
|---|---:|---:|---:|---:|
| global | 0 | 0 | 10 | 0 |
| zero_tls | 0 | 4 | 20 | 0 |
| constinit_tls | 4 | 0 | 14 | 0 |
| both_tls | 4 | 4 | 28 | 0 |
| dynamic_tls | 0 | 5 | 118 | 16 |

Dynamic TLS adds a five-byte zero-storage input including a guard, and leaves four recorded undefined names: __cxa_thread_atexit, __dso_handle, witness_seed and witness_sink. Do not multiply the raw TLS input by a hypothetical task count as a complete RAM budget: final link alignment, per-task allocations, runtime registration, destruction and ownership remain unmeasured. The compiler-reported maximum local frame is not a call-chain or task stack bound. Stage 100's static/abstract cleanup evidence does not replace actual lifetime execution. Neither stage qualifies a new product acceptance checkpoint. Agent 00 owns its test totals; no duplicate experiment or count.

## 2. Proposed evidence intake aid

The eight open checkpoints already have objectives in [R056](R056-optimization-closeout.md) and the [fixed index](OPTIMIZATION-PROGRESS.md). [Original metadata preflight](R059-receipt-preflight.js) is a small optional research tool that checks whether a candidate receipt has the minimum declared identifiers and artifact roles to enter manual review. It covers all eight open checkpoints with 38 role assignments. It deliberately returns admitted=false in every outcome.

It distinguishes complete-product-link from matched-target-runtime evidence; requires baseline/candidate source and build identities, review and authorization references, matched feature/workload/environment manifest digests, a comparison description and checkpoint-specific artifact metadata. It rejects missing roles, duplicate roles, malformed hashes, unsafe relative-path shape, unrecognized checkpoints and wrong evidence tiers. Identical declared comparison manifests are a conservative proposed convention; justified experimental differences must be represented explicitly and reviewed. This is not a new owner-approved requirement or an automatic acceptance gate.

Run the original synthetic shape checks locally using `node research/agent98/R059-receipt-preflight.js`. The published functions were actually executed in the research tool isolate: eight complete synthetic shapes accepted for manual review, 163 malformed/mismatched shapes rejected, 171 total checks, zero admissions. Each checkpoint's required role omissions were tested independently. The synthetic identifiers and hashes are not actual receipts. No dependency or paid runner required.

**Critical limit:** the tool does not open artifact paths, calculate digests, authenticate references, establish reviewer independence, inspect actual metrics, confirm safety authorization or verify equivalent service. Even a successful structural result can contain false claims. Manual provenance/content review and the applicable existing safety process are required. It never updates progress or grants runtime/deployment authority.

## 3. Final boundary

The pinned tree remains research-only, with no independent product build tree at root. The fixed 8/16 (50%) optimization evidence index remains unchanged; bounded desk/static work is 8/8. The eight remaining product link/runtime checkpoints cannot be closed by additional source reviews, metadata validators, synthetic checks or cross-agent isolated objects. Actual independent implementation, qualifying linked receipts, authorized target measurements and fault injection remain necessary. No production setting, safety waiver, new OEM decoding, firmware, device operation or savings claim. Independent Clean-Room Firmware mandatory.

[Structured receipt](R059-evidence.json).
