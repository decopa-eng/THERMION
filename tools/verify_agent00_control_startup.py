#!/usr/bin/env python3
"""Host-only startup order and configuration metadata checks."""
import argparse
import hashlib
import json
import struct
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
    e=json.loads((ROOT/"research/control-startup-order-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]
    for x in e["legacy"]+[e["new_04"]]:
        row=next(y for y in m["images"] if y["version"]==x["version"])
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"] and row["git_blob"]==x["blob"]
        segs=list(segments(data))
        def get(site,n):
            a=int(site,16) if isinstance(site,str) else site
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return c[o:o+n]
        def read(site,n):
            return int.from_bytes(get(site,n),"little")
        def edge(site):
            a=int(site,16); h=read(a,2)
            if h&3!=3:
                assert h&3==1
                if h>>13 in (6,7):
                    j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
                    return hex(a+sx(j,9))
                assert h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex(a+sx(j,12))
            w=read(a,4)
            if w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                return hex((a+sx(j,21))&0xffffffff)
            u=read(a-4,4)
            assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
            return hex((a-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
        def address(l,a):
            u,w=read(l,4),read(a,4)
            assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31)
            return hex(((u&0xfffff000)+sx(w>>20,12))&0xffffffff)
        def cli(site,rd):
            h=read(site,2)
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        legacy="calls" in x
        table=x["config_table"] if legacy else x["table"]
        assert address(x["table_lui"],x["table_addi"])==table
        assert list(struct.unpack("<12I",get(table,48)))==sum(e["records"],[])
        assert all(edge(a)==x["config_target"] for a in x["config_calls"])
        if legacy:
            assert address(x["entry_lui"],x["entry_addi"])==x["entry"]
            assert edge(x["registration"])==x["registration_target"]
            assert read(x["entry"],2)==0x1141
            assert all(edge(a["site"])==a["target"] for a in x["calls"])
            assert [int(a["site"],16) for a in x["calls"]]==[int(x["entry"],16)+k for k in (10,14,18)]
        else:
            assert edge(x["event_create"])==x["event_target"]
            assert edge(x["event_failure_branch"])==x["event_success_target"]
            assert edge(x["gpio_init_call"])==x["gpio_init"] and edge(x["gpio_failure_branch"])==x["failure_target"]
            assert edge(x["failure_delete_tail"])==x["delete_target"]
            assert all(edge(a)==x["initial_level_target"] for a in x["initial_level_calls"])
            for a,(pin,level) in zip(x["initial_level_calls"],x["initial_level_args"]):
                i=int(a,16)
                assert cli(i-2,10)==pin and cli(i-4,11)==level
            assert edge(x["input_config_call"])==x["config_target"] and edge(x["service_call"])==x["service_target"] and edge(x["register_call"])==x["register_target"]
            assert edge(x["event_wake"])==x["event_wake_target"] and edge(x["event_wait"])==x["event_wait_target"]
            assert edge(x["temp_create"])==edge(x["app_create"])==x["create_target"]
            assert edge(x["temp_calibration_call"])==x["temp_calibration_target"]
            w=read(x["ready_store"],4)
            assert w&127==0x23 and (w>>12&7)==0 and (w>>20&31)==14
            assert int(x["ready_base"],16)+sx((w>>25<<5)|(w>>7&31),12)==int(x["ready_address"],16)
            assert cli(int(x["ready_store"],16)-2,14)==x["ready_value"]
        print("PASS",x["version"],"selected startup order and GPIO configuration")
    print("PASS 6/6 control startup image groups")
if __name__=="__main__":
    main()
