#!/usr/bin/env python3
"""Replay selected MQTT reconnect anchors without firmware execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=json.loads((ROOT/"research/mqtt-reconnect-lifetime-evidence.json").read_text());m=json.loads((ROOT/"research/manifest.json").read_text())
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"] and e["blob"]==r["git_blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
    ss=list(segments(data))
    def rd(z,n=4):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def imm(z,f,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==f and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    def li(z,r,v):
        h=rd(z,2)
        if h&3==3:return imm(z,0,r,0,v)
        return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def const(pair,r):
        h=rd(pair[0],2)
        if h&3!=3:
            assert h&3==1 and h>>13==3 and (h>>7&31)==r
            u=sx((h>>2&31)|((h>>12&1)<<5),6)<<12
        else:
            w=rd(pair[0]);assert w&127==0x37 and (w>>7&31)==r;u=w&0xfffff000
        w=rd(pair[1]);assert w&127==0x13 and (w>>12&7)==0 and (w>>7&31)==(w>>15&31)==r
        return (u+sx(w>>20,12))&0xffffffff
    def mem(z,store,f,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b:return False
        if store:return w&127==0x23 and (w>>12&7)==f and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>12&7)==f and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def swsp(z,r,o):
        h=rd(z,2);return h&3==2 and h>>13==6 and (h>>2&31)==r and (((h>>9&15)<<2)|((h>>7&3)<<6))==o
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def br(z,f,r,s,t):
        w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r and (w>>20&31)==s and int(z,16)+sx(j,13)==int(t,16)
    edges={};words={}
    for base,c in ss:
        if base!=0x42000020:continue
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
            words[ip]=(w,n);prev=(ip,w,n);i+=n
    c=e["config"];checks={}
    for x in c["selected"]:
        assert li(x["zero_literal"],12,x["zero_size"]) and edges[x["zero_call"]]=="0x40000354" and edges[x["init"]]=="0x42016d98"
        assert li(x["keepalive_literal"],15,c["keepalive_s"]) and swsp(x["keepalive_store"],15,156)
        assert const([x["timeout_upper"],x["timeout_lower"]],15)==c["network_timeout_ms"] and swsp(x["timeout_store"],15,176)
        assert li(x["disable_literal"],13,1) and mem(x["disable_store"],True,0,13,2,184)
        # Reject direct SP-relative writes overlapping selected zero-default fields.
        for ip,(w,n) in words.items():
            if not int(x["zero_call"],16)<ip<int(x["init"],16):continue
            if n==2 and w&3==2 and w>>13==6:
                off=((w>>9&15)<<2)|((w>>7&3)<<6);width=4
            elif n==4 and w&127==0x23 and (w>>15&31)==2 and (w>>12&7)<=2:
                off=sx((w>>25<<5)|(w>>7&31),12);width=1<<(w>>12&7)
            else:continue
            assert all(not(off<z+4 and off+width>z) for z in (172,180))
        checks[x["role"]]=True
    x=c["consumer"]
    checks["network_timeout"]=mem(x["timeout_read"],False,2,15,8,144) and br(x["timeout_branch"],4,0,15,x["timeout_store"]) and const(x["timeout_default"],15)==10000 and mem(x["timeout_store"],True,2,15,18,36)
    checks["auto_reconnect_config"]=mem(x["refresh_read"],False,2,15,8,148) and mem(x["refresh_store"],True,2,15,18,40) and mem(x["disable_read"],False,4,15,8,152) and imm(x["disable_invert"],4,15,15,1) and mem(x["auto_store"],True,0,15,18,32) and mem(x["reconnect_read"],False,2,15,8,140) and cb(x["reconnect_branch"],7,15,x["reconnect_store"]) and const(x["reconnect_default"],15)==10000 and mem(x["reconnect_store"],True,2,15,18,44)
    x=e["abort"]
    checks["abort"]=edges[x["close"]]=="0x4206dcf0" and cw(x["config_timeout_read"],False,15,15,44) and cw(x["wait_store"],True,15,9,32) and edges[x["clock"]]=="0x42017d12" and all(mem(z,True,2,r,8,o) for z,r,o in zip(x["clock_stores"],[10,11],[152,156])) and li(x["state_literal"],15,3) and cw(x["state_store"],True,15,9,0) and li(x["event_literal"],15,2) and cw(x["event_store"],True,15,9,40) and mem(x["ping_clear"],True,0,0,8,229) and edges[x["dispatch"]]=="0x420157d4"
    x=e["reconnect"]
    checks["reconnect_admission"]=cb(x["null_branch"],6,10,"0x42016c8a") and mem(x["state_read"],False,2,13,10,128) and li(x["state_literal"],14,3) and li(x["failure_literal"],10,-1) and br(x["state_branch"],1,13,14,"0x42016c90") and mem(x["timeout_clear"],True,2,0,15,160) and li(x["bit_literal"],11,2) and edges[x["signal"]]=="0x420e60d2" and li(x["success"],10,0)
    checks["reconnect_inventory"]=sorted(k for k,v in edges.items() if v==x["entry"])==x["irom_callers"] and cb(x["bambu_null_branch"],6,10,"0x4200b5c0") and cb(x["bambu_result_branch"],7,10,"0x4200b5b6")
    x=e["wait"]
    checks["automatic_wait"]=mem(x["auto_read"],False,4,15,15,32) and cb(x["auto_branch"],6,15,"0x420163f8") and edges[x["clock"]]=="0x42017d12" and mem(x["timestamp_reads"][0],False,2,14,8,156) and mem(x["timestamp_reads"][1],False,2,15,8,152) and mem(x["timeout_read"],False,2,14,8,160) and br(x["elapsed_compare"][0],6,13,11,"0x42016434") and br(x["elapsed_compare"][1],1,11,13,"0x420163d6") and br(x["elapsed_compare"][2],6,14,15,"0x42016434") and mem(x["automatic_state_clear"],True,2,0,20,0) and edges[x["automatic_clock"]]=="0x42017d12" and all(mem(z,True,2,r,8,o) for z,r,o in zip(x["automatic_clock_stores"],[10,11],[152,156]))
    checks["manual_wait"]=edges[x["manual_event_read"]]=="0x420e6034" and edges[x["manual_event_clear"]]=="0x420e6034" and li("0x420163fc",11,0) and li("0x4201640a",11,2) and mem(x["manual_state_clear"],True,2,0,20,0) and const(x["manual_timeout_default"],15)==10000 and mem(x["manual_timeout_store"],True,2,15,8,160) and li(x["wait_bit"],11,2) and edges[x["wait_call"]]=="0x420e61a0"
    x=e["exit"]
    checks["worker_exit"]=edges[x["close"]]=="0x4206dcf0" and edges[x["outbox_delete_all"]]=="0x42017c1e" and li(x["stopped_bit"],11,1) and edges[x["stopped_signal"]]=="0x420e60d2" and li(x["state_literal"],15,1) and mem(x["state_store"],True,2,15,20,0)
    for k,v in checks.items():
        assert v,k
        print("PASS",k)
    assert len(checks)==10
    print("PASS 10/10 MQTT reconnect and worker exit groups")
if __name__=="__main__":main()
