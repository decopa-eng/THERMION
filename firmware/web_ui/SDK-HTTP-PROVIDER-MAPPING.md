# ESP-IDF HTTP server provider contract — Rev76

Scope: public SDK interface/source analysis and original host wire framing only.
No server registration, socket calls, configuration changes, live admission,
physical operation or vendor firmware implementation reuse.

Pinned SDK: [051e4c4eb20346e043cdd47bc388fde75ff8af63](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63).
Public API guide: https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/protocols/esp_http_server.html
(the rolling guide is supplementary; source observations below are pinned).
Source blobs:
- [httpd_txrx.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_txrx.c), ae2b42e8be4484188386c0b7e776cfe00573993f, lines 49–85, 254 onward, 342 onward, 798 onward.
- [httpd_main.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_main.c), a273b3bab0fcb4ee2aa0a8cf44bfbd3810effbb0, lines 95–103, 268–275.
- [httpd_uri.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_uri.c), 75b45561436e3edee2e126ff0fd30abfed394f61, lines 369–374.
- [httpd_sess.c](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_sess.c), 351c5ed3c5ee053e476cfa6abbfb7b59f347a488, lines 356 onward, 486 onward.

## Compatibility findings

1. Metadata setters are not transmission commitment. Complete-response send
   combines headers and body; incremental send uses chunked framing and
   requires finalization. Neither directly implements the existing separate
   header-commit/positive-body-byte callback contract. Complete send uses
   supplied body length for Content-Length; a zero-length HEAD send must not
   be assumed to preserve representation length. Do not map setter success
   to WebIo::committed or send a dummy GET body for HEAD.
2. Raw httpd_send delegates to the session send function once and returns
   its result. This is a candidate for exact fixed-length framing, not a
   qualified nonblocking provider. Default send uses socket send with supplied
   flags; accepted sockets receive a configured SO_SNDTIMEO. A timeout is not
   proof of zero bytes committed across an arbitrary provider. A per-call
   timeout is not an absolute lifetime bound. Do not treat negative or zero
   returns as safe retry without source/runtime proof.
3. The internal complete-send loop advances by returned count and rejects
   negative returns; a custom callback returning zero for nonempty data
   cannot be assumed to make progress. No vendor code copied or patched.
4. Handler error propagates into session teardown. Trigger-close queues work;
   success is not observed physical closure. Never double-close a server-owned
   fd or use the fd alone as a generation. Keep application scope release
   distinct from actual SDK connection closure. Callback close success must
   have explicit semantics; deferred cleanup needs a witness.
5. Request pointer lifetime, header extraction before send, serialized handler
   ownership, unique generation allocation, fresh admission, bounded provider
   I/O and clock observations before/after operations remain hard gates.
   Server configuration, task stack, concurrency, interface binding, actual
   socket/resource release and deadline behavior are not qualified.

## Chosen bounded next step

Original pure wire encoder for the static diagnostic preview, fixed-length
HTTP/1.1, explicit Connection: close, no-store, representation Content-Length
for HEAD without body, no chunked framing, no user-controlled header text,
caller-owned capacity, zero bytes written on insufficient capacity. This
does not change the transport callback contract and does not authorize raw
network sends. Future provider must prove header all-or-nothing disposition:
partial/uncertain header => abort, never retry. Verify the exact wire bytes
and actual SDK behavior before selecting any live backend. No product timeout
or access policy selected here.

## Rev79 bridge

Host-only WebPreviewProvider maps a qualified raw provider to WebTransportPort. Positive partial header, uncertain outcome, invalid counts or failed live guard abort. Only proven zero-byte backpressure retries. The raw guard must enforce actual identity, authorization and deadline before and after each call; the bridge does not establish them. Release confirmation is distinct from deferred queue acceptance. Deferred cleanup is still backend-owned, and the caller must witness closure before reusing resources. No SDK backend admitted or called.

## Rev80 pinned public declaration evidence

[esp_http_server.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/include/esp_http_server.h), blob `f03a5cf95f30b57fc029162c1ea8f824fd69ad67`: send override (line 852), request to socket descriptor (929), raw request send (1543), session trigger close (1687). Source declarations verified; no SDK compile or live provider qualification claimed. The upcoming compile-only SDK witness must remain separate from the matched no-network ELF profiles, and may check types without invoking functions. Actual send disposition, scope generations, pre/post guard clock and admission, nonblocking bounds, closure witness and safe server ownership are still open.

## Rev81 compile-only boundary

The separate `sdk_contract` project checks five pinned public API/callback types and distinct negative socket-error constants. Its selected object must have zero TEXT/DATA/BSS and no undefined imports; the workflow does not link the SDK witness or call any SDK API. This is compile evidence only, not a real provider. `httpd_send` is valid in a live URI handler; a send override applies to the session, and trigger-close success indicates initiation rather than observed closure. Those lifecycle and timing semantics remain backend qualification gates.

## Rev83 conservative SDK result mapping

Pure `web_sdk_result.hpp` maps signed send results only for nonempty offered ranges up to 512 B. Positive in-range counts indicate local acceptance. All zero/negative/over-reported/invalid results are uncertain; timeout is never presumed safe retry. Partial header remains terminal at the provider. `ESP_OK` from trigger-close means deferred, not confirmed; all other outcomes fail. Actual identity, nonblocking timing, callback lifetime and closure observation are still required. The extended compile-only witness checks the real pinned SDK constants against this mapping without emitting code or invoking SDK APIs.

## Rev84 session ownership boundary

`WebSessionLedger<Capacity>` is a host-only serialized authority ledger, not an SDK connection manager. One response per connection, exact generation and descriptor matching, separate close initiation/result, observed closure and observed drain. Deferred close or failed close cannot free the descriptor. Backend must authenticate the generation at event origin and prove all fd-only queued work is consumed or invalidated before reuse; an fd lookup after reuse is not evidence. Capacity and lifetime are caller choices; no product limit or backend admission.

## Rev85 pinned closure path review

- [httpd_sess.c lines 136–150, 188–226, 356–399, 479–493](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_sess.c), blob 351c5ed3c5ee053e476cfa6abbfb7b59f347a488: trigger-close resolves the descriptor to a mutable SDK session slot and queues that slot pointer, not an application generation. Reuse clears and repopulates the same slot; the internal LRU guard is not a generation comparison. Application ledger protection alone cannot invalidate that queued SDK operation. This is a source-level risk, not a reproduced live race.
- The custom close callback replaces the default close and occurs before context clearing and SDK slot retirement. Callback entry and the fd-only disconnect event are not sufficient closure/drain evidence. A rejected open may also invoke teardown; do not attribute that to an older lease solely by fd.
- [httpd_main.c lines 147–177, 213–245, 268–275, 304–329](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_main.c), blob a273b3bab0fcb4ee2aa0a8cf44bfbd3810effbb0: a control work item runs before session processing and accept in one iteration; queue acceptance is not execution or global drain. Queue mode can block. Do not infer a global barrier from an arbitrary callback.
- [httpd_uri.c lines 369–376](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_uri.c), [httpd_parse.c lines 726–727, 869–874](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_parse.c) (blob 0f8067072309dc604b50c694d21e0b808e843e7d), and httpd_sess.c 420–441 trace non-success synchronous URI return to request cleanup and server session deletion. This avoids an application-queued trigger-close and direct fd close. It does not prove closure, drain or peer delivery, and SDK warning logging on non-success is a known trade-off.

Candidate path for a dedicated serialized static-preview server: synchronous handler exits after complete or aborted response, no application async trigger-close/async request/work scheduling, no LRU purge (candidate policy, not applied config), no custom close ownership without proof. Retain exact origin generation, distinguish response outcome from handler return, and retain lease until authenticated closure and all work drain. Actual server configuration, rejected-open attribution, context teardown and true close/drain witness remain unqualified. No SDK patch, server registration, live calls or device operation.

## Rev86 transport context origin and release

Pinned [httpd_sess.c lines 231–260, 313–331, 356–399](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/src/httpd_sess.c), blob 351c5ed3c5ee053e476cfa6abbfb7b59f347a488: transport context setter returns void and replaces/frees old context if changed; getter permits exact readback. Context free callback can mean replacement rather than teardown. Default socket close return is not checked; disconnect dispatch and context clearing precede SDK slot retirement. Context release does not prove socket closure or drain. The custom close hook replaces default close, so its adoption requires separate close ownership and success evidence. [Public declarations](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_http_server/include/esp_http_server.h), lines 127, 1643, 1654.
 
Session revision 3 adds stable opaque borrowed context storage, pending attachment, exact pointer readback, uncertain quarantine, release tracking and context-specific live guard. A backend must first prove the SDK context is empty, avoid replacement and free the opaque address never, preserve the original lease by value, and authenticate the callback origin. The model does not supply an actual SDK callback or recover identity by looking up a reused pointer. Attached/pending/uncertain context pins the lease until authenticated release, actual closure and drain. Context-only release blocks sending but does not prove teardown. No actual SDK registration or close/drain witness; default close return uncertainty is an explicit backend blocker. Future live backend needs a reviewed closure mechanism rather than simply treating context destruction as success.

## Rev87 boundary disposition

Host context model retained. Actual backend remains blocked: no authenticated origin and closure/drain witness, nonblocking timing or live admission. No more synthetic layering without concrete new evidence. Resource integration proceeds separately in `firmware/combined_mock` without SDK network calls.

## Rev602 isolated POSIX loopback qualification candidate

The separate SDK Linux executable now has an original one-shot owner for an
already-classified admitted preview response, not an HTTP request server.
It transfers exclusive ownership of a connected IPv4 TCP loopback descriptor
and binds one immutable generation/request scope; the existing wire, provider,
transport and lifecycle components issue bounded nonblocking sends. The owner
samples the real monotonic clock around live selected-root approval and refuses
late or revoked acceptance; it relinquishes the descriptor before one checked
POSIX close, never queues or retries close. The fixture checks actual GET/HEAD
wire bytes, peer EOF and cleanup, including retired-root and stale descriptor
reuse paths. Local host evidence and exact SDK Linux CI are recorded separately.
This is neither an ESP-IDF HTTP-server backend nor selected ESP32-C3 network
admission. Request parsing, external peer/credential policy, target socket
semantics, actual HTTPD context origin/close/drain and physical acceptance remain
unqualified. No new target source or listener is admitted by this path.

## Rev603 target socket contract disposition and Linux idle cutoff candidate

The exact ESP-IDF 6.1.1 gitlink pins lwIP `c6f2f878e7b0f86033214b85547d579be43351e3`.
`MSG_DONTWAIT` avoids TCP send-buffer waiting but both socket send and checked
close dispatch through the synchronous TCPIP API-message path. The default
mailbox/semaphore route has no explicit owner wait budget; core locking also
requires the shared lock. `SO_PROTOCOL` is absent in the pinned socket header.
Successful close invalidates the descriptor on the success path, not necessarily
FIN delivery or complete PCB reclamation; close error does not confirm release.
The pinned TCP implementation may schedule pending FIN after a successful close.
Do not claim a nonblocking target `WebTransportPort` or copy the SDK implementation.
No target adapter or runtime is admitted. See the [Rev603 candidate receipt](../../spec/review/CANDIDATE-LINUX-WEB-IDLE-CUTOFF-REV603.json) for exact source URLs, hashes and limitations.

The locally reproduced Linux adapter idle-origin mismatch is corrected
without changing the shared transport: headers do not renew idle; only positive
body acknowledgement renews it at the same observation tick as the lifecycle.
Fresh post-send admission crossing the old idle cutoff yields no new credit and
terminal cleanup even if the peer received bytes. Three focused local real TCP
cases pass; the actual SDK Linux selected-root fixture now requires 12/12 (pending).
