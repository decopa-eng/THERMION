#!/usr/bin/env python3
"""Original bounded ELF32 RISC-V ET_REL inventory, not a safety verifier."""
import collections, json, struct, sys
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def inventory(path):
    data = Path(path).read_bytes()
    require(len(data) >= 52 and data[:6] == b'\x7fELF\x01\x01', 'ELF32 little-endian required')
    h = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    require(h[1:3] == (1, 243) and h[4] == 0 and h[10] == 0, 'RISC-V ET_REL with no entry/program headers required')
    off, ents, count, strings = h[6], h[11], h[12], h[13]
    require(ents == 40 and 0 < count < 0xff00 and strings < count and off + count * ents <= len(data), 'unsupported section table')
    sh = [struct.unpack_from('<10I', data, off + i * ents) for i in range(count)]

    def payload(i):
        require(0 <= i < count, 'section index')
        s = sh[i]
        require(s[1] != 8 and s[4] + s[5] <= len(data), 'section payload bounds')
        return data[s[4]:s[4]+s[5]]

    def string(buf, offset):
        require(0 <= offset < len(buf) and b'\0' in buf[offset:], 'string bounds')
        return buf[offset:buf.index(b'\0', offset)].decode('utf-8')

    names = [string(payload(strings), s[0]) for s in sh]
    tabs = [i for i,s in enumerate(sh) if s[1] == 2]
    require(len(tabs) == 1, 'single static symbol table required')
    tab = tabs[0]
    require(sh[tab][9] == 16 and sh[tab][5] % 16 == 0, 'symbol table entry size')
    symdata, strdata = payload(tab), payload(sh[tab][6])
    symbols = []
    for pos in range(0,len(symdata),16):
        no, val, size, info, other, ndx = struct.unpack_from('<IIIBBH', symdata, pos)
        require(ndx != 0xffff, 'extended symbol indexes unsupported')
        symbols.append((string(strdata,no), ndx, info >> 4))
    undefined = {name for name,ndx,binding in symbols if ndx == 0 and name and binding in (1,2)}
    refs = {'alloc':collections.defaultdict(collections.Counter), 'nonalloc':collections.defaultdict(collections.Counter)}
    counts = collections.Counter()
    for i,s in enumerate(sh):
        if s[1] not in (4,9): continue
        width = 12 if s[1] == 4 else 8
        require(s[6] == tab and 0 < s[7] < count and s[9] == width and s[5] % width == 0, 'relocation table layout')
        target = s[7]
        category = 'alloc' if sh[target][2] & 2 else 'nonalloc'
        raw = payload(i)
        for pos in range(0,len(raw),width):
            where, info = struct.unpack_from('<II',raw,pos)
            index, kind = info >> 8, info & 255
            require(index < len(symbols), 'relocation symbol index')
            counts['raw'] += 1
            counts[category] += 1
            if kind in (0,51):
                counts['none' if kind == 0 else 'relax'] += 1
                continue
            name,ndx,binding = symbols[index]
            if ndx == 0:
                if index == 0:
                    counts['nonmarker_null_symbol'] += 1
                    continue
                require(name and name in undefined, 'unexpected undefined symbol kind')
                refs[category][name][f'{target}:{names[target]}:type{kind}'] += 1
    a,n = set(refs['alloc']), set(refs['nonalloc'])
    return dict(undefined=sorted(undefined), alloc_referenced=sorted(a), nonalloc_only=sorted(n-a),
                no_nonmarker_reference=sorted(undefined-a-n), counts=dict(counts),
                references={k:{name:dict(sorted(c.items())) for name,c in sorted(v.items())} for k,v in refs.items()})


if __name__ == '__main__':
    print(json.dumps({p:inventory(p) for p in sys.argv[1:]}, indent=2))
