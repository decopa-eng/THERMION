"""Isolated baseline/retained web fixture ELF audit. Never execute or package."""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

ROOT=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent/"target_mock"))
from measure_elf import summarize
from pack_asset import encode, generate

def require(ok,msg):
    if not ok: raise ValueError(msg)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(*args,cwd=None):
    result=subprocess.run(args,cwd=cwd,check=True,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    require("warning:" not in result.stdout.lower(),"compiler or tool warning")
    return result.stdout

def normalized_commands(rows,profile,root):
    expected={root/"web_asset.cpp",root/"target/main/entry.cpp"}
    seen=set()
    output=[]
    marker="-DTHM_WEB_RETAIN="+str(profile)
    for row in rows:
        cwd=pathlib.Path(row["directory"])
        source=(cwd/row["file"]).resolve()
        args=row.get("arguments") or shlex.split(row["command"])
        flags=[x for x in args if x.startswith("-DTHM_WEB_RETAIN=")]
        if source in expected:
            require(source not in seen and flags==[marker],"first-party retention flag/inventory")
            seen.add(source)
            require([x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23" and "-Werror" in args,
                    "first-party flags")
            require(any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3]),"first-party compiler")
            require([x for x in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",x)][-1]=="-Os","optimization")
            args=["<RETENTION>" if x==marker else x for x in args]
        else:
            require(not flags,"unexpected retention flag")
        output.append((str(source),str(cwd),args))
    require(seen==expected,"incomplete first-party source inventory")
    return sorted(output)

def retained_bytes(data,loads,address,size):
    require(size>0,"zero asset")
    matches=[]
    for seg in loads:
        start=int(seg["virtual_address"],16)
        if start<=address and address-start+size<=seg["file_bytes"]:
            offset=seg["offset"]+address-start
            matches.append(data[offset:offset+size])
    require(len(matches)==1,"ambiguous or non-file-backed asset symbol")
    return matches[0]

def owner_imports(rows):
    names=[]
    for line in rows.splitlines():
        fields=line.strip().split(maxsplit=1)
        require(len(fields)==2 and fields[0]=="U","unexpected owner undefined-symbol row")
        name=fields[1]
        require(name in {"memcmp","memcpy","memmove","memset","strlen"},"unexpected web owner dependency: "+name)
        require(name not in names,"duplicate owner dependency")
        names.append(name)
    return sorted(names)

def inspect(root,profile,gzip):
    work=root/"target"
    build=work/"build"
    elf=build/"thm_web_target.elf"
    mapfile=build/"thm_web_target.map"
    data=elf.read_bytes()
    resources=summarize(data)
    symbols=run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf))
    asset=[]
    for line in symbols.splitlines():
        if line.startswith("thm::web_asset::gzip "):
            fields=line.split()
            require(len(fields)==4 and fields[1] in ("R","r","u","V"),"asset symbol format")
            asset.append((int(fields[2],16),int(fields[3],16)))
    for name in ("thm::select_web_asset(","thm::web_asset_chunk("):
        require(sum(line.startswith(name) for line in symbols.splitlines())==profile,"retained API inventory")
    require(len(asset)==profile,"retained asset inventory")
    if profile:
        address,size=asset[0]
        require(size==len(gzip) and retained_bytes(data,resources["load_segments"],address,size)==gzip,
                "retained bytes mismatch")
        require(any(r["allocated"] and not r["writable"] and not r["nobits"] and
                    int(r["address"],16)<=address and address-int(r["address"],16)+size<=r["bytes"]
                    for r in resources["sections"]),"asset is not in a read-only allocated section")
    require(mapfile.is_file() and mapfile.stat().st_size>0,"missing map")
    objects=list(build.rglob("web_asset.cpp.obj"))
    require(len(objects)==1,"web owner object inventory")
    imports=owner_imports(run("riscv32-esp-elf-nm","-C","-u",str(objects[0])))
    owner_sections=run("riscv32-esp-elf-size","-B",str(objects[0])).splitlines()[-1].split()
    ot,od,ob,os=map(int,owner_sections[:4])
    require(ot+od+ob==os,"owner object size arithmetic")
    # Diagnostic exact names from actual linked inventory, not a claim of
    # all transitive allocations or runtime execution.
    interesting=[x for x in symbols.splitlines() if
                 any(k in x for k in ("__throw_out_of_range","__cxa_throw","__cxa_allocate_exception",
                                      "operator new(","operator delete("))]
    interesting.sort()
    cmds=normalized_commands(json.loads((build/"compile_commands.json").read_text()),profile,root)
    return {"retention_profile":profile,"asset_symbol_bytes":asset[0][1] if asset else 0,
            "asset_bytes_verified":bool(profile),"normalized_command_sha256":sha(json.dumps(cmds).encode()),
            "compile_commands":len(cmds),"sdkconfig_sha256":sha((work/"sdkconfig").read_bytes()),
            "map_sha256":sha(mapfile.read_bytes()),"resources":resources,
            "owner":{"text":ot,"data":od,"bss":ob,"undefined_symbols":imports},
            "selected_linked_support_symbols":interesting}

def main():
    require(ROOT==pathlib.Path("/work/web_ui"),"not disposable root")
    work=ROOT/"target"
    require(not (work/"build").exists() and not (work/"sdkconfig").exists(),"not fresh build")
    packed=generate(ROOT/"assets/index.html",ROOT/"generated/web_asset_data.hpp")
    gzip=encode((ROOT/"assets/index.html").read_bytes())
    inputs={str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in (
        ROOT/"assets/index.html",ROOT/"pack_asset.py",ROOT/"web_asset.cpp",ROOT/"include/web_asset.hpp",
        ROOT/"generated/web_asset_data.hpp",work/"CMakeLists.txt",work/"sdkconfig.defaults",
        work/"main/CMakeLists.txt",work/"main/entry.cpp")}
    results=[]
    for profile in (0,1):
        print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3",f"-DTHM_WEB_RETAIN={profile}","reconfigure",cwd=work),flush=True)
        print(run("ninja","-C","build","thm_web_target.elf",cwd=work),flush=True)
        results.append(inspect(ROOT,profile,gzip))
        require(all(sha((ROOT/p).read_bytes())==digest for p,digest in inputs.items()),"source drift")
    a,b=results
    require(a["sdkconfig_sha256"]==b["sdkconfig_sha256"],"config drift")
    require(a["normalized_command_sha256"]==b["normalized_command_sha256"],"compile command drift")
    require(a["owner"]==b["owner"],"owner object accounting drift")
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_WEB_LINK_EXPERIMENT "+json.dumps({
        "scope":"ADDITIVE_STATIC_RETENTION_LINK_ONLY_NOT_FEATURE_EQUIVALENT_PRODUCT",
        "asset":packed,"source_inventory":inputs,"baseline":a,"retained":b,
        "delta":{k:b["resources"][k]-a["resources"][k] for k in keys},
        "actual_flash_image_measured":False,"runtime_measured":False,"physical_operation_authorized":False
    },sort_keys=True),flush=True)

def selftest():
    root=pathlib.Path("/fixture")
    def rows(profile):
        return [{"directory":str(root),"file":str(root/p),"arguments":["riscv32-esp-elf-g++",
                "-Os","-std=gnu++23","-Werror",f"-DTHM_WEB_RETAIN={profile}",p]}
                for p in ("web_asset.cpp","target/main/entry.cpp")]
    a,b=rows(0),rows(1)
    require(normalized_commands(a,0,root)==normalized_commands(b,1,root),"normalized fixture")
    data=b"abcd1234"
    seg={"virtual_address":"0x1000","offset":4,"file_bytes":4}
    require(retained_bytes(data,[seg],0x1001,2)==b"23","retained range fixture")
    require(owner_imports(" U memcpy\n U strlen")==["memcpy","strlen"] and owner_imports("")==[],"owner import fixtures")
    negatives=[
        lambda:normalized_commands(a[:1],0,root),
        lambda:normalized_commands(a+[a[0]],0,root),
        lambda:normalized_commands(a,1,root),
        lambda:normalized_commands([{**a[0],"arguments":a[0]["arguments"]+["-O2"]},a[1]],0,root),
        lambda:retained_bytes(data,[seg],0x1003,2),
        lambda:retained_bytes(data,[seg,seg],0x1000,1),
        lambda:retained_bytes(data,[seg],0x1000,0),
        lambda:owner_imports(" U std::__throw_out_of_range_fmt(char const*, ...)"),
        lambda:owner_imports(" U malloc"),
        lambda:owner_imports(" U memcpy\n U memcpy"),
        lambda:owner_imports(" W strlen"),
    ]
    for fn in negatives:
        try:fn()
        except ValueError:continue
        raise ValueError("negative fixture accepted")
    print("THERMION_WEB_LINK_SELFTEST "+json.dumps({"negative_cases":len(negatives)}))

if __name__=="__main__":
    if sys.argv[1:]==["--selftest"]:selftest()
    else:main()
