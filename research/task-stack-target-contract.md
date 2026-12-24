# Stage 97 — Target SDK stack/TLS contract and configuration-dependent resource budget

Agent 00 / 2026-12-24. Target ESP-IDF v6.1.1 annotated tag object 28569fea03f8059256af6cf37d2651b030382c06 resolves to commit 051e4c4eb20346e043cdd47bc388fde75ff8af63. Source-level contract study, not target compilation. Starting THERMION snapshot 838eb9b6086cf659f6d30626e84310007a033ff5. [Evidence and source blob pins](task-stack-target-contract-evidence.json). Extends [Stage 96](task-context-tls-boundary.md).

## Independent public SDK findings

1. Both legacy and SMP RISC-V ports specify byte-sized StackType_t and 16-byte alignment. Do not multiply ESP-IDF stack size requests by four simply because the architecture is RV32. Exact application task allocation APIs and capabilities still depend on the selected build profile.
2. The public RvExcFrame declaration contains 37 four-byte fields: 148 bytes in the stated RV32 layout, rounded to 160 by RV_STK_FRMSZ. The selected OEM frame reservation is consistent with this contract. The Stage 96 144-byte clear from offset 4 through 147 plus separate field stores is consistent with optimized initialization, not proof of the precise compiler transformation or equivalence of the complete OEM and target ABI. The declared field offsets for mepc/gp/tp/a0 are 0/12/16/40, consistent with selected Stage 96 stores; this is not a complete trap-frame verification.
3. Both target ports reserve rounded TLS extents before the initial frame. The source retains a TODO for checking TLS area fit. This is a source-level review concern, not a demonstrated target overflow. The target link map, compiled configuration and independent stack measurements must establish the budget. Language TLS is separate from C runtime TLS block initialization/deinitialization; the two kernel variants do not use identical initialization signatures. No assumption of zero TLS in THERMION, and no transfer of OEM TCB size.
4. The target configuration header declares conditional stack allowances of 256 B for strong/all stack checking, 320 B for disabled compiler optimization, 1,280 B for apptrace, and 60 B for the stack watchpoint. The arithmetic sum of all four is 1,916 B. These are SDK sizing allowances, not measured incremental usage, universal per-task additions, or proof all combinations are legal. Match the actual profile and task definitions before applying them; do not disable protection for savings.
5. C++23 thread_local objects, runtime/library choices, task-local resources, call depth, ISR/context work, and instrumented build profiles require independent measurement. No claimed saving from suppressing TLS or reducing stack protections.

## Verification

Executed 8/8 source-contract groups against six freshly fetched pinned public SDK files; 512/512 abstract alignment cases (16 starting offsets by 32 synthetic TLS sizes); 16/16 abstract configuration allowance combinations. These are not target execution, real stack measurements, or 536 new OEM binary observations. [Reproducible source checker](../tools/verify_agent00_target_stack.py) verifies public Git blob identities before source inspection and is registered in the existing standard free runner. CI receipt pending.

## Stage 96 CI follow-up

Run [51569547153](https://github.com/decopa-eng/THERMION/actions/runs/51569547153), job 159384557467, exact commit 96e8ad68703a6ecf7e784a078e8d007142cab66c: success; logs confirm 5/5 initial context groups and prior regression summaries. Cumulative prior CI 6,937 (506 static, 6,425 synthetic/abstract, 6 arithmetic). Stage 97 checks are separate evidence and not yet included in the CI count.

## Handoff and limitations

Source contract confirmation does not prove actual target C++23/Picolibc toolchain flags, target ELF layout, task resource maxima or timing. Prefer independent linker-map/resource measurements and a reviewed consolidated budget, not repeated static operand scans. No reference implementation or bytes transferred. No device access, deployment, physical P0 closure, or measured optimization gains.
