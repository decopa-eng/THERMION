#!/usr/bin/env python3
"""Replay selected allocation and stop path contracts; never run firmware."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(x,n):return x-(1<<n) if x&(1<<(n-1)) else x
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("legacy-websocket-shutdown-evidence.json");m=load("manifest.json");prior=load("legacy-websocket-lifetime-evidence.json")
    assert e["source_commit"]==m["source_commit"]==prior["source_commit"]
    count=0
    for x in e["images"]:
        v=x["version"];r=next(y for y in m["images"] if y["version"]==v);q=next(y for y in prior["images"] if y["version"]==v)
        data=(a.official_root/r["path"]).read_bytes();assert hashlib.sha256(data).hexdigest()==r["sha256"]
        ss=list(segments(data))
        def rd(z,n=4):
            z=int(z,16) if isinstance(z,str) else z
            c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
            return int.from_bytes(c[o:o+n],"little")
        def edge(z):
            z=int(z,16) if isinstance(z,str) else z;h=rd(z,2)
            if h&3!=3:
                assert h&3==1 and h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((z+sx(j,12))&0xffffffff)
            w=rd(z)
            if w&127==0x6f:
                j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
                return hex((z+sx(j,21))&0xffffffff)
            u=rd(z-4);assert w&127==0x67 and u&127==0x17 and (u>>7&31)==(w>>15&31)
            return hex((z-4+(u&0xfffff000)+sx(w>>20,12))&0xfffffffe)
        def imm(z,rd0,rs,val):
            w=rd(z);return w&127==0x13 and (w>>12&7)==0 and (w>>7&31)==rd0 and (w>>15&31)==rs and sx(w>>20,12)==val
        def li(z,r0,val):
            h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r0 and sx((h>>2&31)|((h>>12&1)<<5),6)==val
        def cb(z,f,r0,target):
            h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==f and 8+(h>>7&7)==r0 and int(z,16)+sx(j,9)==int(target,16)
        def br(z,f,r0,t,target):
            w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return w&127==0x63 and (w>>12&7)==f and (w>>15&31)==r0 and (w>>20&31)==t and int(z,16)+sx(j,13)==int(target,16)
        def mv(z,d,s):return rd(z,2)==(0x8002|(d<<7)|(s<<2))
        def ret(z):return rd(z,2)==0x8082
        def cw(z,d,b,o):
            h=rd(z,2);return h&3==0 and h>>13==2 and 8+(h>>2&7)==d and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
        h=rd(x["caps_upper"],2)
        assert x["wrapper"]==q["allocator"] and edge(x["wrapper_call"])==x["allocator"]
        assert h&3==1 and h>>13==3 and (h>>7&31)==11 and sx((h>>2&31)|((h>>12&1)<<5),6)<<12==4096
        assert imm(x["caps_lower"],11,11,e["caps"]-4096) and edge(x["allocator_call"])==x["heap_entry"]
        count+=1
        k=e["heap"]
        assert edge(k["base_call"])==k["base_target"] and mv(k["save_result"],8,10) and cb(k["null_branch"],6,10,k["size_zero_branch"]) and mv(k["return_move"],10,8)
        assert cb(k["size_zero_branch"],6,9,k["return_move"]) and edge(k["failure_call"])==k["failure_target"] and edge(k["failure_return"])==k["return_move"]
        u,w=rd(k["hook_upper"]),rd(k["hook_load"])
        assert u&127==0x37 and (u>>7&31)==15 and w&127==3 and (w>>12&7)==2 and (w>>7&31)==(w>>15&31)==15
        assert ((u&0xfffff000)+sx(w>>20,12))==int(x["hook_pointer"],16)
        assert cb(k["hook_null_branch"],6,15,k["hook_noop_return"]) and rd(k["hook_indirect"],2)==0x9782 and ret(k["hook_noop_return"])
        count+=1
        assert x["queue"]==q["queue"] and li(x["queue_failure_return"],10,-1) and all(imm(z,10,0,258) for z in x["queue_null_returns"])
        assert edge(x["stop_call"])==x["ctrl_target"]==q["queue_ctrl_target"] and li(x["stop_message_size"],13,12)
        for z in x["stop_zero_fields"]:
            h=rd(z,2);assert h&3==2 and h>>13==6 and (h>>2&31)==0
        count+=1
        assert br(x["stop_result_branch"],5,10,0,x["state_read"]) and li(x["stop_error_return"],10,-1)
        assert imm(x["wait_literal"],10,0,100) and cw(x["state_read"],14,8,100) and li(x["state_literal"],15,3) and br(x["state_branch"],1,14,15,x["wait_literal"])
        count+=1
        print("PASS",v,"four selected allocator/shutdown groups")
    assert count==20
    print("PASS 20/20 legacy allocator and shutdown groups")
if __name__=="__main__":main()
