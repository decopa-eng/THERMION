#!/usr/bin/env python3
"""Verify public target SDK source contracts and independent arithmetic; never build/run OEM firmware."""
import hashlib
import itertools
import json
from pathlib import Path
import re
import urllib.request

ROOT=Path(__file__).resolve().parents[1]
def main():
    e=json.loads((ROOT/"research/task-stack-target-contract-evidence.json").read_text())
    assert e["sdk_commit"]=="051e4c4eb20346e043cdd47bc388fde75ff8af63"
    texts=[]
    for path,expected in e["sources"].items():
        url=f"https://raw.githubusercontent.com/espressif/esp-idf/{e['sdk_commit']}/{path}"
        with urllib.request.urlopen(url,timeout=20) as response:
            raw=response.read(1048577)
        assert len(raw)<=1048576
        assert hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()==expected,path
        texts.append(raw.decode("utf-8"))
    frame,p1,p2,m1,m2,config=texts
    fields=re.findall(r"^STRUCT_FIELD\s*\(long,\s*4,",frame.split("STRUCT_END(RvExcFrame)")[0],re.M)
    checks={
        "frame_fields":len(fields)==37,
        "frame_rounding":"ALIGNUP(0x10, RV_STK_SZ1)" in frame,
        "stack_units":all(re.search(r"portSTACK_TYPE\s+uint8_t",x) for x in (m1,m2)),
        "stack_alignment":all(re.search(r"portBYTE_ALIGNMENT\s+16",x) for x in (m1,m2)),
        "tls_rounding":all("ALIGNUP(16, tls_data_size + tls_bss_size)" in x for x in (p1,p2)),
        "frame_reservation":all("STACKPTR_ALIGN_DOWN(16, uxStackPointer - RV_STK_FRMSZ)" in x for x in (p1,p2)),
        "tls_fit_open":all("TODO: check that TLS area fits the stack" in x for x in (p1,p2)),
        "config_allowances":all(re.search(r"STACK_OVERHEAD_"+k+r"\s+"+str(v)+r"\b",config) for k,v in e["allowances"].items())
    }
    for key,ok in checks.items():
        assert ok,key
    assert len(checks)==e["source_checks"]
    print("PASS 8/8 target SDK source contract groups")
    # The independent model assumes a 2048-byte stack and non-coprocessor frame.
    # Not a minimum safe stack or evidence of physical runtime.
    payload=4*len(fields)
    reservation=(payload+15)//16*16
    assert (payload,reservation)==(148,160)
    count=0
    for offset,tls in itertools.product(range(16),range(32)):
        top=4096+offset+2048-1
        aligned=top//16*16
        tls_aligned=(tls+15)//16*16
        sp=aligned-tls_aligned-reservation
        assert top-sp==(top%16)+tls_aligned+reservation
        assert sp%16==0 and top-sp>=reservation+tls
        assert 0<=tls_aligned-tls<16
        count+=1
    assert count==512
    print("PASS 512/512 abstract stack alignment cases")
    profiles=[]
    for flags in itertools.product((0,1),repeat=4):
        profiles.append(sum(f*v for f,v in zip(flags,e["allowances"].values())))
    assert len(profiles)==16 and min(profiles)==0 and max(profiles)==1916
    print("PASS 16/16 abstract configuration allowance combinations")
if __name__=="__main__":
    main()
