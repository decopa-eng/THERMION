#!/usr/bin/env python3
"""Primary fault-gate anchor checks and a separate finite acceptance model."""
import argparse, hashlib, json
from collections import deque
from pathlib import Path
from verify_agent00_adc_tables import segments
ROOT=Path(__file__).resolve().parents[1]
def sx(v,n): return v-(1<<n) if v&(1<<(n-1)) else v
def check_primary(root,e):
    m=json.loads((ROOT/"research/manifest.json").read_text())
    prior=json.loads((ROOT/"research/mode-restore-rearm-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]==prior["source_commit"]
    count=0
    for x in e["legacy"]:
        r=next(y for y in m["images"] if y["version"]==x["version"])
        q=next(y for y in prior["legacy"] if y["version"]==x["version"])
        data=(root/r["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest()==r["sha256"] and q["record"]==x["record"]
        segs=list(segments(data))
        def read(a,n=4):
            a=int(a,16) if isinstance(a,str) else a
            c,o=next((c,a-b) for b,c in segs if b<=a and a+n<=b+len(c))
            return int.from_bytes(c[o:o+n],"little")
        def mem(a,store,off,reg,base):
            w=read(a)
            if (w>>15&31)!=base:return False
            if store:return w&127==0x23 and (w>>12&7)==0 and (w>>20&31)==reg and sx((w>>25<<5)|(w>>7&31),12)==off
            return w&127==3 and (w>>12&7)==4 and (w>>7&31)==reg and sx(w>>20,12)==off
        def cb(a,f,target):
            h=read(a,2)
            j=((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return h&3==1 and h>>13==f and 8+(h>>7&7)==15 and int(a,16)+sx(j,9)==int(target,16)
        def edge(a):
            a=int(a,16);h=read(a,2)
            if h&3!=3:
                assert h&3==1 and h>>13 in (1,5)
                j=((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
                return hex((a+sx(j,12))&0xffffffff)
            w=read(a);assert w&127==0x6f
            j=((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+sx(j,21))&0xffffffff)
        def lui(a,p):return read(a)&0xfffff000==int(p,16) and read(a)&127==0x37 and (read(a)>>7&31)==15
        assert all(mem(a,False,o,15,8) for a,o in zip(x["status_reads"],[3,2]))
        assert cb(x["branches"][0],7,x["clear_base"]) and cb(x["branches"][1],6,x["zero_status_target"])
        assert lui(x["clear_base"],x["page"]) and mem(x["clear_store"],True,x["offset"],0,15)
        assert int(x["page"],16)+x["offset"]==int(x["record"],16)
        assert [edge(a) for a in x["flag_calls"]]==x["flag_helpers"]
        for a,off,addr in zip(x["flag_helpers"],x["flag_offsets"],x["flag_addresses"]):
            a=int(a,16)
            assert lui(a,x["flag_page"]) and read(a+4,2)==0x4705 and mem(a+6,True,off,14,15)
            assert int(x["flag_page"],16)+off==int(addr,16)
        count+=1
        print("PASS",x["version"],"selected fault work-gate group")
    assert count==5
    print("PASS 5/5 legacy fault work-gate groups")

# Only a proposed abstract acceptance relation, never a device controller.
FIELDS=("cfg","ready","a","b","guard","fault","armed")
INITIAL=(False,)*len(FIELDS)
def advance(state,event):
    s=dict(zip(FIELDS,state)); n=s.copy()
    if event=="reset":return INITIAL
    if event=="restore_valid": n.update(cfg=True,armed=False)
    elif event=="restore_invalid": n.update(cfg=False,fault=True,armed=False)
    elif event=="init_ok":n["ready"]=True
    elif event=="init_failed":n.update(ready=False,fault=True,armed=False)
    elif event=="sample_a_ok":n["a"]=True
    elif event=="sample_b_ok":n["b"]=True
    elif event in ("sample_a_invalid","sample_a_stale"):n.update(a=False,fault=True,armed=False)
    elif event in ("sample_b_invalid","sample_b_stale"):n.update(b=False,fault=True,armed=False)
    elif event=="guard_on":n.update(guard=True,armed=False)
    elif event=="guard_off":n["guard"]=False
    elif event=="fault_ack":
        if s["cfg"] and s["ready"] and s["a"] and s["b"] and not s["guard"]:n.update(fault=False,armed=False)
    elif event=="fresh_start":
        if s["cfg"] and s["ready"] and s["a"] and s["b"] and not s["guard"] and not s["fault"]:n["armed"]=True
    elif event=="cancel":n["armed"]=False
    elif event not in ("report_ack","persisted_start"):raise ValueError(event)
    return tuple(n[k] for k in FIELDS)
def check_model(model):
    todo=deque([INITIAL]);seen={INITIAL};count=0
    invalidators={"reset","restore_valid","restore_invalid","init_failed","sample_a_invalid","sample_b_invalid","sample_a_stale","sample_b_stale","guard_on","cancel"}
    while todo:
        state=todo.popleft()
        for event in model["events"]:
            nxt=advance(state,event);count+=1
            cfg,ready,a,b,guard,fault,armed=nxt
            assert not armed or (cfg and ready and a and b and not guard and not fault)
            assert not (armed and not state[-1]) or event=="fresh_start"
            if event in invalidators:assert not armed
            if event in ("report_ack","persisted_start"):assert nxt==state
            if event in ("sample_a_ok","sample_b_ok","guard_off","init_ok"):assert nxt[-1]==state[-1]
            if event=="reset":assert nxt==INITIAL
            if nxt not in seen:seen.add(nxt);todo.append(nxt)
    assert len(seen)==model["reachable_states"] and count==model["state_event_edges"] and sum(s[-1] for s in seen)==model["armed_states"]
    for tr in model["traces"]:
        s=INITIAL
        for event in tr["sequence"]:s=advance(s,event)
        assert (s[-1],s[-2])==(tr["armed"],tr["fault"]),tr["name"]
    assert len(model["traces"])==12
    print("PASS 1170/1170 abstract re-arm state-event edges")
    print("PASS 12/12 explicit abstract re-arm traces")
def main():
    p=argparse.ArgumentParser();p.add_argument("official_root",type=Path);args=p.parse_args()
    e=json.loads((ROOT/"research/fault-work-gate-acceptance-evidence.json").read_text())
    check_primary(args.official_root,e);check_model(e["model"])
if __name__=="__main__":main()
