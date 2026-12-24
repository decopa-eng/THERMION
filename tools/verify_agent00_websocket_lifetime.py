#!/usr/bin/env python3
"""Verify selected legacy WebSocket ownership anchors without execution."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=json.loads((ROOT/"research/legacy-websocket-lifetime-evidence.json").read_text());m=json.loads((ROOT/"research/manifest.json").read_text())
    assert e["source_commit"]==m["source_commit"]
    count=0
    for x in e["images"]:
        row=next(z for z in m["images"] if z["version"]==x["version"])
        data=(a.official_root/row["path"]).read_bytes();assert hashlib.sha256(data).hexdigest()==row["sha256"]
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
        def li(z,r,v):
            h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
        def mv(z,d,s):return rd(z,2)==(0x8002|(d<<7)|(s<<2))
        def cw(z,store,d,b,o):
            h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==d and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
        def cb(z,f,r,target):
            h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(target,16)
        def sw(z,r,b,o):
            w=rd(z);return w&127==0x23 and (w>>12&7)==2 and (w>>20&31)==r and (w>>15&31)==b and sx((w>>25<<5)|(w>>7&31),12)==o
        def mat(l,a):
            u,w=rd(l),rd(a);assert u&127==0x37 and w&127==0x13 and (w>>12&7)==0 and (u>>7&31)==(w>>15&31)==(w>>7&31)
            return hex(((u&0xfffff000)+sx(w>>20,12))&0xffffffff)
        assert rd(x["root_init"],2)==0xc602 and rd(x["root_load"],2)==0x4532 and cb(x["root_null_branch"],6,10,x["report_epilogue"])
        assert edge(x["serializer_call"])==x["serializer"] and mv(x["serialized_pointer_move"],8,10) and edge(x["length_call"])==x["length_target"]
        assert li(x["serializer_format_literal"],11,1) and edge(x["serializer_inner_call"])==x["serializer_inner"]
        w=rd(x["serializer_hook"]);assert w&127==0x13 and (w>>7&31)==12 and (w>>15&31)==3 and sx(w>>20,12)==x["serializer_hook_offset"]
        count+=1
        assert edge(x["fanout_call"])==x["fanout"] and edge(x["delete_call"])==x["delete_target"] and edge(x["buffer_free_call"])==x["buffer_free_target"]
        assert rd(int(x["fanout_call"],16)+4,2)==0x4532
        assert cw(x["fanout_first_load"],False,8,10,0) and li(x["fanout_zero_result"],9,0) and edge(x["fanout_call_site"])==x["leaf"] and rd(x["fanout_accumulate"],2)==0x8cc9 and cw(x["fanout_next"],False,8,8,8) and cb(x["fanout_loop"],7,8,hex(int(x["fanout"],16)+22)) and mv(x["fanout_return_move"],10,9)
        count+=1
        assert li(x["metadata_size_site"],10,16) and edge(x["metadata_alloc"])==edge(x["payload_alloc"])==x["allocator"]
        assert sw(x["handle_store"],20,10,0) and sw(x["descriptor_store"],19,10,4) and cw(x["length_store"],True,9,10,12) and cw(x["payload_store"],True,10,8,8)
        assert edge(x["copy_call"])==x["copy_target"] and mat(x["callback_upper"],x["callback_lower"])==x["callback"] and edge(x["queue_call"])==x["queue"]
        count+=1
        assert li(x["queue_ctrl_size"],13,12) and edge(x["queue_ctrl_send"])==x["queue_ctrl_target"] and li(x["queue_success_literal"],10,0)
        w=rd(x["queue_failure_branch"]);assert w&127==0x63 and (w>>12&7)==4 and (w>>15&31)==10 and (w>>20&31)==0
        count+=1
        assert li(x["callback_type_literal"],15,1) and edge(x["callback_send"])==x["callback_send_target"] and edge(x["callback_payload_free"])==edge(x["callback_record_free"])==x["callback_free_wrapper"] and edge(int(x["callback_free_wrapper"],16)+8)==x["callback_free_target"]
        count+=1
        print("PASS",x["version"],"five selected WebSocket ownership groups")
    assert count==25
    print("PASS 25/25 legacy WebSocket ownership groups")
if __name__=="__main__":main()
