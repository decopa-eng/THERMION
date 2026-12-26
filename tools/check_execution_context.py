#!/usr/bin/env python3
"""Conservative generated direct-transfer observation of a host ELF, not an ISR proof."""
import hashlib
import json
import pathlib
import re
import subprocess
import sys

HEADER = re.compile(r"^([0-9a-f]+) <(.+)>:$")
INSTRUCTION = re.compile(r"^\s*([0-9a-f]+):\s+([a-z][a-z0-9.]*)\s*(.*?)\s*$")
TARGET = re.compile(r"^([0-9a-f]+)\s+<(.+)>$")
TRANSFER = {"call", "callq", "jmp", "jmpq"}
PREFIX = {"notrack", "bnd", "rep", "repz", "repnz", "data16", "addr32"}

def decode_transfer(op, operand):
    while op in PREFIX:
        parts = operand.split(None, 1)
        if not parts:
            raise ValueError("empty instruction prefix")
        op, operand = parts[0], parts[1] if len(parts)==2 else ""
    return op, operand

def require(ok, message):
    if not ok:
        raise ValueError(message)

def parse(raw):
    functions = {}
    active = None
    for line in raw.splitlines():
        h = HEADER.fullmatch(line.strip())
        if h:
            address = int(h[1], 16)
            require(address not in functions, "duplicate entry address")
            active = {"name": h[2], "instructions": []}
            functions[address] = active
            continue
        if not line.strip() or line.startswith("Disassembly of section") or "file format" in line:
            continue
        m = INSTRUCTION.fullmatch(line)
        if m and active is not None:
            pc = int(m[1], 16)
            require(not active["instructions"] or pc > active["instructions"][-1][0], "unordered instructions")
            active["instructions"].append((pc, m[2], m[3]))
        else:
            raise ValueError("unrecognized disassembly line: " + line)
    require(functions and all(f["instructions"] and f["instructions"][0][0]==a for a,f in functions.items()), "missing entry instruction")
    return functions

def observe(functions, root):
    roots = [a for a, f in functions.items() if f["name"] == root]
    require(len(roots) == 1, "root missing or ambiguous")
    visited, edges, indirect, unresolved, external = set(), set(), set(), set(), set()
    todo = roots.copy()
    while todo:
        a = todo.pop()
        if a in visited:
            continue
        visited.add(a)
        f = functions[a]
        if "@plt" in f["name"]:
            external.add(f["name"])
            continue
        own = {pc for pc, _, _ in f["instructions"]}
        for pc, op, operand in f["instructions"]:
            op, operand = decode_transfer(op, operand)
            if op not in TRANSFER and not op.startswith(("j", "loop")):
                continue
            if operand.startswith("*"):
                indirect.add((f["name"], pc, op))
                continue
            m = TARGET.fullmatch(operand)
            if not m:
                unresolved.add((f["name"], pc, operand))
                continue
            dest = int(m[1], 16)
            if dest in own and dest != a:
                if op in {"call", "callq"}:
                    unresolved.add((f["name"], pc, operand))
                continue
            if dest not in functions:
                unresolved.add((f["name"], pc, operand))
                continue
            # Direct branches and calls are both included, not inferred C++ calls.
            edges.add((f["name"], functions[dest]["name"], op))
            if dest not in visited:
                todo.append(dest)
    return {"root":root,"reachable_entries":sorted(functions[a]["name"] for a in visited),
            "direct_transfers":sorted(edges),"indirect_sites":sorted(indirect),
            "unresolved_sites":sorted(unresolved),"external_plt_boundaries":sorted(external),
            "complete_context_verified":False,"target_timing_measured":False,
            "product_acceptance":False}

def selftest():
    sample = """0000000000001000 <main>:
 1000: call 2000 <helper>
 1005: jne 100a <main+0xa>
 1007: call *%rax
 100a: jmp 3000 <external@plt>
0000000000002000 <helper>:
 2000: call 4000 <unknown>
 2005: ret
0000000000003000 <external@plt>:
 3000: jmp *%rax
"""
    f = parse(sample)
    out = observe(f, "main")
    require(out["reachable_entries"] == ["external@plt","helper","main"],"fixture reachability")
    require(len(out["direct_transfers"])==2 and len(out["indirect_sites"])==1 and len(out["unresolved_sites"])==1 and out["external_plt_boundaries"]==["external@plt"],"fixture boundaries")
    prefixed = sample.replace("call *%rax","notrack call *%rax").replace("jmp 3000","bnd jmp 3000")
    require(observe(parse(prefixed),"main")==out,"prefixed transfer equivalence")
    looped=sample.replace("jne 100a <main+0xa>","loop 2000 <helper>")
    require(("main","helper","loop") in observe(parse(looped),"main")["direct_transfers"],"loop transfer")
    count=0
    for bad in ("",sample+"\nunparsed",sample.replace("2000 <helper>:","1000 <helper>:"),sample.replace("2005: ret","1999: ret"),sample.replace("2000: call","2001: call")):
        try: parse(bad)
        except ValueError: count+=1
        else: raise AssertionError("invalid disassembly accepted")
    try: observe(f,"missing")
    except ValueError: count+=1
    else: raise AssertionError("missing root accepted")
    try: observe(parse(sample.replace("call *%rax","notrack")),"main")
    except ValueError: count+=1
    else: raise AssertionError("empty prefix accepted")
    return count

def main(binary):
    raw=subprocess.run(["objdump","-d","--no-show-raw-insn",str(binary)],check=True,capture_output=True,text=True).stdout
    require("file format elf64-x86-64" in raw,"unsupported ELF architecture")
    out=observe(parse(raw),"main")
    require(any("run_foundation_smoke" in n for n in out["reachable_entries"]),"foundation root missing")
    require(any("Runtime" in n for n in out["reachable_entries"]),"runtime root missing")
    require(out["indirect_sites"],"expected unresolved callback boundary absent")
    out.update(scope="HOST_X86_64_GENERATED_DIRECT_TRANSFER_OBSERVATION_ONLY",
               elf_sha256=hashlib.sha256(binary.read_bytes()).hexdigest(),
               parser_negative_rejected=selftest())
    print("THERMION_EXECUTION_CONTEXT "+json.dumps(out,sort_keys=True))

if __name__=="__main__":
    if len(sys.argv)!=2:
        raise SystemExit("usage: check_execution_context.py HOST_ELF")
    main(pathlib.Path(sys.argv[1]))
