"""Audit isolated component resolution and link; not target runtime."""
import hashlib,json,os,pathlib,re,shlex,subprocess,sys
import yaml
root=pathlib.Path(sys.argv[1]).resolve()
sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
lock=yaml.safe_load((root/"dependencies.lock").read_text())
dep=lock["dependencies"]["espressif/libsodium"]
assert dep["version"]=="1.0.22~1",dep
assert re.fullmatch(r"[0-9a-f]{64}",dep["component_hash"]),dep
component=root/"managed_components/espressif__libsodium"
assert component.is_dir()
license_files={p.relative_to(component).as_posix():digest(p) for p in component.rglob("LICENSE*") if p.is_file()}
assert license_files, "missing license evidence"
inventory={}
for p in component.rglob("*"):
    assert not p.is_symlink(),p
    if p.is_file(): inventory[p.relative_to(component).as_posix()]=digest(p)
tree_hash=hashlib.sha256(json.dumps(inventory,sort_keys=True,separators=(",",":")).encode()).hexdigest()
expected={"main/entry.cpp","main/sodium_verifier.cpp","main/vectors.cpp"}
found={};external=0;sdk_count=0
for c in json.loads((root/"build/compile_commands.json").read_text()):
    p=pathlib.Path(c["file"])
    if not p.is_absolute():p=pathlib.Path(c["directory"])/p
    p=p.resolve()
    if p.is_relative_to(component):external+=1;continue
    if p.is_relative_to(sdk):sdk_count+=1;continue
    assert p.is_relative_to(root),p
    rel=p.relative_to(root).as_posix()
    if rel in {"build/project_elf_src_esp32c3.c","build/x509_crt_bundle.S"}:continue
    assert rel in expected and rel not in found,rel
    args=c.get("arguments") or shlex.split(c["command"])
    assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
    assert any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3])
    found[rel]=digest(p)
assert set(found)==expected and external and sdk_count
elf=root/"build/thm_candidate_sodium.elf"
symbols=subprocess.check_output(["riscv32-esp-elf-nm","-C","--defined-only",str(elf)],text=True)
for name in ("candidate_sodium_vectors()","SodiumVerifier::verify(","crypto_sign_verify_detached","sodium_init","app_main"):
    assert name in symbols,name
config=(root/"sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$",config,re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$',config,re.M)
size=subprocess.check_output(["riscv32-esp-elf-size","-A",str(elf)],text=True)
sections={}
for line in size.splitlines():
    m=re.match(r"^\s*(\.[\w.]+)\s+(\d+)\s+\d+\s*$",line)
    if m:sections[m[1]]=int(m[2])
assert sections
print("THERMION_SODIUM_TARGET_LINK "+json.dumps({"scope":"ISOLATED_DEPENDENCY_LINK_ONLY","component_version":dep["version"],"component_hash":dep["component_hash"],"dependency_lock_sha256":digest(root/"dependencies.lock"),"component_tree_sha256":tree_hash,"component_files":len(inventory),"license_hashes":license_files,"first_party":found,"dependency_units":external,"sdk_units":sdk_count,"elf_sha256":digest(elf),"elf_bytes":elf.stat().st_size,"section_bytes":sections,"runtime_executed":False,"authentication_admitted":False,"physical_operation_authorized":False},sort_keys=True))
