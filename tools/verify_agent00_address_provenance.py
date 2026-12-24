#!/usr/bin/env python3
"""Bounded single-register address provenance replay, no firmware execution."""
import argparse
import hashlib
import json
from pathlib import Path
from verify_agent00_adc_tables import segments

ROOT=Path(__file__).resolve().parents[1]
MASK=0xffffffff
SAVED={8,9,*range(18,28)}
def sx(v,n):
    return v-(1<<n) if v&(1<<(n-1)) else v
def j_imm(w):
    return sx(((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1),21)
def b_imm(w):
    return sx(((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1),13)
def cj_imm(h):
    return sx(((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5),12)
def cb_imm(h):
    return sx(((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5),9)
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/local-action-address-provenance-evidence.json").read_text())
    row=next(x for x in m["images"] if x["version"]==e["version"])
    data=(args.official_root/row["path"]).read_bytes()
    assert m["source_commit"]==e["source_commit"] and row["git_blob"]==e["blob"] and hashlib.sha256(data).hexdigest()==row["sha256"]
    ranges=[tuple(int(v,16) for v in pair) for pair in e["ranges"]]
    margin=e["seed_margin_bytes"]
    limit=e["step_limit"]
    def inside(v,n=1):
        return any(v<b and v+n>a for a,b in ranges)
    code={}; seeds=[]
    for base,raw in segments(data):
        if not (base==0x42000020 or 0x40380000<=base<0x40400000):
            continue
        i=0
        while i+2<=len(raw):
            ip=base+i
            h=int.from_bytes(raw[i:i+2],"little")
            n=4 if h&3==3 else 2
            if i+n>len(raw): break
            w=int.from_bytes(raw[i:i+n],"little")
            code[ip]=(w,n)
            if n==4 and w&127 in (0x37,0x17):
                v=((w&0xfffff000)+(ip if w&127==0x17 else 0))&MASK
                if any(a-margin<=v<=b+margin for a,b in ranges):
                    seeds.append((ip,w>>7&31,v))
            i+=n
    hits={}; states=truncated=0
    for seed,initial_reg,initial_value in seeds:
        todo=[(seed+4,initial_reg,initial_value,0)]
        seen=set()
        while todo:
            ip,r,v,steps=todo.pop()
            if steps>=limit:
                truncated+=1
                continue
            key=(ip,r,v)
            if key in seen or ip not in code or not r: continue
            seen.add(key); states+=1
            w,n=code[ip]; nxt=ip+n
            op=w&127; rd=w>>7&31; rs=w>>15&31; rt=w>>20&31; fn=w>>12&7
            cont=True; write=-1; derived=None; call=False
            def add(target,reg,value):
                todo.append((target,reg,value&MASK,steps+1))
            def hit(kind,value,width):
                if inside(value,width):
                    k=(ip,kind,value,width)
                    hits.setdefault(k,dict(site=hex(ip),kind=kind,value=hex(value),width=width,seed=hex(seed),base_reg=r))
            if n==4:
                if op in (3,0x23):
                    off=sx(w>>20,12) if op==3 else sx((w>>25<<5)|(w>>7&31),12)
                    widths=(1,2,4,0,1,2) if op==3 else (1,2,4)
                    width=widths[fn] if fn<len(widths) else 0
                    if rs==r and width:
                        hit("load" if op==3 else "store",(v+off)&MASK,width)
                    if op==3: write=rd
                elif op==0x13:
                    write=rd
                    if rs==r and fn==0: derived=v+sx(w>>20,12)
                elif op==0x33:
                    write=rd
                    if fn==0 and w>>25==0 and ((rs==r and rt==0) or (rt==r and rs==0)):
                        derived=v
                elif op in (0x37,0x17,0x73,0x2f): write=rd
                elif op==0x63: add(ip+b_imm(w),r,v)
                elif op==0x6f:
                    if rd==0:
                        add(ip+j_imm(w),r,v); cont=False
                    else: call=True
                elif op==0x67:
                    if rd==0: cont=False
                    else: call=True
                elif op!=0xf: cont=False
            else:
                h=w; q=h&3; f=h>>13; rr=h>>7&31; b=h>>2&31
                im=sx(b|((h>>12&1)<<5),6)
                if q==0 and f in (2,6):
                    rs=8+(h>>7&7); rd=8+(h>>2&7)
                    off=((h>>10&7)<<3)|((h>>6&1)<<2)|((h>>5&1)<<6)
                    if rs==r: hit("load" if f==2 else "store",(v+off)&MASK,4)
                    if f==2: write=rd
                elif q==1 and f==0:
                    write=rr
                    if rr==r: derived=v+im
                elif q==1 and f in (2,3): write=rr
                elif q==1 and f==4: write=8+(h>>7&7)
                elif q==2 and f==4:
                    if b==0:
                        if h>>12&1: call=True
                        else: cont=False
                    else:
                        write=rr
                        if not(h>>12&1) and b==r: derived=v
                elif q==2 and f in (0,2): write=rr
                elif q==0 and f==0: write=8+(h>>2&7)
                elif q==2 and f==6: pass
                elif q==1 and f in (6,7): add(ip+cb_imm(h),r,v)
                elif q==1 and f in (1,5):
                    if f==5:
                        add(ip+cj_imm(h),r,v); cont=False
                    else: call=True
                else: cont=False
            if not cont: continue
            if call:
                if r in SAVED: add(nxt,r,v)
                continue
            if derived is not None:
                hit("address",derived&MASK,1)
                add(nxt,write,derived)
            if write!=r: add(nxt,r,v)
    actual=sorted(hits.values(),key=lambda x:x["site"])
    assert len(code)==e["instruction_candidates"]
    assert len(seeds)==e["seed_count"]
    assert states==e["visited_states"] and truncated==e["step_limit_arrivals"], (states,truncated)
    assert actual==e["hits"],actual
    print(f"PASS provenance replay: {len(seeds)} seeds, {states} states, {truncated} bounded arrivals")
    print("PASS 8/8 selected address provenance hits")
    print("PASS 1/1 bounded provenance inventory group")
if __name__=="__main__":
    main()
