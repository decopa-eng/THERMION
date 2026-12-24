#!/usr/bin/env python3
"""Selected material and cancellation anchors; no firmware execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/drying-material-cancellation-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
    segs=list(segments(data))
    def get(a,n):
        a=int(a,16) if isinstance(a,str) else a
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return c[o:o+n]
    def read(a,n=4): return int.from_bytes(get(a,n),"little")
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
    def literal(a,rd):
        h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
        return sx(w>>20,12)
    def imm(a,rd,rs):
        w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>7&31)==rd and (w>>15&31)==rs
        return sx(w>>20,12)
    def material(l,a):
        h=read(l,2)
        if h&3==3:
            w=read(l); assert w&127==0x37
            upper=w&0xfffff000; rd=w>>7&31
        else:
            assert h&3==1 and h>>13==3
            upper=sx((h>>2&31)|((h>>12&1)<<5),6)<<12; rd=h>>7&31
        return (upper+imm(a,rd,rd))&0xffffffff
    def mem(a,store,off,fn,reg,base=None):
        w=read(a)
        if base is not None and (w>>15&31)!=base: return False
        if store: return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
        return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
    def op(a,fn,funct,rd,rs,rt):
        w=read(a); return w&127==0x33 and (w>>12&7)==fn and w>>25==funct and (w>>7&31)==rd and (w>>15&31)==rs and (w>>20&31)==rt
    def cb(a,fn,rs,target):
        h=read(a,2)
        j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==fn and 8+(h>>7&7)==rs and int(a,16)+sx(j,9)==int(target,16)
    q,s,t=[e[k] for k in ("profile","start","stop")]
    cmp="0x4000036c"
    checks={
      "public_labels":all(get(a,len(k)+1)==k.encode()+b"\0" for k,a in e["labels"]),
      "ordinal_mapping":edge(q["petg_compare"])==edge(q["custom_compare"])==cmp and literal(q["petg_literal"],15)==2 and literal(q["custom_literal"],15)==3 and literal(q["fallback_literal"],15)==1 and cb("0x42008e02",6,10,"0x42008e1e") and cb("0x42008e1a",6,10,"0x42008e1e"),
      "preset_custom":edge(q["custom_compare_preset"])==cmp and cb("0x42008e48",7,10,"0x42008e6e") and mem(q["custom_temp_load"],False,15,4,14) and mem(q["custom_hours_load"],False,16,4,10) and mem(q["custom_temp_store"],True,-1644,2,14,3),
      "preset_defaults":edge(q["petg_compare_preset"])==cmp and cb("0x42008e82",7,10,"0x42008e90") and literal(q["petg_temp_literal"],15)==60 and literal(q["pla_temp_literal"],15)==55 and edge(q["pla_copy"])=="0x400003f0" and edge("0x42008eaa")==q["temp_store"] and mem(q["temp_store"],True,-1644,2,15,3) and literal(q["hours_literal"],10)==12 and mem(q["hours_store"],True,-1648,2,10,3) and edge(q["hours_tail"])==q["hours_target"],
      "setter_aliases":all(edge(a)==cmp for a in q["setter_compares"]) and [imm(a,11,r) for a,r in zip(["0x42008eb6","0x42008ece","0x42008f0a","0x42008f1e","0x42008f3a","0x42008f4e"],[9,11,9,11,9,11])]==[-140,-116,-136,-112,-124,-104] and edge(q["setter_copy"])=="0x400003f0" and edge(q["setter_preset"])==q["preset_entry"],
      "external_material":all(edge(a)==cmp for a in s["parser_compares"]) and [imm(a,11,r) for a,r in zip(["0x4200eea2","0x4200eeb6","0x4200eeca"],[23,11,11])]==[-140,-136,-124] and edge(s["material_set"])==q["setter_entry"],
      "rounded_hours":material(s["ceil_add_upper"],s["ceil_add_lower"])==3599 and material(s["ceil_div_upper"],s["ceil_div_lower"])==3600 and read(s["ceil_add"],2)==(0x9002|(15<<7)|(21<<2)) and op(s["ceil_div"],5,1,20,15,14),
      "custom_persistence_intent":edge(s["custom_compare"])==cmp and cb("0x4200ef6e",7,10,"0x4200ef86") and mem(s["custom_temp_store"],True,15,0,22) and mem(s["custom_hours_store"],True,16,0,20) and literal(s["dirty_literal"],10)==8 and edge(s["dirty_call"])=="0x4200a3ce",
      "working_exact_parameters":mem(s["working_temp_store"],True,-1644,2,22,3) and mem(s["working_hours_store"],True,-1648,2,20,3) and edge(s["exact_seconds_call"])==s["exact_seconds_target"] and edge(s["time_call"])=="0x40381710" and edge(s["baseline_call"])=="0x42008da6" and mem(s["requested_temp_store"],True,-596,2,22) and mem(s["requested_seconds_store"],True,-580,2,21),
      "stop_dispatch":imm("0x4200f002",11,11)==1836 and edge(t["command_compare"])==cmp and cb(t["dispatch_branch"],7,10,"0x4200f074") and edge(t["stop_call"])==t["helper"] and edge(t["dirty_call"])=="0x4200a3ce",
      "conditional_disable_reload":edge(t["disable_call"])==t["disable_helper"] and mem(t["selected_mode_load"],False,-1468,2,8) and edge(t["enable_getter_call"])=="0x42008c1c" and cb("0x42008d8e",6,10,"0x42008d9e") and literal(t["disable_literal"],11)==0 and edge(t["disable_tail"])==t["mode_setter"] and mem(t["hours_load"],False,-1648,2,10,3) and edge(t["reload_call"])==q["hours_target"] and edge(t["notify_tail"])=="0x42007ea8",
      "reset_distinction":imm("0x4200f078",11,11)==1848 and edge(t["reset_compare"])==cmp and edge(t["reset_stop"])==t["helper"] and literal(t["reset_mode_enable"],11)==0 and literal(t["reset_mode_literal"],10)==1 and edge(t["reset_mode_set"])==t["mode_setter"] and edge(t["reset_profile_set"])==q["setter_entry"] and edge(t["reset_dirty"])=="0x4200a3ce"
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    print("PASS 12/12 drying material and cancellation groups")
if __name__=="__main__":
    main()
