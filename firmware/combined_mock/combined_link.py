"""Matched unavailable-provider foundation + web link only, no BIN or run."""
import ast
import hashlib
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys

ROOT=pathlib.Path(__file__).resolve().parent
WORK=ROOT.parent
MOCK=WORK/"target_mock"
WEB=WORK/"web_ui"
sys.path.insert(0,str(WEB))
from target_link import OWNERS, module_objects, retained_bytes, stack_report
from pack_asset import encode, generate
from measure_elf import summarize
from layout_accounting import compare as compare_layout, PINNED_LAYOUT, selftest as layout_selftest
from compiler_experiment import stack_rows

def require(ok,msg):
    if not ok: raise ValueError(msg)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(*args,cwd=MOCK):
    p=subprocess.run(args,cwd=cwd,text=True,stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT,check=False)
    if p.returncode or "warning:" in p.stdout.lower():
        print(p.stdout,flush=True)
        raise ValueError("command failed or warned: "+str(args))
    return p.stdout

def replace_once(text,old,new):
    require(text.count(old)==1,"patch anchor mismatch: "+old)
    return text.replace(old,new,1)

def literal_manifest(path,name):
    tree=ast.parse(path.read_text())
    nodes=[n for n in tree.body if isinstance(n,ast.Assign) and
           any(isinstance(t,ast.Name) and t.id==name for t in n.targets)]
    require(len(nodes)==1,"manifest inventory")
    return ast.literal_eval(nodes[0].value)

def normalized(rows,expected,marked,generated,sdk,profile):
    seen=set()
    result=[]
    marker="-DTHM_WEB_RETAIN="+str(profile)
    for row in rows:
        cwd=pathlib.Path(row["directory"])
        source=(cwd/row["file"]).resolve()
        args=row.get("arguments") or shlex.split(row["command"])
        flags=[x for x in args if x.startswith("-DTHM_WEB_RETAIN=")]
        require(source not in seen,"duplicate source: "+str(source))
        seen.add(source)
        require(source in expected or source in generated or source.is_relative_to(sdk),
                "unexpected source: "+str(source))
        require(flags==([marker] if source in marked else []),"unexpected profile flag")
        if source in expected:
            require(any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3]),"compiler")
            require([x for x in args if x.startswith("-std=")][-1:]==["-std=gnu++23"] and
                    "-Werror" in args,"first-party flags")
            require([x for x in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",x)][-1:]==["-Os"],
                    "optimization")
        if source in expected:
            require(args.count("-fstack-usage")==1,"missing frame report flag")
        result.append((str(source),str(cwd),["<RETENTION>" if x==marker else x for x in args]))
    require(expected|generated<=seen,"incomplete source inventory")
    return sorted(result)

def mmu_page(config):
    rows=[line.partition("=")[2] for line in config.splitlines()
          if line.startswith("CONFIG_MMU_PAGE_SIZE=")]
    require(len(rows)==1,"missing or duplicate MMU page size")
    value=rows[0]
    require(re.fullmatch(r"(?:0[xX][0-9a-fA-F]+|[0-9]+)",value) is not None,
            "invalid MMU page size")
    return int(value,16 if value.lower().startswith("0x") else 10)

def selftest():
    root=pathlib.Path("/fixture")
    a=root/"a.cpp";b=root/"b.cpp";sdk=root/"sdk";c=sdk/"c.c"
    def rows(p):
        return [{"directory":str(root),"file":str(x),"arguments":
                 (["riscv32-esp-elf-g++","-Os","-std=gnu++23","-Werror","-fstack-usage",
                   "-DTHM_WEB_RETAIN="+str(p)] if x==a else
                  ["riscv32-esp-elf-g++","-Os","-std=gnu++23","-Werror","-fstack-usage"] if x==b else
                  ["riscv32-esp-elf-gcc"])} for x in (a,b,c)]
    def norm(rs,p): return normalized(rs,{a,b},{a},set(),sdk,p)
    x,y=rows(0),rows(5)
    require(norm(x,0)==norm(y,5),"matched fixture")
    bad=[(x[:1],0),(x+[x[0]],0),(x,5),
         ([{**x[0],"arguments":x[0]["arguments"]+["-O2"]},*x[1:]],0),
         ([{**x[0],"arguments":[q for q in x[0]["arguments"] if q!="-fstack-usage"]},*x[1:]],0),
         ([x[0],{**x[1],"arguments":x[1]["arguments"]+["-DTHM_WEB_RETAIN=0"]},x[2]],0),
         ([x[0],x[1],{**x[2],"file":str(root/"unknown.cpp")}],0)]
    for rs,p in bad:
        try: norm(rs,p)
        except ValueError: continue
        raise ValueError("negative command fixture accepted")
    print("THERMION_COMBINED_LINK_SELFTEST "+json.dumps({"negative_cases":len(bad)}),flush=True)
    layout_selftest()
    require(mmu_page("CONFIG_MMU_PAGE_SIZE=65536\n")==65536 and
            mmu_page("CONFIG_MMU_PAGE_SIZE=0x10000\n")==65536,"MMU config forms")
    invalid=("", "CONFIG_MMU_PAGE_SIZE=bad", "CONFIG_MMU_PAGE_SIZE=65536\nCONFIG_MMU_PAGE_SIZE=65536",
             "CONFIG_MMU_PAGE_SIZE=-1", "CONFIG_MMU_PAGE_SIZE=0x")
    for config in invalid:
        try: mmu_page(config)
        except ValueError: continue
        raise ValueError("invalid MMU configuration accepted")
    print("THERMION_COMBINED_MMU_SELFTEST "+json.dumps({"negative_cases":len(invalid)}),flush=True)

def inventory():
    paths=[]
    for base in (WORK/"host",MOCK,WEB):
        for p in base.rglob("*"):
            if p.is_file() and not any(x in ("build","__pycache__",".git") for x in p.relative_to(base).parts) and (
                    p.suffix in (".cpp",".hpp",".py",".html") or p.name in ("CMakeLists.txt","sdkconfig.defaults")):
                paths.append(p)
    paths.extend((ROOT/"combined_link.py",ROOT/"layout_accounting.py"))
    return {str(p.relative_to(WORK)):sha(p.read_bytes()) for p in sorted(paths)}

def prepare():
    require(ROOT==pathlib.Path("/work/combined_mock"),"not disposable root")
    require(not (MOCK/"build").exists() and not (MOCK/"sdkconfig").exists(),"not fresh")
    generate(WEB/"assets/index.html",WEB/"generated/web_asset_data.hpp")
    entry=MOCK/"main/entry.cpp"
    original=entry.read_text()
    entry.write_text(replace_once(replace_once(original,"int unavailable_composition() noexcept;",
        "int unavailable_composition() noexcept;\nvoid combined_web_witness();"),
        "if(unavailable_composition()!=0) std::abort();",
        "if(unavailable_composition()!=0) std::abort();\n    combined_web_witness();"))
    # Exact original isolated web witness, only rename app_main to avoid
    # competing entry points. This is a static retention experiment.
    witness=MOCK/"main/web_witness.cpp"
    require(not witness.exists(),"witness already present")
    witness.write_text(replace_once((WEB/"target/main/entry.cpp").read_text(),
        'extern "C" void app_main(){',"void combined_web_witness(){"))
    cmake=MOCK/"main/CMakeLists.txt"
    sources=" ".join('"../../web_ui/'+x+'.cpp"' for x in OWNERS)
    text=replace_once(cmake.read_text(),'SRCS "entry.cpp"', 'SRCS "entry.cpp" "web_witness.cpp" '+sources)
    text=replace_once(text,'PRIV_INCLUDE_DIRS ', 'PRIV_INCLUDE_DIRS "../../web_ui/include" "../../web_ui/generated" ')
    cmake.write_text(text+'\nif(NOT THM_WEB_RETAIN MATCHES "^(0|5)$")\n'
        '  message(FATAL_ERROR "invalid combined profile")\nendif()\n'
        'target_compile_definitions(${COMPONENT_LIB} PRIVATE THM_WEB_RETAIN=${THM_WEB_RETAIN})\n'
        'target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)\n')
    expected={WORK/p for p in literal_manifest(MOCK/"verify_link.py","EXPECTED")}
    require(len(expected)==18,"foundation inventory drift")
    generated={WORK/p for p in literal_manifest(MOCK/"verify_link.py","GENERATED")}
    web={WEB/(x+".cpp") for x in OWNERS}|{witness}
    marked=web|{entry,MOCK/"main/unavailable_composition.cpp",WORK/"host/components/thm_app/foundation.cpp"}
    # Instrument all compiled foundation components in the disposable copy.
    for path in sorted((MOCK/"components").glob("*/CMakeLists.txt")):
        original=path.read_text()
        if "target_compile_options(" not in original: continue
        require(original.count("target_compile_options(")==1 and "-std=gnu++23" in original,
                "unexpected foundation component flags")
        path.write_text(original+'\ntarget_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)\n')
    return expected|web,marked,generated

def inspect(profile,expected,marked,generated,sdk,gzip):
    build=MOCK/"build"
    elf=build/"thm_target_mock.elf"
    mapfile=build/"thm_target_mock.map"
    data=elf.read_bytes()
    resources=summarize(data)
    symbols=run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf))
    lines=symbols.splitlines()
    for name in ("app_main ","combined_web_witness() ","unavailable_composition() ",
                 "thm::run_foundation_smoke() ","thm::MockSafety::evaluate(",
                 "thm::MockOutputGate::observe(","thm::MockHeater::evaluate(",
                 "thm::MockFan::evaluate(","thm::MockUnavailableStorage::config("):
        require(any(line.startswith(name) for line in lines),"missing foundation symbol: "+name)
    for name in ("thm::plan_web_preview(","thm::WebPreviewLifecycle::offer(",
                 "thm::WebPreviewTransfer::acknowledge(","thm::WebPreviewTransport::step(",
                 "thm::write_web_preview_header(","thm::WebPreviewProvider::bind("):
        require(any(line.startswith(name) for line in lines)==(profile==5),"retention mismatch: "+name)
    assets=[line.split() for line in lines if line.startswith("thm::web_asset::gzip ")]
    require(len(assets)==int(profile==5),"asset symbol inventory")
    if assets:
        _,kind,addr,n=assets[0]
        address,size=int(addr,16),int(n,16)
        require(kind in ("R","r","u","V") and size==len(gzip) and
                retained_bytes(data,resources["load_segments"],address,size)==gzip,"asset bytes")
        require(any(r["allocated"] and not r["writable"] and not r["nobits"] and
                    int(r["address"],16)<=address and address-int(r["address"],16)+size<=r["bytes"]
                    for r in resources["sections"]),"asset not read-only")
    require("thm_actuator_hal" not in mapfile.read_text(),"physical backend")
    require(not (build/"thm_target_mock.bin").exists(),"unexpected image packaging")
    config=(MOCK/"sdkconfig").read_text()
    require("CONFIG_LIBC_PICOLIBC=y" in config.splitlines() and
            'CONFIG_IDF_TARGET="esp32c3"' in config.splitlines(),"config mismatch")
    rows=json.loads((build/"compile_commands.json").read_text())
    cmds=normalized(rows,expected,marked,generated,sdk,profile)
    objects=list(build.rglob("web_witness.cpp.obj"))
    require(len(objects)==1,"witness inventory")
    modules=module_objects(build,WORK)
    frames={}
    for row in rows:
        cwd=pathlib.Path(row["directory"])
        source=(cwd/row["file"]).resolve()
        if source not in expected: continue
        args=row.get("arguments") or shlex.split(row["command"])
        indexes=[i for i,x in enumerate(args) if x=="-o"]
        require(len(indexes)==1 and indexes[0]+1<len(args),"object output")
        obj=(cwd/args[indexes[0]+1]).resolve()
        require(obj.is_relative_to(build) and obj.is_file(),"object path")
        report=obj.with_suffix(".su")
        require(report.is_file(),"missing stack report "+str(report))
        raw=report.read_bytes()
        records=stack_rows(raw.decode().replace(str(WORK)+"/",""))
        frames[str(source.relative_to(WORK))]={"sha256":sha(raw),
            "maximum_frame_bytes":max(r["bytes"] for r in records),
            "dynamic_unbounded_rows":sum(r["kind"]=="dynamic" for r in records),"rows":records}
    require(len(frames)==len(expected),"incomplete frame inventory")
    page=mmu_page(config)
    return {"profile":profile,"first_party_units":len(expected),"compile_commands":len(cmds),
            "normalized_command_sha256":sha(json.dumps(cmds).encode()),
            "sdkconfig_sha256":sha(config.encode()),"elf_sha256":sha(data),
            "map_sha256":sha(mapfile.read_bytes()),"resources":resources,
            "modules":modules,"witness_stack":stack_report(objects[0],WORK),
            "all_first_party_frames":frames,"mmu_page_bytes":page,
            "asset_bytes_verified":bool(assets)}

def main():
    sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
    require(run("git","-C",str(sdk),"rev-parse","HEAD").strip()==
            "051e4c4eb20346e043cdd47bc388fde75ff8af63","SDK drift")
    for path,blob in PINNED_LAYOUT.items():
        if path=="sdk_commit": continue
        require(run("git","-C",str(sdk),"hash-object",str(sdk/path)).strip()==blob,"linker source drift")
    before=inventory()
    expected,marked,generated=prepare()
    after=inventory()
    gzip=encode((WEB/"assets/index.html").read_bytes())
    result=[]
    for p in (0,5):
        print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3",f"-DTHM_WEB_RETAIN={p}","reconfigure"),flush=True)
        print(run("ninja","-C","build","thm_target_mock.elf"),flush=True)
        result.append(inspect(p,expected,marked,generated,sdk,gzip))
        require(inventory()==after,"source drift")
    a,b=result
    for key in ("normalized_command_sha256","sdkconfig_sha256","modules"):
        require(a[key]==b[key],"profile drift: "+key)
    require(a["mmu_page_bytes"]==b["mmu_page_bytes"],"MMU page drift")
    layout=compare_layout(a["resources"],b["resources"],a["mmu_page_bytes"])
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_COMBINED_LINK "+json.dumps({
        "scope":"UNAVAILABLE_FOUNDATION_AND_FAKE_WEB_LINK_ONLY",
        "source_inventory_before":before,"disposable_source_inventory":after,
        "baseline":a,"combined":b,"layout_attribution":layout,
        "delta":{k:b["resources"][k]-a["resources"][k] for k in keys},
        "actual_flash_image_measured":False,"runtime_measured":False,
        "network_provider_qualified":False,"physical_operation_authorized":False
    },sort_keys=True),flush=True)

if __name__=="__main__":
    if sys.argv[1:]==["--selftest"]: selftest()
    else: main()
