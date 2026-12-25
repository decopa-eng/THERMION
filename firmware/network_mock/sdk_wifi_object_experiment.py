"""Compile isolated ESP-IDF adapters, boot preparation and ABI probe only.

Separate SDK configuration from the neutral owner baseline. No executed registration,
driver start, link, flash, or runtime. SDK headers are pinned by workflow.
"""
import json
import pathlib
import shlex
import sys
import re
from target_object_experiment import (compile_args, image_inventory, is_configure_probe,
    parse_stack, require, run, sha, validate_elf, write, quote, ROOT, FLAGS)

from sdk_wifi_config_compare import BOUNDED, parse, check_pair, selftest, compare, normalize_command

SDK = ROOT.parent / "sdk_wifi_probe"
WIFI = ROOT / "components/thm_wifi/include"


def build_profile(work, requested):
    require(not work.exists() and work.parent==pathlib.Path("/work"),"not fresh root")
    write(work/"CMakeLists.txt", 'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nidf_build_set_property(MINIMAL_BUILD ON)\nproject(thm_sdk_wifi_probe)\n')
    write(work/"sdkconfig.defaults","CONFIG_LIBC_PICOLIBC=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n"+"".join(f"{k}={v}\n" for k,v in requested.items()))
    write(work/"main/main.cpp",'extern "C" void app_main() {}\n')
    write(work/"main/CMakeLists.txt",'idf_component_register(SRCS "main.cpp" PRIV_REQUIRES wifi_probe)\n')
    probe=work/"components/wifi_probe/abi.cpp"
    write(probe,'#include "sdk_wifi_registration.hpp"\n#include "sdk_wifi_drain_probe.hpp"\n#include "sdk_wifi_stop_probe.hpp"\n#include "sdk_wifi_teardown.hpp"\n#include "sdk_wifi_boot_preparation.hpp"\n#include "sdk_wifi_prepared_session.hpp"\n#include "sdk_wifi_start_probe.hpp"\n#include "sdk_resource_sample.hpp"\nextern "C" { unsigned char thm_sdk_inbox_abi[sizeof(thm::SdkWifiInbox)]{}; unsigned char thm_sdk_registration_abi[sizeof(thm::SdkWifiRegistration)]{}; unsigned char thm_sdk_drain_abi[sizeof(thm::SdkWifiDrainProbe)]{}; unsigned char thm_sdk_stop_abi[sizeof(thm::SdkWifiStopProbe)]{}; unsigned char thm_sdk_teardown_abi[sizeof(thm::SdkWifiTeardown)]{}; unsigned char thm_sdk_boot_abi[sizeof(thm::SdkWifiBootPreparation)]{}; unsigned char thm_sdk_binding_abi[sizeof(thm::SdkWifiPreparedSession)]{}; unsigned char thm_sdk_start_abi[sizeof(thm::SdkWifiStartProbe)]{}; unsigned char thm_sdk_resource_abi[sizeof(thm::ResourceSample)]{}; unsigned char thm_sdk_heap_pair_abi[sizeof(thm::HeapPairSample)]{}; }\n')
    source=SDK/"sdk_wifi_inbox.cpp"
    registration=SDK/"sdk_wifi_registration.cpp"
    drain=SDK/"sdk_wifi_drain_probe.cpp"
    health=SDK/"sdk_wifi_health.cpp"
    stop=SDK/"sdk_wifi_stop_probe.cpp"
    teardown=SDK/"sdk_wifi_teardown.cpp"
    boot=SDK/"sdk_wifi_boot_preparation.cpp"
    binding=SDK/"sdk_wifi_prepared_session.cpp"
    activation=SDK/"sdk_wifi_start_probe.cpp"
    resource=SDK/"sdk_resource_sample.cpp"
    write(work/"components/wifi_probe/CMakeLists.txt",
          "idf_component_register(SRCS "+quote(source)+" "+quote(registration)+" "+quote(drain)+" "+quote(health)+" "+quote(stop)+" "+quote(teardown)+" "+quote(boot)+" "+quote(binding)+" "+quote(activation)+" "+quote(resource)+" \"abi.cpp\" INCLUDE_DIRS "+quote(SDK)+" "+quote(WIFI)+
          " PRIV_REQUIRES esp_wifi esp_event esp_netif freertos lwip heap esp_timer)\n"+
          "target_compile_options(${COMPONENT_LIB} PRIVATE "+FLAGS+")\n")
    run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure",cwd=work)
    build=work/"build"
    config=(work/"sdkconfig").read_text()
    require("CONFIG_LIBC_PICOLIBC=y" in config and 'CONFIG_IDF_TARGET="esp32c3"' in config,"config")
    before=image_inventory(build)
    require(all(is_configure_probe(x) for x in before),"unexpected configure image")
    records={}
    for row in json.loads((build/"compile_commands.json").read_text()):
        cwd=pathlib.Path(row["directory"]).resolve()
        path=(cwd/row["file"]).resolve()
        if path not in {source,registration,drain,health,stop,teardown,boot,binding,activation,resource,probe}:continue
        require(path not in records,"duplicate")
        args,metadata=compile_args(row.get("arguments") or shlex.split(row["command"]),cwd,build)
        std=[a for a in args if a.startswith("-std=")]
        opts=[a for a in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?",a)]
        require(std and std[-1]=="-std=gnu++23" and opts and opts[-1]=="-Os" and "-Werror" in args and "-fstack-usage" in args,"flags")
        require(any("riscv32-esp-elf-g++" in pathlib.Path(a).name for a in args[:3]),"compiler")
        require(sum((cwd/a).resolve()==path for a in args[1:] if not a.startswith("-"))==1,"source")
        obj=(cwd/args[args.index("-o")+1]).resolve()
        require(obj.is_relative_to(build) and not obj.exists(),"object path")
        obj.parent.mkdir(parents=True,exist_ok=True)
        output=run(*args,cwd=cwd)
        require("warning:" not in output.lower(),"warning: "+output)
        validate_elf(run("riscv32-esp-elf-readelf","-h",str(obj)))
        metadata["normalized_command_sha256"]=sha(json.dumps(normalize_command(args,work)).encode())
        records[path]=(obj,metadata)
    require(set(records)=={source,registration,drain,health,stop,teardown,boot,binding,activation,resource,probe},"source inventory")
    require(image_inventory(build)==before,"new linked image")
    obj,meta=records[source]
    fields=run("riscv32-esp-elf-size","-B",str(obj)).splitlines()[-1].split()
    text,data,bss,total=map(int,fields[:4])
    require(text+data+bss==total,"size arithmetic")
    rows=parse_stack(obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    undefined=run("riscv32-esp-elf-nm","-P","-u",str(obj)).splitlines()
    require(not any(re.search(r"\b(?:esp_wifi_|esp_event_handler_|esp_netif_)",x) for x in undefined),"unexpected SDK lifecycle reference")
    symbols=run("riscv32-esp-elf-nm","-P","-S",str(records[probe][0])).splitlines()
    abi=[x.split() for x in symbols if x.startswith("thm_sdk_inbox_abi ")]
    require(len(abi)==1 and len(abi[0])==4 and abi[0][1] in {"B","D"},"ABI symbol")
    registration_obj,registration_meta=records[registration]
    vals=run("riscv32-esp-elf-size","-B",str(registration_obj)).splitlines()[-1].split()
    rt,rd,rb,rs=map(int,vals[:4])
    require(rt+rd+rb==rs,"registration size arithmetic")
    rr=parse_stack(registration_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    imports=run("riscv32-esp-elf-nm","-P","-u",str(registration_obj)).splitlines()
    lifecycle={x.split()[0] for x in imports if re.search(r"\b(?:esp_wifi_|esp_event_handler_|esp_netif_)",x)}
    require(lifecycle=={"esp_event_handler_instance_register","esp_event_handler_instance_unregister"},"unexpected registration lifecycle imports: "+str(lifecycle))
    ra=[x.split() for x in symbols if x.startswith("thm_sdk_registration_abi ")]
    require(len(ra)==1 and len(ra[0])==4 and ra[0][1] in {"B","D"},"registration ABI symbol")
    drain_obj,drain_meta=records[drain]
    dv=run("riscv32-esp-elf-size","-B",str(drain_obj)).splitlines()[-1].split()
    dt,dd,db,ds=map(int,dv[:4])
    require(dt+dd+db==ds,"drain size arithmetic")
    dr=parse_stack(drain_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    di=run("riscv32-esp-elf-nm","-P","-u",str(drain_obj)).splitlines()
    de={x.split()[0] for x in di if re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x)}
    require(de=={"esp_event_handler_instance_register","esp_event_handler_instance_unregister","esp_event_post"},"unexpected drain imports: "+str(de))
    da=[x.split() for x in symbols if x.startswith("thm_sdk_drain_abi ")]
    require(len(da)==1 and len(da[0])==4 and da[0][1] in {"B","D"},"drain ABI symbol")
    health_obj,health_meta=records[health]
    hv=run("riscv32-esp-elf-size","-B",str(health_obj)).splitlines()[-1].split()
    ht,hd,hb,hs=map(int,hv[:4])
    require(ht+hd+hb==hs,"health size arithmetic")
    hr=parse_stack(health_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    hi=run("riscv32-esp-elf-nm","-P","-u",str(health_obj)).splitlines()
    he={x.split()[0] for x in hi if re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x)}
    require(he=={"esp_wifi_sta_get_aid","esp_netif_is_netif_up","esp_netif_get_ip_info","esp_netif_tcpip_exec","esp_netif_get_netif_impl"},"unexpected health imports: "+str(he))
    require(any(x.split()[0]=="netif_get_by_index" for x in hi),"missing exact lwIP membership lookup")
    stop_obj,stop_meta=records[stop]
    sv=run("riscv32-esp-elf-size","-B",str(stop_obj)).splitlines()[-1].split()
    st,sd,sb,ss=map(int,sv[:4])
    require(st+sd+sb==ss,"stop size arithmetic")
    sr=parse_stack(stop_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    si=run("riscv32-esp-elf-nm","-P","-u",str(stop_obj)).splitlines()
    se={x.split()[0] for x in si if re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x)}
    require(se=={"esp_wifi_get_mode","esp_wifi_stop","esp_netif_is_netif_up","esp_netif_dhcpc_get_status"},"unexpected stop imports: "+str(se))
    sa=[x.split() for x in symbols if x.startswith("thm_sdk_stop_abi ")]
    require(len(sa)==1 and len(sa[0])==4 and sa[0][1] in {"B","D"},"stop ABI symbol")
    teardown_obj,teardown_meta=records[teardown]
    tv=run("riscv32-esp-elf-size","-B",str(teardown_obj)).splitlines()[-1].split()
    tt,td,tb,ts=map(int,tv[:4])
    require(tt+td+tb==ts,"teardown size arithmetic")
    tr=parse_stack(teardown_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    ti=run("riscv32-esp-elf-nm","-P","-u",str(teardown_obj)).splitlines()
    require(not any(re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x) for x in ti),"direct SDK lifecycle import in coordinator")
    ta=[x.split() for x in symbols if x.startswith("thm_sdk_teardown_abi ")]
    require(len(ta)==1 and len(ta[0])==4 and ta[0][1] in {"B","D"},"teardown ABI symbol")
    boot_obj,boot_meta=records[boot]
    bv=run("riscv32-esp-elf-size","-B",str(boot_obj)).splitlines()[-1].split()
    bt,bd,bb,bs=map(int,bv[:4])
    require(bt+bd+bb==bs,"boot size arithmetic")
    br=parse_stack(boot_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    bi=run("riscv32-esp-elf-nm","-P","-u",str(boot_obj)).splitlines()
    be={x.split()[0] for x in bi if re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x)}
    require(be=={"esp_netif_init","esp_event_loop_create_default","esp_wifi_init","esp_wifi_set_storage","esp_wifi_set_mode",
                "esp_netif_new","esp_netif_attach_wifi_station","esp_wifi_set_default_wifi_sta_handlers"},"unexpected boot imports: "+str(be))
    ba=[x.split() for x in symbols if x.startswith("thm_sdk_boot_abi ")]
    require(len(ba)==1 and len(ba[0])==4 and ba[0][1] in {"B","D"},"boot ABI symbol")
    binding_obj,binding_meta=records[binding]
    cv=run("riscv32-esp-elf-size","-B",str(binding_obj)).splitlines()[-1].split()
    ct,cd,cb,cs=map(int,cv[:4])
    require(ct+cd+cb==cs,"binding size arithmetic")
    cr=parse_stack(binding_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    ci=run("riscv32-esp-elf-nm","-P","-u",str(binding_obj)).splitlines()
    require(not any(re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x) for x in ci),"direct SDK import in binding")
    ca=[x.split() for x in symbols if x.startswith("thm_sdk_binding_abi ")]
    require(len(ca)==1 and len(ca[0])==4 and ca[0][1] in {"B","D"},"binding ABI symbol")
    activation_obj,activation_meta=records[activation]
    av=run("riscv32-esp-elf-size","-B",str(activation_obj)).splitlines()[-1].split()
    at,ad,ab,ass=map(int,av[:4])
    require(at+ad+ab==ass,"start size arithmetic")
    ar=parse_stack(activation_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    ai=run("riscv32-esp-elf-nm","-P","-u",str(activation_obj)).splitlines()
    ae={x.split()[0] for x in ai if re.search(r"\b(?:esp_wifi_|esp_event_|esp_netif_)",x)}
    require(ae=={"esp_wifi_get_mode","esp_wifi_start"},"unexpected start imports: "+str(ae))
    aa=[x.split() for x in symbols if x.startswith("thm_sdk_start_abi ")]
    require(len(aa)==1 and len(aa[0])==4 and aa[0][1] in {"B","D"},"start ABI symbol")
    resource_obj,resource_meta=records[resource]
    rv=run("riscv32-esp-elf-size","-B",str(resource_obj)).splitlines()[-1].split()
    xt,xd,xb,xs=map(int,rv[:4])
    require(xt+xd+xb==xs,"resource size arithmetic")
    xr=parse_stack(resource_obj.with_suffix(".su").read_text().replace(str(SDK)+"/",""))
    xi=run("riscv32-esp-elf-nm","-P","-u",str(resource_obj)).splitlines()
    # Only the two SDK observation APIs and compiler-generated memory helpers.
    xnames={x.split()[0] for x in xi}
    require({"heap_caps_get_info","esp_timer_get_time"}<=xnames and
            xnames<={"heap_caps_get_info","esp_timer_get_time","memset","memcpy"},"unexpected resource imports: "+str(xnames))
    xa=[x.split() for x in symbols if x.startswith("thm_sdk_resource_abi ")]
    require(len(xa)==1 and len(xa[0])==4 and xa[0][1] in {"B","D"},"resource ABI symbol")
    xp=[x.split() for x in symbols if x.startswith("thm_sdk_heap_pair_abi ")]
    require(len(xp)==1 and len(xp[0])==4 and xp[0][1] in {"B","D"},"heap pair ABI symbol")
    receipt={"scope":"sdk_callback_collector_compile_only",
          "text":text,"data":data,"bss":bss,"abi_bytes":int(abi[0][3],16),
          "stack_rows":len(rows),"max_frame":max(rows,key=lambda x:x["bytes"]),
          "unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in rows),
          "undefined_symbols":undefined,"compiler":run("riscv32-esp-elf-g++","--version").splitlines()[0],
          "sdkconfig_sha256":sha(config.encode()),"source_sha256":sha(source.read_bytes()),
          "metadata":meta,"configure_probes":before,"direct_compile_commands":11,"linked_image":False,
          "resource":{"text":xt,"data":xd,"bss":xb,"abi_bytes":int(xa[0][3],16),"abi_pair_bytes":int(xp[0][3],16),"stack_rows":len(xr),"max_frame":max(xr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in xr),"undefined_symbols":xi,"source_sha256":sha(resource.read_bytes()),"metadata":resource_meta},
          "abi_probe":{"source_sha256":sha(probe.read_bytes()),"metadata":records[probe][1],"symbols":symbols},
          "activation":{"text":at,"data":ad,"bss":ab,"abi_bytes":int(aa[0][3],16),"stack_rows":len(ar),
          "max_frame":max(ar,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in ar),
          "undefined_symbols":ai,"source_sha256":sha(activation.read_bytes()),"metadata":activation_meta},
          "binding":{"text":ct,"data":cd,"bss":cb,"abi_including_teardown_bytes":int(ca[0][3],16),"stack_rows":len(cr),
          "max_frame":max(cr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in cr),
          "undefined_symbols":ci,"source_sha256":sha(binding.read_bytes()),"metadata":binding_meta},
          "boot":{"text":bt,"data":bd,"bss":bb,"abi_bytes":int(ba[0][3],16),"stack_rows":len(br),
          "max_frame":max(br,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in br),
          "undefined_symbols":bi,"source_sha256":sha(boot.read_bytes()),"metadata":boot_meta},
          "teardown":{"text":tt,"data":td,"bss":tb,"abi_including_registration_stop_drain_bytes":int(ta[0][3],16),"stack_rows":len(tr),
          "max_frame":max(tr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in tr),
          "undefined_symbols":ti,"source_sha256":sha(teardown.read_bytes()),"metadata":teardown_meta},
          "stop":{"text":st,"data":sd,"bss":sb,"abi_bytes":int(sa[0][3],16),"stack_rows":len(sr),
          "max_frame":max(sr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in sr),
          "undefined_symbols":si,"source_sha256":sha(stop.read_bytes()),"metadata":stop_meta},
          "health":{"text":ht,"data":hd,"bss":hb,"stack_rows":len(hr),"max_frame":max(hr,key=lambda x:x["bytes"]),
          "unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in hr),"undefined_symbols":hi,
          "source_sha256":sha(health.read_bytes()),"metadata":health_meta},
          "drain":{"text":dt,"data":dd,"bss":db,"abi_bytes":int(da[0][3],16),"stack_rows":len(dr),
          "max_frame":max(dr,key=lambda x:x["bytes"]),"unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in dr),
          "undefined_symbols":di,"source_sha256":sha(drain.read_bytes()),"metadata":drain_meta},
          "registration":{"text":rt,"data":rd,"bss":rb,"abi_including_inbox_bytes":int(ra[0][3],16),
          "stack_rows":len(rr),"max_frame":max(rr,key=lambda x:x["bytes"]),
          "unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in rr),
          "undefined_symbols":imports,"source_sha256":sha(registration.read_bytes()),"metadata":registration_meta}}
    return parse(config),receipt


if __name__=="__main__":
    count=selftest()
    work=pathlib.Path(sys.argv[1]).resolve()
    base,baseline=build_profile(work,{})
    print("THERMION_SDK_WIFI_OBJECT "+json.dumps(baseline,sort_keys=True),flush=True)
    candidate,limited=build_profile(work.with_name(work.name+"_bounded"),BOUNDED)
    print("THERMION_SDK_WIFI_BOUNDED_OBJECT "+json.dumps(limited,sort_keys=True),flush=True)
    print("THERMION_SDK_WIFI_CONFIG_COMPARE "+json.dumps(compare(base,candidate,baseline,limited,count),sort_keys=True),flush=True)
