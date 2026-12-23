# Stage 09 addendum — delay call reconciliation

The stage-09 bounded walker does not resolve AUIPC/JALR pairs; its known_delay_calls field counts only decoded JAL/C.JAL matches inside the window. Zero is not evidence of absent delay. 04.x temperature window is intentionally incomplete and its one direct delay match is not the previously identified 500-tick anchor.

All six pinned images were re-read. Each prior 500-argument anchor decodes to ADDI a0, x0, 500. The following direct or adjacent PC-relative call sequence resolves to the previously corroborated vTaskDelay address (stage 07). Additionally, a bounded linear scan of the first 1024 bytes of each control task entry finds one call candidate to that same delay target. Its runtime reachability, argument value and cadence are not proven by this scan.

| Version | Argument anchor | Call form | Call instruction | Resolved target | Control scan candidate |
|---|---|---|---|---|---|
| 1.0.1 | 0x4200baac | AUIPC/JALR | 0x4200bab4 | 0x403883c4 | 0x4200bfca |
| 1.0.2 | 0x4200bae8 | AUIPC/JALR | 0x4200baf0 | 0x403883c4 | 0x4200bf1a |
| 1.0.3 | 0x4200c8de | AUIPC/JALR | 0x4200c8e6 | 0x4038840a | 0x4200cd10 |
| 1.0.4 | 0x4200cfe0 | AUIPC/JALR | 0x4200cfe8 | 0x4038840a | 0x4200d412 |
| 1.0.5 | 0x4200cfee | AUIPC/JALR | 0x4200cff6 | 0x4038840a | 0x4200d428 |
| 04.00.00.02 | 0x420088da | JAL | 0x420088de | 0x420e7566 | 0x420092de |

Result: six out of six explicit temperature delay anchors revalidated; five use AUIPC/JALR and one JAL. See stage 08 for the strong nominal 1 kHz tick inference, not measured timing. No change to production requirements or P0 physical gates.
