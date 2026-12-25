# WF-07 — Host-only output boundary denial witness

Under THM-POL-001, after verified sensor and inhibit-only safety slices, introduce thm_output_gate as an isolated host library. All requests are denied, no positive permit or applied state, no physical provider, no backend callback, no output value or pin. Identity-only requests carry config/authority/sensor epoch/context revision, sequence and exclusive synthetic expiry. Read current mock context through a borrowed provider at submission, compare evaluation tick to clock after reading, check nonzero identity and monotonic identity components, STOP, current/latched safety faults, feedback, exact identity, expiry and replay. A valid request is still denied. Clock/identity regression is terminal within the instance. Context provider is a trusted synthetic fixture; no proof of authentic, atomic or live system state or real feedback. Caller must serialize and keep providers alive. No qualified time units or physical limits, no actual commit boundary or actuator effect. No positive permission or physical operation. All product tasks, SAF and P0 remain open. Partial objectives THM-NR-08-02/03/04, 11-02/03/06, 03-01. Test evidence is bounded to the host witness. No target binding.

## Rev02 — interruption retirement

[Rev01 receipt](../WF07-GATE-REV01-RECEIPT.json). STOP, active/latched fault, unavailable/invalid feedback or unavailable/invalid context retire the last observed authority generation; an interruption before any valid identity retires the first recovered generation. Same generation remains retired even when context/configuration changes; only a greater authority can reach the no-permit disposition. The second clock read occurs even if context is absent. Terminal time/identity faults remain. This is an instance-local synthetic witness of observed interruption, not an authenticated owner, durable epoch allocator or proof that unobserved changes are detected. No actuation, release or physical qualification. Rev02 CI pending.

Rev02 verified: [receipt](../WF07-GATE-REV02-RECEIPT.json), 113/113 gate assertions per host profile; full runtime/sensor/safety regressions passed. No target or physical binding.

## Rev03 — request-independent observation

`observe()` uses the same context/time/fault retirement path as submit without consuming request sequence. Unavailable or invalid context now retires both last known and first valid recovered authority, even if that recovered generation is greater. This conservative mock policy avoids treating unknown-interval authority changes as fresh admission. Tests include same-tick STOP and recovery without output requests. No positive permit/backend. See [chain scope](CHAIN-MOCK-SCOPE.md). CI pending.

Rev03 verified: [chain Rev01 receipt](../WF07-CHAIN-REV01-RECEIPT.json), 123/123 gate assertions in both host profiles, with [Rev02 chain regression](../WF07-CHAIN-REV02-RECEIPT.json). No physical binding.
