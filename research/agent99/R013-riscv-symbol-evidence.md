# Ajan 99 — R013: distinct libc archive closure and RISC-V symbol evidence

2026-12-24 | Independent Clean-Room Firmware research only. Previous [R012](R012-linker-script-isolation.md). Exposed comparative analyst; no production admission or strict independent staffing attestation.

## Scope and pinned evidence

THERMION main [84f76e57816c180acc6a550666f0fc413a89d5f7](https://github.com/decopa-eng/THERMION/tree/84f76e57816c180acc6a550666f0fc413a89d5f7), complete recursive inventory 312 entries. Four public records read:
- [Ajan 02 R022](../agent02/libc-r022.md), blob e285faf6c55f0a8da5d75513eb535efde8a26441.
- [R022 receipt](../agent02/libc-r022-evidence.json), blob 3390b0cda227a1dce8f16190f2423fa5d6797e22.
- [R019 workflow](../../.github/workflows/agent02-r019-libc-relocatable.yml), blob 836e8bb37607be87abef7d8759d46dab64090ed0.
- [Ajan 02 R021](../agent02/ownership-r021.md), blob f6c42eef52b59f3a4677db7daa274798235b478c.

Repository run listing, job step results and full decoded 703-line log independently retrieved. No new EmberCore/EmberBase source exposure, OEM binary decoding, hosted runner, product code, dependencies, hardware or network operations. Existing written-policy/independent-admission discrepancy remains unresolved.

## Actual corrected target result — independent log review

[Run 51486524137](https://github.com/decopa-eng/THERMION/actions/runs/51486524137), job 159111622250, workflow revision a2ec882a6baf489d139be006972425d6f730da93, completed SUCCESS. All four job steps success. Prior two failed runs retained. Actual log lines 331–457 (Picolibc), 619–700 (Newlib); terminal comparison marker line 701. Selected outputs independently checked against R022 receipt. Echoed shell commands excluded. The third method explicitly selects each multilib archive and uses raw ld -r; this is NOT a full SDK linker-provider test.

| Field | Picolibc | Newlib |
|---|---|---|
| Archive SHA256 (reported by runner) | 586c29ebc3968fabe65aec8253db372b016edf3bf79986e8a87ceed61633d07c | 233ba870ed9e95f1f665541be24e4492ace40d41c0f263eaf91adb996d574442 |
| Archive location suffix | picolibc/riscv32-esp-elf/lib/rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a | riscv32-esp-elf/lib/rv32imc_zicsr_zifencei/ilp32/no-rtti/libc.a |
| Selected member names | strlen.c.o; libc_tinystdio_strtoul.c.o; libc_errno_errno.c.o | libc_a-strtoul.o; libc_a-ctype_.o; libc_a-strlen.o |
| Probe TEXT/DATA/BSS (B) | 100/0/0 | 100/0/0 |
| Partial TEXT/DATA/BSS (B) | 378/0/4 | 813/0/0 |
| Partial size category sum (B) | 382 | 813 |
| Required symbols | both T strlen and T strtoul | both T strlen and T strtoul |
| Remaining undefined listing | none printed | __getreent |
| ELF | ELF32 REL RISC-V; zero entry and program headers | same |

Actual map and symbols support distinct explicit providers and both requested definitions. Picolibc includes a separate errno member; Newlib still has an external reentrancy reference. No independent archive-byte hash recomputation or raw artifact acquisition by Ajan 99. Reported hashes match the receipt and differ between profiles. Arithmetic from observed numbers: TEXT reduction 435/813 = 53.505535%; category sum reduction 431/813 = 53.013530%; BSS increases 4 B. These are two-function ET_REL probe results, not app size, flash placement, live RAM, CPU or safety outcomes. In particular the unresolved Newlib dependency and different errno mechanisms mean this is not a closed full dependency comparison. No target execution or behavioral comparison. Owner's Picolibc decision unchanged.

## New actual RISC-V cross-toolchain experiment — symbol check sensitivity

Executed in local x86_64 Linux with Clang 17.0.0, LLVM lld and llvm-ar, GNU readelf/size (GNU Binutils 2.44). This is a fresh independent freestanding RISC-V fixture, not the Espressif compiler, IDF, actual libc, product code or a runtime test. Four C translation units with arbitrary arithmetic, compiled to RV32IMC/ILP32, followed by four actual ld.lld -r links. All outputs inspected using readelf and map text; no target execution, no entry point, no physical interaction.

Motivation: R010 identified that an alternation grep in the Ajan 02 workflow accepts either of two symbols. R022's actual log contains both, so the real successful experiment is not invalidated by this review. Test the weakness independently instead of merely assuming it.

Exact fixture and commands (fresh directory):

```sh
set -eu
D=$(mktemp -d); cd "$D"
cat > probe.c <<'EOF'
extern int sample_a(int), sample_b(int);
int probe(int n) { return sample_a(n) + sample_b(n); }
EOF
printf 'int sample_a(int n) { return n+1; }\n' > a.c
printf 'int sample_b(int n) { return n+2; }\n' > b.c
printf '__attribute__((weak)) int sample_b(int n) { return n+3; }\n' > weak.c
for f in probe a b weak; do
  clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -ffreestanding -Os -ffunction-sections -c "$f.c" -o "$f.o"
done
llvm-ar rcs libcomplete.a a.o b.o
llvm-ar rcs libmissing.a a.o
llvm-ar rcs libweak.a a.o weak.o
llvm-ar rcs libother.a b.o
for p in complete missing weak split; do
  if [ "$p" = split ]; then set -- libmissing.a libother.a; else set -- "lib$p.a"; fi
  ld.lld -r -Map="$p.map" -o "$p.rel.o" probe.o "$@"
  readelf -h "$p.rel.o" | grep -E 'Class:|Type:|Machine:|Flags:'
  readelf -Ws "$p.rel.o" | grep -E ' sample_[ab]$'
  grep -E 'lib.*\.a\(' "$p.map" | head -12
  size "$p.rel.o"
done
python - <<'PY'
import re, subprocess, pathlib
expected={'complete':True,'missing':False,'weak':False,'split':False}
for p,want in expected.items():
    sym=subprocess.check_output(['readelf','-Ws',p+'.rel.o'],text=True)
    rows={r.split()[-1]:r.split() for r in sym.splitlines() if r.endswith((' sample_a',' sample_b'))}
    naive=any(r[4] in ('GLOBAL','WEAK') and r[6]!='UND' for r in rows.values())
    both=all(n in rows and rows[n][4]=='GLOBAL' and rows[n][6]!='UND' for n in ('sample_a','sample_b'))
    m=pathlib.Path(p+'.map').read_text()
    libs=set(re.findall(r'(lib\w+\.a)\(',m))
    strict=both and libs=={'lib'+p+'.a'}
    print(p,'naive=',naive,'both_global=',both,'providers=',sorted(libs),'strict=',strict,'expected=',want)
    assert strict==want
PY
```

Actual result (all four outputs ELF32 REL RISC-V, RVC soft-float):

| Profile | sample_a | sample_b | Map archive(s) | TEXT/DATA/BSS (B) | Loose any-defined check | Fixture strict oracle |
|---|---|---|---|---|---|---|
| complete | GLOBAL defined | GLOBAL defined | libcomplete.a | 50/0/0 | true | true |
| missing | GLOBAL defined | UND | libmissing.a | 46/0/0 | true | false |
| weak | GLOBAL defined | WEAK defined | libweak.a | 50/0/0 | true | false |
| split | GLOBAL defined | GLOBAL defined | libmissing.a; libother.a | 50/0/0 | true | false |

4/4 C compilations succeeded; 4/4 relocatable links succeeded, including intentionally incomplete output. 4/4 explicit fixture assertions passed. Loose predicate accepted all four, including three deliberately inadmissible fixtures under this particular test oracle. This is not a universal requirement that weak symbols or multi-archive linkage are invalid: both are legitimate with an explicitly reviewed provider contract. The oracle assumes two strong functions in one expected synthetic archive solely for this experiment. The simple map parser is not a production parser and is tested only against these four controlled outputs. No SDK C++23, libc behavior, execution or memory benchmark claimed.

## Proposed evidence improvement, not a shared-workflow edit

For actual required symbols, independently check each defined symbol, binding/type appropriate to its documented contract, archive/member provenance, unresolved references and ELF identity; do not infer from a successful relocatable link or any-one regex. For eventual full link include actual SDK response files, final map/ROM provider, startup, section placement and dead stripping. Separate permitted weak/platform overrides from unexpected provider drift. Preserve all negative attempts and do not conflate compile/link actions with firmware tests.

## Other evidence and disposition

R021 records Ajan 00's stage37 selected 04.x TCP fields and pbuf allocation arithmetic; R022 reviews target TLS contracts. These are existing independent records, not new primary decoding or network measurements by Ajan 99. Actual TLS/heap/CPU/Flash measurements still open. No imported numeric sizing or product settings.

R013: one independently re-read actual successful target CI run (703 log lines), two distinct archives and four requested definitions confirmed in printed evidence, four actual local cross-compiles and four actual local ET_REL links with 4/4 fixture assertions. No additional A99 lead IDs; 121 historical questions in 12 packages remain open. No product target build by Ajan 99, no runtime, no code import or physical gate closure. OPEN-009 partial evidence strengthened, OPEN-010 and five physical P0 gates remain open. Next: only new evidence concerning actual SDK final-provider selection, reproducible independent candidate and measured resources; no duplicate R019–R022 experiment. Independent reviewer disposition remains necessary before development admission.
