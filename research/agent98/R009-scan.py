#!/usr/bin/env python3
"""Original bounded fixture decoder. Not a general ELF parser or safety verifier."""
import hashlib, json, struct, sys
from pathlib import Path
EXPECTED = {
 'reg_call':'INDIRECT_UNKNOWN', 'reg_tail':'INDIRECT_UNKNOWN',
 'ordinary_return':'RETURN_PATTERN', 'offset_return':'INDIRECT_UNKNOWN',
 'direct_call':'SYMBOLIC_PAIR_UNRESOLVED', 'direct_tail':'SYMBOLIC_PAIR_UNRESOLVED',
 'unbound_pair':'INDIRECT_UNKNOWN', 'local_jump':'DIRECT_JUMP_PATTERN',
 'ordinary_alu':'NO_TRANSFER_OBSERVED', 'compressed_call':'INDIRECT_UNKNOWN',
 'compressed_tail':'INDIRECT_UNKNOWN', 'compressed_return':'RETURN_PATTERN',
 'compressed_break':'NO_TRANSFER_OBSERVED', 'compressed_move':'NO_TRANSFER_OBSERVED',
 'compressed_add':'NO_TRANSFER_OBSERVED'}

def decode(data, call_relocs):
    pc=0; previous=None; result=[]
    while pc<len(data):
        if len(data)-pc<2: raise ValueError('truncated parcel')
        half=int.from_bytes(data[pc:pc+2], 'little')
        width=2 if half&3!=3 else 4
        if width==4 and half&31==31: raise ValueError('unsupported instruction length')
        if pc+width>len(data): raise ValueError('truncated instruction')
        w=int.from_bytes(data[pc:pc+width], 'little')
        label=None; target=None
        if width==2:
            rs1=(w>>7)&31; rs2=(w>>2)&31; funct4=w>>12
            if w&3==2 and funct4 in (8,9) and rs2==0 and rs1!=0:
                label='RETURN_PATTERN' if funct4==8 and rs1==1 else 'INDIRECT_UNKNOWN'
            elif w&3==1 and w>>13 in (1,5):
                label='DIRECT_JUMP_PATTERN'
        elif w&127==0x67 and (w>>12)&7==0:
            rd=(w>>7)&31; rs1=(w>>15)&31; imm=w>>20
            if previous is not None and previous[0]==pc-4 and previous[1]&127==0x17 and (previous[1]>>7)&31==rs1 and rs1!=0 and pc-4 in call_relocs:
                target=call_relocs[pc-4]
                label='SYMBOLIC_PAIR_UNRESOLVED' if target['undefined'] else 'SYMBOLIC_PAIR_DEFINED'
            elif rd==0 and rs1==1 and imm==0: label='RETURN_PATTERN'
            else: label='INDIRECT_UNKNOWN'
        elif width==4 and w&127==0x6f: label='DIRECT_JUMP_PATTERN'
        if label: result.append(dict(offset=pc,width=width,encoding=f'{w:0{width*2}x}',label=label,target=target))
        previous=(pc,w) if width==4 else None; pc+=width
    return result

def scan(path):
    data=Path(path).read_bytes()
    assert data[:6]==b'\x7fELF\x01\x01'
    h=struct.unpack_from('<16sHHIIIIIHHHHHH',data)
    assert h[1:3]==(1,243) and h[11]==40 and h[12]>0 and h[13]<h[12]
    off,n,si=h[6],h[12],h[13]
    assert off+40*n<=len(data)
    sh=[struct.unpack_from('<10I',data,off+i*40) for i in range(n)]
    def payload(i):
        start,size=sh[i][4:6]; assert start+size<=len(data)
        return data[start:start+size]
    def string(buf,o): return buf[o:buf.index(b'\0',o)].decode()
    names=[string(payload(si),s[0]) for s in sh]
    calls={}; relocations=0; relax=0
    for i,s in enumerate(sh):
        if s[1]!=4: continue
        assert s[9]==12 and s[5]%12==0 and s[7]<n
        sym=s[6]; assert sh[sym][1]==2 and sh[sym][9]==16
        symdata=payload(sym); strings=payload(sh[sym][6]); raw=payload(i)
        for p in range(0,len(raw),12):
            addr,info,addend=struct.unpack_from('<IIi',raw,p); typ=info&255
            relocations+=1; relax+=typ==51
            if typ not in (18,19): continue
            no,_,_,_,_,ndx=struct.unpack_from('<IIIBBH',symdata,(info>>8)*16)
            d=calls.setdefault(s[7],{}); assert addr not in d
            d[addr]={'symbol':string(strings,no),'undefined':ndx==0,'type':typ,'addend':addend}
    results={}
    for i,name in enumerate(names):
        if not name.startswith('.research.'): continue
        assert sh[i][1]==1 and sh[i][2]&4
        raw=payload(i); events=decode(raw,calls.get(i,{})); key=name.split('.')[-1]
        label=events[0]['label'] if events else 'NO_TRANSFER_OBSERVED'
        assert len(events)<=1 and EXPECTED[key]==label,(key,label)
        results[key]={'section_bytes':len(raw),'events':events,'label':label}
    assert set(results)==set(EXPECTED)
    return dict(bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),relocations=relocations,relax_records=relax,results=results)

if __name__=='__main__':
    rows=[scan(p) for p in sys.argv[1:]]
    assert len(rows)==2
    def semantic(row):
        return {k:(v['label'],v['section_bytes'],[(e['offset'],e['width'],e['target']) for e in v['events']]) for k,v in row['results'].items()}
    assert semantic(rows[0])==semantic(rows[1])
    rejects=[]
    for b in (b'\x02',b'\x67\x00',b'\x1f\x00'):
        try: decode(b,{})
        except ValueError as e: rejects.append({'hex':b.hex(),'error':str(e)})
        else: raise AssertionError('expected decode rejection')
    print(json.dumps(dict(profiles=rows,distinct_fixtures=len(EXPECTED),classifications=len(EXPECTED)*len(rows),decode_rejections=rejects),indent=2))
