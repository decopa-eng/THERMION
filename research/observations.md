# THM-RE — consolidated observations

Source: official Panda_Breath commit 2b9596864c24d57048f6ae2f8554dceb617c3241. See manifest for exact image hashes. No vendor implementation or extracted UI is included.

| ID | Evidence | Finding / limitation |
|---|---|---|
| THM-RE-001 | STATIC, 6/6 | ESP application magic E9, chip ID 5 (ESP32-C3), six segments, DIO, image declares 4 MiB capacity and speed nibble F (clock source divisor one; actual frequency unmeasured). Physical flash, eFuses and bootloader unverified. |
| THM-RE-002 | STATIC, 6/6 | SDK descriptors 5.1.4-dirty (1.x), 5.3.3-dirty (04.x); image internal digest and XOR pass. |
| THM-RE-003 | STATIC, 3 GZIP resources | GZIP CRC32/size checks previously passed for 1.0.1, 1.0.2, 1.0.5. 1.0.5 HTML 212141 bytes uncompressed, 41504 compressed. 1.0.3 and 1.0.4 plaintext HTML observed. No HTML found in 04.x by prior scan; absence is not proof of no HTTP service. |
| THM-RE-004 | STATIC, 6/6 | Linear scan produced 122843 direct-call candidates (not unique functions or a complete CFG). Address anchors in manifest. |
| THM-RE-005 | STATIC + INFERENCE, 6/6 | ADC calls use channel 0 (chamber) and 1 (PTC). ADC1 initialization explicitly examined in 04.x, 12-bit, attenuation enum 3; GPIO0/1 mapping conditional on board. Separate calibration handles. |
| THM-RE-006 | STATIC, 6/6 | Float table binary search uses 116 entries in five 1.x images; 100 entries in 04.x. 464 bytes identical across 1.x; 400-byte prefix identical in 04.x. Index offset +10 observed; inferred range 10–125 and 10–109 C. Not safe operational limits. |
| THM-RE-007 | INFERENCE | Nominal NTC 100 kOhm at 25 C, approximate beta 3950 K based on selected table points. Selected-point resistance deviation up to 5.82%; physical R25/Beta/topology/tolerance unknown. No table reproduction in project. |
| THM-RE-008 | STATIC, 1.0.4/04.x | Five-slot cyclic sample storage, sum/count filter behavior; exact sampling latency and full error path not proven. |
| THM-RE-009 | STATIC, 6/6 | ADC raw <=20 => state 1; 21..4093 => 0; >=4094 => 2 (within 12-bit domain). Same 1.x instruction sequence, 04.x inline equivalent. Physical fault labels and heater shutoff unproven. Evidence addresses in manifest; 04.x 0x4200867c..0x42008684 and 0x420087be..0x420087c6. |
| THM-RE-010 | STATIC, 1.0.4/1.0.5 | GPIO3 and GPIO18 configured output; GPIO19 input with pull-up. 04.x input config also observed for GPIO19. GPIO7 interrupt setup candidate in 1.0.4. |
| THM-RE-011 | STATIC, 04.x | GPIO4/5/6/21 output initialization candidate with zero level; GPIO3/18 zero-level calls. GPIO2/8/9/10 read calls observed; physical function/polarity unknown. |
| THM-RE-012 | STATIC, 6/6 | Delay-like call with argument 500 near temperature loop, see addresses in manifest. Unit, tick rate and actual period unverified. |
| THM-RE-013 | STATIC + INFERENCE | 1.0.1 insufficient-heating-rise and sensor-anomaly message code references observed; absence of identical messages in later versions does not establish removal of protection. |
| THM-RE-014 | STATIC | 1.0.4 HA discovery contains target-temperature UI bounds 0..60 C, filter activation 0..120 C; not physical safety limits. 1.0.5 retains HA/Moonraker references. |
| THM-RE-015 | STATIC | 04.x OTA journal, status sequence and NVS failure string references; state transitions/atomicity/recovery not proven. |

## GPIO evidence anchors

| Version | Set-level candidate | Get-level candidate | Config candidate |
|---|---|---|---|
| 1.0.4 | 0x4202289c | 0x42022948 | 0x42022960 |
| 1.0.5 | 0x42022584 | unverified | unverified |
| 04.00.00.02 | 0x42047918 | 0x4204796a | 0x4204797e |

1.0.4 GPIO configuration record addresses 0x3c0e6820 (GPIO19), 0x3c0e6838 (GPIO3), 0x3c0e6850 (GPIO18); 1.0.5 corresponding records begin 0x3c0e6838. 04.x GPIO19 record 0x3c100920. GPIO3/18 wrappers in 1.0.4 0x4200d098/0x4200d086, and 1.0.5 0x4200d0a6/0x4200d094; no direct call sites or aligned pointer records found by limited prior scan. Do not infer no runtime callers. 04.x zero-level calls for GPIO3/18 at 0x42015228 / 0x42015232.

## Official release notes

[1.0.5](https://github.com/bigtreetech/Panda_Breath/blob/2b9596864c24d57048f6ae2f8554dceb617c3241/Firmware/1.0.5/readme.txt) adds P3C binding to 1.0.4 functionality. [04.00.00.02](https://github.com/bigtreetech/Panda_Breath/blob/2b9596864c24d57048f6ae2f8554dceb617c3241/Firmware/04.00.00.02/readme.txt) adds BIQU Hub binding, Wi-Fi improvements and filter activation temperature correction; Web UI, HA, and Klipper binding unsupported in that release. Embedded library strings do not establish feature availability.

## Limits

Custom linear RV32IMC decoding and local pattern/data-flow inspection only, not full Ghidra decompilation, verified symbol recovery or execution. Network DNS from local sandbox failed; connector base64 retrieval worked. No physical PCB inspection, HIL, firmware flash or device control.

## Stage 07 refinements

See [stage-07-thermal-timing.md](stage-07-thermal-timing.md) for THM-RE-016 through THM-RE-019. THM-RE-012 is refined: vTaskDelay is identified in all six images, and 500 is a tick count; real tick frequency remains unknown. No physical safety gate is closed.

## Stage 08 refinements

See [stage-08-architecture.md](stage-08-architecture.md) for THM-RE-020 through THM-RE-024. THM-RE-017 is further refined by six nominal 1000-us tick alarm arguments and SDK HAL cross-checks. Actual runtime timing remains unmeasured. The official v6.1.1 tag exists; C++23 requires explicit configuration rather than the SDK default. No physical P0 gate is closed.

**Stage 70 correction:** THM-RE-001's early 80 MHz header interpretation is superseded by THM-BIN-001 and THM-OTA-012. The header encodes a divider, not a measured frequency. Historical versions preserved.
