#!/usr/bin/env python3
"""Selected cloud session admission and teardown anchors; never execute firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=json.loads((ROOT/"research/cloud-mqtt-session-lifetime-evidence.json").read_text())
    m=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
    ss=list(segments(data))
    def rd(z,n=4):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def li(z,r,v):
        h=rd(z,2)
        if h&3!=3:return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
        return imm(z,0,r,0,v)
    def imm(z,fn,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==fn and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    def mem(z,store,fn,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b:return False
        if store:return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>12&7)==fn and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def br(z,f,r,s,t):
        w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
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
    c,v,t,s=[e[k] for k in ("cloud","events","teardown","sdk_stop")]
    checks={
      "init_handle":edges[c["init"]]=="0x42016d98" and cw(c["init_store"],True,10,8,0) and cb(c["null_branch"],6,10,c["failure_state_literal"]),
      "registration":edges[c["register"]]=="0x42017074" and li(c["register_event_literal"],11,-1) and rd(c["callback_upper"])&0xfffff000==0x4200d000 and imm(c["callback_lower"],0,12,12,-658) and int(c["callback"],16)==0x4200d000-658,
      "start_gate":cb(c["register_branch"],6,15,c["start"]) and edges[c["start"]]=="0x42016bcc" and cb(c["start_branch"],6,10,"0x4200de98"),
      "failure_cleanup":edges[c["failure_destroy"]]=="0x42016d32" and mem(c["failure_clear"],True,2,0,8,0) and li(c["failure_state_literal"],20,7) and mem(c["failure_state_store"],True,2,20,8,4),
      "callback_gate":mem(v["gate"],False,4,15,15,-635) and cb(v["gate_branch"],7,15,"0x4200cdbc") and br(v["connected_branch"],0,9,18,v["connected"]) and br(v["disconnected_branch"],0,9,14,v["disconnected"]) and br(v["subscribed_branch"],0,9,15,v["subscribed"]),
      "subscribe_requests":li(v["counter_init_literal"],14,512) and mem(v["counter_init_store"],True,1,14,15,882) and all(li(z,12,1) for z in v["subscribe_literals"]) and all(edges[z]==v["subscribe_target"] for z in v["subscribe_calls"]),
      "subscription_count":mem(v["counter_read"],False,4,13,15,882) and mem(v["threshold_read"],False,4,12,15,883) and rd(v["increment"],2)==0x0685 and imm(v["mask"],7,13,13,255) and mem(v["counter_store"],True,0,13,15,882) and br(v["threshold_branch"],6,13,12,"0x4200cdbc") and cw(v["ready_store"],True,9,14,4),
      "disconnect_state":cw(v["disconnect_state_store"],True,9,15,4) and mem(v["disconnect_clear"],True,0,0,15,881) and edges[v["disconnect_reset"]]=="0x4200c594",
      "stop_destroy_helper":edges[t["stop"]]==s["entry"] and cb(t["stop_branch"],6,10,"0x4200c60c") and li(t["failure_literal"],10,0) and edges[t["destroy"]]=="0x42016d32" and cb(t["destroy_branch"],7,10,t["failure_literal"]) and mem(t["handle_clear"],True,2,0,8,0) and mem(t["state_clear"],True,2,0,8,4),
      "loop_teardown":edges[t["loop_stop"]]==s["entry"] and cb(t["loop_stop_branch"],7,10,"0x4200d87c") and edges[t["loop_destroy"]]=="0x42016d32" and cb(t["loop_destroy_branch"],7,10,"0x4200d89c") and mem(t["loop_clear"],True,2,0,8,0),
      "sdk_stop_wait":mem(s["running_read"],False,4,15,8,228) and edges[s["task_call"]]=="0x4038b4d8" and mem(s["task_handle_read"],False,2,15,8,244) and br(s["same_task_branch"],1,15,10,"0x42016cd2") and li(s["failure_literal"],10,-1) and mem(s["run_clear"],True,0,0,8,228) and li(s["disconnected_literal"],15,1) and cw(s["state_store"],True,15,9,0) and all(li(z,r,val) for z,r,val in zip(s["wait_args"],[14,13,12,11],[-1,1,0,1])) and edges[s["wait_call"]]==s["wait_target"] and li(s["success_literal"],10,0),
      "stop_inventory":sorted(k for k,vv in edges.items() if vv==s["entry"])==sorted(s["stop_direct_callers"])
    }
    for k,vv in checks.items():
        assert vv,k
        print("PASS",k)
    print("PASS 12/12 cloud MQTT session lifetime groups")
if __name__=="__main__":main()
