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
