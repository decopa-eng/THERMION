#!/usr/bin/env python3
"""Read-only selected local action and indicator anchors."""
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
    e=json.loads((ROOT/"research/local-action-indicator-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest()==row["sha256"] and row["git_blob"]==e["blob"] and m["source_commit"]==e["source_commit"]
    segs=list(segments(data))
    def get(site,n):
        a=int(site,16) if isinstance(site,str) else site
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return c[o:o+n]
    def read(site,n=4):
        return int.from_bytes(get(site,n),"little")
    def edge(site):
        a=int(site,16); h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13 in (1,5)
            j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
            return hex((a+sx(j,12))&0xffffffff)
        w=read(a)
        if w&127==0x6f:
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        u=read(a-4)
        assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
        return hex((a-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
    def imm(site,kind=0):
        w=read(site)
        assert w&127==0x13 and (w>>12&7)==kind
        return sx(w>>20,12)
    def cli(site):
        h=read(site,2)
        assert h&3==1 and h>>13==2
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    def addr(l,a):
        u,w=read(l),read(a)
        assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31)
        return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
    def sw(site,off):
        w=read(site)
        return w&127==0x23 and (w>>12&7)==2 and sx((w>>25<<5)|(w>>7&31),12)==off
    a,p,r,i=[e[k] for k in ("action","persistence","record","indicator")]
    checks={
      "action_dispatch":cli(a["dirty_argument"])==cli(a["other_dirty_argument"])==a["dirty_mask"] and edge(a["dirty_call"])==edge(a["other_dirty_call"])==a["dirty_target"] and edge(a["record_call"])==a["record_target"] and edge(a["release_call"])==a["release_target"],
      "marker_key_and_value":addr(p["key_lui"],p["key_addi"])==int(p["key_address"],16) and get(p["key_address"],5)==b"sign\0" and addr(p["marker_lui"],p["marker_addi"])==p["marker_value"] and cli(p["length_literal"])==p["length"] and edge(p["write_call"])==p["write_target"],
      "marker_mismatch":addr(p["startup_marker_lui"],p["startup_marker_addi"])==p["startup_expected_marker"] and p["marker_value"]==p["startup_expected_marker"]+1 and edge(p["startup_mismatch_write"])==edge(p["startup_default_write"])==p["write_target"],
      "dirty_sequence":imm(p["mask16_test"],7)==16 and imm(p["mask32_test"],7)==32 and imm(p["mask64_test"],7)==64 and imm(p["mask32_or"],6)==32 and imm(p["mask64_or"],6)==64 and all(sw(x,-700) for x in (p["mask16_clear"],p["mask32_clear"],p["mask64_clear"],p["mask32_store"],p["mask64_store"])),
      "delay_restart":imm(p["delay_literal"])==p["delay_argument"] and edge(p["delay_call"])==edge(p["delay2_tail"])==p["delay_target"] and edge(p["delay2_call"])==p["delay2_target"] and imm(p["delay2_literal"])==p["delay2_argument"] and edge(p["restart_call"])==p["restart_target"],
      "record_bounds":imm(r["zero_length_literal"])==r["record_bytes"] and edge(r["zero_call"])==r["zero_target"] and imm(r["payload_bound_literal"])==r["payload_bound"] and cli(r["depth_literal"])==r["depth_bound"] and imm(r["stride_literal"])==r["stride"] and addr(r["base_lui"],r["base_addi"])==int(r["base"],16) and r["stride"]*r["depth_bound"]==r["derived_record_span"] and edge(r["copy_call"])==r["copy_target"],
      "record_counters":sw(r["sequence_store"],-880) and sw(r["depth_store"],-876),
      "mode_table":cli(i["bound_literal"])==i["max_mode"] and cli(i["stride_literal"])==i["stride"] and cli(i["fallback_literal"])==i["fallback"] and addr(i["table_lui"],i["table_addi"])==int(i["table"],16) and list(struct.unpack("<12I",get(i["table"],48)))==sum(i["table_rows"],[]),
      "indicator_transitions":all(edge(x)==i["lookup"] for x in i["lookup_calls"]) and all(edge(x)==i["level_wrapper"] for x in i["level_calls"]) and cli(i["previous_level_literal"])==0 and cli(i["current_level_literal"])==1 and edge(i["level_wrapper"])==i["level_target"],
      "separate_gpio21":cli(i["gpio21_separate_pin_literal"])==21 and edge(i["gpio21_separate_call"])==i["level_wrapper"],
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} local action and indicator anchors")
if __name__=="__main__":
    main()
