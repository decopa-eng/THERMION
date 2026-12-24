#!/usr/bin/env python3
"""Research fixture only. Read ELF32 RISC-V relocations, not a general safety verifier."""
import sys,struct,json,hashlib
from pathlib import Path

def scan(path):
    data=Path(path).read_bytes()
    assert data[:6]==b'\x7fELF\x01\x01'
    h=struct.unpack_from('<16sHHIIIIIHHHHHH',data)
    assert h[1:3]==(1,243) # ET_REL, EM_RISCV
    off,ents,n,si=h[6],h[11],h[12],h[13]
    sh=[struct.unpack_from('<10I',data,off+i*ents) for i in range(n)]
    def payload(i): return data[sh[i][4]:sh[i][4]+sh[i][5]]
    def string(buf,o): return buf[o:buf.index(b'\0',o)].decode()
    names=[string(payload(si),s[0]) for s in sh]
    symtab=next(i for i,s in enumerate(sh) if s[1]==2)
    syms=[]
    for pos in range(0,sh[symtab][5],16):
        no,v,z,info,other,ndx=struct.unpack_from('<IIIBBH',payload(symtab),pos)
        syms.append((string(payload(sh[symtab][6]),no),ndx))
    edges={}; raw=relax=0
    for i,s in enumerate(sh):
        if s[1]!=4: continue # SHT_RELA
        assert s[6]==symtab and s[9]==12
        for pos in range(0,s[5],12):
            where,info,addend=struct.unpack_from('<IIi',payload(i),pos)
            raw+=1; typ=info&255
            if typ==51: relax+=1; continue # R_RISCV_RELAX metadata
            symbol,ndx=syms[info>>8]
            dest=names[ndx] if 0<ndx<n else 'UNRESOLVED:'+symbol
            edges.setdefault(names[s[7]],set()).add(dest)
    roots={}
    for r in sorted(x for x in names if x.startswith('.research.root.')):
        seen=set(); todo=[r]
        while todo:
            u=todo.pop()
            if u in seen: continue
            seen.add(u); todo.extend(edges.get(u,()))
        external=sorted(x for x in seen if x.startswith('.research.external.'))
        unresolved=sorted(x for x in seen if x.startswith('UNRESOLVED:'))
        # Fixture-specific separately inspected register-indirect call sites; not inferred by relocations.
        indirect=r.endswith(('.param','.indirect'))
        result='EXTERNAL_WITNESS' if external else 'UNKNOWN' if unresolved or indirect else 'NO_EXTERNAL_EDGE_OBSERVED'
        roots[r]={'reachable':sorted(seen-{r}),'external':external,'unresolved':unresolved,'manual_indirect':indirect,'result':result}
    return {'sha256':hashlib.sha256(data).hexdigest(),'bytes':len(data),'raw_relocations':raw,'relax_records':relax,'edges':{k:sorted(v) for k,v in sorted(edges.items())},'roots':roots}
if __name__=='__main__':
    results=[scan(p) for p in sys.argv[1:]]
    expected={'clean':'NO_EXTERNAL_EDGE_OBSERVED','direct':'EXTERNAL_WITNESS','data':'EXTERNAL_WITNESS','indirect':'EXTERNAL_WITNESS','unknown':'UNKNOWN','param':'UNKNOWN'}
    for r in results:
        assert {k.rsplit('.',1)[-1]:v['result'] for k,v in r['roots'].items()}==expected
    assert results[0]['edges']==results[1]['edges']
    print(json.dumps(results,indent=2))
