"""Compare complete ELF bytes, not just size. No target execution."""
import hashlib, json, pathlib, struct
root=pathlib.Path("/project/evidence")
def sha(data): return hashlib.sha256(data).hexdigest()
def section_hashes(data):
    # ELF32 little-endian section table with standard numbering (fixture only).
    assert data[:6]==b"\x7fELF\x01\x01"
    off=struct.unpack_from("<I",data,32)[0]
    entsize,num,strings=struct.unpack_from("<HHH",data,46)
    assert entsize==40 and 0<strings<num and off+num*entsize<=len(data)
    headers=[struct.unpack_from("<10I",data,off+i*entsize) for i in range(num)]
    st=headers[strings]; names=data[st[4]:st[4]+st[5]]
    rows={}
    for i,h in enumerate(headers):
        name=names[h[0]:].split(b"\0",1)[0].decode("ascii")
        key=str(i)+":"+name
        if h[1]==8: # NOBITS: no file bytes
            rows[key]={"type":h[1],"size":h[5],"hash":None}
        else:
            assert h[4]+h[5]<=len(data)
            rows[key]={"type":h[1],"size":h[5],"hash":sha(data[h[4]:h[4]+h[5]])}
    return rows
result={}
for profile in ("PICOLIBC","NEWLIB"):
    a,b=(root/f"{profile}_{i}" for i in (1,2))
    file_names=("app.elf","app.map","sdkconfig","appdesc.bin","size.txt")
    hashes={name:[sha((d/name).read_bytes()) for d in (a,b)] for name in file_names}
    x,y=((d/"app.elf").read_bytes() for d in (a,b))
    sx,sy=section_hashes(x),section_hashes(y)
    different=[k for k in sorted(sx.keys()|sy.keys()) if sx.get(k)!=sy.get(k)]
    count=sum(u!=v for u,v in zip(x,y))+abs(len(x)-len(y))
    result[profile]={"hashes":hashes,"elf_equal":x==y,"different_section_records":different,
                     "different_file_byte_positions":count,
                     "size_output":[(d/"size.txt").read_text().splitlines()[-1].split()[:3] for d in (a,b)],
                     "appdesc_equal":hashes["appdesc.bin"][0]==hashes["appdesc.bin"][1]}
print("WF03_REPRO_RESULT "+json.dumps({"profiles":result,"fixed_source_date_epoch":1798156800,
      "probe_sha256":sha(pathlib.Path("/project/main/probe.cpp").read_bytes()),
      "all_elf_equal":all(x["elf_equal"] for x in result.values()),
      "scope":"Two same-path clean links per libc in one isolated runner with explicit reproducibility policy; not cross-runner or product evidence. Original non-reproducible ELFs not retained for causal byte comparison."},sort_keys=True))
