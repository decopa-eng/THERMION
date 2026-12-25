"""Compile a type-only SDK witness; never link or execute the project."""
import hashlib
import json
import os
import pathlib
import shlex
import struct
import subprocess

ROOT=pathlib.Path(__file__).resolve().parent
SDK_COMMIT="051e4c4eb20346e043cdd47bc388fde75ff8af63"
HEADER_BLOB="f03a5cf95f30b57fc029162c1ea8f824fd69ad67"

def require(ok,message):
    if not ok:
        raise ValueError(message)

def run(*args):
    p=subprocess.run(args,cwd=ROOT,text=True,stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT,check=False)
    if p.returncode or "warning:" in p.stdout.lower():
        print(p.stdout,flush=True)
        raise ValueError("command failed or warned: "+str(args))
    return p.stdout

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    require(ROOT==pathlib.Path("/work/web_ui/sdk_contract"),"not disposable root")
    require(not (ROOT/"build").exists() and not (ROOT/"sdkconfig").exists(),"not fresh")
    sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
    header=sdk/"components/esp_http_server/include/esp_http_server.h"
    require(run("git","-C",str(sdk),"rev-parse","HEAD").strip()==SDK_COMMIT,"SDK drift")
    require(run("git","-C",str(sdk),"hash-object",str(header)).strip()==HEADER_BLOB,"header drift")
    inputs={str(p.relative_to(ROOT)):digest(p) for p in
            (ROOT/"CMakeLists.txt",ROOT/"sdkconfig.defaults",ROOT/"verify.py",
             ROOT/"main/CMakeLists.txt",ROOT/"main/sdk_contract.cpp")}
    # Include the exact original header-only mapping and all first-party
    # transitive headers in the evidence inventory.
    headers=sorted((ROOT.parent/"include").glob("*.hpp"))
    require(any(p.name=="web_sdk_result.hpp" for p in headers),"missing SDK mapping")
    inputs.update({"../include/"+p.name:digest(p) for p in headers})
    print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure"),flush=True)
    build=ROOT/"build"
    rows=json.loads((build/"compile_commands.json").read_text())
    source=ROOT/"main/sdk_contract.cpp"
    found=[r for r in rows if (pathlib.Path(r["directory"])/r["file"]).resolve()==source]
    require(len(found)==1,"witness command inventory")
    args=found[0].get("arguments") or shlex.split(found[0]["command"])
    require(any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3]),"compiler")
    require([x for x in args if x.startswith("-std=")][-1:]==["-std=gnu++23"] and "-Werror" in args,"language flags")
    require("CONFIG_LIBC_PICOLIBC=y" in (ROOT/"sdkconfig").read_text().splitlines(),"libc drift")
    targets=[x.split(": ",1)[0] for x in run("ninja","-C","build","-t","targets","all").splitlines()
             if x.split(": ",1)[0].endswith("/sdk_contract.cpp.obj")]
    require(len(targets)==1,"object target inventory")
    target=targets[0]
    obj=(build/target).resolve()
    require(obj.is_relative_to(build),"object path escape")
    print(run("ninja","-C","build",target),flush=True)
    data=obj.read_bytes()
    require(data[:6]==b"\x7fELF\x01\x01" and struct.unpack_from("<HH",data,16)==(1,243),
            "not ELF32 little-endian relocatable RISC-V object")
    require(not run("riscv32-esp-elf-nm","-u",str(obj)).strip(),"undefined runtime imports")
    size=run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()
    require(list(map(int,size[:4]))==[0,0,0,0],"runtime code/data present")
    require(not any((build/("thm_web_sdk_contract"+ext)).exists()
                    for ext in (".elf",".bin",".map")),"linked project output present")
    require(all(digest(ROOT/p)==v for p,v in inputs.items()),"witness source drift")
    require(run("git","-C",str(sdk),"hash-object",str(header)).strip()==HEADER_BLOB,"header drift after compile")
    print("THERMION_WEB_SDK_CONTRACT "+json.dumps({
        "scope":"SDK_TYPE_ONLY_COMPILE_NOT_LINK_OR_RUNTIME",
        "sdk_commit":SDK_COMMIT,"header_git_blob":HEADER_BLOB,
        "header_sha256":digest(header),"input_sha256":inputs,
        "object_sha256":digest(obj),"object_target":target,
        "compile_command_sha256":hashlib.sha256(json.dumps(args).encode()).hexdigest(),
        "sdkconfig_sha256":digest(ROOT/"sdkconfig"),
        "signature_checks":12,"static_assert_groups":21,"result_mapping_groups":6,
        "text":0,"data":0,"bss":0,"undefined_imports":[],
        "linked_project":False,"sdk_api_invoked":False,
        "provider_qualified":False,"physical_operation_authorized":False
    },sort_keys=True),flush=True)

if __name__=="__main__":
    main()
