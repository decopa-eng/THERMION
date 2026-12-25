"""Isolated first-party compiler comparison; never deploy or execute an ELF."""
import hashlib
import json
import pathlib
import re
import shlex
import sys
from collections import defaultdict
import copy
import difflib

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
            'target_compile_options(${COMPONENT_LIB} PRIVATE "SHELL:-${THM_MOCK_EXPERIMENT_OPT} -fstack-usage")\n')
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

def normalized_args(args):
    # Preserve all options and their order except the effective optimization.
    result=list(args)
    indexes=[i for i,x in enumerate(result) if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",x)]
    require(indexes,"missing optimization flag")
    result[indexes[-1]]="<EXPERIMENT_OPT>"
    return result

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
                      "stack_report_sha256":digest(raw),"rows":records,
                      "command":{"directory":row["directory"],"args":args},
                      "normalized_command_sha256":digest(json.dumps(
                          {"directory":row["directory"],"args":normalized_args(args)},sort_keys=True).encode())}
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
         "all_frames":sorted(all_rows,key=lambda r:(r["source"],r["function"],r["kind"],r["bytes"])),
         "normalized_first_party_commands":{k:v["normalized_command_sha256"] for k,v in sorted(entries.items())},
         "first_party_commands":{k:v["command"] for k,v in sorted(entries.items())},
         "source_inventory":{k:v["source_sha256"] for k,v in sorted(entries.items())},
         "stack_reports":{k:{"sha256":v["stack_report_sha256"],"rows":len(v["rows"])} for k,v in sorted(entries.items())},
         "other_compile_commands_sha256":digest(json.dumps(sdk_rows,sort_keys=True).encode()),
         "sdkconfig_sha256":digest((root/"sdkconfig").read_bytes()),"resources":resource,
         "runtime_stack_measured":False,"cpu_measured":False,"wifi_measured":False,
         "physical_operation_authorized":False}
    (root/f"experiment-{profile}.json").write_text(json.dumps(out,sort_keys=True)+"\n")
    print("THERMION_COMPILER_EXPERIMENT "+json.dumps(out,sort_keys=True))

def compare(a,b):
    require((a["profile"],b["profile"])==PROFILES,"profile identity/order")
    if a["normalized_first_party_commands"]!=b["normalized_first_party_commands"]:
        differences=[]
        for path in sorted(a["first_party_commands"].keys() & b["first_party_commands"].keys()):
            x,y=a["first_party_commands"][path],b["first_party_commands"][path]
            xa,ya=normalized_args(x["args"]),normalized_args(y["args"])
            if x["directory"]!=y["directory"] or xa!=ya:
                differences.append({"source":path,"os_directory":x["directory"],"o2_directory":y["directory"],
                    "argument_diff":list(difflib.ndiff(xa,ya))})
        print("THERMION_COMPILER_COMMAND_MISMATCH "+json.dumps(differences,sort_keys=True),flush=True)
    for key in ("source_inventory","normalized_first_party_commands","sdkconfig_sha256","other_compile_commands_sha256"):
        require(a[key]==b[key],"experiment mismatch: "+key)
    for p in (a,b):
        require(p["source_units"]==SOURCE_COUNT and p["stack_report_files"]==SOURCE_COUNT and
                len(p["source_inventory"])==SOURCE_COUNT and
                set(p["source_inventory"])==set(p["normalized_first_party_commands"])==set(p["stack_reports"])==set(p["first_party_commands"]),
                "incomplete inventory")
        for path,command in p["first_party_commands"].items():
            args=command["args"]
            require(effective_opt(args)=="-"+p["profile"] and "-fstack-usage" in args,"profile command mismatch")
            require(digest(json.dumps({"directory":command["directory"],"args":normalized_args(args)},sort_keys=True).encode())==
                    p["normalized_first_party_commands"][path],"command fingerprint mismatch")
        grouped=defaultdict(list)
        for r in p["all_frames"]:
            require(r["source"] in p["source_inventory"] and isinstance(r["bytes"],int) and
                    r["bytes"]>=0 and r["kind"] in ("static","dynamic","dynamic,bounded"),"invalid frame")
            grouped[r["source"]].append(r)
        require(set(grouped)==set(p["stack_reports"]) and all(len(v)==p["stack_reports"][k]["rows"] for k,v in grouped.items()),"incomplete frame rows")
        require(len(p["all_frames"])==p["functions_reported"] and
                max(r["bytes"] for r in p["all_frames"])==p["max_reported_single_frame_bytes"],"inconsistent frame total")
        require(not any(p[k] for k in ("runtime_stack_measured","cpu_measured","wifi_measured","physical_operation_authorized")),"unexpected runtime claim")
    def group(rows):
        result=defaultdict(list)
        for r in rows: result[(r["source"],r["function"])].append(r)
        return result
    aa,bb=group(a["all_frames"]),group(b["all_frames"])
    matched=[]; unmatched=[]
    for source,function in sorted(aa.keys()|bb.keys()):
        key=(source,function)
        x,y=aa.get(key,[]),bb.get(key,[])
        if len(x)==len(y)==1:
            matched.append({"source":source,"function":function,"os_bytes":x[0]["bytes"],
                            "o2_bytes":y[0]["bytes"],"delta":y[0]["bytes"]-x[0]["bytes"],
                            "os_kind":x[0]["kind"],"o2_kind":y[0]["kind"]})
        else:
            unmatched.append({"source":source,"function":function,"os_rows":x,"o2_rows":y,
                              "reason":"absent_or_ambiguous_compiler_record_not_zero"})
    return {"scope":"STATIC_COMPARISON_ONLY","normalized_first_party_commands_equal":True,
            "source_inventory_equal":True,"other_compile_commands_equal":True,"sdkconfig_equal":True,
            "matched_frames":matched,"unmatched_frames":unmatched,
            "allocated_file_backed_delta":b["resources"]["allocated_file_backed_section_bytes"]-a["resources"]["allocated_file_backed_section_bytes"],
            "runtime_stack_measured":False,"cpu_measured":False,"physical_operation_authorized":False}

def reset_stack_reports(root):
    # Prevent a successful comparison from reusing stale .su files.
    # Build flags must cause recompilation; otherwise inspect fails closed.
    require(root==pathlib.Path("/work/target_mock"),"not isolated experiment root")
    for report in (root/"build").rglob("*.su"):
        report.unlink()

def compare_files(root):
    a,b=(json.loads((root/f"experiment-{p}.json").read_text()) for p in PROFILES)
    print("THERMION_COMPILER_EXPERIMENT_COMPARISON "+json.dumps(compare(a,b),sort_keys=True))

def compare_selftest():
    inventory={str(i):str(i) for i in range(SOURCE_COUNT)}
    a={"profile":"Os","source_units":SOURCE_COUNT,"stack_report_files":SOURCE_COUNT,
       "source_inventory":inventory,
       "first_party_commands":{k:{"directory":"/fixture","args":["g++","-Os","-Os","-fstack-usage",k]} for k in inventory},
       "normalized_first_party_commands":{k:digest(json.dumps({"directory":"/fixture",
          "args":normalized_args(["g++","-Os","-Os","-fstack-usage",k])},sort_keys=True).encode()) for k in inventory},
       "sdkconfig_sha256":"fixture","other_compile_commands_sha256":"fixture",
       "stack_reports":{k:{"rows":1} for k in inventory},
       "all_frames":[{"source":k,"function":"f","bytes":32,"kind":"static"} for k in inventory],
       "functions_reported":SOURCE_COUNT,"max_reported_single_frame_bytes":32,
       "resources":{"allocated_file_backed_section_bytes":10},
       "runtime_stack_measured":False,"cpu_measured":False,"wifi_measured":False,
       "physical_operation_authorized":False}
    b=copy.deepcopy(a);b["profile"]="O2";b["all_frames"][0]["function"]="g"
    for command in b["first_party_commands"].values(): command["args"][2]="-O2"
    b["all_frames"][1]["bytes"]=16;b["resources"]["allocated_file_backed_section_bytes"]=12
    result=compare(a,b)
    require(len(result["matched_frames"])==17 and len(result["unmatched_frames"])==2 and
            result["allocated_file_backed_delta"]==2,"compare fixture")
    require(normalized_args(["g++","-Os","-O2","-Wall"])==normalized_args(["g++","-Os","-Os","-Wall"]),"normalize only effective flag")
    require(normalized_args(["g++","-O1","-O2"])!=normalized_args(["g++","-Os","-Os"]),"preserve prior optimization")
    bads=[]
    for key,value in (("profile","Os"),("sdkconfig_sha256","different"),
                      ("other_compile_commands_sha256","different"),("source_inventory",{}),
                      ("normalized_first_party_commands",{}),("functions_reported",0),
                      ("all_frames",[]),("cpu_measured",True)):
        bad=copy.deepcopy(b);bad[key]=value;bads.append(bad)
    for key,value in (("args",["g++","-O2","-fstack-usage"]),("directory","/different")):
        bad=copy.deepcopy(b);bad["first_party_commands"]["0"][key]=value;bads.append(bad)
    for bad in bads:
        try: compare(a,bad)
        except ValueError: continue
        raise ValueError("invalid comparison accepted")
    print(f"THERMION_COMPILER_COMPARISON_PARSER {len(bads)}/{len(bads)} negative cases rejected")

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
    compare_selftest()

if __name__=="__main__":
    if sys.argv[1]=="--selftest": selftest()
    elif sys.argv[1]=="--prepare": prepare(ROOT)
    elif sys.argv[1]=="--compare": compare_files(ROOT)
    elif sys.argv[1]=="--reset-stack": reset_stack_reports(ROOT)
    else: inspect(ROOT,sys.argv[1])
