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
