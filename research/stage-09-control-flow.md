# Stage 09 — bounded control-flow and NTC invariants

Date: 2026-12-24. Source: [pinned Panda_Breath snapshot](https://github.com/bigtreetech/Panda_Breath/tree/2b9596864c24d57048f6ae2f8554dceb617c3241). Six actual image byte streams were re-read with expected Git blob IDs and ESP XOR checks. No vendor code, table values, images, disassembly or UI are distributed. No device execution.

## THM-RE-025 — bounded task control-flow
The stage-08 task-entry and delay anchors seed a direct RV32IMC control-flow traversal. A 512-byte window begins at each temperature task candidate; a 4096-byte window begins at the ptc_task (1.x) or app_task (04.x) candidate. Follow conditional successors and direct jumps within that window, treating calls as returning to the next instruction (do not descend into callees). Stop on indirect jumps/returns/traps; indirect calls are conservatively treated as returning. Report edges leaving the window, overlaps and direct call targets. Seven synthetic instruction decoder checks passed. No function-boundary recovery, interprocedural reachability, full opcode legality checking, formal verification or timing proof.

| Image | Temp reachable instruction starts | Temp direct callsites | Temp known delay sites | Temp outside successors | Control reachable instruction starts | Control direct callsites | Control known delay sites | Control outside successors |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1.0.1 | 12 | 6 | 0 | 0 | 116 | 12 | 0 | 0 |
| 1.0.2 | 12 | 6 | 0 | 0 | 104 | 10 | 0 | 0 |
| 1.0.3 | 12 | 6 | 0 | 0 | 104 | 10 | 0 | 0 |
| 1.0.4 | 12 | 6 | 0 | 0 | 104 | 10 | 0 | 0 |
| 1.0.5 | 12 | 6 | 0 | 0 | 90 | 10 | 0 | 0 |
| 04.00.00.02 | 161 | 10 | 1 | 3 | 393 | 21 | 1 | 1 |

These counts are candidate-level static observations, not runtime invocation counts. An unresolved or absent call does not mean a safety path is missing. The control role changes in 04.x; raw count differences must not be interpreted as complexity or safety scores.

## THM-RE-026 — NTC lookup invariants independently rechecked
The previously documented lookup address and entry count for each image were mapped back into its data segment and checked without publishing any vendor coefficients or values. All six candidate arrays are finite and strictly monotonic. For the five 1.x images, the full 464-byte candidate table equals the 1.0.1 bytes; 04.x has a byte-identical 400-byte prefix. This corroborates prior THM-RE-006, not physical sensor calibration or valid operating range. The physical NTC model, divider topology, tolerances and open/short mapping remain P0 open.

## THM-RE-027 — bounded raw entry-window comparison
Compare equal-length bytes starting at stage-08 registered entries in 1.0.4 and 1.0.5. This is not a function-boundary or normalized control-flow comparison.

| Window | Identical bytes |
|---|---:|
| temp entry, 32 B | 32 |
| temp entry, 64 B | 60 |
| temp entry, 128 B | 120 |
| control entry, 64 B | 33 |
| control entry, 128 B | 38 |
| control entry, 256 B | 40 |

## Reproducibility
[Machine-readable evidence](stage-09-control-flow.json) includes every direct callsite candidate, outside successor and overlap count. [Offline tool](../tools/analyze_control_flow.cjs) uses Node standard libraries only; `node tools/analyze_control_flow.cjs --self-test` and `node tools/analyze_control_flow.cjs /path/to/pinned/Panda_Breath`. Actual analysis executed in connector JavaScript with the same parser/decoder/walk and seven decoder self-tests; the Node CLI wrapper itself was not separately executed in this environment. No production thresholds, GPIO mapping or safety gate closure. All physical P0 gates remain open.
