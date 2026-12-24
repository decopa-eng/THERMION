#!/usr/bin/env python3
"""Selected mode-change and reporting anchors, never execute firmware."""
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
    e=json.loads((ROOT/"research/mode-change-recovery-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
    segs=list(segments(data))
    def get(a,n):
        a=int(a,16) if isinstance(a,str) else a
        c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
        return c[o:o+n]
    def read(a,n=4): return int.from_bytes(get(a,n),"little")
    def literal(a,rd):
        h=read(a,2)
        if h&3!=3:
            assert h&3==1 and h>>13==2 and (h>>7&31)==rd
            return sx((h>>2&31)|((h>>12&1)<<5),6)
        w=read(a); assert w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==0 and (w>>7&31)==rd
        return sx(w>>20,12)
    def branch(a,fn,rs,rt):
        w=read(a)
        return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==rs and (w>>20&31)==rt
    def cb(a,fn,rs,target):
        h=read(a,2)
        j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==fn and 8+(h>>7&7)==rs and int(a,16)+sx(j,9)==int(target,16)
    def mem(a,store,off,fn,reg,base=None):
        w=read(a)
        if base is not None and (w>>15&31)!=base: return False
        if store: return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
        return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
    def material(l,a):
        u,w=read(l),read(a)
        assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31)
        return ((u&0xfffff000)+sx(w>>20,12))&0xffffffff
    edges={}
    for base,code in segs:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000): continue
        i=0; prev=None
        while i+2<=len(code):
            ip=base+i; h=int.from_bytes(code[i:i+2],"little"); n=4 if h&3==3 else 2
            if i+n>len(code): break
            w=int.from_bytes(code[i:i+n],"little"); t=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                t=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                t=ip+sx(j,12)
            if t is not None: edges[hex(ip)]=hex(t&0xffffffff)
            prev=(ip,w,n); i+=n
    s,a,r,f=[e[k] for k in ("setter","start","reporting","fault")]
    checks={
      "bound_and_returns":literal(s["bound_literal"],18)==s["max_mode"] and branch(s["bound_branch"],6,18,10) and literal(s["reject_return_literal"],10)==0 and literal(s["accept_return_literal"],10)==1,
      "guard_rejection":all(mem(z,False,o,4,15,15) for z,o in zip(s["guard_reads"],s["guard_offsets"])) and cb(s["guard_branches"][0],6,15,"0x42008c94") and all(cb(z,7,15,"0x42008c7e") for z in s["guard_branches"][1:]) and edges[s["reject_unlock"]]=="0x4038a9d8",
      "change_comparison":all(mem(z,False,o,4,10,15) for z,o in zip(s["old_enable_reads"],[4,5,6])) and all(branch(z,fn,10,reg) for z,fn,reg in zip(s["change_branches"],[1,1,1,0],[9,8,13,12])),
      "change_publication":all(mem(z,True,o,0,11,10) for z,o in zip(s["change_stores"],[-795,-796])) and all(mem(z,True,o,0,reg,15) for z,o,reg in zip(s["enable_stores"],[4,5,6],[8,13,12])) and mem(s["active_store"],True,-794,0,12,15) and cb(s["change_branch"],7,11,"0x42008d44") and edges[s["wake"]]==s["wake_target"],
      "setter_inventory":sorted(k for k,v in edges.items() if v==s["entry"])==sorted(s["direct_transfers"]),
      "start_return_use":literal(a["enable_literal"],11)==1 and edges[a["setter_call"]]==s["entry"] and cb(a["success_branch"],7,10,"0x4200e26e") and edges[a["failure_notification"]]=="0x42007ea8" and edges[a["timer_call"]]=="0x40381710" and edges[a["baseline_call"]]=="0x42008da6",
      "first_flag_consumer":mem(r["state_store"],True,-816,2,11,23) and branch(r["state_compare"],0,27,15) and mem(r["state_changed_set"],True,-795,0,15,22) and mem(r["flag_a_read"],False,-795,4,15,22) and branch(r["state_one_branch"],1,15,14) and edges[r["idle_call"]]=="0x420150ea" and branch(r["idle_branch"],1,10,0) and mem(r["flag_a_clear"],True,-795,0,0,22) and edges[r["report_call"]]==r["report_target"],
      "second_flag_consumer":mem(r["flag_b_read"],False,-796,4,10,15) and mem(r["flag_b_clear"],True,-796,0,0,15) and edges[r["flag_b_consumer"]]==r["flag_b_getter"] and cb(r["flag_b_branch"],6,14,"0x42014cb6"),
      "report_labels":material(r["label_lui"],r["label_addi"])==int(r["label_address"],16) and material(r["other_label_lui"],r["other_label_addi"])==int(r["other_label_address"],16) and all(get(r[k+"_address"],len(r[k])+1)==r[k].encode()+b"\0" for k in ("label","other_label")),
      "fault_request_boundary":edges[f["disable_call"]]==f["disable_target"] and edges[f["disable_tail"]]==s["entry"] and [literal(z,reg) for z,reg in zip(f["local_zero"],[10,18])]==[0,0] and mem(f["clear_stores"][0],True,-381,0,10,19) and mem(f["clear_stores"][1],True,-380,0,0,22)
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    print("PASS 10/10 mode change and recovery groups")
if __name__=="__main__":
    main()
