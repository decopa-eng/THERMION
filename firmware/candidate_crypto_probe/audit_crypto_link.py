"""Report effective preprocessor capability, not actual crypto runtime."""
import json, os, pathlib, re, shlex, subprocess, sys, hashlib
root=pathlib.Path(sys.argv[1]).resolve()
sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
entries=json.loads((root/"build/compile_commands.json").read_text())
rows=[]
for c in entries:
    p=pathlib.Path(c["file"])
    if not p.is_absolute(): p=pathlib.Path(c["directory"])/p
    if p.resolve()==root/"main/entry.cpp": rows.append(c)
assert len(rows)==1
row=rows[0]
args=row.get("arguments") or shlex.split(row["command"])
assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
assert any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3])
# Reuse exact compile flags, excluding output, dependency generation and -c.
filtered=[]
skip=False
for x in args:
    if skip: skip=False; continue
    if x in ("-o","-MF","-MT","-MQ"): skip=True; continue
    if x in ("-c","-MD","-MMD","-MP","-MG"): continue
    filtered.append(x)
macros=subprocess.check_output(filtered+["-dM","-E"],cwd=row["directory"],text=True)
names=("PSA_WANT_ALG_PURE_EDDSA","PSA_WANT_ECC_TWISTED_EDWARDS_255","PSA_ALG_PURE_EDDSA","PSA_ECC_FAMILY_TWISTED_EDWARDS")
observed={k:None for k in names}
for line in macros.splitlines():
    m=re.match(r"^#define (\w+)\s+(.*)$",line)
    if m and m[1] in observed: observed[m[1]]=m[2]
elf=root/"build/thm_candidate_crypto_probe.elf"
symbols=subprocess.check_output(["riscv32-esp-elf-nm","--defined-only",str(elf)],text=True)
for s in ("app_main","psa_crypto_init","psa_import_key","psa_verify_message","psa_destroy_key"):
    assert re.search(r"\b"+s+r"$",symbols,re.M),s
config=(root/"sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$",config,re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$',config,re.M)
print("THERMION_PSA_ED25519_LINK_PROBE "+json.dumps({
    "scope":"API_LINK_AND_EFFECTIVE_MACRO_INSPECTION_ONLY","sdk_commit":subprocess.check_output(["git","-C",str(sdk),"rev-parse","HEAD"],text=True).strip(),
    "effective_macros":observed,"elf_sha256":hashlib.sha256(elf.read_bytes()).hexdigest(),
    "elf_bytes":elf.stat().st_size,"runtime_executed":False,"ed25519_runtime_verified":False,
    "authentication_admitted":False,"physical_operation_authorized":False
},sort_keys=True))
