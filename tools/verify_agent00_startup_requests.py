#!/usr/bin/env python3
"""Host-only startup range and prior request-containment checks."""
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
    e=json.loads((ROOT/"research/startup-request-initialization-evidence.json").read_text())
    ctl=json.loads((ROOT/"research/thermal-control-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]==ctl["upstream"]
    assert len(m["images"])==len(e["images"])==6
    for row,x in zip(m["images"],e["images"]):
        assert row["version"]==x["version"] and row["git_blob"]==x["blob"]
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"]
        assert int.from_bytes(data[4:8],"little")==int(x["entry"],16)==int(row["entry"],16)
        segs=list(segments(data))
        def read(site,n):
            a=int(site,16) if isinstance(site,str) else site
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return int.from_bytes(c[o:o+n],"little")
        def lui_add(l,a,rd):
            u,w=read(l,4),read(a,4)
            assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0
            assert (u>>7&31)==(w>>15&31) and (w>>7&31)==rd
            return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
        def target(site):
            a=int(site,16)
            u,w=read(a-4,4),read(a,4)
            assert u&127==0x17 and w&127==0x67 and (u>>7&31)==(w>>15&31)
            return hex((a-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
        def ranges(a):
            start=lui_add(a["start_lui"],a["start_addi"],10)
            end=lui_add(a["end_lui"],a["end_addi"],15)
            assert lui_add(a["start_lui"],a["size_start_addi"],12)==start
            sub=read(a["size_sub"],4)
            assert sub&127==0x33 and sub>>25==32 and (sub>>12&7)==0 and (sub>>7&31)==12 and (sub>>15&31)==15 and (sub>>20&31)==12
            zero=read(a["zero_arg"],2)
            assert zero&3==1 and zero>>13==2 and (zero>>7&31)==11 and sx((zero>>2&31)|((zero>>12&1)<<5),6)==0
            assert target(a["call"])==a["target"]=="0x40000354"
            return start,end
        a=x["anchors"]
        start,end=ranges(a)
        assert (start,end)==(int(x["bss_start"],16),int(x["bss_end_exclusive"],16))
        assert end-start==x["bytes"] and start<end
        assert target(a["reset_call"])==a["reset_target"]
        dram_end=max(b+len(c) for b,c in segs if 0x3fc80000<=b<0x3fce0000)
        assert dram_end==int(x["last_dram_segment_end"],16) and start-dram_end==x["gap_bytes"]
        req=next(y for y in ctl["images"] if y["version"]==x["version"])["requests"]
        assert [y["ram"] for y in req]==x["requests"]
        assert x["requests_inside"] and all(start<=int(y,16)<end for y in x["requests"])
        print("PASS",x["version"],"startup range and prior request containment")
        if x["version"]=="04.00.00.02":
            rtc=e["new_04"]["rtc"]
            lo,hi=ranges(rtc)
            assert lo==hi==int(rtc["start"],16)==int(rtc["end_exclusive"],16) and rtc["bytes"]==0
            w=read(rtc["branch"],4)
            imm=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            assert w&127==0x63 and (w>>12&7)==0 and hex(int(rtc["branch"],16)+sx(imm,13))==rtc["skip_target"]
            h=read(rtc["reset_code_literal"],2)
            assert h&3==1 and h>>13==2 and sx((h>>2&31)|((h>>12&1)<<5),6)==rtc["deep_sleep_code"]
            assert all(start<=int(y["address"],16) and int(y["address"],16)+y["bytes"]<=end for y in e["new_04"]["additional_objects"])
            print("PASS 04.x RTC zero-span and additional object containment")
    print("PASS 6/6 startup request initialization checks")
if __name__=="__main__":
    main()
