#!/usr/bin/env python3
"""Independent SDK configuration experiment only. No app_main, device or final link."""
import hashlib,json,pathlib,subprocess
P=pathlib.Path
root=P.cwd()
common={"CONFIG_LIBC_PICOLIBC":"y","CONFIG_COMPILER_OPTIMIZATION_SIZE":"y"}
buffer={"CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM":"6","CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM":"12","CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM":"12","CONFIG_LWIP_TCP_SND_BUF_DEFAULT":"2880","CONFIG_LWIP_TCP_WND_DEFAULT":"2880"}
iram={"CONFIG_ESP_WIFI_IRAM_OPT":"n","CONFIG_ESP_WIFI_RX_IRAM_OPT":"n"}
profiles={"base":{},"bounded":buffer,"static_tx":{"CONFIG_ESP_WIFI_STATIC_TX_BUFFER":"y","CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM":"16"},"iram_off":iram,"combined":{**buffer,**iram}}
def parse(path):
    vals={}
    for line in path.read_text().splitlines():
        if line.startswith("CONFIG_") and "=" in line:
            k,v=line.split("=",1);vals[k]=v
        elif line.startswith("# CONFIG_") and line.endswith(" is not set"):
            vals[line[2:-11]]="n"
    return vals
rows=[]
for name,change in profiles.items():
    work=root/name; (work/"main").mkdir(parents=True)
    (work/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(thm_r038_research)\n")
    (work/"main/CMakeLists.txt").write_text('idf_component_register(SRCS "probe.cpp" INCLUDE_DIRS "." REQUIRES esp_wifi lwip)\n')
    (work/"main/probe.cpp").write_text('// Configuration witness only; no application entry point.\n#include "sdkconfig.h"\n')
    (work/"sdkconfig.defaults").write_text("".join(f"{k}={v}\n" for k,v in {**common,**change}.items()))
    subprocess.run(["idf.py","-DIDF_TARGET=esp32c3","reconfigure"],cwd=work,check=True)
    cfg=work/"sdkconfig";v=parse(cfg)
    for k,x in {**common,**change}.items():
        assert v.get(k)==x,(name,k,x,v.get(k))
    assert not (work/"build/thm_r038_research.elf").exists()
    assert not (work/"build/thm_r038_research.bin").exists()
    rows.append(dict(name=name,requested=change,sha256=hashlib.sha256(cfg.read_bytes()).hexdigest(),config=v))
    print("PROFILE_COMPLETE="+name,flush=True)
base=rows[0]["config"]
keys=("CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM","CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM","CONFIG_ESP_WIFI_TX_BUFFER_TYPE","CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM","CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM","CONFIG_ESP_WIFI_RX_BA_WIN","CONFIG_ESP_WIFI_TX_BA_WIN","CONFIG_ESP_WIFI_AMPDU_RX_ENABLED","CONFIG_ESP_WIFI_AMPDU_TX_ENABLED","CONFIG_ESP_WIFI_IRAM_OPT","CONFIG_ESP_WIFI_RX_IRAM_OPT","CONFIG_LWIP_IRAM_OPTIMIZATION","CONFIG_LWIP_TCP_SND_BUF_DEFAULT","CONFIG_LWIP_TCP_WND_DEFAULT","CONFIG_LWIP_TCP_RECVMBOX_SIZE","CONFIG_LWIP_MAX_SOCKETS","CONFIG_LWIP_TCP_MSS","CONFIG_ESP_WIFI_ENABLE_WPA3_SAE","CONFIG_ESP_WIFI_MBEDTLS_CRYPTO")
for r in rows:
    c=r.pop("config")
    r["selected"]={k:c.get(k) for k in keys}
    r["delta_from_base"]={k:[base.get(k),c.get(k)] for k in sorted(base.keys()|c.keys()) if base.get(k)!=c.get(k)}
    security={k:v for k,v in base.items() if any(s in k for s in ("WPA","PMF","SAE","MBEDTLS","TLS","SECURE","FLASH_ENCRYPT"))}
    assert all(c.get(k)==v for k,v in security.items()),(r["name"],"security configuration changed")
print("BEGIN_R038_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R038_JSON")
print("R038_CONFIG_ONLY_PASS")
