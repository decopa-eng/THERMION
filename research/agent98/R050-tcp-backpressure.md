# THERMION — Agent 98 R050 | TCP partial writes and bounded service accounting

**Date:** 2026-12-24  
**Baseline:** a0e4680325142434076343dc0321ed30ec0af593  
**Status:** ACTUAL HOST LOOPBACK EVIDENCE COMPLETE / TARGET NETWORK AND CPU ACCEPTANCE OPEN

## Scope and nonduplication

Prior OEM pbuf allocation, outbox resource and independent network-lifetime records remain separate. R050 examines a concrete socket-boundary ownership and service-work question, without copying OEM logic or choosing product settings.
- [research/tcp-pbuf-allocation.md](https://github.com/decopa-eng/THERMION/blob/a0e4680325142434076343dc0321ed30ec0af593/research/tcp-pbuf-allocation.md) — ed7af78918fd6af22ec63824a7a377b38e28b483
- [research/wifi-outbox-resource.md](https://github.com/decopa-eng/THERMION/blob/a0e4680325142434076343dc0321ed30ec0af593/research/wifi-outbox-resource.md) — be4bdcf5d33e2c8e58291205cd6572304e7975b5
- [research/agent99/R005-network-lifetime.md](https://github.com/decopa-eng/THERMION/blob/a0e4680325142434076343dc0321ed30ec0af593/research/agent99/R005-network-lifetime.md) — aa0f0190c3309b96ee3da7d10cef85f69f1033e2

Pinned [ESP-IDF lwIP guide](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/lwip.rst), blob 22a4d1c0019847de6f7e121937fb396b33163159: nonblocking TCP example reference, send/select support, socket error retrieval via SO_ERROR, O_NONBLOCK/FIONBIO, TCP_NODELAY and task-lifetime restrictions while waiting in select/poll. The guide documents poll via select and conditional VFS select performance. These contracts justify separate service/error/lifetime checks, not a blanket configuration change. The attempted older lwipopts.h path was absent; no conclusion is based on it. No OEM decoding this round.

## Actual loopback experiment

[Original Python fixture](R050-loopback.py), [measured receipt](R050-evidence.json). Actual Linux 6.18.64, Python 3.13.5, IPv4 TCP endpoints bound to loopback, peer identity checked. No external device or network contact. The exact published source blob matches the local git hash. The test sends a deterministic 262,144-byte synthetic stream in each of 24 combinations, twice: requested SO_SNDBUF 4096/16384/65536 B; application offer cap 16384/65536 B; TCP_NODELAY 0/1; at most one or eight send calls per cooperative turn. The effective Linux buffer readbacks are 8192/32768/131072 B respectively, not ESP-IDF settings. Both endpoints nonblocking after connect. Each turn performs bounded sends, then one receive of up to 8192 B. Advance the send cursor only on positive returned bytes, preserve the remainder after partial sends, stop the current send batch on would-block. Read and verify each returned payload against the expected position. Half-close only after all bytes are admitted, drain to EOF, verify full payload SHA256 and conservation. Deadline and turn limits terminate stalled tests; no actual physical deadlines assessed.

All 48 completed; 12,582,912 accepted and independently received bytes (48 x 262,144), all exact SHA256 matches. Per-case observations retained in compact numeric rows and aggregate reconciliation performed independently from those rows.

| Observation | Actual count |
|---|---:|
| sendCalls | 1258 |
| sendPositive | 538 |
| sendPartial | 108 |
| sendWouldBlock | 720 |
| sendOfferedBytes | 43992714 |
| sendAcceptedBytes | 12582912 |
| recvCalls | 1628 |
| recvPositive | 1578 |
| recvWouldBlock | 2 |
| turns | 1628 |
| selectWaits | 0 |
| Sessions with partial positive send | 34 |
| Sessions with send would-block | 42 |

A positive partial return is a concrete witness that the full offered length was not admitted. Offered-byte sums include repeated attempts; 43,992,714 offered bytes are NOT transmitted bytes. The receiver hash proves delivery to this local receiving application, not higher-layer durable acknowledgement, printer acceptance or freshness. No actual timing measurements, packet capture or CPU counters.

## Bounded service comparison

| Send budget per turn | Sessions | Accepted B | Send calls | Partial returns | Would-block | Turns | Max accepted-minus-read B |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 24 | 6291456 | 530 | 50 | 264 | 814 | 188416 |
| 8 | 24 | 6291456 | 728 | 58 | 456 | 814 | 253952 |

Both budgets delivered equal payload in this finite sample. Eight-call budget generated 198 more send calls and 192 more would-block returns, with identical aggregate turn counts, under this particular single-threaded loop and receive budget. This is not a CPU performance result or proof that one-call scheduling is superior. Kernel buffering, host scheduling and ACK behavior vary; some repeated cells have differing counters. The highest outstanding accepted-minus-read quantity, 253,952 B, is logical in-flight or buffered stream data, not actual socket heap occupancy or a sender buffer measurement. No select wait was reached: the fallback readiness-wait path is present but not dynamically covered. This experiment does not test real congestion, disconnection, reconnect, concurrent tasks, RF, transport security, or control deadlines.

## Acceptance and progress

For eventual target tests, preserve stream offset and ownership until the relevant admission contract is fulfilled; distinguish accepted bytes, application receipt, protocol acknowledgement and durable observation. Measure actual lwIP send pressure, effective allocation and queue residency, matched useful throughput, task latency and time base, reconnect behavior and thermal deadline coverage. Vary offer budget and TCP_NODELAY independently before combined trials. Record target-specific configuration and never copy Linux SO_SNDBUF behavior into an ESP-IDF budget. No product setting, firmware, deployment, new OEM decoding or physical acceptance. Fixed [optimization evidence index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%); no matched target runtime or linked-image checkpoint closed. Independent Clean-Room Firmware mandatory.
