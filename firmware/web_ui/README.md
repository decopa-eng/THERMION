# Original browser asset fixture — Rev64
Isolated host-only thm_web_ui candidate. Original static Turkish diagnostic
preview, no vendor markup/assets, no scripts, forms, remote resources, live
data, control affordances or simulated successful state. Text wordmark and
provisional dark palette only; approved original logo file is not in the
repository and D16 remains open. Not a product UI acceptance or accessibility
audit.

Build-time deterministic gzip (fixed header, raw DEFLATE, CRC32 and ISIZE),
bounded raw/compressed source sizes and exact round trip. Determinism tested
within the same zlib implementation; cross-version byte identity not claimed.
Generated header is transient; only one compressed representation in the
candidate library. No on-device inflate or duplicate identity body.
Strict bounded Accept-Encoding selection: absent permits gzip, empty field
does not, explicit gzip overrides wildcard, q=0 excludes; malformed syntax
or duplicate relevant coding rejected. Adapter must translate invalid to
appropriate HTTP error and not-acceptable to 406 with no body from this
module. No actual HTTP status or headers are transmitted. Cache policy
no-store and Vary Accept-Encoding; no stale capability UI. Borrowed chunks
at most 512 bytes; actual transport must manage lifetime, partial writes,
cancellation and authorization. No real HTTP, network, target link, physical
operation or product admission. No target Flash or runtime savings claim.

Research uptake: Agent03 E007/E016/E022, THM-NR-21-02/21-04; no OEM content,
policy or size imported. Same-agent original author/reviewer, not independent
acceptance. Next: matched target link/retained-section experiment, qualified
API snapshot and browser/accessibility checks, actual transport negotiation.

Rev64 [host CI 51807672771](https://github.com/decopa-eng/THERMION/actions/runs/51807672771) passed 24597 assertions/profile (+79 web), 106/106 CTest, 3 pack negatives, zero warnings, both normal and ASan/UBSan, all five triggered workflows. Identical gzip SHA-256 in both host profiles; raw 2527 B, gzip 1224 B (-1303, 51.56%). [Receipt](WF12-WEB-ASSET-REV64-RECEIPT.json). Rev65 adds separate minimal Picolibc ESP32-C3 link-only retention comparison. Same two first-party source units, fixed asset and SDK config, normalized compile commands except explicit retention witness macro; baseline compiles but does not call web module, retained fixture references selection/chunk and checks exact linked gzip bytes in read-only allocated section. No device calls in entry, no execution, BIN packaging or artifact publication. Reports ELF allocated file-backed and NOBITS deltas only; baseline is not feature-equivalent and not full firmware. Seven audit negative fixtures. No product task closure or physical operation. Same-agent review; CI pending.

Rev65 [host CI 51808222194](https://github.com/decopa-eng/THERMION/actions/runs/51808222194) passed 24597 assertions/profile, 79 web, 3 pack negatives, 106/106 CTest, zero warnings in normal and ASan/UBSan. [Receipt](WF12-WEB-LINK-REV65-RECEIPT.json). 5/6 triggered workflows successful; target job 160166914292 observed in_progress/null, exact receipt verified false. Isolated additive retention link, not a full feature-equivalent product comparison. No physical operation, runtime measurement, actual flashed-image size, product task closure or independent acceptance. Same-agent review.

Rev65 target [51808222198](https://github.com/decopa-eng/THERMION/actions/runs/51808222198) passed 460 matched commands, identical SDK config, exact 1224 B retained gzip in read-only allocated ELF, baseline zero. File-backed 111658 -> 121312 B (+9654); allocated NOBITS 101732 -> 102098 (+366), including alignment/reservation sections, not actual RAM. DRAM data +8 B, BSS +480 B; IRAM text +114 B and pad -114 B. Updated WF12-WEB-LINK-REV65-RECEIPT.json. Rev66 investigates disproportionately high link cost: eliminate checked string_view substr and library find operations in already bounded grammar; explicit delimiter scanning, checked view construction, punctuation switch and borrowed span construction. Preserve public API, input bounds, exact gzip asset, grammar and chunk range semantics. Added 1259 checks (all byte values, all 1000 fractional qvalues, exact header/token bounds and short chunk); audit actual owner object undefined symbols with strict exact memory-helper allowlist and report selected linked support symbols, 11 audit negatives. No claim of causal attribution until measured; no full product link/runtime or physical operation. Same-agent review; CI pending.

Rev66 correction: input `63e8f7ddc941b7bc51ef58eb360d9f05f17dbd15`. [Host CI 51809539627](https://github.com/decopa-eng/THERMION/actions/runs/51809539627) failed; readback identified truncated token switch and duplicated parser tail in web_asset.cpp. Restored complete punctuation switch and a single bounded parser implementation; preserved exhaustive byte/qvalue tests, public API and target audit. No new resource or passing-test claim; verify corrected exact-commit host and target runs. No physical operation or product task closure. Same-agent technical review.

Rev66 corrected exact commit `f43bc0951c3fd4fee8d05f20a6cdde8dcd243176`: [host 51809832402](https://github.com/decopa-eng/THERMION/actions/runs/51809832402) normal and ASan/UBSan success, 25856 assertions/profile, 1338 web, 106 CTest, 3 pack negatives, zero warnings. [Target 51809832390](https://github.com/decopa-eng/THERMION/actions/runs/51809832390) success, matched commands/config, exact retained gzip, owner text/data/BSS 2263/0/0 B; only memcpy/memset imports; selected linked exception/allocation support symbols absent. Additive file-backed ELF delta 2284 B vs 9654 B (-7370 B); NOBITS delta zero vs 366 B. [Receipt](WF12-WEB-LINK-REV66-RECEIPT.json). No full firmware or runtime measurement.

Rev67: isolated host-only static HTTP response plan, separate from asset owner. Trusted adapter must supply validated method/route and live admission; default denied, no implicit permission. GET and HEAD only, explicit 400/403/404/405/406/200, HEAD retains metadata/length but no bytes, rejected plans expose no asset, no-store, Vary and Allow as applicable. Bounded borrowed chunks for GET only; no socket, raw request parser, credential, authentication provider, command or target integration. Matrix covers unknown enum values, encoding dispositions, lengths, headers and chunk boundaries. New CI pending. Same-agent review; no product task or physical gate closed. Next: verify new exact-commit host CI and review adapter boundary before any target integration.

Rev67 verified [host CI 51810307906](https://github.com/decopa-eng/THERMION/actions/runs/51810307906) on `7de016f11a7060fbff157d2230561cc4b4529d5b`: both profiles 29475 assertions, 1338 asset and 3619 response, 107 CTest, 3 pack negatives, zero warnings. [Receipt](WF12-WEB-RESPONSE-REV67-RECEIPT.json). Asset-only target observation: completed/success, exact receipt verified true. No target response-plan claim.

Rev68: separate host-only one-shot serialized body transfer cursor. Explicit confirmed-header prerequisite, fresh admission input on every offer/ack, one pending bounded borrowed span, monotonic per-instance tickets, partial/zero writes, checked offsets, overack/stale/overlap fault, terminal cancellation/completion, no reset or copy. No transport, actual header transmission, peer acknowledgement, socket, deadline or authorization provider. Adapter must correlate instance/connection, discard outstanding borrow on revocation, enforce timeouts and release transport resources; immutable spans cannot be revoked by the cursor. HEAD/error plans complete with zero body. New CI pending. Same-agent review; no product/physical closure. Next: verify exact host tests and adapter lifecycle requirements before any target integration.

Rev68 verified [host CI 51810713730](https://github.com/decopa-eng/THERMION/actions/runs/51810713730) exact commit `a34a01e0be612632aed1045d8dde71a82c10ed08`: both profiles 34656 assertions, 1338 asset, 3619 response, 5181 transfer, 108 CTest, 3 pack negatives, zero warnings. [Receipt](WF12-WEB-TRANSFER-REV68-RECEIPT.json). Asset-only target observation completed/success, exact receipt verified true. No target transfer claim.

Rev69: separate host-only scoped lifecycle guard over unchanged transfer cursor. Nonzero connection/request generations; reject foreign events without mutating current owner; fresh admission, monotonic ticks, absolute lifetime and idle budgets with exact boundary expiry and overflow-safe subtraction. Only successful positive writes refresh idle; no resurrection; late acknowledgement, regression/wrap, stale tickets and cancellation tested. Timeout parameters are caller-supplied fixture budgets, not product values. Adapter still owns unique scope allocation, clock, authentication, real header/socket I/O, periodic owner polling, discard of outstanding borrows and actual cleanup. No peer-delivery or physical claim. New CI pending; same-agent review. Next: verify exact Rev69 CI, then measured target integration of bounded web response/transfer/lifecycle as a separate link fixture, not real transport.
