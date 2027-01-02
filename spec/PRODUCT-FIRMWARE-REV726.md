# THERMION — Rev726 / PF-08 S07 synthetic trust lifecycle

Status: **PENDING_EXACT_CI**.

Run the post-Rev724 plan S07 after exact Rev725 main CI (8/8 jobs). S04 prior retained inventory and security trace remain scoped only. No external endpoint, real credential or mutation. Source input: `bab290e64c999edd271c20859d97a8a5618c48ee`.

## Acceptance criteria
- Retained 48 API cases plus 20 named witnesses; actual generated mTLS and exact SDK owner counts. Same-subject/new-key leaf and wrong EKU deny; explicit new pin admits only new leaf. Withdrawal is irreversible per gateway, checked before owner handoff and public response; after a completed read or partial TLS write, retire without retry. TLS session tickets disabled, resumed session cannot handoff. Already-accepted bytes cannot be retracted; scheduled fixture boundaries are not real-world revocation latency.
- The private inherited pipe uses a fixed boot-bound contiguous sequence plus immutable deadline. Reject wrong boot, future, duplicate and late sequence without claiming next slot. Actual owner must remain inhibited and refuse sink replay. Existing public read-only routes unchanged. No cross-boot carryover or stale reply after owner retirement; transport/protocol failure makes the channel terminal.
- Errors must be exact generic HTTP envelopes or no bytes. Positive response schema contains only synthetic boot/read-only unavailable projections; no public certificate/key/pin/peer address, canary or error detail. Witness logs contain only named counters/booleans; keys remain in generated temporary directory. No real trust service or selected listener.
- Hosted source profile 6/6 workflows, 8/8 exact jobs, followed by record profile and non-force main update. Verify live main and stop after Rev726.
- No product or independent acceptance, actual device, physical/external operation, write, OTA, USB Flasher or release. Actual PF-08 admission remains open.

[Candidate and threat trace](review/CANDIDATE-PRODUCT-SERVICE-TRUST-REV726.json); [Rev725 verified](review/CANDIDATE-PRODUCT-SERVICE-BOUNDARY-REV725-VERIFIED.json).
