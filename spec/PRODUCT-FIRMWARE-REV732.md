# THERMION — Rev732 / S13 PF-06 Diagnostic history, reset provenance and resource evidence hygiene

**VERIFIED_SCOPED**. Input main `cc6f7cf508cf0b8fe5be84e60ccdb556adba568f`; previous scoped prerequisite verified. [Candidate receipt](review/CANDIDATE-PRODUCT-DIAGNOSTICS-HYGIENE-REV732.json).

## Concrete gap and change

The prior diagnostic wire exposed the reset enum without explicit session/age provenance. The fixture now projects a reset only from a known, unambiguous, current-session and nonexpired generated record. Schema v2 explicitly carries current history session and nullable reset age. Invalid or stale history, missing/foreign/future/expired reset and unknown enum remain unavailable; refreshing history cannot renew reset age. Preserve bounded eight-event history, the existing ten SDK and nineteen Chromium cases; add three SDK reset journeys and six browser cases including contradictory reset age/session. No raw private data, credentials or new device telemetry.

## Resource ledger

The verified record will bind generated static app/section sizes and slot fit to exact source/tree, selected profile, compiler and pinned SDK identity, units in bytes, and explicit static-only availability. CPU/RF/actual RAM and actual installed flash remain unavailable; generated struct samples are fixture-only, no unmeasured value presented as a device measurement. Exact source CI and evidence record required.

Formal product tasks 0/342 and optimization 8/16; all qualified gates remain OPEN. No actual device, actuation, tuning, flashing/write/OTA, USB Flasher, independent review, product acceptance or release. Stop after verified Rev734.

**2027-01-02 — Rev732 / S13 PF-06 VERIFIED_SCOPED.** Exact source `6f2958914de4cbb62b3d958068e0c990aadfd2cd` / tree `bed8c00f8daeb2a8151ef8db6d7ef213fbf1dac2`, 6/6 workflows and 8/8 exact checkout jobs. Native 5528/5528 each; SDK TLS 9/9; diagnostic SDK 13/13, Chromium 25/25; retained safety, printer, Wi-Fi, API, maintenance, preferences and Chromium floors. Selected C3 non-actuating link only 695216 B; 10/10 clean outputs equal. Reset hygiene SDK 3/3 and Chromium 6/6 added; reset evidence unavailable on ambiguity, expiry or session mismatch; exact static ledger. [Verified receipt](review/CANDIDATE-PRODUCT-DIAGNOSTICS-HYGIENE-REV732-VERIFIED.json), [scope](spec/PRODUCT-FIRMWARE-REV732.md). Continue to owner-authorized Rev733; stop after Rev734. No actual qualified board, physical, device write, independent or product acceptance or release.
