"""Evidence-backed static mock regression gates, not product resource limits."""
import copy
import json
import pathlib

REFERENCE=pathlib.Path(__file__).with_name("resource-baseline-rev103.json")
SCOPE="MATCHED_MOCK_STATIC_REGRESSION_REFERENCE_NOT_PRODUCT_BUDGET"
PROFILES=("0","5","6","7","8","9","10","11","12")
PADDING={".flash_rodata_dummy",".dram0.dummy",".iram0.text_end",".dram0.heap_start"}

def require(ok,msg):
    if not ok: raise ValueError(msg)

def nonnegative(value):
    require(type(value) is int and value>=0,"invalid resource measurement")
    return value

def object_metrics(obj):
    return {key:nonnegative(obj[key]) for key in ("text","data","bss")}

def snapshot(profiles):
    result={}
    for p in profiles:
        key=str(p["profile"])
        require(key not in result,"duplicate measured profile")
        sections=[r for r in p["resources"]["sections"] if r["allocated"]]
        require(len(sections)==len({r["name"] for r in sections}),"duplicate allocated section")
        for r in sections:
            nonnegative(r["bytes"])
            require(type(r["nobits"]) is bool,"invalid section kind")
        frames=p["all_first_party_frames"]
        require(len(frames)==p["first_party_units"] and
                all(type(v["dynamic_unbounded_rows"]) is int and
                    v["dynamic_unbounded_rows"]==0 for v in frames.values()),
                "incomplete or unbounded frame inventory")
        objects={"web/"+k:object_metrics(v) for k,v in p["modules"].items()}
        objects.update({"network/"+k:object_metrics(v) for k,v in p["network_objects"].items()})
        require("network/mock_wifi.cpp" not in objects,"duplicate Wi-Fi owner")
        objects["network/mock_wifi.cpp"]=object_metrics(p["wifi_object"])
        result[key]={
            "context":{k:p[k] for k in ("first_party_units","compile_commands",
                "normalized_command_sha256","sdkconfig_sha256","mmu_page_bytes","mbedtls_symbols")},
            "metrics":{
                "file_backed_bytes":nonnegative(p["resources"]["allocated_file_backed_section_bytes"]),
                "ram_sections":{r["name"]:r["bytes"] for r in sections
                    if r["name"] not in PADDING and
                    (r["name"].startswith((".dram",".iram",".rtc")) or r["name"]==".noinit")},
                "frames":{k:nonnegative(v["maximum_frame_bytes"]) for k,v in frames.items()},
                "objects":objects},
            "allocated_section_kinds":{r["name"]:r["nobits"] for r in sections
                if r["name"] not in PADDING}}
    require(set(result)==set(PROFILES),"measured profile inventory mismatch")
    return result

def load_reference():
    reference=json.loads(REFERENCE.read_text())
    require(reference["schema"]==1 and reference["scope"]==SCOPE,"reference schema or scope mismatch")
    require(set(reference["profiles"])==set(PROFILES),"reference profile inventory mismatch")
    return reference

def compare(reference,observed):
    # No automatic rebaseline; configuration and inventory drift require
    # explicit review. Growth in any budgeted metric is a regression,
    # even if another metric shrinks. Padding/aliases are not RAM budgets.
    require(reference["schema"]==1 and reference["scope"]==SCOPE,"reference scope mismatch")
    baseline=reference["profiles"]
    require(set(baseline)==set(observed)==set(PROFILES),"profile inventory mismatch")
    regressions=[]
    improvements=[]
    checked=0
    def walk(a,b,path):
        nonlocal checked
        if isinstance(a,dict):
            require(isinstance(b,dict) and set(a)==set(b),"metric inventory drift: "+path)
            for key in sorted(a):
                walk(a[key],b[key],path+"/"+key)
            return
        old,new=nonnegative(a),nonnegative(b)
        checked+=1
        if old!=new:
            change={"metric":path,"baseline":old,"observed":new,"delta":new-old}
            (regressions if new>old else improvements).append(change)
    for key in PROFILES:
        old,new=baseline[key],observed[key]
        require(set(old)==set(new)=={"context","metrics","allocated_section_kinds"},
                "profile schema mismatch: "+key)
        require(old["context"]==new["context"],"build context drift: "+key)
        require(old["allocated_section_kinds"]==new["allocated_section_kinds"],
                "allocated section inventory drift: "+key)
        walk(old["metrics"],new["metrics"],"profile/"+key)
    return {"scope":SCOPE,"reference_commit":reference["tested_commit"],
            "checked_metrics":checked,"regressions":regressions,"improvements":improvements,
            "product_budget":False,"runtime_measured":False}

def verify(profiles):
    report=compare(load_reference(),snapshot(profiles))
    print("THERMION_COMBINED_RESOURCE_BUDGET "+json.dumps(report,sort_keys=True),flush=True)
    require(not report["regressions"],"static mock resource regression")
    return report

def selftest():
    ref=load_reference()
    old=ref["profiles"]
    equal=compare(ref,copy.deepcopy(old))
    require(equal["checked_metrics"]>0 and not equal["regressions"] and
            not equal["improvements"],"baseline identity")
    lower=copy.deepcopy(old)
    lower["12"]["metrics"]["file_backed_bytes"]-=1
    require(len(compare(ref,lower)["improvements"])==1,"lower cost")
    # Exercise independent growth gates, including no trade-off hiding
    # and object DATA growth from a zero baseline.
    cases=[
        ("file_backed_bytes",),
        ("ram_sections",".dram0.bss"),
        ("ram_sections",".dram0.data"),
        ("ram_sections",".iram0.text"),
        ("frames","network_mock/components/thm_api/mock_ingress.cpp"),
        ("objects","network/mock_ingress.cpp","text"),
        ("objects","network/mock_ingress.cpp","data"),
        ("objects","web/web_asset","bss"),
    ]
    for path in cases:
        changed=copy.deepcopy(old)
        target=changed["12"]["metrics"]
        for part in path[:-1]:target=target[part]
        target[path[-1]]+=1
        changed["0"]["metrics"]["file_backed_bytes"]-=1
        report=compare(ref,changed)
        require(len(report["regressions"])==1 and len(report["improvements"])==1,
                "growth hidden by another decrease")
    invalid=[]
    x=copy.deepcopy(old);del x["12"];invalid.append(x)
    x=copy.deepcopy(old);x["13"]=x["12"];invalid.append(x)
    x=copy.deepcopy(old);x["12"]["context"]["compile_commands"]+=1;invalid.append(x)
    x=copy.deepcopy(old);x["12"]["context"]["sdkconfig_sha256"]="0"*64;invalid.append(x)
    x=copy.deepcopy(old);x["12"]["allocated_section_kinds"][".new"]=True;invalid.append(x)
    x=copy.deepcopy(old);del x["12"]["metrics"]["frames"]["network_mock/components/thm_api/mock_ingress.cpp"];invalid.append(x)
    x=copy.deepcopy(old);x["12"]["metrics"]["file_backed_bytes"]=-1;invalid.append(x)
    x=copy.deepcopy(old);x["12"]["metrics"]["file_backed_bytes"]=True;invalid.append(x)
    for x in invalid:
        try:compare(ref,x)
        except ValueError:continue
        raise ValueError("invalid resource snapshot accepted")
    print("THERMION_COMBINED_BUDGET_SELFTEST "+json.dumps(
        {"negative_cases":len(cases)+len(invalid),"checked_metrics":equal["checked_metrics"]}),flush=True)
