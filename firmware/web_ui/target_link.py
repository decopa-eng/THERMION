"""Isolated baseline/retained web fixture ELF audit. Never execute or package."""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

ROOT=pathlib.Path(__file__).resolve().parent
OWNERS=("web_asset","web_response","web_transfer","web_lifecycle","web_transport","web_wire","web_provider")
OWNER_DEPENDENCIES={"web_asset":(), "web_response":("web_asset",),
                    "web_transfer":("web_asset","web_response"), "web_lifecycle":("web_transfer",),
                    "web_transport":("web_lifecycle",), "web_wire":("web_asset","web_response"),
                    "web_provider":("web_wire",)}
MEMORY_HELPERS={"memcmp","memcpy","memmove","memset","strlen"}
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
    expected={root/(name+".cpp") for name in OWNERS}|{root/"target/main/entry.cpp"}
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
            require(args.count("-fstack-usage")==1,"missing or repeated stack accounting flag")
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
        require(name in MEMORY_HELPERS,"unexpected web owner dependency: "+name)
        require(name not in names,"duplicate owner dependency")
        names.append(name)
    return sorted(names)

def raw_symbols(rows,undefined):
    names=set()
    for line in rows.splitlines():
        fields=line.split()
        require(len(fields)>=2,"invalid object symbol row")
        name,kind=fields[:2]
        if undefined:
            require(kind=="U" and name not in names,"unexpected undefined symbol")
        else:
            require(kind!="U","undefined symbol in definitions")
        names.add(name)
    return names

def check_module_imports(owner,imports,definitions):
    allowed=set(MEMORY_HELPERS)
    for dependency in OWNER_DEPENDENCIES[owner]:
        allowed.update(definitions[dependency])
    require(imports<=allowed,"unexpected dependency "+owner+": "+", ".join(sorted(imports-allowed)))

def parse_stack_rows(content):
    rows=[]
    for line in content.splitlines():
        if not line.strip():
            continue
        fields=line.split("\t")
        require(len(fields)==3 and fields[0].strip() and fields[1].isascii() and
                fields[1].isdecimal(),"invalid stack row: "+line)
        label,size,kind=fields
        require(kind in {"static","dynamic,bounded"},"unbounded or unknown stack qualifier: "+kind)
        rows.append({"function":label,"bytes":int(size),"qualifier":kind})
    require(rows,"empty stack report")
    require(len({r["function"] for r in rows})==len(rows),"ambiguous stack label")
    return sorted(rows,key=lambda r:(-r["bytes"],r["function"]))

def stack_report(path,root):
    report=path.with_suffix(".su")
    require(report.is_file(),"missing stack report: "+str(report))
    data=report.read_text().replace(str(root)+"/","")
    rows=parse_stack_rows(data)
    return {"scope":"COMPILER_PER_FUNCTION_FRAME_ESTIMATE_NOT_PEAK",
            "rows":rows,"maximum_frame_bytes":max(r["bytes"] for r in rows),
            "bounded_dynamic_rows":sum(r["qualifier"]=="dynamic,bounded" for r in rows)}

def module_objects(build,root):
    objects={}
    definitions={}
    imports={}
    for owner in OWNERS:
        paths=list(build.rglob(owner+".cpp.obj"))
        require(len(paths)==1,"web module object inventory: "+owner)
        path=paths[0]
        definitions[owner]=raw_symbols(run("riscv32-esp-elf-nm","-g","--defined-only","-P",str(path)),False)
        imports[owner]=raw_symbols(run("riscv32-esp-elf-nm","-u","-P",str(path)),True)
        values=run("riscv32-esp-elf-size","-B",str(path)).splitlines()[-1].split()
        text,data,bss,total=map(int,values[:4])
        require(text+data+bss==total,"object size arithmetic")
        objects[owner]={"text":text,"data":data,"bss":bss,"undefined_symbols":sorted(imports[owner]),
                        "stack":stack_report(path,root)}
    for owner in OWNERS:
        check_module_imports(owner,imports[owner],definitions)
    return objects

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
    for name,needed in (("thm::select_web_asset(",profile==1),
                        ("thm::web_asset_chunk(",profile!=0),
                        ("thm::web_asset_representation(",profile>=2)):
        require(sum(line.startswith(name) for line in symbols.splitlines())==int(needed),
                "retained API inventory: "+name)
    # The status-only function may also be retained by the legacy wrapper.
    status_present=any(line.startswith("thm::select_web_asset_status(") for line in symbols.splitlines())
    require(profile<2 or status_present,"composition status-only negotiation missing")
    require(profile!=0 or not status_present,"baseline status-only negotiation retained")
    require(len(asset)==int(profile!=0),"retained asset inventory")
    for name in ("thm::plan_web_preview(","thm::WebPreviewLifecycle::offer(",
                 "thm::WebPreviewLifecycle::acknowledge(","thm::WebPreviewLifecycle::poll(",
                 "thm::WebPreviewLifecycle::cancel(","thm::WebPreviewTransfer::offer(",
                 "thm::WebPreviewTransfer::acknowledge("):
        require(any(line.startswith(name) for line in symbols.splitlines())==(profile>=2),
                "composition retained API inventory: "+name)
    for name in ("thm::WebPreviewTransport::step(","thm::WebPreviewTransport::cancel(",
                 "thm::WebPreviewTransport::~WebPreviewTransport("):
        require(any(line.startswith(name) for line in symbols.splitlines())==(profile>=3),
                "transport retained API inventory: "+name)
    require(any(line.startswith("thm::write_web_preview_header(") for line in symbols.splitlines())==(profile>=4),
            "wire encoder retained API inventory")
    for name in ("thm::WebPreviewProvider::bind(","thm::WebPreviewProvider::headers(",
                 "thm::WebPreviewProvider::body(","thm::WebPreviewProvider::close("):
        require(any(line.startswith(name) for line in symbols.splitlines())==(profile==5),
                "provider retained API inventory: "+name)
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
    modules=module_objects(build,root)
    entries=list(build.rglob("entry.cpp.obj"))
    require(len(entries)==1,"entry object inventory")
    entry_stack=stack_report(entries[0],root)
    cmds=normalized_commands(json.loads((build/"compile_commands.json").read_text()),profile,root)
    return {"retention_profile":profile,"asset_symbol_bytes":asset[0][1] if asset else 0,
            "asset_bytes_verified":bool(profile),"normalized_command_sha256":sha(json.dumps(cmds).encode()),
            "compile_commands":len(cmds),"sdkconfig_sha256":sha((work/"sdkconfig").read_bytes()),
            "map_sha256":sha(mapfile.read_bytes()),"resources":resources,
            "owner":{"text":ot,"data":od,"bss":ob,"undefined_symbols":imports},
            "selected_linked_support_symbols":interesting,"modules":modules,"entry_stack":entry_stack}

def main():
    require(ROOT==pathlib.Path("/work/web_ui"),"not disposable root")
    work=ROOT/"target"
    require(not (work/"build").exists() and not (work/"sdkconfig").exists(),"not fresh build")
    packed=generate(ROOT/"assets/index.html",ROOT/"generated/web_asset_data.hpp")
    gzip=encode((ROOT/"assets/index.html").read_bytes())
    inputs={str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in (
        ROOT/"assets/index.html",ROOT/"pack_asset.py",ROOT/"target_link.py",ROOT/"web_asset.cpp",ROOT/"include/web_asset.hpp",
        ROOT/"generated/web_asset_data.hpp",*(ROOT/(name+".cpp") for name in OWNERS if name!="web_asset"),
        *(ROOT/"include"/(name+".hpp") for name in OWNERS if name!="web_asset"),
        work/"CMakeLists.txt",work/"sdkconfig.defaults",
        work/"main/CMakeLists.txt",work/"main/entry.cpp")}
    measure_source=ROOT.parent/"target_mock/measure_elf.py"
    measure_hash=sha(measure_source.read_bytes())
    results=[]
    for profile in (0,1,2,3,4,5):
        print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3",f"-DTHM_WEB_RETAIN={profile}","reconfigure",cwd=work),flush=True)
        print(run("ninja","-C","build","thm_web_target.elf",cwd=work),flush=True)
        results.append(inspect(ROOT,profile,gzip))
        require(all(sha((ROOT/p).read_bytes())==digest for p,digest in inputs.items()),"source drift")
        require(sha(measure_source.read_bytes())==measure_hash,"measurement helper drift")
    a,b,c,d,e,f=results
    for key in ("sdkconfig_sha256","normalized_command_sha256","owner","modules"):
        require(all(p[key]==a[key] for p in results),"profile drift: "+key)
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_WEB_LINK_EXPERIMENT "+json.dumps({
        "scope":"SIX_PROFILE_STATIC_WEB_PROVIDER_LINK_ONLY_NOT_FEATURE_EQUIVALENT_PRODUCT",
        "asset":packed,"source_inventory":inputs,"measurement_helper_sha256":measure_hash,
        "baseline":a,"retained":b,"composition":c,"transport":d,"wire":e,"provider":f,
        "delta":{k:b["resources"][k]-a["resources"][k] for k in keys},
        "composition_delta_from_asset":{k:c["resources"][k]-b["resources"][k] for k in keys},
        "composition_delta_from_baseline":{k:c["resources"][k]-a["resources"][k] for k in keys},
        "transport_delta_from_composition":{k:d["resources"][k]-c["resources"][k] for k in keys},
        "transport_delta_from_baseline":{k:d["resources"][k]-a["resources"][k] for k in keys},
        "wire_delta_from_transport":{k:e["resources"][k]-d["resources"][k] for k in keys},
        "wire_delta_from_baseline":{k:e["resources"][k]-a["resources"][k] for k in keys},
        "provider_delta_from_wire":{k:f["resources"][k]-e["resources"][k] for k in keys},
        "provider_delta_from_baseline":{k:f["resources"][k]-a["resources"][k] for k in keys},
        "actual_flash_image_measured":False,"runtime_measured":False,"physical_operation_authorized":False
    },sort_keys=True),flush=True)

def selftest():
    root=pathlib.Path("/fixture")
    def rows(profile):
        return [{"directory":str(root),"file":str(root/p),"arguments":["riscv32-esp-elf-g++",
                "-Os","-std=gnu++23","-Werror","-fstack-usage",f"-DTHM_WEB_RETAIN={profile}",p]}
                for p in tuple(name+".cpp" for name in OWNERS)+("target/main/entry.cpp",)]
    a,b,c,d,e,f=rows(0),rows(1),rows(2),rows(3),rows(4),rows(5)
    require(normalized_commands(a,0,root)==normalized_commands(b,1,root)==normalized_commands(c,2,root)==normalized_commands(d,3,root)==normalized_commands(e,4,root)==normalized_commands(f,5,root),"normalized fixture")
    data=b"abcd1234"
    seg={"virtual_address":"0x1000","offset":4,"file_bytes":4}
    require(retained_bytes(data,[seg],0x1001,2)==b"23","retained range fixture")
    require(owner_imports(" U memcpy\n U strlen")==["memcpy","strlen"] and owner_imports("")==[],"owner import fixtures")
    definitions={owner:{owner+"_symbol"} for owner in OWNERS}
    check_module_imports("web_lifecycle",{"memcpy","web_transfer_symbol"},definitions)
    require(raw_symbols("memcpy U\n".replace(chr(10),""),True)=={"memcpy"},"raw undefined fixture")
    require(parse_stack_rows("f\t16\tstatic\ng\t32\tdynamic,bounded")[0]["bytes"]==32,"stack positive fixture")
    check_module_imports("web_transport",{"web_lifecycle_symbol","memcpy"},definitions)
    check_module_imports("web_wire",{"web_asset_symbol","web_response_symbol","memcpy"},definitions)
    check_module_imports("web_provider",{"web_wire_symbol","memset"},definitions)
    negatives=[
        lambda:check_module_imports("web_provider",{"web_asset_symbol"},definitions),
        lambda:check_module_imports("web_wire",{"web_provider_symbol"},definitions),
        lambda:normalized_commands(f,4,root),
        lambda:check_module_imports("web_wire",{"web_transport_symbol"},definitions),
        lambda:check_module_imports("web_asset",{"web_wire_symbol"},definitions),
        lambda:normalized_commands(e,3,root),
        lambda:check_module_imports("web_transport",{"web_asset_symbol"},definitions),
        lambda:check_module_imports("web_lifecycle",{"web_transport_symbol"},definitions),
        lambda:normalized_commands(d,2,root),
        lambda:normalized_commands(a[:1],0,root),
        lambda:normalized_commands(a+[a[0]],0,root),
        lambda:normalized_commands(a,1,root),
        lambda:normalized_commands([{**a[0],"arguments":a[0]["arguments"]+["-O2"]},*a[1:]],0,root),
        lambda:retained_bytes(data,[seg],0x1003,2),
        lambda:retained_bytes(data,[seg,seg],0x1000,1),
        lambda:retained_bytes(data,[seg],0x1000,0),
        lambda:owner_imports(" U std::__throw_out_of_range_fmt(char const*, ...)"),
        lambda:owner_imports(" U malloc"),
        lambda:owner_imports(" U memcpy\n U memcpy"),
        lambda:owner_imports(" W strlen"),
        lambda:check_module_imports("web_asset",{"web_lifecycle_symbol"},definitions),
        lambda:check_module_imports("web_lifecycle",{"web_asset_symbol"},definitions),
        lambda:check_module_imports("web_response",{"malloc"},definitions),
        lambda:raw_symbols("memcpy W",True),
        lambda:parse_stack_rows(""),
        lambda:parse_stack_rows("f\t-1\tstatic"),
        lambda:parse_stack_rows("f\t8\tdynamic"),
        lambda:parse_stack_rows("f\t8\tunknown"),
        lambda:parse_stack_rows("f\t8"),
        lambda:parse_stack_rows("f\t8\tstatic\nf\t9\tstatic"),
        lambda:normalized_commands([{**a[0],"arguments":[x for x in a[0]["arguments"] if x!="-fstack-usage"]},*a[1:]],0,root),
    ]
    for fn in negatives:
        try:fn()
        except ValueError:continue
        raise ValueError("negative fixture accepted")
    print("THERMION_WEB_LINK_SELFTEST "+json.dumps({"negative_cases":len(negatives)}))

if __name__=="__main__":
    if sys.argv[1:]==["--selftest"]:selftest()
    else:main()
