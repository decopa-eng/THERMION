#!/usr/bin/env python3
"""Host-only metadata verification across official versions."""
import argparse
import hashlib
import json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):
    return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/nvs-cross-version-migration-evidence.json").read_text())
    prev=json.loads((ROOT/"research/nvs-schema-deferred-write-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]==prev["source_commit"]
    groups=0
    markers=[]
    for x in e["legacy"]+[e["new_04"]]:
        row=next(y for y in m["images"] if y["version"]==x["version"])
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"] and x["blob"]==row["git_blob"]
        segs=list(segments(data))
        def get(site,n):
            a=int(site,16) if isinstance(site,str) else site
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return c[o:o+n]
        def read(site,n=4):
            return int.from_bytes(get(site,n),"little")
        def addr(l,a,rd):
            u,w=read(l),read(a)
            assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31) and (w>>7&31)==rd
            return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
        def literal(site,rd):
            h=read(site,2)
            if h&3==3:
                w=read(site)
                assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
                return sx(w>>20,12)
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        def jal(site):
            w=read(site)
            assert w&127==0x6f
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((site+sx(j,21))&0xffffffff)
        k=x["marker"]
        value=int(k["expected"],16)
        # Legacy compare register x15; 04.x materialization may use another register.
        rd=read(k["compare_addi"])>>7&31
        assert addr(k["compare_lui"],k["compare_addi"],rd)==value
        w=read(k["branch"])
        j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        assert w&127==0x63 and (w>>12&7)==0 and hex(int(k["branch"],16)+sx(j,13))==k["match_target"]
        markers.append(value)
        if "read_wrapper" in x:
            assert addr(k["default_lui"],k["default_addi"],15)==value
            assert read(int(x["records"][0]["read"],16)+4,2)==0x4732
            for rec in x["records"]:
                assert get(rec["key_address"],len(rec["key"])+1)==rec["key"].encode()+b"\0"
                for kind in ("read","default_write","deferred_write"):
                    a=int(rec[kind],16)
                    target=x["read_wrapper"] if kind=="read" else x["write_wrapper"]
                    assert jal(a)==target
                    assert addr(a-8,a-4,10)==int(rec["key_address"],16)
                    delta=12 if rec["key"]=="sign" else 18 if rec["bytes"]<=31 else 20
                    assert literal(a-delta,12)==rec["bytes"]
                groups+=1
            print("PASS",x["version"],len(x["records"]),"legacy record groups and marker")
        else:
            assert x["records"]==[{"key":y["key"],"bytes":y["bytes"]} for y in prev["keys"]]
            print("PASS 04.x schema cross-link and marker")
        assert sum(y["bytes"] for y in x["records"])==x["selected_payload_bytes"]
    assert groups==40 and len(markers)==len(set(markers))==6
    assert sum(a!=b for a in markers for b in markers)==30
    print("PASS 40/40 legacy NVS record groups")
    print("PASS 6/6 cross-version marker groups")
if __name__=="__main__":
    main()
