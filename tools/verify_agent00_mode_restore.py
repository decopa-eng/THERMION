#!/usr/bin/env python3
"""Selected mode-record restore and logical work-gate anchors; no firmware execution."""
import argparse, hashlib, json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/mode-restore-rearm-evidence.json").read_text())
    boot=json.loads((ROOT/"research/startup-request-initialization-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]==boot["source_commit"]
    count=0
    for x in e["legacy"]+[e["new_04"]]:
        row=next(y for y in m["images"] if y["version"]==x["version"])
        s=next(y for y in boot["images"] if y["version"]==x["version"])
        data=(args.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"]
        segs=list(segments(data))
        def read(a,n=4):
            a=int(a,16) if isinstance(a,str) else a
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return int.from_bytes(c[o:o+n],"little")
        def literal(a,rd):
            h=read(a,2)
            if h&3!=3:
                assert h&3==1 and h>>13==2 and (h>>7&31)==rd
                return sx((h>>2&31)|((h>>12&1)<<5),6)
            w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
            return sx(w>>20,12)
        def material(l,a,base,rd):
            u,w=read(l),read(a)
            assert u&127==0x37 and (u>>7&31)==base and w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==base and (w>>7&31)==rd
            return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
        def mem(a,store,off,fn,reg,base):
            w=read(a)
            if (w>>15&31)!=base:return False
            if store:return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
            return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
        def edge(a):
            a=int(a,16); h=read(a,2)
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
        def cb(a,fn,rs,target=None):
            h=read(a,2); j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==fn and 8+(h>>7&7)==rs and (target is None or int(a,16)+sx(j,9)==int(target,16))
        def beq(a,rs,rt,target=None):
            w=read(a); j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return w&127==0x63 and (w>>12&7)==0 and (w>>15&31)==rs and (w>>20&31)==rt and (target is None or int(a,16)+sx(j,13)==int(target,16))
        def mv(a,rd,rs):
            return read(a,2)==(0x8002|(rd<<7)|(rs<<2))
        addr=int(x["record"],16)
        checks={"bss_containment":int(s["bss_start"],16)<=addr and addr+x["length"]<=int(s["bss_end_exclusive"],16)}
        if x["version"]!="04.00.00.02":
            checks.update({
                "read_write_live_record":material(x["read_pointer_upper"],x["read_pointer_lower"],8,11)==addr and material(x["write_pointer_upper"],x["write_pointer_lower"],11,11)==addr and literal(int(x["read"],16)-18,12)==x["length"] and literal(int(x["deferred_write"],16)-18,12)==x["length"] and edge(x["read"])==x["read_target"] and edge(x["deferred_write"])==x["write_target"],
                "precheck_derived_fields":mv(x["status_save"],9,10) and mem(x["temp_load"],False,x["temp_offset"],4,14,8) and mem(x["temp_store"],True,x["temp_gp"],2,14,3) and mem(x["hours_load"],False,x["hours_offset"],4,10,8) and mem(x["hours_store"],True,x["hours_gp"],2,10,3) and edge(x["duration_call"])==x["duration_target"] and cb(x["status_branch"],7,9),
                "work_gate":read(x["gate_upper"])&0xfffff000==int(x["page"],16) and read(x["gate_upper"])&127==0x37 and (read(x["gate_upper"])>>7&31)==15 and mem(x["gate_read"],False,x["offset"],4,15,15) and (cb(x["gate_branch"],6,15,x["gate_target"]) if x["gate_encoding"]=="compressed" else beq(x["gate_branch"],15,0,x["gate_target"]))
            })
            z=x["extra_ordinal_store"]
            if z: assert literal(z["literal"],14)==3 and mem(z["store"],True,-1983,0,14,3)
        else:
            checks.update({
                "restore_normalization":material(x["read_pointer_upper"],x["read_pointer_lower"],19,11)==addr and edge(x["read"])==x["read_target"] and mv(x["read_status_save"],20,10) and mem(x["dry_clear"],True,6,0,0,19) and edge(x["profile_call"])==x["profile_target"] and edge(x["ordinal_call"])==x["ordinal_target"] and mem(x["ordinal_store"],True,-1612,0,10,3) and mem(x["derived_store"],True,-662,0,15,14) and beq(x["status_branch"],20,0),
                "copy_normalization":material(x["copy_source_upper"],x["copy_source_lower"],11,11)==addr and literal(x["copy_length"],12)==x["length"] and edge(x["copy_call"])==x["copy_target"] and mem(x["copy_dry_clear"],True,18,0,0,2) and edge(x["write_call"])==x["write_target"],
                "enable_field_distinction":all(mem(z,False,-1468+o,4,10,15) for z,o in zip(x["enable_reads"],x["enable_offsets"])) and mem(x["default_enable_clears"][0],True,4,1,0,8) and mem(x["default_enable_clears"][1],True,6,0,0,8)
            })
        for k,v in checks.items():
            assert v,(x["version"],k)
            count+=1
        print("PASS",x["version"],"four selected mode restore groups")
    assert count==24
    print("PASS 24/24 mode restore and re-arm static groups")
if __name__=="__main__":
    main()
