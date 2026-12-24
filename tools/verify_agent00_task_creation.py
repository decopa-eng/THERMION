#!/usr/bin/env python3
"""Replay selected task creation/admission operands on pinned public data, never execute firmware."""
import argparse
import hashlib
import json
from pathlib import Path
from itertools import product
from verify_agent00_adc_tables import segments

ROOT = Path(__file__).resolve().parents[1]

def sx(x, n):
    return (x ^ (1 << (n-1))) - (1 << (n-1))

def main():
    p = argparse.ArgumentParser()
    p.add_argument("official_root", type=Path)
    a = p.parse_args()
    m = json.loads((ROOT/"research/manifest.json").read_text())
    row = next(x for x in m["images"] if x["version"] == "04.00.00.02")
    data = (a.official_root/row["path"]).read_bytes()
    assert m["source_commit"] == "2b9596864c24d57048f6ae2f8554dceb617c3241"
    assert row["git_blob"] == "5ec0b14457892932d9faf7d2a1d7c184c2e8513e"
    assert len(data) == 1233184 and hashlib.sha256(data).hexdigest() == row["sha256"]
    ss = list(segments(data))
    def rd(p,n=4):
        c,o = next((c,p-b) for b,c in ss if b<=p and p+n<=b+len(c))
        return int.from_bytes(c[o:o+n],"little")
    def h(p): return rd(p,2)
    def pair(p):
        x,y=rd(p),rd(p+4)
        assert x&127==23 and y&127==103 and (x>>7&31)==(y>>15&31)
        return (p+(x&0xfffff000)+sx(y>>20,12))&0xfffffffe
    def jal(p):
        x=rd(p)
        assert x&127==111
        return p+sx(((x>>31)<<20)|((x>>12&255)<<12)|((x>>20&1)<<11)|((x>>21&1023)<<1),21)
    def imm(p,f,d,s,i):
        x=rd(p)
        return x&127==19 and (x>>12&7)==f and (x>>7&31)==d and (x>>15&31)==s and sx(x>>20,12)==i
    def mem(p,st,f,r,b,i):
        x=rd(p)
        return x&127==(35 if st else 3) and (x>>12&7)==f and (x>>15&31)==b and (((x>>20&31)==r and sx((x>>25<<5)|(x>>7&31),12)==i) if st else ((x>>7&31)==r and sx(x>>20,12)==i))
    def cw(p,st,r,b,i):
        x=h(p)
        return x&3==0 and x>>13==(6 if st else 2) and 8+(x>>2&7)==r and 8+(x>>7&7)==b and (((x>>10&7)<<3)|((x>>6&1)<<2)|((x>>5&1)<<6))==i
    def ci(p,f,r,i):
        x=h(p)
        return x&3==1 and x>>13==f and (x>>7&31)==r and sx((x>>2&31)|((x>>12&1)<<5),6)==i
    def cb(p,f,r,t):
        x=h(p)
        return x&3==1 and x>>13==f and 8+(x>>7&7)==r and p+sx(((x>>12&1)<<8)|((x>>10&3)<<3)|((x>>5&3)<<6)|((x>>3&3)<<1)|((x>>2&1)<<5),9)==t
    def br(p,f,r,s,t):
        x=rd(p)
        return x&127==99 and (x>>12&7)==f and (x>>15&31)==r and (x>>20&31)==s and p+sx(((x>>31)<<12)|((x>>7&1)<<11)|((x>>25&63)<<5)|((x>>8&15)<<1),13)==t
    def mv(p,d,s):
        x=h(p)
        return x&0xf003==0x8002 and (x>>7&31)==d and (x>>2&31)==s
    # Stage 94: replay the original nine groups, no new-count double counting.
    old = {
      "identity": True,
      "stack_request": mv(0x420e7cd8,18,12) and mv(0x420e7d12,10,18) and jal(0x420e7d14)==0x420e62ee,
      "first_failure": mv(0x420e7d18,9,10) and cb(0x420e7d1a,7,10,0x420e7d34) and ci(0x420e7d1c,2,10,-1),
      "tcb_request": imm(0x420e7d34,0,10,0,336) and jal(0x420e7d38)==0x420e62ee,
      "second_failure": mv(0x420e7d3c,8,10) and cb(0x420e7d3e,6,10,0x420e7d70),
      "zero_init": imm(0x420e7d40,0,12,0,336) and ci(0x420e7d44,2,11,0) and pair(0x420e7d46)==0x40000354,
      "stack_pointer": cw(0x420e7d5c,True,9,8,48),
      "admission": mv(0x420e7d4e,16,8) and pair(0x420e7d5e)==0x4038b05e and mv(0x420e7d66,10,8) and jal(0x420e7d68)==0x420e722a and ci(0x420e7d6c,2,10,1),
      "rollback": mv(0x420e7d70,10,9) and jal(0x420e7d72)==0x420e62fc,
    }
    new = {
      "stack_fill": mem(0x4038b064,False,2,10,16,48) and imm(0x4038b06c,0,11,0,165) and pair(0x4038b086)==0x40000354,
      "top_alignment": imm(0x4038b08e,0,14,9,-1) and cw(0x4038b092,False,9,8,48) and h(0x4038b094)&0xf003==0x9002 and (h(0x4038b094)>>7&31)==9 and (h(0x4038b094)>>2&31)==14 and h(0x4038b096)&0xec03==0x8801 and 8+(h(0x4038b096)>>7&7)==9 and sx((h(0x4038b096)>>2&31)|((h(0x4038b096)>>12&1)<<5),6)==-16 and cw(0x4038b098,True,9,8,68),
      "name_capacity": ci(0x4038b0a0,2,13,16) and mem(0x4038b0ae,True,0,15,12,52) and mem(0x4038b0ba,True,0,0,8,67),
      "priority_fields": ci(0x4038b0be,2,15,24) and br(0x4038b0c0,7,15,18,0x4038b0e4) and mem(0x4038b0e8,True,2,18,8,44) and mem(0x4038b0ec,True,2,18,8,72),
      "list_init": imm(0x4038b0e4,0,10,8,4) and pair(0x4038b0f0)==0x420e63b0 and imm(0x4038b0f8,0,10,8,24) and pair(0x4038b0fc)==0x420e63b0 and ci(0x4038b104,2,15,25) and cw(0x4038b10a,True,15,8,24) and cw(0x4038b110,True,8,8,16) and cw(0x4038b112,True,8,8,36),
      "context_then_handle": pair(0x4038b11e)==0x420e63b6 and cw(0x4038b126,True,10,8,0) and br(0x4038b128,0,21,0,0x4038b130) and mem(0x4038b12c,True,2,8,21,0),
      "ready_count": pair(0x420e7238)==0x4038a9aa and mem(0x420e7244,False,2,14,15,-1080) and ci(0x420e7250,0,14,1) and mem(0x420e7252,True,2,14,15,-1080),
      "first_list_count": imm(0x420e7264,0,19,9,500) and ci(0x420e726a,0,18,20) and br(0x420e7270,1,19,18,0x420e7268),
      "ready_insertion": cw(0x420e7320,True,12,8,8) and cw(0x420e7324,True,10,8,12) and cw(0x420e7334,True,15,8,20) and ci(0x420e7338,0,12,1) and cw(0x420e733a,True,12,15,0),
      "preempt_exit": ci(0x420e7346,0,14,1) and br(0x420e734a,7,15,14,0x420e7356) and pair(0x420e734e)==0x4038aa3e and pair(0x420e7362)==0x4038a9d8,
    }
    for name,checks in (("creation rollback",old),("initialization admission",new)):
        for key,passed in checks.items():
            assert passed,key
        print(f"PASS {len(checks)}/{len(checks)} {name} groups")
    # Abstract resource accounting; deliberately not an RTOS implementation.
    count=0
    for stack_ok,tcb_ok,self_delete,idle_service in product((False,True),repeat=4):
        owned=set()
        if stack_ok: owned.add("stack")
        if stack_ok and tcb_ok: owned.add("tcb")
        ready=owned=={"stack","tcb"}
        if not ready: owned.clear()
        elif not self_delete or idle_service: owned.clear()
        assert owned==({"stack","tcb"} if stack_ok and tcb_ok and self_delete and not idle_service else set())
        count+=1
    print(f"PASS {count}/{count} abstract creation reclamation cases")

    context = {
      "alignment": imm(0x420e63c6,7,15,10,15),
      "tls_symbols": len({(rd(p)&0xfffff000)+sx(rd(q)>>20,12) for p,q in ((0x420e63f0,0x420e63fc),(0x420e63f4,0x420e63f8),(0x420e6406,0x420e640a),(0x420e640e,0x420e6416))})==1,
      "tls_routines": pair(0x420e6430)==0x40000358 and pair(0x420e6442)==0x40000354,
      "frame": imm(0x420e644a,0,10,8,-156) and imm(0x420e644e,0,12,0,144) and pair(0x420e6454)==0x40000354 and imm(0x420e645c,0,9,8,-160),
      "initial_fields": cw(0x420e6460,True,8,9,16) and imm(0x420e6466,0,15,3,0) and mem(0x420e646a,True,2,21,9,0) and mem(0x420e646e,True,2,20,9,40) and cw(0x420e6472,True,15,9,12),
    }
    for key,passed in context.items():
        assert passed,key
    print(f"PASS {len(context)}/{len(context)} initial context groups")

    cleanup = {
      "callback_presence": cw(0x420e6484,False,15,10,84) and cb(0x420e6486,6,15,0x420e64d0),
      "range_branch_structure": br(0x420e6492,6,14,13,0x420e64a4) and br(0x420e64a0,7,14,13,0x420e64aa) and br(0x420e64b4,6,14,13,0x420e64a4) and br(0x420e64c0,6,14,13,0x420e64a4),
      "callback_arguments_tail": cw(0x420e64a4,False,11,10,80) and ci(0x420e64a6,2,10,0) and h(0x420e64a8)&0xf07f==0x8002 and (h(0x420e64a8)>>7&31)==15,
      "rejection_and_null_exit": pair(0x420e64c8)==0x4038e950 and h(0x420e64d0)&0xf07f==0x8002 and (h(0x420e64d0)>>7&31)==1,
    }
    for key,passed in cleanup.items():
        assert passed,key
    print(f"PASS {len(cleanup)}/{len(cleanup)} TLSP cleanup hook groups")

if __name__=="__main__":
    main()
