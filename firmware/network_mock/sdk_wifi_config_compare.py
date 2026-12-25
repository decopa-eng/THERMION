"""Compare the existing R038 bounded candidate on actual WF10 adapters.
No production profile or driver runtime change. Exact generated config delta.
"""
import json
import re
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
OWNERS = ("inbox","registration","drain","health","stop","teardown","boot","binding","activation")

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
    return count

def compare(base,candidate,baseline,limited,negative_cases):
    changes=check_pair(base,candidate)
    require(baseline["compiler"]==limited["compiler"],"compiler drift")
    require(baseline["direct_compile_commands"]==limited["direct_compile_commands"]==10,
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
        abi=[k for k in a if k.startswith("abi_")]
        require(all(a[k]==b[k] for k in abi),"ABI drift: "+name)
        fields=("text","data","bss")
        metrics[name]={"baseline":{k:a[k] for k in fields},"bounded":{k:b[k] for k in fields},
                       "frame_baseline":a["max_frame"]["bytes"],"frame_bounded":b["max_frame"]["bytes"],
                       "abi":{k:a[k] for k in abi},"normalized_command_sha256":a["metadata"]["normalized_command_sha256"]}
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
