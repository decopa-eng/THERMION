# Ajan 99 — R014: scoped research closure, dependency evidence and handoff

2026-12-24 | Independent Clean-Room Firmware | Research-only. Previous [R013](R013-riscv-symbol-evidence.md). Exposed comparative analyst, not an unexposed implementer.

## Scope and completion decision

Pinned THERMION main [18ed4a9cd61fe61da13dc1726e0cca7a246c7b57](https://github.com/decopa-eng/THERMION/tree/18ed4a9cd61fe61da13dc1726e0cca7a246c7b57), complete recursive inventory 318 entries, not truncated. All 13 previous Ajan 99 report paths and blob identities match the prior recorded tree evidence. New reads include Ajan02 R023, Ajan00 stage38 report and structured evidence, Ajan01 blocker triage, README, open issues, R001 and R013. No new private source exposure, source import or primary binary decode.

Owner asked to continue and notify upon completion. Disposition: targeted Ajan 99 comparative research and evidence-method work can close at this bounded scope. This is NOT exhaustive line-by-line review of both private repositories, a validated implementation, or closure of the 121 questions. Initial tree inventory sizes (478 and 1713 entries, including directories) are not examined-file counts. R001 initial reads were not all immutable-ref reads; later records establish bounded selected inspections. Earlier host experiments are historical recorded evidence, not rerun this turn. The project README still excludes EmberCore/EmberBase consultation and incorporation; owner assignment versus written baseline discrepancy remains open. Do not treat this closure as a waiver, a release or authorization to feed exposed analyst findings directly into implementation. No additional private source analysis is necessary without a specific admitted question and clarified boundary.

## New independently checked evidence

[Ajan00 stage38](../tls-record-allocation.md), blob 274c2c19cabdc9caa9de0b8310e5d48b968c17cf; structured evidence blob 3280c52a5611e722e0c782192e50cd67f824f1a6. Actual JavaScript arithmetic checks performed on all six public JSON records: each selected count argument 1 and selected input/output requests 16717 + 4429 = 21146 B, 6/6 match. The three selected 04.x handshake object requests 220 + 152 + 592 = 964 B; combined selected requests 22110 B; both recorded sums match. Example overhead component sum 333 B also matches. No new binary read, live allocation, timing, negotiated cipher, actual allocator destination or simultaneous-use claim. These are historical selected requests, not approved THERMION settings, not total TLS heap. Preserve peer authentication and independent safety.

[Ajan02 R023](../agent02/dependencies-r023.md), blob d7238ef9c3ad4b1d86a1d7a2b7e4bcd078cefaff: explicit dependency versions, lock metadata, actual resolved packages, final linked providers and runtime remain distinct. R024 official-component feasibility [run 51488389919](https://github.com/decopa-eng/THERMION/actions/runs/51488389919) checked twice, last observed in_progress, no conclusion. Do not claim success or rerun another agent's work. R022 distinct explicit libc partial link and MQTT component compile evidence remain valid within their scopes.

[Ajan01 blocker triage](../agent01/blocker-triage-01.md), blob 9339c62ac5e1e7feef12224c01e179d0cd2c3844: preserve missing Prusa stage02 record, do not reconstruct blocked material or bypass controls. Actual printer interoperability not verified. R022 subsequently updates the historical partial-link status, not full target/runtime validation.

## Actual new independent RISC-V dependency closure experiment

Executed locally on x86_64 Linux with Clang 17.0.0, LLD 17.0.0, llvm-ar and GNU readelf/size. Freestanding RV32IMC ILP32 synthetic C, no Espressif SDK or real libc, no product code, no target executable or execution. Four translation units and four actual ET_REL links. This tests the distinction between a named symbol, its actual provider, transitive unresolved dependencies and staged provenance. No private source or fixture used.

Exact commands (reproduce in fresh directory):

```sh
set -eu
D=$(mktemp -d); cd "$D"
printf 'extern int sample(int); int probe(int x){return sample(x);}\n' > probe.c
printf '__attribute__((weak)) int sample(int x){return x+1;}\n' > fallback.c
printf 'extern int dependency(int); int sample(int x){return dependency(x)+2;}\n' > provider.c
printf 'int dependency(int x){return x*3;}\n' > dependency.c
for f in probe fallback provider dependency; do
  clang --target=riscv32-unknown-elf -march=rv32imc -mabi=ilp32 -ffreestanding -Os -ffunction-sections -c "$f.c" -o "$f.o"
done
llvm-ar rcs libprovider.a provider.o
llvm-ar rcs libdependency.a dependency.o
ld.lld -r -Map=fallback.map -o fallback.rel.o probe.o fallback.o libprovider.a libdependency.a
ld.lld -r -Map=partial.map -o partial.rel.o probe.o libprovider.a
ld.lld -r -Map=closed.map -o closed.rel.o partial.rel.o libdependency.a
ld.lld -r -Map=forced.map -o forced.rel.o probe.o fallback.o --whole-archive libprovider.a --no-whole-archive libdependency.a
for p in fallback partial closed forced; do
  readelf -h "$p.rel.o" | grep -E 'Class:|Type:|Machine:|Entry point address|Number of program headers'
  readelf -Ws "$p.rel.o" | grep -E ' (sample|dependency)$'
  grep -E 'lib(provider|dependency)\.a\(' "$p.map" | head -12 || :
  size "$p.rel.o"
done
python - <<'PY'
import subprocess,pathlib
expected={'fallback':('WEAK',None,False,False),'partial':('GLOBAL','UND',True,False),'closed':('GLOBAL','defined',False,True),'forced':('GLOBAL','defined',True,True)}
for p,e in expected.items():
 s=subprocess.check_output(['readelf','-Ws',p+'.rel.o'],text=True)
 rows={r.split()[-1]:r.split() for r in s.splitlines() if r.endswith((' sample',' dependency'))}
 m=pathlib.Path(p+'.map').read_text()
 a=(rows['sample'][4],None if 'dependency' not in rows else ('UND' if rows['dependency'][6]=='UND' else 'defined'),'libprovider.a(' in m,'libdependency.a(' in m)
 print(p,a,'PASS' if a==e else 'FAIL')
 assert a==e
PY
```

| Profile | sample binding | dependency | provider archive in current map | dependency archive in current map | TEXT B | Oracle |
|---|---|---|---|---|---:|---|
| fallback | WEAK | absent | no | no | 12 | PASS |
| partial | GLOBAL | UND | yes | no | 28 | PASS |
| closed | GLOBAL | defined | no (prior stage) | yes | 36 | PASS |
| forced | GLOBAL | defined | yes | yes | 40 | PASS |

Actual: four compiles and four links successful, 4/4 explicit tuple assertions passed. All four ELF32 REL RISC-V, entry 0, program headers 0; DATA/BSS 0 in these tiny examples. No actual function execution. Weak definition in the direct object prevented normal archive extraction in the fallback case. A strong definition alone did not imply dependency closure. The second-stage map does not re-list the earlier archive, despite its code being present via the partial input. Preserve maps and identities from every stage; the final map alone may not reconstruct provenance. Whole-archive forced extraction in this fixture and produced a larger TEXT category, not an optimization recommendation. Weak providers and staged links can be legitimate with an explicit contract. No ROM, SDK final-placement, runtime or actual memory measurement inferred.

## Handoff: completed research work versus remaining evidence

| Work packet | Research disposition | Remaining independent evidence |
|---|---|---|
| W01 physical isolation/output | targeted comparative review complete | board-level isolated verification, independent protection |
| W02 sensors/metrology | targeted review complete | actual channel identity, calibration, fault and timing measurements |
| W03 authority/fault response | targeted review complete | independently reviewed original supervisor, actual response |
| W04 storage | targeted review complete | independently authorized storage tests and interruption evidence |
| W05 image/recovery | targeted review complete | actual boot chain and eligible recovery |
| W06 observation | targeted review complete | actual provider compatibility, freshness |
| W07 trust | targeted review complete | independent protocol, identity, privacy, authorization verification |
| W08 async lifetime | targeted review complete | configured SDK actual concurrency/retirement |
| W09 diagnostics | targeted review complete | original diagnostic implementation and observer overhead |
| W10 performance | measurement-method research complete at current evidence tier | feature-equivalent build and actual RAM/Flash/CPU data |
| W11 build provenance | partial compile/link evidence established | final SDK provider resolution, complete link/map/ROM evidence |
| W12 admission | provenance boundary documented | independent review and explicit written policy reconciliation |

121 historical A99 questions, 12 packages, 42 cross-links to 25 independent editorial domains retained; none admitted or closed by this report. All 14 draft SAF requirements remain draft. Existing five P0 gates remain open; no hardware authorization or release. R014 adds eight arithmetic reconciliation checks (six image rows plus two sums), one example overhead sum reconciliation and four local fixture assertions. No duplicate CI, target build, new private reads or new counted leads. Research status: TARGETED_SCOPE_COMPLETE; further questions require changed evidence, independent admission, specific scope or authorized testing. This is the completion notification for Ajan 99's current research assignment, not all THERMION research or product validation. No asynchronous work promised. Canonical continuation: this report and R007/R008 crosswalk; preserve all other agents' work.
