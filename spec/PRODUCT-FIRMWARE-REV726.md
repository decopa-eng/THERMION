# THERMION — Rev726 / PF-08 S07 synthetic trust lifecycle

Status: **VERIFIED_SCOPED; PAUSED_BY_OWNER**.

Run the post-Rev724 plan S07 after exact Rev725 main CI (8/8 jobs). S04 prior retained inventory and security trace remain scoped only. No external endpoint, real credential or mutation. Source input: `bab290e64c999edd271c20859d97a8a5618c48ee`.

## Acceptance criteria
- Retained 48 API cases plus 20 named witnesses; actual generated mTLS and exact SDK owner counts. Same-subject/new-key leaf and wrong EKU deny; explicit new pin admits only new leaf. Withdrawal is irreversible per gateway, checked before owner handoff and public response; after a completed read or partial TLS write, retire without retry. TLS session tickets disabled, resumed session cannot handoff. Already-accepted bytes cannot be retracted; scheduled fixture boundaries are not real-world revocation latency.
- The private inherited pipe uses a fixed boot-bound contiguous sequence plus immutable deadline. Reject wrong boot, future, duplicate and late sequence without claiming next slot. Actual owner must remain inhibited and refuse sink replay. Existing public read-only routes unchanged. No cross-boot carryover or stale reply after owner retirement; transport/protocol failure makes the channel terminal.
- Errors must be exact generic HTTP envelopes or no bytes. Positive response schema contains only synthetic boot/read-only unavailable projections; no public certificate/key/pin/peer address, canary or error detail. Witness logs contain only named counters/booleans; keys remain in generated temporary directory. No real trust service or selected listener.
- Hosted source profile 6/6 workflows, 8/8 exact jobs, followed by record profile and non-force main update. Verify live main and stop after Rev726.
- No product or independent acceptance, actual device, physical/external operation, write, OTA, USB Flasher or release. Actual PF-08 admission remains open.

[Candidate and threat trace](review/CANDIDATE-PRODUCT-SERVICE-TRUST-REV726.json); [Rev725 verified](review/CANDIDATE-PRODUCT-SERVICE-BOUNDARY-REV725-VERIFIED.json).

## Exact verification

**2027-01-02 — Rev726 / S07 PF-08 VERIFIED_SCOPED; PAUSED_BY_OWNER.** Exact source `4c2d662b0ab5e0bdfb5c052cf5e624d25d733eed` / tree `f5e27c628903ea9559043301af6c8c879d49978d`: 6/6 workflows and 8/8 exact jobs; completed Rev725 main 8/8 exact. Actual mutual TLS and SDK owner 68/68 (48 retained plus 20 new trust lifecycle witnesses); 40 private attempts, 18 actual posts/sink/replay-refusals, 15 successful private responses, 12 inhibited retired owners. Terminal synthetic pin withdrawal, exact private boot and contiguous sequence, late/replay refusal, owner loss, exact generic privacy responses; no stale success. SDK 9/9, Moonraker 3/3, native 11,030/11,030; Chromium status 32/32, preferences 20/20, Wi-Fi 23/23, printer 50/50, diagnostic 19/19, maintenance 26/26 and premium UI 12/12. Selected non-actuating C3 695120 B (delta 0 B), generated slot remaining 353456 B; 10/10 clean equal, exact offline recovery; asset 16340/7631 B unchanged. See [verified receipt](review/CANDIDATE-PRODUCT-SERVICE-TRUST-REV726-VERIFIED.json). Actual PF-08 admission remains open; formal product 0/342 and optimization 8/16. No physical/external/device operation, real credentials, independent/product acceptance, write, USB Flasher or release. Rev726 only; S08/Rev727 not started.
