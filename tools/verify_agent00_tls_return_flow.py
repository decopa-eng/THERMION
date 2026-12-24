#!/usr/bin/env python3
"""Bounded public compiler archive inspection; no firmware or execution."""
import hashlib
import json
import pathlib
import re
import subprocess
import tempfile

ROOT=pathlib.Path(__file__).resolve().parents[1]
receipt=json.loads((ROOT/"research/agent00-stage102-provider-ci-result.json").read_text())
def call(*args):
    return subprocess.check_output([str(x) for x in args])
def sha(raw):
    return hashlib.sha256(raw).hexdigest()

# RISC-V no-aliases syntax: conservatively classify only recognized instructions.
# Unknown instructions or control flow stop the observation. This is not a CFG.
write_only={"lui","auipc","addi","add","sub","slli","srli","srai","andi","ori","xori",
            "slt","sltu","slti","sltiu","xor","or","and","lw","lh","lhu","lb","lbu",
            "c.li","c.lui","c.mv","c.lw","c.lwsp","c.addi4spn"}
read_write={"c.addi","c.add","c.sub","c.and","c.or","c.xor","c.slli","c.srli","c.srai","c.andi"}
stores={"sw","sh","sb","c.sw","c.swsp"}
control={"jal","jalr","c.j","c.jal","c.jr","c.jalr","beq","bne","blt","bge","bltu","bgeu","c.beqz","c.bnez"}
def classify(insns,start):
    visited=0
    for offset,op,operands in insns:
        if offset<start:
            continue
        visited+=1
        if visited>16:
            break
        parts=[x.strip() for x in operands.split(",")]
        regs=lambda s: bool(re.search(r"(?<![a-zA-Z0-9_])(?:a0|x10)(?![a-zA-Z0-9_])",s))
        if op in control:
            if regs(operands):
                return dict(outcome="read_at_control",offset=offset,examined=visited)
            return dict(outcome="control_before_known_use",offset=offset,examined=visited)
        if op in write_only:
            dest=parts[0] if parts else ""
            if any(regs(x) for x in parts[1:]):
                return dict(outcome="read",offset=offset,examined=visited)
            if dest in ("a0","x10"):
                return dict(outcome="overwritten_without_observed_read",offset=offset,examined=visited)
        elif op in read_write or op in stores:
            if regs(operands):
                return dict(outcome="read",offset=offset,examined=visited)
        elif op not in ("nop","c.nop"):
            return dict(outcome="unclassified_instruction",offset=offset,examined=visited)
    return dict(outcome="no_conclusion_within_bound",examined=visited)

def main():
    members={}
    with tempfile.TemporaryDirectory() as td:
        for label in ("libstdc++","libsupc++"):
            row=next(x for x in receipt["archives"] if x["label"]==label)
            archive=pathlib.Path(row["path"])
            assert sha(archive.read_bytes())==row["sha256"]
            member=receipt["selected_member"]
            assert call("riscv32-esp-elf-ar","t",archive).decode().splitlines().count(member)==1
            raw=call("riscv32-esp-elf-ar","p",archive,member)
            members[label]=sha(raw)
            if label=="libstdc++":
                assert members[label]==receipt["provider"]["sha256"]
                obj=pathlib.Path(td)/"provider.o"
                obj.write_bytes(raw)
        header=call("riscv32-esp-elf-readelf","-h",obj).decode()
        for pat in (r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"):
            assert re.search(pat,header)
        targets=[(".text._ZN12_GLOBAL__N_1L8key_initEv",0x2a,"pthread_key_create"),
                 (".text.__cxa_thread_atexit",0x24,"pthread_once"),
                 (".text.__cxa_thread_atexit",0x5e,"pthread_setspecific")]
        results=[]
        for section,offset,symbol in targets:
            dis=call("riscv32-esp-elf-objdump","-dr","-M","no-aliases","-j",section,obj).decode()
            assert re.search(r"^\s*"+format(offset,"x")+r":\s+R_RISCV_CALL_PLT\s+"+symbol+r"(?:\s|$)",dis,re.M),symbol
            insns=[]
            for line in dis.splitlines():
                m=re.match(r"^\s*([0-9a-f]+):\s+([0-9a-f]{4}|[0-9a-f]{8})\s+([a-z][a-z0-9_.]*)\s*(.*)$",line)
                if m:
                    addr,raw,op,operands=m.groups()
                    insns.append((int(addr,16),op,operands.split("#")[0].strip()))
            assert any(x[0]==offset for x in insns) and any(x[0]==offset+4 for x in insns)
            result=classify(insns,offset+8)
            results.append(dict(section=section,call_offset=offset,symbol=symbol,fallthrough=result))
        print("BEGIN_AGENT00_STAGE106_JSON")
        print(json.dumps(dict(member_hashes=members,identical_members=len(set(members.values()))==1,observations=results),separators=(",",":")))
        print("END_AGENT00_STAGE106_JSON")
        print("AGENT00_STAGE106_ARCHIVE_INSPECTION_PASS")
if __name__=="__main__":
    main()
