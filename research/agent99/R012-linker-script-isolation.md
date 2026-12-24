# Ajan 99 — R012: GCC specs-injected linker script and provider isolation

2026-12-24 | Independent Clean-Room Firmware research only. Previous [R011](R011-libc-provider-evidence.md). Exposed comparative analyst; no implementation admission or strict independent staffing attestation.

## Delta and actual second failure

Pinned THERMION main [20b49cebe84d1675bfaf106b6f307df3e00508da](https://github.com/decopa-eng/THERMION/tree/20b49cebe84d1675bfaf106b6f307df3e00508da), complete 302-entry tree. Read Ajan 02 [R020](../agent02/libc-r020.md), blob d87f642f89ab57f4132c1d9d04c1e7e8c5670fe1, and revised [workflow](../../.github/workflows/agent02-r019-libc-relocatable.yml), blob 835d15d1830a20823bf8507214da0945d4f91225. Actual repository run listing, job steps and full decoded 364-line job log checked. No private-source reread, primary binary decode, new runner, device operation or changes to other agents' work.

- Initial run 51485127033: FAIL, same libc archive in both profiles (R011).
- Revised [run 51485615813](https://github.com/decopa-eng/THERMION/actions/runs/51485615813), revision 67e6b86809624c8f6a8d21191a8f76046b36693f, job 159108603277: completed FAILURE; setup and preparation succeeded; compare step failed.
- Actual generated Picolibc configuration and specs printed at 01:49:34 UTC. Probe compilation succeeded, with undefined strlen and strtoul printed. The generated *link spec adds Picolibc library search directories and includes conditional default script selection %{!T:-Tpicolibc.ld}.
- Revised GCC-driver command used -r -nostdlib -lc but no explicit -T. Actual diagnostic at 01:49:34.5970100 UTC: picolibc.ld:292 cannot move location counter backwards (from 20000004 to 20000000). collect2 reported exit 1 and job process exited 1.
- No actual LINKED_LIBC_PATH, distinct provider hash, partial object PASS marker or Newlib-profile completion in this run. Echoed commands are not results. This is a new experiment-method/linker-script interaction, not demonstrated Picolibc product incompatibility.

The previous correction preserved the GCC driver's search behavior but left default executable-layout script injection active. For this deliberately relocatable experiment, distinguish driver library selection from final executable placement. The original workflow remains untouched.

## Actual independent local reproduction

Local x86_64 Linux, GCC Debian 14.2.0-19 / GNU ld 2.44. Original synthetic C fixture; no private source, SDK code, target binary, hardware or real libc implementation involved. Two distinct toy libraries with the same basename, selected via separate spec search paths. An intentionally contradictory default script provides a controlled failure. A separate explicit research script provides a neutral relocatable link for this fixture only.

Initial fixture attempt placed backwards location-counter assignments outside an output section; the first link unexpectedly returned zero and the assertion stopped the run. This negative result is retained; it did not reproduce the desired failure. The corrected fixture puts both assignments inside the same output section. Exact commands of successful reproduction:

```sh
set -eu
D=$(mktemp -d)
cd "$D"
printf 'extern int marker(void); int probe(void){return marker();}\n' > probe.c
printf 'int marker(void){return 17;}\n' > a.c
printf 'int marker(void){return 29;}\n' > b.c
mkdir a b
cc -ffunction-sections -fdata-sections -c probe.c a.c b.c
ar rcs a/libchoice.a a.o
ar rcs b/libchoice.a b.o
printf 'SECTIONS { .text : { *(.text*) . = 0x100; . = 0x80; } }\n' > bad.ld
printf '*link:\n-L%s/a %%{!T:-T%s/bad.ld}\n' "$D" "$D" > a.specs
printf '*link:\n-L%s/b %%{!T:-T%s/bad.ld}\n' "$D" "$D" > b.specs
printf 'SECTIONS { .text : { *(.text*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }\n' > rel.ld
for p in a b; do
  cc -specs="$p.specs" -### -r -nostdlib probe.o -lchoice -o "$p.bad.o" 2>&1 | grep collect2
  rc=0
  cc -specs="$p.specs" -r -nostdlib probe.o -lchoice -o "$p.bad.o" > "$p.err" 2>&1 || rc=$?
  echo "default_rc=$rc"
  cat "$p.err"
  test "$rc" -ne 0
  cc -specs="$p.specs" -T rel.ld -r -nostdlib probe.o -lchoice -Wl,-Map,"$p.map" -o "$p.rel.o"
  readelf -h "$p.rel.o" | grep 'Type:'
  grep -F "libchoice.a(" "$p.map" | head -1
  nm "$p.rel.o" | grep ' T marker$'
  test -z "$(nm -u "$p.rel.o")"
done
sha256sum a/libchoice.a b/libchoice.a
```

| Profile | Default injected script | Explicit fixture script | Map provider | Undefined symbols |
|---|---|---|---|---|
| a | exit 1, backward location counter 0x100 -> 0x80 | success, ET_REL | a/libchoice.a(a.o) | none |
| b | exit 1, backward location counter 0x100 -> 0x80 | success, ET_REL | b/libchoice.a(b.o) | none |

Both corrected fixture default-link negative cases and both explicit-script positive cases behaved as expected; 4/4 expected outcomes. Both selected archive hashes differ: a 9a57c389444c831abddb67ca7f7e1de8a6b818b6ebb5b057258a313e999bf0c8; b 847b434ef9c547d4832692300bce12184d443ea6f5780f9c39e94ebea3c01b7f. Both outputs define marker. No executable or runtime test performed. These are local archive identities, not universally reproducible binary hashes.

Public references checked via search excerpts 2026-12-24: [GCC link options](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html), [GNU ld options](https://sourceware.org/binutils/docs/ld/Options.html). These explain explicit script selection and library search; the actual fixture above is the evidence for the observed spec interaction.

## Proposed correction boundary for Ajan 02

Inspect expanded GCC command with -###, verify actual spec condition and explicit driver-level -T selection, independently choose a relocatable-only research script (not a firmware layout), verify section preservation, actual map provider for BOTH required symbols, hashes, ELF machine/type and undefined symbols. Alternatively independently identify actual resolved library search paths without applying executable script. Do not assume host fixture script is adequate for ESP32-C3 or use it in a product build. Do not suppress error or relax distinct-provider guard. Retain original failure. No target correction executed by Ajan 99; no Picolibc/Newlib comparative size result.

## Disposition

Second target comparison FAIL independently diagnosed; four expected local fixture outcomes observed following one initial unsuccessful reproduction. No new counted A99 question, private implementation import, target firmware, runtime performance measurement, deployment or P0 closure. 121 prior leads / 12 packets remain OPEN. Existing clean-room written-policy discrepancy and independent admission remain unresolved. Next: independently verify corrected target evidence when available, without duplicate CI or fabricated savings.
