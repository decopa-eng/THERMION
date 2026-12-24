#!/usr/bin/env python3
"""Selected MQTT TLS configuration and bundle anchors; no execution or secret extraction."""
import argparse,hashlib,json
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n):return v-(1<<n) if v&(1<<(n-1)) else v
def load(n):return json.loads((ROOT/"research"/n).read_text())
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);a=p.parse_args()
    e=load("mqtt-tls-verification-evidence.json");m=load("manifest.json");prior=load("mqtt-reconnect-lifetime-evidence.json")
    r=next(x for x in m["images"] if x["version"]==e["version"])
    data=(a.official_root/r["path"]).read_bytes()
    assert e["source_commit"]==m["source_commit"]==prior["source_commit"] and e["blob"]==r["git_blob"] and hashlib.sha256(data).hexdigest()==r["sha256"]
    ss=list(segments(data))
    def rd(z,n=4):
        z=int(z,16) if isinstance(z,str) else z
        c,o=next((c,z-b) for b,c in ss if b<=z and z+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def imm(z,f,d,s,v):
        w=rd(z);return w&127==0x13 and (w>>12&7)==f and (w>>7&31)==d and (w>>15&31)==s and sx(w>>20,12)==v
    def li(z,r,v):
        h=rd(z,2);return h&3==1 and h>>13==2 and (h>>7&31)==r and sx((h>>2&31)|((h>>12&1)<<5),6)==v
    def mat(z,w,r):
        u,v=rd(z),rd(w);assert u&127==0x37 and (u>>7&31)==r and v&127==0x13 and (v>>12&7)==0 and (v>>7&31)==(v>>15&31)==r
        return hex(((u&0xfffff000)+sx(v>>20,12))&0xffffffff)
    def mem(z,store,f,r,b,o):
        w=rd(z)
        if (w>>15&31)!=b:return False
        if store:return w&127==0x23 and (w>>12&7)==f and (w>>20&31)==r and sx((w>>25<<5)|(w>>7&31),12)==o
        return w&127==3 and (w>>12&7)==f and (w>>7&31)==r and sx(w>>20,12)==o
    def cw(z,store,r,b,o):
        h=rd(z,2);return h&3==0 and h>>13==(6 if store else 2) and 8+(h>>2&7)==r and 8+(h>>7&7)==b and (((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6))==o
    def cb(z,f,r,t):
        h=rd(z,2);j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
        return h&3==1 and h>>13==f and 8+(h>>7&7)==r and int(z,16)+sx(j,9)==int(t,16)
    def edge(z):
        z=int(z,16);h=rd(z,2)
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
    def spstore(z):
        h=rd(z,2)
        if h&3==2 and h>>13==6:return (((h>>9&15)<<2)|((h>>7&3)<<6),4,h>>2&31)
        if h&3==3:
            w=rd(z)
            if w&127==0x23 and (w>>15&31)==2 and (w>>12&7)<=2:return (sx((w>>25<<5)|(w>>7&31),12),1<<(w>>12&7),w>>20&31)
        return None
    c=e["config"];count=0
    for x in c["clients"]:
        assert imm(x["zero_literal"],0,12,0,x["zero_bytes"]) and edge(x["zero_call"])=="0x40000354" and edge(x["init"])=="0x42016d98"
        assert li(x["transport_literal"],14,c["transport_value"]) and spstore(x["transport_store"])==(40,4,14)
        lo,hi=(z+c["base_sp"] for z in c["verification_range"])
        ip=int(x["zero_call"],16)+4;hits=[]
        while ip<int(x["init"],16):
            st=spstore(ip)
            if st and st[0]<hi and st[0]+st[1]>lo:hits.append(hex(ip))
            ip+=4 if rd(ip,2)&3==3 else 2
        assert hits==x["verification_stores"]
        if hits:
            assert spstore(hits[0])==(56,4,15) and mat(x["bundle_upper"],x["bundle_lower"],15)==c["bundle"]["entry"]
        count+=1;print("PASS",x["role"],"selected verification construction")
    for x in c["consumer"]:
        if x.get("byte"):
            assert mem(x["load"],False,4,15,8,x["offset"]) and mem(x["store"],True,0,15,18,x["internal_offset"])
        else:
            assert cw(x["load"],False,15,8,x["offset"]) and mem(x["store"],True,2,15,18,x["internal_offset"])
    count+=1;print("PASS selected verification field transfer")
    b=c["bundle"]
    assert mem(b["cache_read"],False,2,15,15,-88) and cb(b["init_branch"],6,15,"0x420480b6") and cb(b["null_conf_branch"],7,8,"0x420480d6") and li(b["success"],10,0)
    assert edge(b["init_call"])==b["init_target"] and cb(b["init_result_branch"],6,10,b["null_conf_branch"])
    count+=1;print("PASS selected bundle init gate")
    assert edge(b["ca_install"])==b["ca_target"] and edge(b["verify_install"])==b["verify_target"] and mat(b["verify_upper"],b["verify_lower"],11)=="0x42047ecc" and edge(b["success_tail"])==b["success"]
    count+=1;print("PASS selected bundle installation")
    assert count==5
    print("PASS 5/5 MQTT TLS verification groups")
if __name__=="__main__":main()
