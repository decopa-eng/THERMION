"""Compare the existing R038 bounded candidate on actual WF10 adapters.
No production profile or driver runtime change. Exact generated config delta.
"""
import json
import re
from copy import deepcopy
from target_object_experiment import require, sha

# R038 configuration receipt: baseline -> bounded, not a product decision.
BASE = {
    "CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM":"10",
    "CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM":"32",
    "CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM":"32",
    "CONFIG_LWIP_TCP_SND_BUF_DEFAULT":"5760",
    "CONFIG_LWIP_TCP_WND_DEFAULT":"5760",
}
BOUNDED = dict(zip(BASE, ("6","12","12","2880","2880")))
ALIASES = {
    "CONFIG_ESP32_WIFI_STATIC_RX_BUFFER_NUM":"CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM",
    "CONFIG_ESP32_WIFI_DYNAMIC_RX_BUFFER_NUM":"CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM",
    "CONFIG_ESP32_WIFI_DYNAMIC_TX_BUFFER_NUM":"CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM",
    "CONFIG_TCP_SND_BUF_DEFAULT":"CONFIG_LWIP_TCP_SND_BUF_DEFAULT",
    "CONFIG_TCP_WND_DEFAULT":"CONFIG_LWIP_TCP_WND_DEFAULT",
}
FIXED = {
    "CONFIG_IDF_TARGET":'"esp32c3"',
    "CONFIG_LIBC_PICOLIBC":"y",
    "CONFIG_COMPILER_OPTIMIZATION_SIZE":"y",
    "CONFIG_ESP_WIFI_TX_BUFFER_TYPE":"1",
    "CONFIG_ESP_WIFI_AMPDU_RX_ENABLED":"y",
    "CONFIG_ESP_WIFI_AMPDU_TX_ENABLED":"y",
    "CONFIG_ESP_WIFI_RX_BA_WIN":"6",
    "CONFIG_ESP_WIFI_TX_BA_WIN":"6",
    "CONFIG_ESP_WIFI_IRAM_OPT":"y",
    "CONFIG_ESP_WIFI_RX_IRAM_OPT":"y",
    "CONFIG_LWIP_TCP_MSS":"1440",
    "CONFIG_LWIP_TCP_RECVMBOX_SIZE":"6",
    "CONFIG_LWIP_MAX_SOCKETS":"10",
    "CONFIG_ESP_WIFI_ENABLE_WPA3_SAE":"y",
    "CONFIG_ESP_WIFI_MBEDTLS_CRYPTO":"y",
}
EXTRA = ("CONFIG_ESP_WIFI_SOFTAP_SUPPORT","CONFIG_ESP_WIFI_ENABLE_ROAMING_APP",
         "CONFIG_ESP_WIFI_NVS_ENABLED","CONFIG_ESP_WIFI_ENTERPRISE_SUPPORT",
         "CONFIG_ESP_EVENT_LOOP_PROFILING","CONFIG_ESP_SYSTEM_EVENT_QUEUE_SIZE",
         "CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE","CONFIG_LWIP_TCPIP_TASK_STACK_SIZE")
OWNERS = ("inbox","registration","drain","health","stop","teardown","boot","binding","activation","resource")
# The root receipt also contains an ABI probe *record*, not an ABI size.
# Explicit owner schema prevents missing, renamed or newly introduced fields
# from being silently ignored; nested metadata is compared separately.
ABI_FIELDS = {
    "inbox": {"abi_bytes"},
    "registration": {"abi_including_inbox_bytes"},
    "drain": {"abi_bytes"},
    "health": set(),
    "stop": {"abi_bytes"},
    "teardown": {"abi_including_registration_stop_drain_bytes"},
    "boot": {"abi_bytes"},
    "binding": {"abi_including_teardown_bytes"},
    "activation": {"abi_bytes"},
    "resource": {"abi_bytes","abi_pair_bytes"},
}

def abi_sizes(owner, receipt):
    expected=ABI_FIELDS[owner]
    found={k for k in receipt if k.startswith("abi_")}
    if owner=="inbox":
        found.discard("abi_probe")
    require(found==expected,"ABI field inventory: "+owner)
    require(all(type(receipt[k]) is int and receipt[k]>0 for k in expected),
            "invalid ABI size: "+owner)
    return {k:receipt[k] for k in sorted(expected)}


def parse(text):
    result={}
    for line in text.splitlines():
        m=re.fullmatch(r"(CONFIG_[A-Za-z0-9_]+)=(.*)",line)
        off=re.fullmatch(r"# (CONFIG_[A-Za-z0-9_]+) is not set",line)
        if not m and not off:
            continue
        key=m[1] if m else off[1]
        value=m[2] if m else "n"
        # Generated compatibility aliases may be repeated identically.
        # Reject contradictory values, never silently take the last one.
        require(key not in result or result[key]==value,"conflicting config: "+key)
        result[key]=value
    require(result,"empty config")
    return result

def check_pair(base,candidate):
    for key,val in {**BASE,**FIXED}.items():
        require(base.get(key)==val,"baseline configuration drift: "+key)
    for key,val in {**BOUNDED,**FIXED}.items():
        require(candidate.get(key)==val,"candidate configuration drift: "+key)
    expected={k:[BASE[k],BOUNDED[k]] for k in BASE}
    for alias,key in ALIASES.items():
        if alias in base or alias in candidate:
            require(base.get(alias)==BASE[key] and candidate.get(alias)==BOUNDED[key],
                    "alias mismatch: "+alias)
            expected[alias]=[BASE[key],BOUNDED[key]]
    actual={k:[base.get(k),candidate.get(k)] for k in sorted(base.keys()|candidate.keys())
            if base.get(k)!=candidate.get(k)}
    require(actual==expected,"unexpected config delta: "+json.dumps(actual,sort_keys=True))
    for values in (base,candidate):
        static=int(values["CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM"])
        dynamic=int(values["CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM"])
        require(static>=int(values["CONFIG_ESP_WIFI_RX_BA_WIN"]) and dynamic>=static,
                "RX capacity relation")
        for key in ("CONFIG_LWIP_TCP_SND_BUF_DEFAULT","CONFIG_LWIP_TCP_WND_DEFAULT"):
            require(int(values[key])>=2*int(values["CONFIG_LWIP_TCP_MSS"]),"TCP window below two MSS")
    return actual

def normalize_command(args, work):
    # A directory boundary is essential: /work/sdk_wifi_probe is a shared
    # source root, not a descendant of /work/sdk_wifi. Preserve all suffixes,
    # flags, order and unrelated paths. Do not normalize config values.
    pattern=re.escape(str(work))+r"(?=/|=|$)"
    return [re.sub(pattern,"<profile>",arg) for arg in args]

def selftest():
    base={**BASE,**FIXED}
    cand={**BOUNDED,**FIXED}
    require(len(check_pair(base,cand))==5,"positive profile")
    require(parse("CONFIG_X=y\nCONFIG_X=y\n# CONFIG_Y is not set\n# CONFIG_Y is not set")=={"CONFIG_X":"y","CONFIG_Y":"n"},"identical generated repeats")
    bad=[{**cand,"CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM":"0"},
         {**cand,"CONFIG_ESP_WIFI_IRAM_OPT":"n"},
         {**cand,"CONFIG_ESP_WIFI_ENABLE_WPA3_SAE":"n"},
         {**cand,"CONFIG_ESP32_WIFI_STATIC_RX_BUFFER_NUM":"6"},
         {**cand,"CONFIG_UNRELATED":"y"},
         {k:v for k,v in cand.items() if k!="CONFIG_LWIP_TCP_WND_DEFAULT"}]
    count=0
    for c in bad:
        try: check_pair(base,c)
        except ValueError: count+=1
        else: raise ValueError("config negative accepted")
    for raw in ("","CONFIG_X=y\n# CONFIG_X is not set"):
        try: parse(raw)
        except ValueError: count+=1
        else: raise ValueError("config parser negative accepted")
    base_root="/work/sdk_wifi"
    bounded_root="/work/sdk_wifi_bounded"
    shared="/work/sdk_wifi_probe/sdk_wifi_inbox.cpp"
    def command(root):
        return ["riscv32-esp-elf-g++","-I"+root+"/build/config","-I/work/sdk_wifi_probe",
                "-fmacro-prefix-map="+root+"=.", "-c",shared,"-o",root+"/build/inbox.o"]
    a=normalize_command(command(base_root),base_root)
    b=normalize_command(command(bounded_root),bounded_root)
    require(a==b and shared in a and "-I/work/sdk_wifi_probe" in a,"profile path identity")
    require(normalize_command([base_root,base_root+"/x",shared],base_root)==
            ["<profile>","<profile>/x",shared],"exact directory boundary")
    for changed in (command(bounded_root)+["-DNEW=1"],
                    [x.replace(shared,"/work/sdk_wifi_probe/other.cpp") for x in command(bounded_root)],
                    [x.replace("/build/config","/build/other") for x in command(bounded_root)],
                    list(reversed(command(bounded_root)))):
        require(normalize_command(changed,bounded_root)!=a,"command negative accepted")
        count+=1
    return count+compare_selftest(base,cand)

def compare_selftest(base,cand):
    # Exercise the entire comparator, not just config parsing/normalization.
    # Representative root+nested receipt shapes, deliberately different raw
    # command and response paths with equal normalized commands and symbols.
    def fixture(root):
        def owner(name):
            return {"source_sha256":"source-"+name,
                    "metadata":{"normalized_command_sha256":"command-"+name,
                                "expanded_command_sha256":root+"/expanded",
                                "response_sha256":{root+"/flags":"raw"}},
                    "undefined_symbols":["fixture U"],"unbounded_dynamic_rows":0,
                    "text":10,"data":0,"bss":1,"max_frame":{"bytes":16},
                    **{k:8 for k in ABI_FIELDS[name]}}
        result=owner("inbox")
        result.update({name:owner(name) for name in OWNERS if name!="inbox"})
        result.update(compiler="fixture",direct_compile_commands=11,linked_image=False,
                      sdkconfig_sha256=root+"/config",
                      abi_probe={"source_sha256":"probe","symbols":["size B 0 8"],
                                 "metadata":{"normalized_command_sha256":"probe-command",
                                             "expanded_command_sha256":root+"/probe"}})
        return result
    a=fixture("/work/sdk_wifi")
    b=fixture("/work/sdk_wifi_bounded")
    result=compare(base,cand,a,b,0)
    require(result["source_and_command_matches"]==10 and result["abi_probe_command_match"]
            and result["totals"]=={"baseline":{"text":100,"data":0,"bss":10},
                                  "bounded":{"text":100,"data":0,"bss":10}}
            and result["metrics"]["inbox"]["abi"]=={"abi_bytes":8},"complete positive comparison")
    # A changed resource measurement is a result, not a reason to reject
    # the matched experiment.
    changed=deepcopy(b)
    changed["boot"]["text"]=12
    require(compare(base,cand,a,changed,0)["totals"]["bounded"]["text"]==102,
            "measured text delta retained")
    def reject(label, mutate):
        bad=deepcopy(b)
        mutate(bad)
        try: compare(base,cand,a,bad,0)
        except ValueError: return 1
        raise ValueError("receipt negative accepted: "+label)
    negatives=(
        ("missing ABI",lambda x:x.pop("abi_bytes")),
        ("unexpected ABI",lambda x:x.update(abi_extra=8)),
        ("invalid ABI type",lambda x:x.update(abi_bytes=True)),
        ("changed ABI",lambda x:x["binding"].update(abi_including_teardown_bytes=16)),
        ("missing nested ABI",lambda x:x["boot"].pop("abi_bytes")),
        ("unexpected health ABI",lambda x:x["health"].update(abi_bytes=8)),
        ("changed source",lambda x:x["health"].update(source_sha256="different")),
        ("changed command",lambda x:x["boot"]["metadata"].update(normalized_command_sha256="different")),
        ("changed imports",lambda x:x["stop"].update(undefined_symbols=[])),
        ("unbounded frame",lambda x:x["drain"].update(unbounded_dynamic_rows=1)),
        ("changed probe symbols",lambda x:x["abi_probe"].update(symbols=[])),
        ("changed probe source",lambda x:x["abi_probe"].update(source_sha256="different")),
        ("changed probe command",lambda x:x["abi_probe"]["metadata"].update(normalized_command_sha256="different")),
        ("changed compiler",lambda x:x.update(compiler="different")),
        ("changed inventory",lambda x:x.update(direct_compile_commands=9)),
        ("linked image",lambda x:x.update(linked_image=True)),
    )
    return sum(reject(name,mutate) for name,mutate in negatives)

def compare(base,candidate,baseline,limited,negative_cases):
    changes=check_pair(base,candidate)
    require(baseline["linked_image"] is False and limited["linked_image"] is False,"unexpected linked image")
    require(baseline["compiler"]==limited["compiler"],"compiler drift")
    require(baseline["direct_compile_commands"]==limited["direct_compile_commands"]==11,
            "compile inventory drift")
    require(baseline["abi_probe"]["source_sha256"]==limited["abi_probe"]["source_sha256"] and
            baseline["abi_probe"]["metadata"]["normalized_command_sha256"]==
            limited["abi_probe"]["metadata"]["normalized_command_sha256"],
            "ABI probe command/source drift")
    require(baseline["abi_probe"]["symbols"]==limited["abi_probe"]["symbols"],"ABI probe symbols drift")
    metrics={}
    for name in OWNERS:
        a=baseline if name=="inbox" else baseline[name]
        b=limited if name=="inbox" else limited[name]
        require(a["source_sha256"]==b["source_sha256"],"source drift: "+name)
        require(a["metadata"]["normalized_command_sha256"]==b["metadata"]["normalized_command_sha256"],
                "command drift: "+name)
        require(a["undefined_symbols"]==b["undefined_symbols"],"import drift: "+name)
        require(not a["unbounded_dynamic_rows"] and not b["unbounded_dynamic_rows"],"unbounded frame")
        abi=abi_sizes(name,a)
        require(abi==abi_sizes(name,b),"ABI drift: "+name)
        fields=("text","data","bss")
        metrics[name]={"baseline":{k:a[k] for k in fields},"bounded":{k:b[k] for k in fields},
                       "frame_baseline":a["max_frame"]["bytes"],"frame_bounded":b["max_frame"]["bytes"],
                       "abi":abi,"normalized_command_sha256":a["metadata"]["normalized_command_sha256"]}
    totals={p:{k:sum(v[p][k] for v in metrics.values()) for k in ("text","data","bss")} for p in ("baseline","bounded")}
    return {"scope":"MATCHED_ADAPTER_OBJECTS_ONLY_NOT_DRIVER_HEAP_OR_IMAGE",
            "config_delta":changes,"config_keys":len(base),"negative_cases_rejected":negative_cases,
            "baseline_selected":{k:base.get(k) for k in (*BASE,*FIXED,*EXTRA)},
            "bounded_selected":{k:candidate.get(k) for k in (*BASE,*FIXED,*EXTRA)},
            "baseline_sdkconfig_sha256":baseline["sdkconfig_sha256"],
            "bounded_sdkconfig_sha256":limited["sdkconfig_sha256"],
            "metrics":metrics,"totals":totals,
            "source_and_command_matches":len(metrics),"abi_probe_command_match":True,
            "compiler":baseline["compiler"],"linked_image":False,
            "runtime_measured":False}


if __name__=="__main__":
    print("THERMION_SDK_CONFIG_COMPARATOR_SELFTEST "+json.dumps({"negative_cases_rejected":selftest(),"complete_positive_comparison":True},sort_keys=True))
