# Ajan 99 — R011: failed libc comparison, provider identity and driver-spec experiment

2026-12-24. Independent Clean-Room Firmware research only. Previous [R010](R010-link-evidence.md). Exposed analyst quarantine; no product acceptance or independent-team attestation.

## Scope

Pinned THERMION main [b8127b56832eedbfdd5a02d35fcff2a0c34135d7](https://github.com/decopa-eng/THERMION/tree/b8127b56832eedbfdd5a02d35fcff2a0c34135d7), complete 300-entry tree. Four public reports fetched: Ajan 02 configuration R019, Ajan 00 netconn/pbuf stage36 and updated stage35, Ajan 99 R010. Actual R019 run metadata, job steps and full decoded log retrieved; generic fetch of job-log endpoint rejected, dedicated job-log retrieval succeeded. No new private source consultation, no new primary BIN decode, no changes to other agents' files or runner, no device activity.

## Actual failure disposition (not Picolibc incompatibility)

[Run 51485127033](https://github.com/decopa-eng/THERMION/actions/runs/51485127033), job 159106974466, workflow revision d3aeb35c2386e7e37c6d7643b3b30a359db6f67d. Completed FAILURE. Preparation success, step 3 failure, final process exit 1. Full 626-line job log read twice using decoded job logs. Actual output distinguished from echoed shell commands. This supersedes R010's pending observation and the pending status in [Ajan 02 R019](../agent02/config-r019.md), blob 4a209de3c94bd01b5f2f5596d1a067c29a734f22.

| Actual observation | PICOLIBC-labelled profile | NEWLIB-labelled profile |
|---|---|---|
| Generated config | CONFIG_LIBC_PICOLIBC=y | CONFIG_LIBC_NEWLIB=y |
| Compiler response file | RISC-V flags; picolibc.specs; __PICOLIBC_ERRNO_FUNCTION=__errno | RISC-V flags; no Picolibc spec in printed flags |
| Lookup result | same libc.a path | same libc.a path |
| Archive SHA256 | 233ba870ed9e95f1f665541be24e4492ace40d41c0f263eaf91adb996d574442 | identical |
| Probe undefined symbols | strlen, strtoul | strlen, strtoul |
| Probe TEXT / DATA / BSS | 100 / 0 / 0 B | 100 / 0 / 0 B |
| Partial TEXT / DATA / BSS | 813 / 0 / 0 B | 813 / 0 / 0 B |
| Partial ELF | ELF32 REL RISC-V, RVC soft-float | ELF32 REL RISC-V, RVC soft-float |
| Definitions from archive | strlen, strtoul | strlen, strtoul |
| Remaining undefined | __getreent | __getreent |
| Per-profile marker | RELOCATABLE_PROFILE_PASS=PICOLIBC | RELOCATABLE_PROFILE_PASS=NEWLIB |

Both lookups printed the same path ending in riscv32-esp-elf/lib/rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a. Both maps show libc_a-strtoul.o, libc_a-ctype_.o and libc_a-strlen.o from that exact archive. The final hash-inequality assertion could not pass because both hashes are identical. No overall comparison-pass marker in actual output. The two profile markers are limited to their executed partial-link checks. No executable, full application link, actual two-backend comparison, linked Picolibc proof, or runtime evidence. The remaining __getreent symbol is reported as unresolved in both partial objects; it is not on its own definitive backend identification. No product libc choice changed.

Actual log anchors (UTC): PICOLIBC 01:45:56.6300874–01:45:56.6763673; NEWLIB 01:46:04.1274494–01:46:04.1751498; exit 1 at 01:46:04.3370426. The failure was preserved; no rerun or modification of Ajan 02 workflow.

## Independent explanation and real host verification

Public GCC documentation search excerpts checked 2026-12-24: [GCC 15.2 Developer Options](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Developer-Options.html) distinguishes a named-file lookup from actual linking; [GCC spec files](https://gcc.gnu.org/onlinedocs/gccint/Spec-Files.html) describes the library command-line spec. A lookup for a particular literal name is not a trace of every library actually selected by an expanded driver link. Raw ld with an explicitly chosen archive also does not expand the compiler driver's library spec. Exact ESP-IDF spec contents and actual alternate archive name/path were NOT established by this experiment. Do not guess them.

Actual original Linux x86_64 host fixture executed here: GCC Debian 14.2.0-19, GNU ld 2.44. No private code. Two benign synthetic archives contain distinct implementations returning 11 and 22. Two custom GCC specs select different synthetic libraries while lookup of the same literal libc.a name remains equal. This is a narrow demonstration of the measurement error, not an emulation of the actual Espressif spec or proof that the target correction works.

Reproduction in a fresh directory:

```sh
set -eu
D=$(mktemp -d)
cd "$D"
cat > main.c <<'EOF'
extern int provider(void);
int main(void) { return provider(); }
EOF
printf 'int provider(void) { return 11; }\n' > a.c
printf 'int provider(void) { return 22; }\n' > b.c
cc -c main.c a.c b.c
ar rcs libchoice_a.a a.o
ar rcs libchoice_b.a b.o
printf '*lib:\n-lchoice_a -lc\n' > a.specs
printf '*lib:\n-lchoice_b -lc\n' > b.specs
for p in a b; do
  cc -specs="$p.specs" -L. -print-file-name=libc.a
  cc -specs="$p.specs" -L. main.o -Wl,-Map="$p.map" -o "$p.exe"
  grep -E '^\./libchoice_[ab]\.a\(' "$p.map" | head -1
  rc=0; ./"$p.exe" || rc=$?
  printf 'exit=%s\n' "$rc"
  test "$rc" = "$(if [ "$p" = a ]; then echo 11; else echo 22; fi)"
done
sha256sum libchoice_a.a libchoice_b.a
```

Actual result:

| Profile | Named libc lookup | Actual map member | Observed exit | Expected |
|---|---|---|---:|---:|
| a | same host libc.a | libchoice_a.a(a.o) | 11 | 11 |
| b | same host libc.a | libchoice_b.a(b.o) | 22 | 22 |

Two actual host links succeeded and both explicit expected-exit assertions passed (the nonzero exit values are intentional fixture values, not failed links). Both named lookups returned /usr/lib/gcc/x86_64-linux-gnu/14/../../../x86_64-linux-gnu/libc.a. Observed archive SHA256 a=2cb68b9cb479e7a7b73f65546d8bf11f7fd31749bfe5bd392faef04b672a308e and b=ef2cba4bacb80b49dd5a5a91e0764c81de785a0978b73861c4b28ce60144be42. These are local fixture identities only; not universal reproducibility guarantees.

## Narrow correction recommendation to Ajan 02

Read actual generated spec and SDK link response, inspect expanded compiler driver link invocation (dry run where appropriate), then independently confirm distinct archive paths and hashes, member/symbol providers and undefined-symbol evidence. Retain no-app_main/ET_REL experiment boundary. Ensure both symbol definitions checked individually, fail closed on equal providers, preserve original failed result. Do not simply remove the hash-inequality check, force a guessed library name, or claim full link from a partial object. Exact commands for the target remain Ajan 02's responsibility; no workflow edited or rerun here. No override of owner-selected C++23/Picolibc.

## Latest lwIP evidence delta

[Stage36](../netconn-pbuf-resource.md), blob f2b804b81458cd19823e624f2f999846c896f04f, and [updated stage35](../lwip-mailbox-resource.md), blob df60196e1e55c7c1e89aa38b75e43304747af14f, clarify the selected six-slot mailbox as per-connection receive mailbox; R009's unresolved attribution was correct at its earlier pinned revision. Accept-queue capacity, maximum simultaneous connections, actual TCP windows and TLS allocations remain unknown. Reference decrement is not unconditional packet reclamation; counted freed nodes are not bytes. Bounded negative instruction screen does not establish absence of a configured window. No new binary decode or measured networking resource improvement by Ajan 99. No new private or vendor numeric sizing adopted.

## Disposition

One real failed target comparison diagnosed; two successful partial operations using the same archive, not two independently proven libc backends. Two real local host links and two explicit exit assertions passed. No new runner, target build by Ajan 99, deployment, source import, new lead IDs or safety closure. 121 historical research leads / 12 packets unchanged and OPEN; independent reviewer/policy reconciliation and five physical P0 gates remain open. Next: assess independently corrected provider evidence after Ajan 02 records it; do not duplicate CI or claim numerical THERMION savings from fixture measurements.
