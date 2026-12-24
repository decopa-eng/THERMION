# THERMION — Agent 98 R051 | Socket readiness, connection completion and orderly half-close

**Date:** 2026-12-24  
**Baseline:** 4168558eaa59e21b04853fe7984297df8f595dfe  
**Status:** ACTUAL HOST LOOPBACK EVIDENCE COMPLETE / TARGET ACCEPTANCE OPEN

## Scope and public contracts

R050 exercised partial writes and backpressure but never reached its readiness wait. R051 closes that bounded host coverage gap and adds connection completion/error and directional shutdown witnesses. No product protocol or retry setting chosen.

Pinned SDK source evidence:
- [docs/en/api-guides/lwip.rst](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/docs/en/api-guides/lwip.rst) — blob 22a4d1c0019847de6f7e121937fb396b33163159, lines 106–114,137–191,309–320,415–417,544
- [examples/protocols/sockets/non_blocking/main/non_blocking_socket_example.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/examples/protocols/sockets/non_blocking/main/non_blocking_socket_example.c) — blob afcaf2ea5b3142a871bc9f2ec6910ca0b90ed424, lines 32,67–100,146–180,200,340–372

The SDK guide supports shutdown, close, select and nonblocking mode; exception-set errors need SO_ERROR, not merely errno from select. It warns that closing a socket from another task may block until outstanding calls return, and deletion while waiting in select/poll can leave globally referenced stack callbacks. Concurrent multiple reads or writes need synchronization. The public nonblocking example separates partial-write offsets, retryable status and nonblocking connection completion via select plus SO_ERROR. These are public contracts/illustrations, not an implementation to copy or proof of bounded production waiting.

## Actual loopback experiments

[Readiness fixture](R051-readiness.py), [connect fixture](R051-connect.py), [measured receipt](R051-evidence.json). Actual local Linux 6.18.64, Python 3.13.5, IPv4 loopback only. Both exact source blobs match local git hash-object. No remote endpoint, device or firmware access.

Four combinations of requested send-buffer sizes 4096/16384 B and application send caps 16384/65536 B, each repeated three times. The effective Linux buffer readbacks are 8192/32768 B; not target configuration. Each session initially confirms would-block on an open empty receive side and absence of readable readiness over a requested 5 ms interval. Reads are withheld until a nonblocking send would block and a requested 20 ms writable wait expires. The fixture then uses select for read/write readiness, advances only by positive accepted bytes, reads up to 8192 B at a time, checks every received prefix and drains to orderly EOF after SHUT_WR. Reverse direction then delivers a 23-byte reply and its own EOF.

| Observation | Count |
|---|---:|
| Sessions completed | 12 |
| pre | 841,566 |
| pre_waits | 12 |
| write_timeouts | 12 |
| send_calls | 507 |
| partial | 105 |
| blocked | 12 |
| read_calls | 1,563 |
| read_block | 0 |
| select_calls | 1,761 |
| writable_events | 459 |
| readable_events | 1,563 |
| received | 12,582,912 |
| reverse_bytes | 276 |

All 12 initial empty reads would block; all 12 initial read readiness calls returned no readable descriptor. All 12 exercised a writable timeout after saturation, then completed with exact payload SHA256 and 276 total reverse bytes. The 1761 recovery select calls include calls returning both descriptors; readable and writable event totals must not be added as exclusive turns. No recovery read would-block occurred in this sample. Pre-drain accepted bytes vary by profile (32768,80357,87040,80357); those quantities are not sender heap or SO_SNDBUF capacity. Timeout arguments are not measured elapsed durations, and no timing or throughput ranking is established.

## Nonblocking connection completion

Twenty-four separate loopback connections, 12 to a listening socket and 12 to a bound but non-listening socket. All connect_ex calls returned EINPROGRESS; every subsequent select reported writable, with no exceptional descriptor indication. SO_ERROR returned zero in the 12 successful cases and ECONNREFUSED in all 12 refused cases. Successful peers were accepted and both peer addresses checked as loopback. A second SO_ERROR read returned zero in all 24 cases, including the refused cases. This demonstrates on the tested Linux host that writable does not prove successful connection and that discarding the first error observation can erase relevant evidence. Linux errno numeric values are retained only in the receipt. No guarantee of identical target error delivery/clearing behavior, and no exceptional-descriptor branch, reset, TLS or reconnection sequence tested.

## Optimization and acceptance

Before claiming Wi-Fi or CPU optimization, measure bounded readiness waiting versus busy retrying under identical useful workload on the actual target, preserve the first completion status and connection-generation identity, distinguish would-block from EOF and failures, and verify independent local control deadlines and cleanup. Directional EOF does not imply both directions closed; send admission, receiver observation and application acknowledgement remain distinct. Required target measurements include resource residency, CPU utilization, latency, RF loss, reconnect behavior and linked image costs. No production settings, network lifetime implementation, new OEM decoding, firmware, hardware action, deployment or P0 closure. Fixed [optimization evidence index](OPTIMIZATION-PROGRESS.md) remains 8/16 (50%). Independent Clean-Room Firmware mandatory.
