"""Isolated first-party compiler comparison; never deploy or execute an ELF."""
import hashlib
import json
import pathlib
import re
import shlex
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent
PROFILES = ("Os", "O2")
MARKER = "# THERMION_EPHEMERAL_COMPILER_EXPERIMENT"
SOURCE_COUNT = 18

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def prepare(root):
    # Only the disposable CI copy may be modified. No committed CMake change.
    require(root == pathlib.Path("/work/target_mock"), "not isolated experiment root")
    paths = [root/"main/CMakeLists.txt", *sorted((root/"components").glob("*/CMakeLists.txt"))]
    selected = []
    for path in paths:
        content = path.read_text()
        require(MARKER not in content, "already prepared")
        if "target_compile_options(" not in content:
            continue
        require(content.count("target_compile_options(")==1 and "-std=gnu++23" in content, "unexpected component flags")
        selected.append((path,content))
    require(len(selected)==15, "unexpected compiled component registration count")
    for path,content in selected:
        path.write_text(content + "\n" + MARKER + "\n" +
            'if(NOT THM_MOCK_EXPERIMENT_OPT MATCHES "^(Os|O2)$")\n'
            '  message(FATAL_ERROR "invalid experiment option")\n'
            'endif()\n'
            'target_compile_options(${COMPONENT_LIB} PRIVATE "-${THM_MOCK_EXPERIMENT_OPT}" -fstack-usage)\n')
    print("THERMION_COMPILER_EXPERIMENT_REGISTRATIONS 15/15")

def stack_rows(content):
    rows=[]
    for line in content.splitlines():
        if not line.strip():
            continue
        fields=line.rsplit("\t",2)
        require(len(fields)==3 and fields[0] and fields[1].isdigit(), "invalid stack record")
        label,size,kind=fields
        require(kind in ("static","dynamic,bounded","dynamic"),"unknown stack qualifier")
        rows.append({"function":label,"bytes":int(size),"kind":kind})
    require(rows,"empty stack report")
    return rows

def arguments(row):
    return row.get("arguments") or shlex.split(row["command"])

def effective_opt(args):
    flags=[x for x in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",x)]
    require(flags,"missing optimization flag")
    return flags[-1]

def object_path(row,args):
    indexes=[i for i,x in enumerate(args) if x=="-o"]
    require(len(indexes)==1 and indexes[0]+1<len(args),"missing/ambiguous object output")
    return (pathlib.Path(row["directory"])/args[indexes[0]+1]).resolve()

def inspect(root,profile):
    require(profile in PROFILES,"invalid profile")
    # Read the verifier's manifest without running its CLI.
    import ast
    tree=ast.parse((root/"verify_link.py").read_text())
    expected=next(ast.literal_eval(n.value) for n in tree.body if isinstance(n,ast.Assign) and
                  any(isinstance(t,ast.Name) and t.id=="EXPECTED" for t in n.targets))
    require(len(expected)==SOURCE_COUNT,"source manifest changed")
    build=root/"build"
    commands=json.loads((build/"compile_commands.json").read_text())
    entries={}
    sdk_rows=[]
    for row in commands:
        args=arguments(row)
        source=(pathlib.Path(row["directory"])/row["file"]).resolve()
        try: rel=source.relative_to(root.parent).as_posix()
        except ValueError: rel=None
        if rel not in expected:
            sdk_rows.append(row)
            continue
        require(rel not in entries,"duplicate first-party source")
        require(effective_opt(args)=="-"+profile and "-fstack-usage" in args,"incorrect actual first-party flags")
        obj=object_path(row,args)
        require(obj.is_relative_to(build) and obj.is_file(),"missing object")
        su=obj.with_suffix(".su")
        require(su.is_file(),"missing stack report: "+str(su))
        raw=su.read_bytes()
        records=stack_rows(raw.decode())
        entries[rel]={"effective_opt":effective_opt(args),"source_sha256":digest(source.read_bytes()),
                      "stack_report_sha256":digest(raw),"rows":records}
    require(set(entries)==expected,"incomplete first-party inventory")
    all_rows=[{**r,"source":s} for s,e in entries.items() for r in e["rows"]]
    from measure_elf import summarize
    resource=summarize((build/"thm_target_mock.elf").read_bytes())
    out={"profile":profile,"source_units":len(entries),"stack_report_files":len(entries),
         "functions_reported":len(all_rows),
         "max_reported_single_frame_bytes":max(r["bytes"] for r in all_rows),
         "dynamic_unbounded_rows":sum(r["kind"]=="dynamic" for r in all_rows),
         "dynamic_bounded_rows":sum(r["kind"]=="dynamic,bounded" for r in all_rows),
         "top_frames":sorted(all_rows,key=lambda r:(-r["bytes"],r["source"],r["function"]))[:12],
         "source_inventory":{k:v["source_sha256"] for k,v in sorted(entries.items())},
         "stack_reports":{k:{"sha256":v["stack_report_sha256"],"rows":len(v["rows"])} for k,v in sorted(entries.items())},
         "other_compile_commands_sha256":digest(json.dumps(sdk_rows,sort_keys=True).encode()),
         "sdkconfig_sha256":digest((root/"sdkconfig").read_bytes()),"resources":resource,
         "runtime_stack_measured":False,"cpu_measured":False,"wifi_measured":False,
         "physical_operation_authorized":False}
    print("THERMION_COMPILER_EXPERIMENT "+json.dumps(out,sort_keys=True))

def selftest():
    require(effective_opt(["g++","-Os","-O2"])=="-O2","last option")
    require(stack_rows("a.cpp:1:2:void f()\t32\tstatic\n")[0]["bytes"]==32,"static row")
    require(stack_rows("a.cpp:1:2:void f()\t64\tdynamic,bounded\n")[0]["kind"]=="dynamic,bounded","bounded row")
    count=0
    for bad in ("", "x\t-1\tstatic", "x\t1\tunknown", "x\t1", "x\t12x\tstatic"):
        try: stack_rows(bad)
        except ValueError: count+=1
        else: raise ValueError("invalid stack row accepted")
    try: effective_opt(["g++","-Wall"])
    except ValueError: count+=1
    else: raise ValueError("missing opt accepted")
    print(f"THERMION_COMPILER_EXPERIMENT_PARSER {count}/{count} negative cases rejected")

if __name__=="__main__":
    if sys.argv[1]=="--selftest": selftest()
    elif sys.argv[1]=="--prepare": prepare(ROOT)
    else: inspect(ROOT,sys.argv[1])
