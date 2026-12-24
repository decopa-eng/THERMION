#!/usr/bin/env python3
"""Replay selected task termination and stack watermark anchors without executing firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def load(n):return json.loads((ROOT/"research"/n).read_text())
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("task-termination-reclaim-evidence.json");m=load("manifest.json")
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"] and e["blob"]==r["git_blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
    ss=list(segments(data))
    def rd(z,n=4):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def mem(z,store,f,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b or (w>>12&7)!=f:return False
        if store:return w&127==0x23 and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def ci(z,f,r,v):
        h=rd(z,2);return h&3==1 and h>>13==f and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def br(z,f,r,s,t):
        w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
    def imm(z,f,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==f and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    edges={}
    for base,c in ss:
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):continue
        i=0;prev=None
        while i+2<=len(c):
            ip=base+i;h=int.from_bytes(c[i:i+2],"little");n=4 if h&3==3 else 2
            if i+n>len(c):break
            w=int.from_bytes(c[i:i+n],"little");t=None
            if n==4 and w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1);t=ip+sx(j,21)
            elif n==4 and w&127==0x67 and prev and prev[2]==4 and prev[1]&127==0x17 and (prev[1]>>7&31)==(w>>15&31):
                t=(prev[0]+(prev[1]&0xfffff000)+sx(w>>20,12))&~1
            elif n==2 and h&3==1 and h>>13 in (1,5):
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5);t=ip+sx(j,12)
            if t is not None:edges[hex(ip)]=hex(t&0xffffffff)
            prev=(ip,w,n);i+=n
    def callers(target):return sorted(k for k,v in edges.items() if v==target)
    d,i,c,w,q=[e[k] for k in ("delete","idle","cleanup","watermark","mqtt")]
    checks={
      "delete_entry":edges[d["critical"]]=="0x4038a9aa" and cb(d["null_branch"],7,8,"0x420e75de") and mem(d["current_read"],False,2,8,18,-1064) and edges[d["state_remove"]]=="0x4038a94e" and cw(d["event_container"],False,15,8,40) and cb(d["event_branch"],6,15,"0x420e762c") and edges[d["event_remove"]]=="0x4038a94e",
      "self_delete":br(d["current_compare"],1,15,8,"0x420e76a6") and rd(d["termination_upper"])&0xfffff000==0x3fc94000 and imm(d["termination_lower"],0,10,10,-1764) and edges[d["insert"]]=="0x4038a906" and mem(d["pending_read"],False,2,15,14,-1076) and ci(d["pending_inc"],0,15,1) and mem(d["pending_store"],True,2,15,14,-1076),
      "immediate_delete":mem(d["immediate_count_read"],False,2,15,14,-1080) and ci(d["immediate_count_dec"],0,15,-1) and mem(d["immediate_count_store"],True,2,15,14,-1080) and edges[d["reset_unblock"]]=="0x4038b03c" and edges[d["critical_exit"]]=="0x4038a9d8" and edges[d["immediate_cleanup"]]==c["entry"],
      "idle_reclaim":mem(i["pending_read"],False,2,15,8,-1076) and cb(i["pending_branch"],7,15,"0x420e73f8") and edges[i["critical"]]=="0x4038a9aa" and mem(i["owner_read"],False,2,19,15,12) and edges[i["remove"]]=="0x4038a94e" and mem(i["task_count_read"],False,2,15,18,-1080) and ci(i["task_count_dec"],0,15,-1) and mem(i["task_count_store"],True,2,15,18,-1080) and mem(i["pending_read2"],False,2,15,8,-1076) and ci(i["pending_dec"],0,15,-1) and mem(i["pending_store"],True,2,15,8,-1076) and edges[i["critical_exit"]]=="0x4038a9d8" and edges[i["cleanup"]]==c["entry"] and edges[i["loop"]]==i["pending_read"],
      "allocation_ownership":edges[c["hook"]]=="0x420e6484" and imm(c["tls_offset"],0,10,8,88) and edges[c["tls_call"]]=="0x420cedf0" and mem(c["ownership_read"],False,4,15,8,333) and cb(c["ownership_branch"],7,15,c["static_stack_literal"]) and cw(c["stack_read"],False,10,8,48) and edges[c["stack_free"]]==edges[c["tcb_free"]]==c["free_entry"] and ci(c["static_stack_literal"],2,14,1) and br(c["static_stack_branch"],0,15,14,"0x420e738a") and ci(c["static_both_literal"],2,14,2) and br(c["static_both_branch"],0,15,14,"0x420e73c8") and edges[c["free_tail"]]=="0x403809d4",
      "caller_inventories":callers(d["entry"])==d["callers"] and callers(c["entry"])==c["callers"] and callers(w["entry"])==w["callers"],
      "watermark":mem(w["current_read"],False,2,10,15,-1064) and cw(w["stack_read"],False,13,10,48) and imm(w["fill_literal"],0,15,0,165) and mem(w["byte_read"],False,4,14,14,0) and br(w["compare"],0,14,15,w["increment"]) and ci(w["increment"],0,10,1) and all(ci(z,2,10,0) for z in w["null_args"]),
      "mqtt_exit_order":edges[q["stopped_signal"]]=="0x420e60d2" and mem(q["state_store"],True,2,15,20,0) and ci(q["null_arg"],2,10,0) and edges[q["delete_call"]]==d["entry"] and int(q["stopped_signal"],16)<int(q["state_store"],16)<int(q["delete_call"],16)
    }
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    print("PASS 8/8 task termination reclaim groups")
if __name__=="__main__":main()
