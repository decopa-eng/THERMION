# RP10 — SDK, language and library integration disposition

**Disposition: CLOSED-EVIDENCED for the isolated research scope.** No product build, runtime, dependency admission or configuration change.

## Existing qualification boundary

- [R037](R037-closeout-optimization-priorities.md), blob 0c5b89800293c580533ab8cbadeeb37f7cb55a71: official SDK 6.1.1, Picolibc, GCC 15.2.0, GNU ld 2.45, eleven compile-only operations and eight relocatable links. Response files not expanded. No final link.
- [R023](R023-sdk-result.md), af93bb45bd3d793c73b9267123b2a342dbdb52a1: six actual target C/C++ compile-only profiles, one original aggregate. Same-mode agreement is not universal ABI evidence; packed access alignment and effective flags matter.
- [Agent 02 R022](../agent02/libc-r022.md), e285faf6c55f0a8da5d75513eb535efde8a26441: explicitly distinct libc archives and relocatable provider extraction; earlier unsuccessful attempts retained. No full SDK provider resolution or runtime equivalence.
- [Agent 02 R026](../agent02/components-r026.md), e1c1ffec8a88313e04963d7ea6a7957f552ad4ec: actual official cJSON/WebSocket/mDNS archive feasibility (lock hashes, not independent package bytes); no final footprint or product component selection.
- [R055](R055-vfs-dispatch-ownership.md), 97e9dad7da951c0fe232151ce259fecb964c4467: object-level VFS configuration comparison, not full application placement/savings.

## New cross-component configuration interaction

Pinned SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63:

| Source | Blob / lines |
|---|---|
| components/lwip/Kconfig | 9500ed266b2e1026a59e9dae1f4e6cacd3ab3809 / 859–874 |
| components/lwip/port/include/lwipopts.h | 85e7b6037c241da57b7beb98d861919bface0df4 / 883–887 |
| components/esp_http_server/Kconfig | f606cfb3caeb9b648e41dbc123f0efe99e623ed3 / 72–86 |
| components/esp_http_server/CMakeLists.txt | 25bc836276bc04357f63dd5c9bdda2afe5cf2742 |
| components/esp_http_server/src/httpd_main.c | a273b3bab0fcb4ee2aa0a8cf44bfbd3810effbb0 / 147–180, 531–552 |

**RP10-FIND-001:** LWIP_UDP_RECVMBOX_SIZE (declared default 6, range 6–64) is not an isolated network buffering knob. lwIP maps it to DEFAULT_UDP_RECVMBOX_SIZE for UDP receive mailboxes; HTTPD creates its control-work counting semaphore with the same size. HTTPD_QUEUE_WORK_BLOCKING changes the waiting policy, not that capacity coupling. Lowering capacity can change buffering, rejected work and waiting even when HTTP features are unchanged. It is not evidence of equivalent service or a RAM reduction in a final product. Count actual instantiated mailboxes, queue/control structures and payload ownership separately; no packet-byte estimate is inferred from slot count. RP07 additionally documents completion/credit lifetime subtleties. No new configuration generated, compiled or executed in this package.

| Interaction | Evidence disposition |
|---|---|
| Effective dialect, libc, architecture | Isolated pinned probes already available; final build and flags open |
| ABI, packing, atomic and library providers | Prior witnesses available; independent type contract, actual resolved final link and execution open |
| HTTPD/lwIP capacity coupling | New pinned source evidence; actual selected workload, admission/progress and heap open |
| External components | Official archive feasibility recorded; independent licensing, inclusion, security and final integration review open |

No meaningful additional generic compile probe is justified without a specific independent product configuration/ABI decision. Previous results are not recounted as new executions. No source transfer or safety gate closure.
