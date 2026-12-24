#!/usr/bin/env python3
"""Selected legacy report and durability anchors, no firmware execution."""
import argparse, hashlib, json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/legacy-fault-report-durability-evidence.json").read_text())
    prev=json.loads((ROOT/"research/fault-work-gate-acceptance-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]==prev["source_commit"]
    count=0
    for x in e["images"]:
        v=x["version"];q=next(y for y in prev["legacy"] if y["version"]==v)
        row=next(y for y in m["images"] if y["version"]==v)
        data=(a.official_root/row["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==row["sha256"]
        ss=list(segments(data))
        def get(z,n):
            z=int(z,16) if isinstance(z,str) else z
            c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
            return c[o:o+n]
        def rd(z,n=4):return int.from_bytes(get(z,n),"little")
        def edge(z):
            z=int(z,16);h=rd(z,2)
            if h&3!=3:
                assert h&3==1 and h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((z+sx(j,12))&0xffffffff)
            w=rd(z);assert w&127==0x6f
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((z+sx(j,21))&0xffffffff)
        def mem(z,store,off,fn,reg,base):
            w=rd(z)
            if (w>>15&31)!=base:return False
            if store:return w&127==0x23 and (w>>12&7)==fn and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
            return w&127==3 and (w>>12&7)==fn and (w>>7&31)==reg and sx(w>>20,12)==off
        def lui(z,p,r):
            w=rd(z);return w&127==0x37 and (w>>7&31)==r and w&0xfffff000==int(p,16)
        def mat(pair,r):
            u,w=map(rd,pair)
            assert u&127==0x37 and (u>>7&31)==r and w&127==0x13 and (w>>12&7)==0 and (w>>15&31)==(w>>7&31)==r
            return hex(((u&0xfffff000)+sx(w>>20,12))&0xffffffff)
        def br(z,fn,rs,rt,target):
            w=rd(z);j=((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
            return w&127==0x63 and (w>>12&7)==fn and (w>>15&31)==rs and (w>>20&31)==rt and int(z,16)+sx(j,13)==int(target,16)
        def cb(z,fn,rs,target=None):
            h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==fn and 8+(h>>7&7)==rs and (target is None or int(z,16)+sx(j,9)==int(target,16))
        def imm(z,fn,d,s,val):
            w=rd(z);return w&127==0x13 and (w>>12&7)==fn and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==val
        def label(pair,addr,name):
            return mat(pair,11)==addr and get(addr,len(name)+1)==name.encode()+b"\0"
        for l,b,c,k,t,o in zip(x["flag_reads"],x["flag_branches"],x["flag_clears"],x["projection_calls"],x["projection_targets"],q["flag_offsets"]):
            assert lui(int(l,16)-4,q["flag_page"],15) and mem(l,False,o,4,15,15)
            assert br(b,1,15,0,hex(int(c,16)-4)) and lui(int(c,16)-4,q["flag_page"],15) and mem(c,True,o,0,0,15) and edge(k)==t
        count+=1
        assert mat([x["work_record_upper"],x["work_record_lower"]],9)==q["record"] and mem(x["work_read"],False,0,4,10,9)
        assert label(x["work_label"],x["work_label_address"],"work_on") and edge(x["work_add"])==x["numeric_add_target"]
        count+=1
        assert edge(x["sensor_getter_call"])==x["sensor_getter_target"]
        assert mem(x["sensor_reads"][0],False,3,4,10,10) and mem(x["sensor_reads"][1],False,2,4,10,15)
        for b,pair,addr,name,add,ex in zip(x["sensor_branches"],x["sensor_labels"],x["sensor_label_addresses"],["ptc_sensor_status","warehouse_sensor_status"],x["sensor_add_calls"],x["sensor_exit_edges"]):
            assert cb(b,7,10,hex(int(pair[0],16)-12)) and label(pair,addr,name) and edge(add)==x["numeric_add_target"] and edge(ex)==x["sensor_exit"]
        count+=1
        o=x["dirty_offset"];page=x["dirty_page"];g=int(x["worker_gate"],16);w=int(x["write"],16)
        assert lui(x["dirty_setter"],page,14) and mem(x["dirty_setter_read"],False,o,2,15,14)
        assert rd(x["dirty_setter_or"],2)==0x8fc9 and mem(x["dirty_setter_store"],True,o,2,15,14)
        assert lui(g-4,page,15) and mem(g,False,o,2,15,15) and imm(x["worker_mask"],7,14,15,8)
        assert cb(x["worker_branch"],7,14,x["worker_clear"]) and rd(x["worker_clear"],2)==0x9bdd and lui(w-26,page,14) and mem(x["worker_clear_store"],True,o,2,15,14)
        assert edge(x["write"])==x["wrapper"] and edge(x["worker_next"])
        dl=int(x["delay_literal"],16)
        assert imm(dl,0,10,0,1000) and edge(hex(dl+4))==x["delay_target"]
        count+=1
        assert [edge(k) for k in x["wrapper_calls"]]==x["wrapper_targets"]
        assert cb(x["wrapper_branches"][0],6,10,hex(int(x["wrapper"],16)+54))
        assert all(cb(z,7,10,x["wrapper_error_return"]) for z in x["wrapper_branches"][1:])
        count+=1
        print("PASS",v,"five legacy report/durability groups")
    assert count==25
    print("PASS 25/25 legacy report and durability groups")
if __name__=="__main__":main()
