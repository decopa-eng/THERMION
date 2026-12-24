# THERMION — Agent 98 R041 | Bounded FIFO payload storage and copy-work trade-offs

**Date:** 2026-12-24  
**Baseline:** 0e0a24c65106e8e4d4b5ff2b83cee3e1e7b48425  
**Status:** ACTUAL HOST AND GENERIC RV32 OBJECT EVIDENCE COMPLETE / SDK FINAL LINK AND RUNTIME ACCEPTANCE OPEN

## 1. Research boundary

Agent 00's outbox study identified separate metadata/payload allocations and bounded byte/item budget questions; queue/mutex research covers FreeRTOS object costs. R026 studies notification loss under policy choices, and R038 verifies network configuration envelopes. R041 is a distinct original, single-threaded synthetic storage experiment: fixed-size item slots versus a shared circular byte arena with a separate four-item length queue. It is not a replacement MQTT outbox, driver, application queue, or product policy. No OEM source or binary logic reused; no new OEM decoding. The invented payload sizes and capacities are not product requirements.

## 2. Actual execution

[Storage fixture](R041-fifo.hpp), [host harness](R041-host.cpp), [target object fixture](R041-target.cpp), [measured receipt](R041-evidence.json). Four final host profiles GCC14.2/Clang17 C++23, Os and O1 nonrecovering UBSan. Two initial GCC builds failed on misleading indentation under -Werror; braces and formatting corrected; all four final profiles compiled and returned zero with identical stdout, no sanitizer diagnostic. Source identities match the actual local files.

Each profile enumerates all 5^8 = 390,625 ordered operation histories with pop or push of 16/64/128/256 bytes. Three candidates independently start empty and are fully drained after each history. The fixed four-slot fixture reserves 1024 payload bytes; the shared arena variants use 1024 or 384 payload bytes and the same four-item limit. Input/output payload bytes and admission outcomes are checked against an independent deque reference. Every admitted record is checked in FIFO order and drained. Rejected pushes must not change copy counters. Empty reads are checked. Across four profiles: 4,687,500 candidate-history executions, 37,500,000 offered operations, excluding terminal drain/empty probes. These are repeated runs of the same finite domain, not independent product tests. A separately executed Python length/offset enumeration reproduces both arena aggregate counts; the same-capacity fixed profile matches admission totals and has no split copies.

| Profile | Object B | Offered pushes | Accepted | Rejected | Successful pops incl. drain | Empty offered pops | Logical copy calls | Payload bytes copied | Split operations | Drain pops |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| fixed | 1036 | 2500000 | 1865120 | 634880 | 1865120 | 126620 | 3730240 | 432707840 | 0 | 1366740 |
| arena1024 | 1042 | 2500000 | 1865120 | 634880 | 1865120 | 126620 | 3741132 | 432707840 | 10892 | 1366740 |
| arena384 | 402 | 2500000 | 1619376 | 880624 | 1619376 | 130206 | 3462770 | 313559072 | 224018 | 1124582 |

Counts are per host profile, aggregated over all histories. Every profile satisfies push=accept+reject, accept=pop, copy calls=2*accept+split. Copy counts track nonzero source-level copy operations only, not actual function-call or instruction counts. Both capacity-matched designs copy 432,707,840 logical bytes; shared arena adds six object bytes and 10,892 split-copy calls across this workload. The 384-byte arena reduces isolated object size by 634 B (61.20%), but rejects 245,744 additional pushes: rejected fractions rise from 25.3952% to 35.22496% (9.82976 percentage points). Lower copy totals in this profile reflect different admission, not a proven efficiency gain at equal delivered work. No measured CPU time or Wi-Fi traffic.

## 3. Real generic RV32 compile-only evidence

Two actual Clang17 RV32IMC/ILP32 GNU C++23 objects, Os/O2, ELF32 ET_REL, entry zero and no program headers. Both have three NOBITS BSS objects of 1036/1042/402 B and one undefined symbol memcpy. These sizes exclude caller buffers, Stats and runtime library providers; not total system RAM. At Os the public wrappers call separate weak methods; at O2 methods are inlined into wrappers. Count both where present:

| Candidate | Os wrapper+method symbol bytes | O2 wrapper symbol bytes | BSS object bytes |
|---|---:|---:|---:|
| fixed | 290 | 240 | 1036 |
| arena1024 | 500 | 474 | 1042 |
| arena384 | 536 | 514 | 402 |

Static symbol sizes include instrumentation and are not final linked Flash or timing. The reduced-capacity arena's smaller BSS comes with larger static code than fixed slots in these profiles. No claim about actual SDK libc/ROM memcpy provider, alignment beyond this fixture, link retention or execution cost. Generic compilation only; no SDK final image.

## 4. Reproduction

From the research directory:
```sh
for c in g++ clang++; do
  "$c" -std=c++23 -Os -Wall -Wextra -Werror R041-host.cpp -o /tmp/r041-os && /tmp/r041-os || exit 1
  "$c" -std=c++23 -O1 -fsanitize=undefined -fno-sanitize-recover=all -Wall -Wextra -Werror R041-host.cpp -o /tmp/r041-ubsan && /tmp/r041-ubsan || exit 1
done
for o in Os O2; do
  clang++ --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -std=gnu++23 -"$o" -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -c R041-target.cpp -o "/tmp/r041-$o.o" || exit 1
  readelf -h -SW -Ws "/tmp/r041-$o.o"
  nm -u "/tmp/r041-$o.o"
done
```
The separate Python oracle source and all measured hashes/counts are in the receipt.

## 5. Optimization acceptance

A fixed memory bound may remove allocation demand from the selected storage layer, but does not guarantee allocation-free application operation, equal loss behavior or bounded end-to-end latency. Compare equivalent offered and delivered workloads, explicit payload sizes and capacity policies before any optimization. Measure real linked image, stack/heap capability margins, copy/provider cost, scheduler/ISR effects, actual traffic and reconnect retention. Fault handling, freshness, acknowledged delivery and independent thermal protection remain separate. No concurrency, invalid-length domain, actual network traffic, hardware or safety acceptance tested. No production flags, queue capacities, firmware, target execution, deployment, standards survey or P0 closure. Independent Clean-Room Firmware mandatory.
