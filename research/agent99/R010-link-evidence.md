# Ajan 99 — R010: archive selection, partial linking and final resource evidence

2026-12-24. Independent Clean-Room Firmware research only. Previous [R009](R009-provenance-measurement.md). Exposed comparative analyst; no production admission or strict independent-team attestation.

## 1. Delta and coordination

Pinned THERMION main [d3aeb35c2386e7e37c6d7643b3b30a359db6f67d](https://github.com/decopa-eng/THERMION/tree/d3aeb35c2386e7e37c6d7643b3b30a359db6f67d), complete tree 292 entries. Five files read: Agent 00/01/02 handoffs, R009 and new Agent 02 R019 workflow. No repeated 151-line audit, private EmberCore/EmberBase consultation, imported implementation or primary BIN decode. No device, new hosted workflow, target executable or flash operation.

The new [R019 workflow](../../.github/workflows/agent02-r019-libc-relocatable.yml), blob 96bac631dce424753e6bf9b95b6ee9c31d57adff, targets two SDK-selected libc archives, a small C++23 probe and ET_REL output only. [Run 51485127033](https://github.com/decopa-eng/THERMION/actions/runs/51485127033), head d3aeb35c2386e7e37c6d7643b3b30a359db6f67d, checked twice: in_progress, conclusion null. No success claimed or duplicate workflow launched. Workflow-scoped run-list API request rejected by connector; repository run-list and individual run queries succeeded. Do not treat rejected lookup as a failed CI run.

## 2. Static review of the new workflow

The workflow checks pinned SDK HEAD, generated libc selection, effective C++ standard via static assertion, prints compiler-selected archive path and hashes, compiles a no-app_main probe with -fno-builtin, performs raw ld -r, prints map/ELF/size/symbol data and compares archive hashes. This is a useful isolated research step, not a final firmware link.

Concrete review notes (proposed to Agent 02; not an edit or finding of actual failed run):

- The current grep for either strtoul or strlen succeeds if only one is present; the literal pipeline does not require both names independently. The undefined-symbol lists and ELF header are printed for review, not separately asserted by a machine-readable gate. Before interpreting a successful run as both functions resolved, inspect each definition and unresolved-symbol output individually. A relocatable object may legitimately retain other unresolved symbols.
- The raw ld -r invocation does not apply the printed SDK linker response flags or final product linker scripts. This is by design for isolated research; it cannot demonstrate complete SDK/product link compatibility, actual final layout, startup, runtime or final libc selection.
- Different archive hashes establish different bytes, not independently authenticated backend provenance or a resource/performance winner. The compiler-selected paths, extracted member identities, map and actual configured build need distinct evidence.
- Size output includes whatever selected sections survive that particular operation; an ET_REL result is not an app-slot or live RAM measurement. No recommendation to select Newlib or to change the owner-selected target.

Public reference: [GNU ld 2.44 options](https://sourceware.org/binutils/docs-2.44/ld/Options.html) (search excerpt checked 2026-12-24) describes section garbage collection and link-map/memory-region reporting; [GNU ld options](https://sourceware.org/binutils/docs/ld/Options.html) describes relocatable linking and possible section grouping effects. No upstream code imported; exact host behavior tested below.

## 3. Actual original host experiment

Ajan 99 executed a new, independent, benign three-translation-unit fixture in local Linux x86_64; GCC Debian 14.2.0-19 / GNU ld 2.44. It is not an ESP32 or libc comparison, not C++23 qualification, and not a deployable product. Purpose: demonstrate how archive extraction, partial linking and final section GC differ. No private source or test case used.

Exact original fixture and shell commands, reproducible in a fresh local directory (requires cc, ar, ld, size, readelf and nm):

```sh
set -eu
d=$(mktemp -d)
cd "$d"
cat > main.c <<'EOF'
extern int chosen(int);
int main(void) { return chosen(3) != 7; }
EOF
cat > pair.c <<'EOF'
int chosen(int x) { return x + 4; }
static volatile unsigned char reserve[4096];
int unused_peer(void) { return reserve[0]; }
EOF
cat > separate.c <<'EOF'
int unselected(void) { return 17; }
EOF
cc -Os -ffunction-sections -fdata-sections -c main.c pair.c separate.c
ar rcs libexample.a pair.o separate.o
ld -r -Map=partial.map -o partial.o main.o libexample.a
cc -Wl,-Map=full.map -o full main.o libexample.a
cc -Wl,--gc-sections,-Map=gc.map -o gc main.o libexample.a
cc -Wl,--gc-sections,-Map=from_partial.map -o from_partial partial.o
size pair.o separate.o partial.o full gc from_partial
for f in partial.o full gc from_partial; do
  readelf -h "$f" | grep 'Type:'
  nm "$f" | grep -E ' (chosen|unused_peer|unselected|reserve)$' || true
done
for f in full gc from_partial; do
  ./"$f"
  echo "$f exit=0"
done
```

Actual size output (GNU size default categories, bytes):

| Artifact | TEXT | DATA | BSS | Sum |
|---|---:|---:|---:|---:|
| pair.o | 76 | 0 | 4096 | 4172 |
| separate.o | 54 | 0 | 0 | 54 |
| partial.o | 146 | 0 | 4096 | 4242 |
| full | 1297 | 528 | 4128 | 5953 |
| gc | 1257 | 520 | 8 | 1785 |
| from_partial | 1257 | 520 | 8 | 1785 |

Actual ELF/symbol observations:

| Artifact | ELF type | chosen | unused_peer | reserve | unselected |
|---|---|---|---|---|---|
| partial.o | REL | present | present | present | absent |
| full | DYN (host PIE) | present | present | present | absent |
| gc | DYN (host PIE) | present | absent | absent | absent |
| from_partial | DYN (host PIE) | present | absent | absent | absent |

All four link commands succeeded. All three benign host executables returned exit 0. No execution of the ET_REL artifact. No assertion of equivalent full executable bytes, only matching selected size categories and symbol observations for the two GC links.

The separately archived unselected function was not extracted. The unreferenced peer function and its 4096-byte synthetic static reservation remained in the selected object at partial link and ordinary final link. Explicit final section GC removed both. On this host fixture ordinary vs GC final size categories changed by TEXT -40 B, DATA -8 B, BSS -4120 B; the BSS difference includes alignment/other section effects and is not exactly the 4096-byte reservation. This is an intentionally constructed demonstration, not a general library savings estimate, actual allocated physical RAM or timing result. The 4096 value is arbitrary test-only data, not a product memory budget.

## 4. Concrete evidence boundary for THERMION

Record these separately before claiming size improvement:
1. Full archive inventory and selected member provenance.
2. Relocatable probe result including all definition and undefined-symbol evidence.
3. Actual final feature-matched ELF/map, link options, GC/LTO behavior, startup and section placement.
4. Real runtime allocations, task lifetimes, stack/heap measurements and workload identity.
5. Independent correctness and physical safety evidence.

R010 adds actual host link and execution evidence to the general measurement-method lane only. No replacement firmware import, target result, measured product RAM/Flash/CPU improvement, new counted lead or acceptance closure. 121 historical Ajan 99 leads / 12 packets remain OPEN. Five P0 physical gates and OPEN-010 independent reviewer/policy reconciliation remain open. R019 remains pending at last query; no asynchronous work promised. Next useful step is review of actual R019 closure once recorded, with no duplicate execution and no new private source exposure until admission boundaries are resolved.
