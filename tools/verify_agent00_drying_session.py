#!/usr/bin/env python3
"""Selected drying session anchors; no firmware execution."""
import argparse,hashlib,json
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
    e=json.loads((ROOT/"research/drying-session-lifetime-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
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
    def material(l,a):
        h=read(l,2); w=read(a)
        if h&3==3:
            u=read(l)
            assert u&127==0x37
            upper=u&0xfffff000; rd=u>>7&31
        else:
            assert h&3==1 and h>>13==3
            upper=sx((h>>2&31)|((h>>12&1)<<5),6)<<12; rd=h>>7&31
        assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==rd and (w>>7&31)==rd
        return (upper+sx(w>>20,12))&0xffffffff
    def mem(site,store,off,width,reg=None):
        w=read(site)
        if store:
            return w&127==0x23 and (w>>12&7)==width and sx((w>>25<<5)|(w>>7&31),12)==off and (reg is None or (w>>20&31)==reg)
        return w&127==3 and (w>>12&7)==width and sx(w>>20,12)==off and (reg is None or (w>>7&31)==reg)
    def cli(site):
        h=read(site,2)
        assert h&3==1 and h>>13==2
        return sx((h>>2&31)|((h>>12&1)<<5),6)
    def branch(site,fn,rs,rt):
        w=read(site)
        return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==rs and (w>>20&31)==rt
    def regop(site,fn,funct,rd,rs,rt):
        w=read(site)
        return w&127==0x33 and (w>>12&7)==fn and w>>25==funct and (w>>7&31)==rd and (w>>15&31)==rs and (w>>20&31)==rt
    c,s,l,r=[e[k] for k in ("clock","start","loop","reporting")]
    checks={
      "duration_seconds":edge(s["parser_seconds_call"])==s["direct_seconds_entry"] and mem(s["direct_seconds_store"],True,-800,2,10),
      "duration_hours":material(s["hours_upper"],s["hours_lower"])==s["hours_factor"] and regop(s["hours_multiply"],0,1,10,10,15) and mem(s["hours_store"],True,-800,2,10),
      "baseline_writers":edge(s["parser_time_call"])==edge(s["mode_enable_time_call"])==c["timer_target"] and edge(s["parser_baseline_call"])==s["baseline_entry"] and all(mem(a,True,off,2,reg) for a,off,reg in zip(s["baseline_stores"]+s["mode_baseline_stores"],[-808,-804]*2,[10,11]*2)),
      "mode_admission":branch(l["mode_branch"],0,15,14) and mem(l["mode_enable_load"],False,6,4,15) and cli(s["mode_literal"])==3 and mem(s["active_store"],True,-794,0,12),
      "clock_and_baseline":edge(l["time_call"])==c["timer_target"] and all(mem(a,False,off,2) for a,off in zip(l["baseline_reads"],[-808,-804])) and all(mem(a,True,off,2) for a,off in zip(l["zero_baseline_stores"],[-808,-804])),
      "elapsed_subtraction":all(regop(a,*v) for a,v in zip(l["difference_sites"],[(0,32,10,14,10),(3,0,13,14,10),(0,32,15,16,15),(0,32,11,15,13)])),
      "seconds_gate":material(l["threshold_upper"],l["threshold_lower"])==l["threshold_us_minus_one"] and branch(l["threshold_branch"],7,15,10) and material(l["division_upper"],l["division_lower"])==c["seconds_divisor"] and edge(l["division_call"])==c["division_target"],
      "decrement_rebase":mem(l["remaining_load"],False,-800,2,15) and regop(l["remaining_sub"],0,32,10,15,10) and mem(l["remaining_store"],True,-800,2,10) and all(mem(a,True,off,2,reg) for a,off,reg in zip(l["baseline_update"],[-808,-804],[14,16])),
      "completion_order":branch(l["positive_branch"],4,0,10) and mem(l["clamp_store"],True,-800,2,0) and edge(l["completion_call"])==l["completion_target"] and mem(l["clear_active"],True,-794,0,0) and mem(l["clear_enable"],True,6,0,0) and all(mem(a,True,off,0,0) for a,off in zip(l["clear_policy"],[-793,-792])) and edge(l["notification_call"])==l["notification_target"],
      "reporting_state":cli(r["completion_arg"])==r["completion_value"] and edge(r["completion_tail"])==r["state_wrapper"] and mem(r["state_store"],True,-624,2,10) and edge(r["event_call"])==r["event_target"] and branch(r["state_compare"],1,15,8) and mem(r["state_clear"],True,-624,2,0),
      "reporting_labels":all(get(r[k+"_address"],len(r[k])+1)==r[k].encode()+b"\0" for k in ("event_string","domain_string")),
      "projection_notification":edge(r["projection_call"])==r["remaining_getter"] and mem(r["remaining_getter_load"],False,-800,2,10) and branch(r["projection_state_compare"],1,25,15) and cli(r["projection_zero"])==0 and cli(r["notification_mask_site"])==r["notification_mask"],
    }
    for name,ok in checks.items():
        assert ok,name
        print("PASS",name)
    print("PASS 12/12 drying session lifetime anchors")
if __name__=="__main__":
    main()
