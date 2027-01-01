"""Matched non-actuating mock ELF and disposable SDK application image evidence."""
import ast
import hashlib
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys
import tempfile

ROOT=pathlib.Path(__file__).resolve().parent
WORK=ROOT.parent
MOCK=WORK/"target_mock"
WEB=WORK/"web_ui"
# Frozen input for historical zero-growth mock benchmarks only. The actual
# selected product asset is independently built and verified by selected CI.
HISTORICAL_ASSET=ROOT/"fixtures/rev709-diagnostic-index.html"
HISTORICAL_ASSET_SHA256="6d10c874ac0e70202683ff265498d5bfe13b29884b26c7f6bef591114a0c22a1"
NETWORK=WORK/"network_mock"
WIFI=NETWORK/"components/thm_wifi/mock_wifi.cpp"
HTTP=(NETWORK/"components/thm_http/mock_http_session.cpp",NETWORK/"components/thm_http/mock_http_request.cpp")
MQTT=NETWORK/"components/thm_mqtt/mock_mqtt.cpp"
WS=NETWORK/"components/thm_websocket/mock_websocket.cpp"
TLS=NETWORK/"components/thm_tls/mock_tls_policy.cpp"
AUTH=NETWORK/"components/thm_auth/mock_auth.cpp"
API=NETWORK/"components/thm_api/mock_ingress.cpp"
NETWORK_OWNERS=(WIFI,*HTTP,MQTT,WS,TLS,AUTH,API)
PROTOCOLS={
    "mqtt":(MQTT,8,"MockMqtt",("begin","step","enqueue","dispatch","acknowledge","take_delivery",
                              "inbound_begin","inbound_append","inbound_complete","take_inbound",
                              "observe","cancel","cleanup_complete")),
    "websocket":(WS,9,"MockWebSocket",("begin","step","frame","take","observe","cancel","cleanup_complete")),
    "tls":(TLS,10,"MockTlsPolicy",("begin","evaluate","cancel","revoke_all")),
    "auth":(AUTH,11,"MockAuth",("bind","authorize","revoke","revoke_all","observe","port")),
    "api":(API,12,"",("validate_mock_ingress",)),
}
HTTP_APIS=tuple("thm::MockHttpSession::"+x+"(" for x in ("begin","event","observe","cancel","cleanup_complete"))+tuple(
    "thm::MockHttpRequest::"+x+"(" for x in ("begin","response","append","complete","copy_response","decide","observe","cancel","cleanup_complete"))
WIFI_APIS=("thm::MockWifiSupervision::start(", "thm::MockWifiSupervision::post(",
           "thm::MockWifiSupervision::service(", "thm::MockWifiSupervision::cleanup_complete(",
           "thm::MockWifiSupervision::stop(")
sys.path.insert(0,str(WEB))
from target_link import OWNERS, module_objects, retained_bytes, stack_report
from pack_asset import encode, generate
from measure_elf import summarize
from layout_accounting import compare as compare_layout, PINNED_LAYOUT, selftest as layout_selftest
from compiler_experiment import stack_rows
from resource_budget import verify as verify_resource_budget, selftest as budget_selftest
from function_budget import verify as verify_function_budget, selftest as function_selftest
sys.path.insert(0,str(WORK/"update_mock"))
from inspect_esp_image import inspect_image, MAX_INSPECTION_BYTES

def require(ok,msg):
    if not ok: raise ValueError(msg)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(*args,cwd=MOCK):
    p=subprocess.run(args,cwd=cwd,text=True,stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT,check=False)
    if p.returncode or "warning:" in p.stdout.lower() or "cmake warning" in p.stdout.lower():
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

def audit_wifi_symbols(lines,retained):
    for name in WIFI_APIS:
        require(any(line.startswith(name) for line in lines)==retained,
                "Wi-Fi retention mismatch: "+name)
    # Detect defined public network entry points, not incidental map strings.
    forbidden=("esp_wifi_", "esp_netif_", "esp_event_", "httpd_", "esp_mqtt_",
               "lwip_socket", "socket ", "connect ", "send ", "recv ")
    require(not any(line.startswith(forbidden) for line in lines),"real network entry retained")

def audit_http_symbols(lines,retained):
    for name in HTTP_APIS:
        require(any(line.startswith(name) for line in lines)==retained,
                "HTTP retention mismatch: "+name)
    # Crypto support is not equivalent to network transport. Reject actual
    # HTTP/TLS/socket namespaces in every profile, including the baseline.
    forbidden=("esp_http_client_", "esp_tls_", "esp_transport_", "httpd_",
               "lwip_connect", "mbedtls_ssl_", "mbedtls_net_", "mbedtls_tls_",
               "mbedtls_dtls_")
    offenders=[line for line in lines if line.startswith(forbidden)]
    require(not offenders,"real HTTP or TLS entry retained: "+repr(offenders))
    return mbedtls_inventory(lines)

def mbedtls_inventory(lines):
    # nm -P -S emits name, kind, value and optional hexadecimal size.
    # Addresses may move during linking; compare names, kinds, sizes and
    # multiplicity. Preserve all non-transport mbedTLS symbols as evidence,
    # rather than assume that they are harmless or silently ignore them.
    result=[]
    for line in lines:
        if not line.startswith("mbedtls_"): continue
        fields=line.split()
        require(len(fields) in (3,4) and len(fields[1])==1 and
                all(re.fullmatch(r"[0-9a-fA-F]+",x) for x in fields[2:]),
                "invalid mbedTLS symbol row: "+repr(line))
        result.append([fields[0],fields[1],int(fields[3],16) if len(fields)==4 else None])
    return sorted(result,key=lambda x:(x[0],x[1],-1 if x[2] is None else x[2]))

def audit_mbedtls_match(baseline,observed):
    require(baseline==observed,"mbedTLS inventory drift: baseline="+repr(baseline)+
            " observed="+repr(observed))

def audit_protocol_symbols(lines,profile):
    for name,(_,minimum,owner,methods) in PROTOCOLS.items():
        for method in methods:
            prefix="thm::"+(owner+"::" if owner else "")+method+"("
            require(any(line.startswith(prefix) for line in lines)==(profile>=minimum),
                    name+" retention mismatch: "+prefix)
    forbidden=("esp_mqtt_", "esp_websocket_", "mqtt_client_", "websocket_client_")
    offenders=[line for line in lines if line.startswith(forbidden)]
    require(not offenders,"real messaging transport retained: "+repr(offenders))

def audit_network_inventory(actual,expected):
    require(len(actual)==len(set(actual)),"duplicate discovered network owner")
    require(len(expected)==len(set(expected)),"duplicate declared network owner")
    missing=set(expected)-set(actual)
    extra=set(actual)-set(expected)
    require(not missing and not extra,
            "network owner inventory mismatch: missing="+repr(sorted(map(str,missing)))+
            " extra="+repr(sorted(map(str,extra))))


PROFILES=(0,5,6,7,8,9,10,11,12)
# Actual SDK-generated image sizes from Rev150 receipt (run 51858600046).
# Mock profile regression ceilings only, not release or partition budgets.
PACKED_REFERENCE="b2265d271a96b5227cb513ea6ef432a4ccb501fa"
PACKED_LIMITS=dict(zip(PROFILES,(130512,135328,138768,143344,147744,150560,152432,154832,156288)))

def compare_packed_images(packed,linked):
    require(tuple(x["profile"] for x in packed)==PROFILES and
            tuple(x["profile"] for x in linked)==PROFILES,"packed profile inventory")
    seen_elf=set()
    seen_image=set()
    regressions=[]
    for image,elf in zip(packed,linked):
        p=image["profile"]
        require(type(p) is int and type(elf["profile"]) is int,"invalid packed profile")
        require(image["elf_sha256"]==elf["elf_sha256"],"packed ELF association")
        for key,seen in (("elf_sha256",seen_elf),("image_sha256",seen_image)):
            value=image[key]
            require(type(value) is str and re.fullmatch(r"[0-9a-f]{64}",value)
                    and value not in seen,"invalid or duplicate "+key)
            seen.add(value)
        require(image["appended_hash_verified"] is True and
                image["embedded_elf_sha256_verified"] is True,"packed proof incomplete")
        n=image["image_bytes"]
        require(type(n) is int and 0<n<=MAX_INSPECTION_BYTES,"invalid packed size")
        require(type(image["segments"]) is int and 1<=image["segments"]<=16,"invalid packed segment count")
        if n>PACKED_LIMITS[p]:
            regressions.append({"profile":p,"limit":PACKED_LIMITS[p],"observed":n,"delta":n-PACKED_LIMITS[p]})
    return {"reference_commit":PACKED_REFERENCE,"checked_limits":len(PROFILES),
            "regressions":regressions,"product_budget":False,"runtime_measured":False}

def packed_budget_selftest():
    from copy import deepcopy
    linked=[{"profile":p,"elf_sha256":sha(("elf"+str(p)).encode())} for p in PROFILES]
    rows=[{**x,"image_sha256":sha(("image"+str(x["profile"])).encode()),
           "image_bytes":PACKED_LIMITS[x["profile"]],"segments":6,
           "appended_hash_verified":True,"embedded_elf_sha256_verified":True} for x in linked]
    require(not compare_packed_images(rows,linked)["regressions"],"packed baseline")
    reduced=deepcopy(rows);reduced[0]["image_bytes"]-=1
    require(not compare_packed_images(reduced,linked)["regressions"],"packed reduction rejected")
    for i in range(len(rows)):
        bad=deepcopy(rows)
        bad[i]["image_bytes"]+=1
        bad[(i+1)%len(rows)]["image_bytes"]-=1
        report=compare_packed_images(bad,linked)
        require(len(report["regressions"])==1 and report["regressions"][0]["profile"]==PROFILES[i],
                "packed growth hidden")
    invalid=[rows[:-1],rows+[rows[0]],list(reversed(rows))]
    for key,value in (("image_bytes",True),("image_bytes",0),("image_bytes",-1),
                      ("image_bytes",MAX_INSPECTION_BYTES+1),("elf_sha256","0"*64),
                      ("image_sha256",rows[1]["image_sha256"]),("image_sha256","z"*64),
                      ("appended_hash_verified",1),("embedded_elf_sha256_verified",False),
                      ("segments",0),("segments",True),("profile",False)):
        bad=deepcopy(rows);bad[0][key]=value;invalid.append(bad)
    for bad in invalid:
        try: compare_packed_images(bad,linked)
        except ValueError: continue
        raise ValueError("invalid packed evidence accepted")
    print("THERMION_COMBINED_PACKED_BUDGET_SELFTEST "+json.dumps(
        {"negative_cases":len(rows)+len(invalid),"checked_limits":len(PROFILES)}),flush=True)

def main_component_lists():
    witnesses=["web_witness.cpp","wifi_witness.cpp","http_witness.cpp"]+[
        name+"_witness.cpp" for name in PROTOCOLS]
    sources=witnesses+["../../web_ui/"+owner+".cpp" for owner in OWNERS]
    dependencies=["thm_wifi_fixture","thm_http_fixture"]+[
        "thm_"+name+"_fixture" for name in PROTOCOLS]
    require(len(sources)==15 and len(set(sources))==len(sources),"main source inventory")
    require(len(dependencies)==7 and len(set(dependencies))==len(dependencies),
            "main dependency inventory")
    return sources,dependencies

def render_main_component(original):
    sources,deps=main_component_lists()
    # Each source is quoted once from the inventory, not a hand-edited
    # concatenation of previously quoted arguments.
    require(all(re.fullmatch(r"[A-Za-z0-9_./-]+",p) for p in sources),"unsafe source name")
    text=replace_once(original,'SRCS "entry.cpp"',
        'SRCS "entry.cpp" '+" ".join('"'+p+'"' for p in sources))
    text=replace_once(text,'PRIV_REQUIRES thm_contracts',
        'PRIV_REQUIRES '+" ".join(deps)+' thm_contracts')
    text=replace_once(text,'PRIV_INCLUDE_DIRS ',
        'PRIV_INCLUDE_DIRS "../../web_ui/include" "../../web_ui/generated" ')
    pattern="^("+"|".join(map(str,PROFILES))+")$"
    return text+'\nif(NOT THM_WEB_RETAIN MATCHES "'+pattern+'")\n'\
        '  message(FATAL_ERROR "invalid combined profile")\nendif()\n'\
        'target_compile_definitions(${COMPONENT_LIB} PRIVATE THM_WEB_RETAIN=${THM_WEB_RETAIN})\n'\
        'target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)\n'

def audit_main_component(original,generated,profile):
    # Real CMake script parser, with registration/compile commands replaced
    # by recording stubs. No SDK, toolchain, linking or device operation.
    first=original.splitlines()[0]
    require(first.startswith("idf_component_register(") and first.endswith(")"),
            "unexpected main template")
    base=shlex.split(first[len("idf_component_register("):-1])
    sources,deps=main_component_lists()
    require(base[:2]==["SRCS","entry.cpp"] and base.count("PRIV_INCLUDE_DIRS")==1 and
            base.count("PRIV_REQUIRES")==1,"main template shape")
    expected=base[:2]+sources+base[2:]
    i=expected.index("PRIV_INCLUDE_DIRS")+1
    expected[i:i]=["../../web_ui/include","../../web_ui/generated"]
    i=expected.index("PRIV_REQUIRES")+1
    expected[i:i]=deps
    with tempfile.TemporaryDirectory(prefix="thm-cmake-") as directory:
        script=pathlib.Path(directory)/"probe.cmake"
        preamble='set(COMPONENT_LIB fixture)\nset(THM_WEB_RETAIN '+str(profile)+')\n'\
            'function(idf_component_register)\nmessage(STATUS "THM_REGISTER=${ARGV}")\nendfunction()\n'\
            'function(target_compile_options)\nmessage(STATUS "THM_OPTIONS=${ARGV}")\nendfunction()\n'\
            'function(target_compile_definitions)\nmessage(STATUS "THM_DEFINITIONS=${ARGV}")\nendfunction()\n'
        script.write_text(preamble+generated)
        output=run("cmake","-P",str(script),cwd=directory)
    def records(name):
        prefix="-- THM_"+name+"="
        return [line[len(prefix):].split(";") for line in output.splitlines() if line.startswith(prefix)]
    require(records("REGISTER")==[expected],"CMake registration argument mismatch")
    require(records("DEFINITIONS")==[["fixture","PRIVATE","THM_WEB_RETAIN="+str(profile)]],
            "CMake retention definition mismatch")
    require(records("OPTIONS")==[["fixture","PRIVATE","-std=gnu++23","-Wall","-Wextra",
                                "-Wconversion","-Wsign-conversion","-Werror"],
                               ["fixture","PRIVATE","-fstack-usage"]],
            "CMake compile option mismatch")

def main_component_selftest():
    original=(MOCK/"main/CMakeLists.txt").read_text()
    rendered=render_main_component(original)
    for profile in PROFILES:
        audit_main_component(original,rendered,profile)
    bad=[
        (rendered.replace('"auth_witness.cpp"','""auth_witness.cpp"'),12),
        (rendered.replace('"api_witness.cpp" ',''),12),
        (rendered.replace('"api_witness.cpp"','"api_witness.cpp" "api_witness.cpp"'),12),
        (rendered.replace("thm_api_fixture ",""),12),
        (rendered.replace("PRIVATE -fstack-usage","PRIVATE -O2"),12),
        (rendered,13),
    ]
    for text,profile in bad:
        require(text!=rendered or profile==13,"negative fixture ineffective")
        try: audit_main_component(original,text,profile)
        except ValueError: continue
        raise ValueError("invalid generated CMake accepted")
    print("THERMION_COMBINED_CMAKE_SELFTEST "+json.dumps(
        {"negative_cases":len(bad),"positive_profiles":len(PROFILES)}),flush=True)

def selftest():
    packed_budget_selftest()
    main_component_selftest()
    budget_selftest()
    function_selftest()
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
    mqtt=["thm::MockMqtt::"+m+"(fixture) T 0 4" for m in PROTOCOLS["mqtt"][3]]
    ws=["thm::MockWebSocket::"+m+"(fixture) T 0 4" for m in PROTOCOLS["websocket"][3]]
    audit_protocol_symbols([],7)
    audit_protocol_symbols(mqtt,8)
    audit_protocol_symbols(mqtt+ws,9)
    for lines,profile in ((mqtt,7),(mqtt[:-1],8),(mqtt+ws,8),(mqtt+ws[:-1],9),
                          (["esp_mqtt_client_start T 0 4"],7),
                          (mqtt+ws+["esp_websocket_client_start T 0 4"],9)):
        try: audit_protocol_symbols(lines,profile)
        except ValueError: continue
        raise ValueError("invalid messaging retention accepted")
    print("THERMION_COMBINED_MESSAGING_SELFTEST "+json.dumps({"negative_cases":6}),flush=True)
    tls=["thm::MockTlsPolicy::"+m+"(fixture) T 0 4" for m in PROTOCOLS["tls"][3]]
    auth=["thm::MockAuth::"+m+"(fixture) T 0 4" for m in PROTOCOLS["auth"][3]]
    lower=mqtt+ws
    audit_protocol_symbols(lower,9)
    audit_protocol_symbols(lower+tls,10)
    audit_protocol_symbols(lower+tls+auth,11)
    for lines,profile in ((lower+tls,9),(lower+tls[:-1],10),
                          (lower+tls+auth,10),(lower+tls+auth[:-1],11),
                          (lower+auth,11),(lower+tls+auth,8)):
        try: audit_protocol_symbols(lines,profile)
        except ValueError: continue
        raise ValueError("invalid trust/auth retention accepted")
    print("THERMION_COMBINED_TRUST_AUTH_SELFTEST "+json.dumps({"negative_cases":6}),flush=True)
    api=["thm::validate_mock_ingress(fixture) T 0 4"]
    all_lower=lower+tls+auth
    audit_protocol_symbols(all_lower,11)
    audit_protocol_symbols(all_lower+api,12)
    for lines,profile in ((all_lower+api,11),(all_lower,12),
                          (lower+tls+api,12),(all_lower+api,10)):
        try: audit_protocol_symbols(lines,profile)
        except ValueError: continue
        raise ValueError("invalid API retention accepted")
    owners=list(NETWORK_OWNERS)
    audit_network_inventory(list(reversed(owners)),owners)
    for discovered,declared in ((owners[:-1],owners),(owners+[root/"extra.cpp"],owners),
                                (owners+[owners[0]],owners),(owners,owners+[owners[0]])):
        try: audit_network_inventory(discovered,declared)
        except ValueError: continue
        raise ValueError("invalid network owner inventory accepted")
    print("THERMION_COMBINED_API_INVENTORY_SELFTEST "+json.dumps({"negative_cases":8}),flush=True)
    symbols=[name+"fixture) T 0 4" for name in WIFI_APIS]
    audit_wifi_symbols([],False)
    audit_wifi_symbols(symbols,True)
    for lines,retained in ((symbols,False),(symbols[:-1],True),
                           (["esp_wifi_start T 0 4"],False),
                           (symbols+["lwip_socket T 0 4"],True)):
        try: audit_wifi_symbols(lines,retained)
        except ValueError: continue
        raise ValueError("invalid Wi-Fi retention accepted")
    print("THERMION_COMBINED_WIFI_SELFTEST "+json.dumps({"negative_cases":4}),flush=True)
    hs=[name+"fixture) T 0 4" for name in HTTP_APIS]
    audit_http_symbols([],False)
    audit_http_symbols(hs,True)
    for lines,retained in ((hs,False),(hs[:-1],True),
                          (["esp_http_client_init T 0 4"],False),
                          (hs+["esp_tls_conn_new_sync T 0 4"],True)):
        try: audit_http_symbols(lines,retained)
        except ValueError: continue
        raise ValueError("invalid HTTP retention accepted")
    print("THERMION_COMBINED_HTTP_SELFTEST "+json.dumps({"negative_cases":4}),flush=True)
    base=["mbedtls_sha256 T 42001000 20","mbedtls_platform_zeroize T 42002000 10"]
    moved=["mbedtls_platform_zeroize T 42003000 10","mbedtls_sha256 T 42004000 20"]
    reference=audit_http_symbols(base,False)
    audit_mbedtls_match(reference,audit_http_symbols(hs+moved,True))
    bad_crypto=[
        base+["mbedtls_ssl_handshake T 0 4"],
        base+["mbedtls_net_connect T 0 4"],
        base+["esp_transport_connect T 0 4"],
        base+["mbedtls_sha256 T 0 nothex"],
        base+["mbedtls_sha256 T 0 20"],
        base[:1],
        [base[0].replace(" 20"," 21"),base[1]],
        [base[0].replace(" T "," D "),base[1]],
        base+["mbedtls_extra T 0 4"],
    ]
    for observed in bad_crypto:
        try: audit_mbedtls_match(reference,audit_http_symbols(hs+observed,True))
        except ValueError: continue
        raise ValueError("invalid transport or mbedTLS inventory accepted")
    print("THERMION_COMBINED_MBEDTLS_SELFTEST "+json.dumps({"negative_cases":len(bad_crypto)}),flush=True)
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
    for base in (WORK/"host",MOCK,WEB,NETWORK):
        for p in base.rglob("*"):
            if p.is_file() and not any(x in ("build","__pycache__",".git") for x in p.relative_to(base).parts) and (
                    p.suffix in (".cpp",".hpp",".py",".html") or p.name in ("CMakeLists.txt","sdkconfig.defaults")):
                paths.append(p)
    paths.append(WORK/"update_mock/inspect_esp_image.py")
    paths.append(HISTORICAL_ASSET)
    paths.extend((ROOT/"combined_link.py",ROOT/"layout_accounting.py",ROOT/"resource_budget.py",ROOT/"resource-baseline-rev103.json",ROOT/"function_budget.py",ROOT/"function-baseline-rev104.json",ROOT/"wifi_witness.cpp",ROOT/"http_witness.cpp",ROOT/"mqtt_witness.cpp",ROOT/"websocket_witness.cpp",ROOT/"tls_witness.cpp",ROOT/"auth_witness.cpp",ROOT/"api_witness.cpp"))
    return {str(p.relative_to(WORK)):sha(p.read_bytes()) for p in sorted(paths)}

def historical_web_bytes():
    raw=HISTORICAL_ASSET.read_bytes()
    require(sha(raw)==HISTORICAL_ASSET_SHA256,"historical mock asset drift")
    return raw

def prepare(*, alternate_root=False):
    root=pathlib.Path("/work-alt" if alternate_root else "/work")
    require(ROOT==root/"combined_mock","not disposable root")
    require(not (MOCK/"build").exists() and not (MOCK/"sdkconfig").exists(),"not fresh")
    audit_network_inventory(list((NETWORK/"components").rglob("*.cpp")),NETWORK_OWNERS)
    historical_web_bytes()
    print("THERMION_HISTORICAL_MOCK_WEB_ASSET "+json.dumps({"scope":"FROZEN_REV709_MOCK_BENCHMARK_ONLY","raw_sha256":HISTORICAL_ASSET_SHA256,"product_asset_measured":False},sort_keys=True),flush=True)
    generate(HISTORICAL_ASSET,WEB/"generated/web_asset_data.hpp")
    entry=MOCK/"main/entry.cpp"
    original=entry.read_text()
    entry.write_text(replace_once(replace_once(original,"int unavailable_composition() noexcept;",
        "int unavailable_composition() noexcept;\nvoid combined_web_witness();\nvoid combined_wifi_witness();\nvoid combined_http_witness();\nvoid combined_mqtt_witness();\nvoid combined_websocket_witness();\nvoid combined_tls_witness();\nvoid combined_auth_witness();\nvoid combined_api_witness();"),
        "if(unavailable_composition()!=0) std::abort();",
        "if(unavailable_composition()!=0) std::abort();\n    combined_web_witness();\n    combined_wifi_witness();\n    combined_http_witness();\n    combined_mqtt_witness();\n    combined_websocket_witness();\n    combined_tls_witness();\n    combined_auth_witness();\n    combined_api_witness();"))
    # Exact original isolated web witness, only rename app_main to avoid
    # competing entry points. This is a static retention experiment.
    witness=MOCK/"main/web_witness.cpp"
    require(not witness.exists(),"witness already present")
    # Profile 6 retains the identical profile-5 web path; only the separate
    # Wi-Fi witness is enabled. Do not change original repository sources.
    witness.write_text("#if THM_WEB_RETAIN >= 6\n#undef THM_WEB_RETAIN\n#define THM_WEB_RETAIN 5\n#endif\n"+
        replace_once((WEB/"target/main/entry.cpp").read_text(),
        'extern "C" void app_main(){',"void combined_web_witness(){"))
    wifi_witness=MOCK/"main/wifi_witness.cpp"
    require(not wifi_witness.exists(),"Wi-Fi witness already present")
    wifi_witness.write_bytes((ROOT/"wifi_witness.cpp").read_bytes())
    component=MOCK/"components/thm_wifi_fixture"
    require(not component.exists(),"Wi-Fi component already present")
    component.mkdir()
    (component/"CMakeLists.txt").write_text(
        'idf_component_register(SRCS "../../../network_mock/components/thm_wifi/mock_wifi.cpp" '
        'INCLUDE_DIRS "../../../network_mock/components/thm_wifi/include" '
        '"../../../network_mock/components/thm_contracts/include" REQUIRES thm_contracts)\n'
        'target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)\n')
    http_witness=MOCK/"main/http_witness.cpp"
    require(not http_witness.exists(),"HTTP witness already present")
    http_witness.write_bytes((ROOT/"http_witness.cpp").read_bytes())
    component=MOCK/"components/thm_http_fixture"
    require(not component.exists(),"HTTP component already present")
    component.mkdir()
    (component/"CMakeLists.txt").write_text(
        'idf_component_register(SRCS "../../../network_mock/components/thm_http/mock_http_session.cpp" '
        '"../../../network_mock/components/thm_http/mock_http_request.cpp" '
        'INCLUDE_DIRS "../../../network_mock/components/thm_http/include" '
        '"../../../network_mock/components/thm_contracts/include" REQUIRES thm_contracts)\n'
        'target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)\n')
    protocol_witnesses=set()
    for name,(source,_,_,_) in PROTOCOLS.items():
        dst=MOCK/"main"/(name+"_witness.cpp")
        require(not dst.exists(),"messaging witness already present")
        dst.write_bytes((ROOT/dst.name).read_bytes())
        protocol_witnesses.add(dst)
        component=MOCK/"components"/("thm_"+name+"_fixture")
        require(not component.exists(),"messaging component already present")
        component.mkdir()
        rel=str(source.relative_to(WORK))
        (component/"CMakeLists.txt").write_text(
            'idf_component_register(SRCS "../../../'+rel+'" '
            'INCLUDE_DIRS "../../../'+str(source.parent.relative_to(WORK))+'/include" '
            '"../../../network_mock/components/thm_contracts/include" REQUIRES thm_contracts)\n'
            'target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror)\n')
    cmake=MOCK/"main/CMakeLists.txt"
    original=cmake.read_text()
    generated_main=render_main_component(original)
    for profile in PROFILES:
        audit_main_component(original,generated_main,profile)
    cmake.write_text(generated_main)
    expected={WORK/p for p in literal_manifest(MOCK/"verify_link.py","EXPECTED")}
    require(len(expected)==18,"foundation inventory drift")
    generated={WORK/p for p in literal_manifest(MOCK/"verify_link.py","GENERATED")}
    web={WEB/(x+".cpp") for x in OWNERS}|{witness,wifi_witness,http_witness}|protocol_witnesses
    marked=web|{entry,MOCK/"main/unavailable_composition.cpp",WORK/"host/components/thm_app/foundation.cpp"}
    # Instrument all compiled foundation components in the disposable copy.
    for path in sorted((MOCK/"components").glob("*/CMakeLists.txt")):
        original=path.read_text()
        if "target_compile_options(" not in original: continue
        require(original.count("target_compile_options(")==1 and "-std=gnu++23" in original,
                "unexpected foundation component flags")
        path.write_text(original+'\ntarget_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)\n')
    return expected|web|set(NETWORK_OWNERS),marked,generated

def frame_records(raw, work, args, extra_flags):
    # GCC may apply the debug-prefix map to the location in a .su label.
    # Only the explicitly configured source-root prefix is interchangeable.
    # Keep the original report digest in inspect(), and never edit the ELF.
    root=str(work)
    flag="-fdebug-prefix-map="+root+"=/thm-source"
    if extra_flags != flag:
        return stack_rows(raw.decode().replace(root+"/",""))
    require(root in ("/work","/work-alt"),"debug stack root")
    require([x for x in args if x.startswith("-fdebug-prefix-map=")]==[flag],
            "debug stack mapping command mismatch")
    records=stack_rows(raw.decode())
    for record in records:
        label=record["function"]
        for prefix in (root+"/","/thm-source/"):
            if label.startswith(prefix):
                relative=label[len(prefix):]
                location=relative.partition(":")[0]
                require(bool(location) and not location.startswith("/") and
                        ".." not in pathlib.PurePosixPath(location).parts,
                        "invalid mapped stack location")
                record["function"]=relative
                break
    return records

def inspect(profile,expected,marked,generated,sdk,gzip):
    build=MOCK/"build"
    elf=build/"thm_target_mock.elf"
    mapfile=build/"thm_target_mock.map"
    data=elf.read_bytes()
    resources=summarize(data)
    symbols=run("riscv32-esp-elf-nm","-C","-P","-S","--defined-only",str(elf))
    lines=symbols.splitlines()
    audit_wifi_symbols(lines,profile>=6)
    crypto=audit_http_symbols(lines,profile>=7)
    audit_protocol_symbols(lines,profile)
    print("THERMION_COMBINED_MBEDTLS_INVENTORY "+json.dumps(
        {"profile":profile,"symbols":crypto},sort_keys=True),flush=True)
    for name in ("app_main ","combined_web_witness() ","unavailable_composition() ",
                 "thm::run_foundation_smoke() ","thm::MockSafety::evaluate(",
                 "thm::MockOutputGate::observe(","thm::MockHeater::evaluate(",
                 "thm::MockFan::evaluate(","thm::MockUnavailableStorage::config("):
        require(any(line.startswith(name) for line in lines),"missing foundation symbol: "+name)
    for name in ("thm::plan_web_preview(","thm::WebPreviewLifecycle::offer(",
                 "thm::WebPreviewTransfer::acknowledge(","thm::WebPreviewTransport::step(",
                 "thm::write_web_preview_header(","thm::WebPreviewProvider::bind("):
        require(any(line.startswith(name) for line in lines)==(profile>=5),"retention mismatch: "+name)
    assets=[line.split() for line in lines if line.startswith("thm::web_asset::gzip ")]
    require(len(assets)==int(profile>=5),"asset symbol inventory")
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
    wifi_objects=list(build.rglob("mock_wifi.cpp.obj"))
    require(len(wifi_objects)==1,"Wi-Fi object inventory")
    wifi_obj=wifi_objects[0]
    wifi_values=list(map(int,run("riscv32-esp-elf-size","-B",str(wifi_obj)).splitlines()[-1].split()[:4]))
    require(sum(wifi_values[:3])==wifi_values[3],"Wi-Fi object size arithmetic")
    wifi_imports=run("riscv32-esp-elf-nm","-u","-P",str(wifi_obj)).splitlines()
    require(all(line.split()[0] in {"memcmp","memcpy","memmove","memset","strlen"} for line in wifi_imports if line.strip()),
            "unexpected Wi-Fi object imports: "+str(wifi_imports))
    wifi={"text":wifi_values[0],"data":wifi_values[1],"bss":wifi_values[2],
          "imports":sorted(wifi_imports),"object_sha256":sha(wifi_obj.read_bytes())}
    network_objects={}
    for source in (*HTTP,MQTT,WS,TLS,AUTH,API):
        paths=list(build.rglob(source.name+".obj"))
        require(len(paths)==1,"network object inventory")
        obj=paths[0]
        values=list(map(int,run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()[:4]))
        require(sum(values[:3])==values[3],"network object size arithmetic")
        imports=run("riscv32-esp-elf-nm","-u","-P",str(obj)).splitlines()
        require(all(line.split()[0] in {"memcmp","memcpy","memmove","memset","strlen"} for line in imports if line.strip()),
                "unexpected network object imports: "+str(imports))
        network_objects[source.name]={"text":values[0],"data":values[1],"bss":values[2],
                           "imports":sorted(imports),"object_sha256":sha(obj.read_bytes())}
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
        records=frame_records(raw,WORK,args,os.environ.get("EXTRA_CPPFLAGS",""))
        frames[str(source.relative_to(WORK))]={"sha256":sha(raw),
            "maximum_frame_bytes":max(r["bytes"] for r in records),
            "dynamic_unbounded_rows":sum(r["kind"]=="dynamic" for r in records),"rows":records}
    require(len(frames)==len(expected),"incomplete frame inventory")
    require(all(f["dynamic_unbounded_rows"]==0 for f in frames.values()),"unbounded first-party stack record")
    page=mmu_page(config)
    return {"profile":profile,"first_party_units":len(expected),"compile_commands":len(cmds),
            "normalized_command_sha256":sha(json.dumps(cmds).encode()),
            "path_normalized_command_sha256":sha(json.dumps(cmds)
                .replace("-fdebug-prefix-map="+str(WORK)+"=/thm-source",
                         "-fdebug-prefix-map=<WORK>=/thm-source")
                .replace(str(WORK)+"/","<WORK>/").encode()),
            "sdkconfig_sha256":sha(config.encode()),"elf_sha256":sha(data),
            "map_sha256":sha(mapfile.read_bytes()),"resources":resources,
            "modules":modules,"wifi_object":wifi,"network_objects":network_objects,"mbedtls_symbols":crypto,"witness_stack":stack_report(objects[0],WORK),
            "all_first_party_frames":frames,"mmu_page_bytes":page,
            "asset_bytes_verified":bool(assets)}

def measure_packed_image(profile,expected_elf_sha,*,observe_bytes=None):
    # Existing verified ELF is the only input. SDK gen_project_binary invokes
    # elf2image, not a serial/flash target. Never retain or publish the BIN.
    build=MOCK/"build"
    elf=build/"thm_target_mock.elf"
    image=build/"thm_target_mock.bin"
    stamp=build/".bin_timestamp"
    require(not image.exists() and not stamp.exists(),"stale image or timestamp")
    require(sha(elf.read_bytes())==expected_elf_sha,"ELF changed before packaging")
    try:
        print(run("ninja","-C","build","gen_project_binary"),flush=True)
        require(image.is_file() and stamp.is_file(),"missing SDK image output")
        require(sha(elf.read_bytes())==expected_elf_sha,"ELF changed during packaging")
        size=image.stat().st_size
        require(0<size<=MAX_INSPECTION_BYTES,"image evidence size limit")
        raw=image.read_bytes()
        require(len(raw)==size,"image length changed")
        structure=inspect_image(raw)
        require(structure.status=="structure_matches" and structure.appended_hash,
                "SDK generated image structure: "+str(structure))
        # ESP-IDF pinned generator passes --elf-sha256-offset 0xb0.
        # Check application descriptor magic and exact full ELF digest, not
        # merely matching the size or trusting a stale generated filename.
        require(raw[32:36]==bytes.fromhex("3254cdab"),"application descriptor magic")
        require(raw[0xb0:0xd0].hex()==expected_elf_sha,"embedded ELF digest mismatch")
        if observe_bytes is not None:
            observe_bytes(raw)
        return {"profile":profile,"image_bytes":size,"image_sha256":sha(raw),
                "elf_sha256":expected_elf_sha,"segments":structure.segments,
                "appended_hash_verified":True,"embedded_elf_sha256_verified":True}
    finally:
        # Remove both SDK products so every profile must generate anew.
        image.unlink(missing_ok=True)
        stamp.unlink(missing_ok=True)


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
    gzip=encode(historical_web_bytes())
    result=[]
    packed=[]
    for p in PROFILES:
        print(run("idf.py","-B","build","-DIDF_TARGET=esp32c3",f"-DTHM_WEB_RETAIN={p}","reconfigure"),flush=True)
        print(run("ninja","-C","build","thm_target_mock.elf"),flush=True)
        observed=inspect(p,expected,marked,generated,sdk,gzip)
        if result:audit_mbedtls_match(result[0]["mbedtls_symbols"],observed["mbedtls_symbols"])
        result.append(observed)
        packed.append(measure_packed_image(p,observed["elf_sha256"]))
        require(inventory()==after,"source drift")
    packed_budget=compare_packed_images(packed,result)
    print("THERMION_COMBINED_PACKED_BUDGET "+json.dumps(packed_budget,sort_keys=True),flush=True)
    require(not packed_budget["regressions"],"packed mock image regression")
    a,b,c,d,m,w,t,u,v=result
    for key in ("normalized_command_sha256","sdkconfig_sha256","modules","wifi_object","network_objects","mmu_page_bytes"):
        require(all(p[key]==a[key] for p in result),"profile drift: "+key)
    require(all(p["first_party_units"]==41 for p in result),"first-party inventory")
    for source in NETWORK_OWNERS:
        key=str(source.relative_to(WORK))
        require(all(p["all_first_party_frames"][key]==a["all_first_party_frames"][key] for p in result),
                "network frame drift: "+key)
    budget=verify_resource_budget(result)
    functions=verify_function_budget(result)
    layout=compare_layout(a["resources"],b["resources"],a["mmu_page_bytes"])
    print("THERMION_COMBINED_PACKED_IMAGES "+json.dumps({
        "scope":"DISPOSABLE_SDK_GENERATED_NON_ACTUATING_MOCK_APP_IMAGES_ONLY",
        "profiles":packed,"delta_bytes":packed[-1]["image_bytes"]-packed[0]["image_bytes"],
        "sdk_commit":PINNED_LAYOUT["sdk_commit"],"actual_mock_app_bin_measured":True,
        "full_flash_dump_measured":False,"product_image_measured":False,
        "runtime_measured":False,"physical_operation_authorized":False,
        "artifacts_retained":False},sort_keys=True),flush=True)
    keys=("allocated_file_backed_section_bytes","allocated_nobits_section_bytes","load_file_bytes_unique")
    print("THERMION_COMBINED_LINK "+json.dumps({
        "scope":"UNAVAILABLE_FOUNDATION_FAKE_WEB_ALL_NETWORK_MOCK_OWNERS_NINE_PROFILE_LINK_ONLY",
        "network_owner_inventory":sorted(str(x.relative_to(WORK)) for x in NETWORK_OWNERS),
        "resource_regression_budget":budget,
        "function_regression_budget":functions,
        "source_inventory_before":before,"disposable_source_inventory":after,
        "baseline":a,"combined":b,"wifi_combined":c,"http_combined":d,"mqtt_combined":m,"websocket_combined":w,"tls_combined":t,"auth_combined":u,"api_combined":v,"layout_attribution":layout,
        "api_layout_attribution":compare_layout(u["resources"],v["resources"],a["mmu_page_bytes"]),
        "api_delta_from_auth":{k:v["resources"][k]-u["resources"][k] for k in keys},
        "all_network_and_web_delta":{k:v["resources"][k]-a["resources"][k] for k in keys},
        "tls_layout_attribution":compare_layout(w["resources"],t["resources"],a["mmu_page_bytes"]),
        "auth_layout_attribution":compare_layout(t["resources"],u["resources"],a["mmu_page_bytes"]),
        "tls_delta_from_websocket":{k:t["resources"][k]-w["resources"][k] for k in keys},
        "auth_delta_from_tls":{k:u["resources"][k]-t["resources"][k] for k in keys},
        "mqtt_layout_attribution":compare_layout(d["resources"],m["resources"],a["mmu_page_bytes"]),
        "websocket_layout_attribution":compare_layout(m["resources"],w["resources"],a["mmu_page_bytes"]),
        "mqtt_delta_from_http":{k:m["resources"][k]-d["resources"][k] for k in keys},
        "websocket_delta_from_mqtt":{k:w["resources"][k]-m["resources"][k] for k in keys},
        "http_layout_attribution":compare_layout(c["resources"],d["resources"],a["mmu_page_bytes"]),
        "http_delta_from_wifi":{k:d["resources"][k]-c["resources"][k] for k in keys},
        "http_delta_from_baseline":{k:d["resources"][k]-a["resources"][k] for k in keys},
        "wifi_layout_attribution":compare_layout(b["resources"],c["resources"],a["mmu_page_bytes"]),
        "wifi_delta_from_web":{k:c["resources"][k]-b["resources"][k] for k in keys},
        "wifi_delta_from_baseline":{k:c["resources"][k]-a["resources"][k] for k in keys},
        "delta":{k:b["resources"][k]-a["resources"][k] for k in keys},
        "actual_flash_image_measured":False,"runtime_measured":False,
        "network_provider_qualified":False,"physical_operation_authorized":False
    },sort_keys=True),flush=True)

if __name__=="__main__":
    if sys.argv[1:]==["--selftest"]: selftest()
    else: main()
