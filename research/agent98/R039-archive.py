#!/usr/bin/env python3
"""R039: read-only inventory of shipped ESP32-C3 Wi-Fi archives. No linking or execution."""
import hashlib,json,os,pathlib,re,subprocess
P=pathlib.Path
lib=P(os.environ["IDF_PATH"])/"components/esp_wifi/lib/esp32c3"
prefixes=(".wifi0iram",".wifirxiram",".wifislpiram",".wifiorslpiram",".wifislprxiram",".wifiextrairam",".rodata_wlog_error",".rodata_wlog_warning",".rodata_wlog_info",".rodata_wlog_debug",".rodata_wlog_verbose")
def call(*args): return subprocess.check_output([str(a) for a in args],text=True)
rows=[]
for name in ("libpp.a","libnet80211.a"):
    p=lib/name
    members=call("riscv32-esp-elf-ar","t",p).splitlines()
    dump=call("riscv32-esp-elf-readelf","-SW",p)
    sections={k:dict(bytes=0,count=0,exec_bytes=0) for k in prefixes}
    groups={}; current=None; file_count=0
    for line in dump.splitlines():
        if line.startswith("File: "):
            current=line.rsplit("(",1)[-1].rstrip(")")
            file_count+=1
            continue
        m=re.match(r"^\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\S+)",line)
        if not m: continue
        idx,sec,typ,addr,off,size,es,flags=m.groups()
        if int(idx)==0:continue
        # Match linker ldgen '+' semantics: exact prefix or dot-suffixed subsection.
        matches=[k for k in prefixes if sec==k or sec.startswith(k+".")]
        if not matches:continue
        assert len(matches)==1 and current is not None,(sec,current)
        k=matches[0]; sz=int(size,16)
        assert typ=="PROGBITS" and "A" in flags,(sec,typ,flags)
        rec=sections[k];rec["bytes"]+=sz;rec["count"]+=1;rec["exec_bytes"]+=sz if "X" in flags else 0
        bucket=groups.setdefault(current,{})
        bucket[k]=bucket.get(k,0)+sz
    assert file_count==len(members),(name,file_count,len(members))
    for k,v in sections.items():
        assert v["bytes"]==sum(x.get(k,0) for x in groups.values())
        if k.startswith(".wifi"):assert v["bytes"]==v["exec_bytes"],(name,k,v)
        else:assert v["exec_bytes"]==0,(name,k,v)
    rows.append(dict(archive=name,sha256=hashlib.sha256(p.read_bytes()).hexdigest(),archive_bytes=p.stat().st_size,member_count=len(members),headers_observed=file_count,sections=sections,member_section_bytes=groups))
    print("ARCHIVE_COMPLETE="+name,flush=True)
assert sum(r["sections"][".wifi0iram"]["bytes"]+r["sections"][".wifirxiram"]["bytes"] for r in rows)>0
print("BEGIN_R039_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R039_JSON")
print("R039_ARCHIVE_INVENTORY_PASS")
