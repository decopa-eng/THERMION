"""Evidence-backed static mock regression gates, not product resource limits."""
import copy
import json
import pathlib

REFERENCE=pathlib.Path(__file__).with_name("resource-baseline-rev103.json")
SCOPE="MATCHED_MOCK_STATIC_REGRESSION_REFERENCE_NOT_PRODUCT_BUDGET"
PROFILES=("0","5","6","7","8","9","10","11","12")
PADDING={".flash_rodata_dummy",".dram0.dummy",".iram0.text_end",".dram0.heap_start"}
# Additional strict ceilings from the accepted Rev111 receipt; the original
# Rev103 inventory and baseline are still independently checked.
ACCEPTED_COMMIT="8e7a01881483085c675f01f80f531c5f6c30be81"
ACCEPTED_LIMITS=(
    ("profile/0/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/0/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/0/objects/web/web_provider/text",648,626),
    ("profile/5/file_backed_bytes",133342,133320),
    ("profile/5/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/5/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/5/objects/web/web_provider/text",648,626),
    ("profile/6/file_backed_bytes",136962,136840),
    ("profile/6/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/6/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/6/objects/web/web_provider/text",648,626),
    ("profile/7/file_backed_bytes",141914,141792),
    ("profile/7/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/7/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/7/objects/web/web_provider/text",648,626),
    ("profile/8/file_backed_bytes",146442,146254),
    ("profile/8/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/8/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/8/objects/web/web_provider/text",648,626),
    ("profile/9/file_backed_bytes",149304,149116),
    ("profile/9/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/9/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/9/objects/web/web_provider/text",648,626),
    ("profile/10/file_backed_bytes",151260,151072),
    ("profile/10/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/10/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/10/objects/web/web_provider/text",648,626),
    ("profile/11/file_backed_bytes",153844,153656),
    ("profile/11/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/11/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/11/objects/web/web_provider/text",648,626),
    ("profile/12/file_backed_bytes",155400,155212),
    ("profile/12/objects/network/mock_mqtt.cpp/text",3266,3200),
    ("profile/12/objects/network/mock_wifi.cpp/text",3172,3062),
    ("profile/12/objects/web/web_provider/text",648,626),
)

def require(ok,msg):
    if not ok: raise ValueError(msg)

def nonnegative(value):
    require(type(value) is int and value>=0,"invalid resource measurement")
    return value

def object_metrics(obj):
    return {key:nonnegative(obj[key]) for key in ("text","data","bss")}

# Exact linked ELF section evidence from Rev115 combined run 51840762448,
# job 160270744561, commit 921934173b7e733337a4c2248738dfd62cc900f3.
# These are mock-only section ceilings, not packed flash or runtime RAM.
SECTION_REFERENCE_COMMIT="921934173b7e733337a4c2248738dfd62cc900f3"
FLASH_SECTIONS=(".flash.text",".flash.rodata",".flash.appdesc",".flash.init_array",".flash.tdata")
FLASH_LIMITS={
    "0":(64894,24052,256,184,16),
    "5":(69724,25836,256,184,16),
    "6":(73164,25916,256,184,16),
    "7":(77734,26092,256,184,16),
    "8":(82132,26156,256,184,16),
    "9":(84946,26204,256,184,16),
    "10":(86814,26292,256,184,16),
    "11":(89214,26476,256,184,16),
    "12":(90682,26564,256,184,16),
}

def allocated_sections(resources):
    rows=resources["sections"]
    seen=set()
    for r in rows:
        name=r["name"]
        require(type(name) is str and bool(name) and name not in seen,"invalid or duplicate section name")
        seen.add(name)
        require(type(r["allocated"]) is bool and type(r["nobits"]) is bool,"invalid section flags")
        nonnegative(r["bytes"])
    sections=[r for r in rows if r["allocated"]]
    require(sum(r["bytes"] for r in sections if not r["nobits"])==
            nonnegative(resources["allocated_file_backed_section_bytes"]),"file-backed total mismatch")
    require(sum(r["bytes"] for r in sections if r["nobits"])==
            nonnegative(resources["allocated_nobits_section_bytes"]),"NOBITS total mismatch")
    require(sum(r["bytes"] for r in sections)==
            nonnegative(resources["allocated_section_bytes"]),"allocated total mismatch")
    return sections

def compare_flash_sections(profiles):
    require(set(FLASH_LIMITS)==set(PROFILES),"flash ceiling profile inventory")
    seen=set()
    regressions=[]
    for p in profiles:
        key=str(p["profile"])
        require(key in FLASH_LIMITS and key not in seen,"flash profile inventory")
        seen.add(key)
        sections={r["name"]:r["bytes"] for r in allocated_sections(p["resources"])
                  if not r["nobits"] and r["name"].startswith(".flash.")}
        require(set(sections)==set(FLASH_SECTIONS),"flash section inventory drift: "+key)
        limits=FLASH_LIMITS[key]
        require(len(limits)==len(FLASH_SECTIONS),"flash ceiling length")
        for name,ceiling in zip(FLASH_SECTIONS,limits):
            value=sections[name]
            if value>nonnegative(ceiling):
                regressions.append({"profile":key,"section":name,"ceiling":ceiling,
                                    "observed":value,"delta":value-ceiling})
    require(seen==set(PROFILES),"incomplete flash profile inventory")
    return {"reference_commit":SECTION_REFERENCE_COMMIT,"checked_limits":len(seen)*len(FLASH_SECTIONS),
            "regressions":regressions,"actual_flash_image_measured":False,"runtime_measured":False,
            "product_budget":False}

def flash_selftest():
    def fixture(key):
        rows=[{"name":name,"bytes":n,"allocated":True,"nobits":False}
              for name,n in zip(FLASH_SECTIONS,FLASH_LIMITS[key])]
        rows.extend([{"name":".dram0.data","bytes":32,"allocated":True,"nobits":False},
                     {"name":".dram0.bss","bytes":64,"allocated":True,"nobits":True},
                     {"name":".debug_info","bytes":10,"allocated":False,"nobits":False}])
        return {"profile":int(key),"resources":{"sections":rows,
                "allocated_file_backed_section_bytes":sum(FLASH_LIMITS[key])+32,
                "allocated_nobits_section_bytes":64,
                "allocated_section_bytes":sum(FLASH_LIMITS[key])+96}}
    base=[fixture(key) for key in PROFILES]
    ok=compare_flash_sections(base)
    require(ok["checked_limits"]==45 and not ok["regressions"],"flash ceiling identity")
    for i in range(len(PROFILES)):
        for j in range(len(FLASH_SECTIONS)):
            changed=copy.deepcopy(base)
            rows=changed[i]["resources"]["sections"]
            rows[j]["bytes"]+=1
            rows[len(FLASH_SECTIONS)]["bytes"]-=1
            # Total bytes unchanged: only the new independent ceiling detects this.
            report=compare_flash_sections(changed)
            require(len(report["regressions"])==1 and
                    report["regressions"][0]["section"]==FLASH_SECTIONS[j] and
                    report["regressions"][0]["profile"]==PROFILES[i],"hidden flash growth")
    lower=copy.deepcopy(base)
    lower[0]["resources"]["sections"][0]["bytes"]-=1
    for k in ("allocated_file_backed_section_bytes","allocated_section_bytes"):
        lower[0]["resources"][k]-=1
    require(not compare_flash_sections(lower)["regressions"],"flash saving rejected")
    bad=[]
    for k in ("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","allocated_section_bytes"):
        x=copy.deepcopy(base);x[0]["resources"][k]+=1;bad.append(x)
    for k in ("allocated","nobits","bytes"):
        x=copy.deepcopy(base);x[0]["resources"]["sections"][0][k]=1 if k!="bytes" else True;bad.append(x)
    x=copy.deepcopy(base);x[0]["resources"]["sections"][-1]["name"]=FLASH_SECTIONS[0];bad.append(x)
    x=copy.deepcopy(base);x[0]["resources"]["sections"][0]["name"]=".flash.unknown";bad.append(x)
    x=copy.deepcopy(base);x[0]["resources"]["sections"][0]["name"]=".other";bad.append(x)
    bad.extend([base[:-1],base+[base[0]]])
    for x in bad:
        try:compare_flash_sections(x)
        except ValueError:continue
        raise ValueError("invalid flash evidence accepted")
    print("THERMION_COMBINED_FLASH_SELFTEST "+json.dumps(
        {"negative_cases":45+len(bad),"checked_limits":45}),flush=True)

def snapshot(profiles):
    result={}
    for p in profiles:
        key=str(p["profile"])
        require(key not in result,"duplicate measured profile")
        sections=allocated_sections(p["resources"])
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

def accepted_leaf(snapshot,path):
    # Metric paths contain source filenames with slashes in general.
    # These explicitly admitted limits only use file totals and object keys
    # with one category/owner slash; resolve that key without splitting it.
    parts=path.split("/")
    require(parts[0]=="profile" and parts[1] in PROFILES,"accepted metric path")
    metrics=snapshot[parts[1]]["metrics"]
    if len(parts)==3 and parts[2]=="file_backed_bytes":
        return metrics,parts[2]
    require(len(parts)==6 and parts[2]=="objects" and parts[5]=="text",
            "accepted object metric path")
    return metrics["objects"][parts[3]+"/"+parts[4]],parts[5]

def compare_accepted(reference,observed):
    regressions=[]
    seen=set()
    for path,baseline,ceiling in ACCEPTED_LIMITS:
        require(path not in seen and nonnegative(ceiling)<nonnegative(baseline),
                "invalid or duplicate accepted resource limit")
        seen.add(path)
        a,key=accepted_leaf(reference["profiles"],path)
        b,observed_key=accepted_leaf(observed,path)
        require(key==observed_key and nonnegative(a[key])==baseline,
                "accepted limit baseline mismatch: "+path)
        value=nonnegative(b[key])
        if value>ceiling:
            regressions.append({"metric":path,"ceiling":ceiling,"observed":value,
                                "delta":value-ceiling})
    require(len(seen)==35,"accepted resource inventory")
    return {"accepted_commit":ACCEPTED_COMMIT,"checked_limits":len(seen),
            "regressions":regressions,"runtime_measured":False,"product_budget":False}

def verify(profiles):
    reference=load_reference()
    observed=snapshot(profiles)
    report=compare(reference,observed)
    print("THERMION_COMBINED_RESOURCE_BUDGET "+json.dumps(report,sort_keys=True),flush=True)
    require(not report["regressions"],"static mock resource regression")
    accepted=compare_accepted(reference,observed)
    print("THERMION_COMBINED_ACCEPTED_RESOURCE "+json.dumps(accepted,sort_keys=True),flush=True)
    require(not accepted["regressions"],"previously accepted resource saving lost")
    flash=compare_flash_sections(profiles)
    print("THERMION_COMBINED_FLASH_BUDGET "+json.dumps(flash,sort_keys=True),flush=True)
    require(not flash["regressions"],"previously verified flash section ceiling exceeded")
    return report

def selftest():
    flash_selftest()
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
    accepted=copy.deepcopy(old)
    for path,_,ceiling in ACCEPTED_LIMITS:
        target,key=accepted_leaf(accepted,path)
        target[key]=ceiling
    require(not compare_accepted(ref,accepted)["regressions"],"accepted resource identity")
    require(len(compare_accepted(ref,old)["regressions"])==len(ACCEPTED_LIMITS),
            "old baseline conceals lost savings")
    for path,_,ceiling in ACCEPTED_LIMITS:
        changed=copy.deepcopy(accepted)
        target,key=accepted_leaf(changed,path)
        target[key]=ceiling+1
        require(not compare(ref,changed)["regressions"],"fixture exceeds original baseline")
        report=compare_accepted(ref,changed)
        require(len(report["regressions"])==1 and report["regressions"][0]["metric"]==path,
                "accepted resource growth missed")
    print("THERMION_COMBINED_BUDGET_SELFTEST "+json.dumps(
        {"negative_cases":len(cases)+len(invalid)+len(ACCEPTED_LIMITS),
         "checked_metrics":equal["checked_metrics"],"accepted_limits":len(ACCEPTED_LIMITS)}),flush=True)
