"""Read-only ELF32 little-endian evidence parser for the original SDK fixture."""
import hashlib
import json
import pathlib
import struct
import sys

def require(ok, message):
    if not ok:
        raise ValueError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def sections(data):
    require(len(data)>=52 and data[:7]==b"\x7fELF\x01\x01\x01","invalid ELF32 little-endian header")
    require(struct.unpack_from("<H",data,16)[0]==2 and struct.unpack_from("<H",data,18)[0]==243,
            "expected executable RISC-V fixture")
    off=struct.unpack_from("<I",data,32)[0]
    entsize,num,strings=struct.unpack_from("<HHH",data,46)
    require(entsize==40 and 0<strings<num and off>=52 and off+num*entsize<=len(data),"invalid section table")
    headers=[struct.unpack_from("<10I",data,off+i*entsize) for i in range(num)]
    st=headers[strings]
    require(st[1]==3 and st[4]+st[5]<=len(data) and st[5]>0,"invalid section names")
    names=data[st[4]:st[4]+st[5]]
    result=[]
    for i,h in enumerate(headers):
        require(h[0]<len(names),"invalid section name offset")
        end=names.find(b"\0",h[0])
        require(end>=0,"unterminated section name")
        name=names[h[0]:end].decode("ascii")
        payload=None
        if h[1]!=8: # SHT_NOBITS occupies no file bytes
            require(h[4]+h[5]<=len(data),"section outside file")
            payload=data[h[4]:h[4]+h[5]]
        result.append({"index":i,"name":name,"type":h[1],"flags":h[2],"address":h[3],
                       "offset":h[4],"size":h[5],"payload_sha256":sha(payload) if payload is not None else None})
    return result

def appdesc(data, rows):
    matches=[x for x in rows if x["name"]==".flash.appdesc"]
    require(len(matches)==1,"missing or duplicate app descriptor")
    x=matches[0]
    require(x["type"]==1 and x["size"]>0,"invalid app descriptor")
    return data[x["offset"]:x["offset"]+x["size"]]

def changed_positions(x,y):
    return sum(a!=b for a,b in zip(x,y))+abs(len(x)-len(y))

def read_attempt(directory):
    d=pathlib.Path(directory)
    elf=(d/"app.elf").read_bytes()
    original=(d/"linked-elf.sha256").read_text().strip()
    require(len(original)==64 and sha(elf)==original,"raw linker identity mismatch")
    rows=sections(elf)
    desc=appdesc(elf,rows)
    hashes={n:sha((d/n).read_bytes()) for n in ("app.elf","app.map","sdkconfig","size.txt")}
    hashes["appdesc.bin"]=sha(desc)
    require(sha((d/"app.elf").read_bytes())==original,"ELF changed during inspection")
    return elf,rows,hashes

def compare(root, profile):
    a,b=[read_attempt(root/f"{profile}_{i}") for i in (1,2)]
    x,sx,hx=a; y,sy,hy=b
    sx={str(q["index"])+":"+q["name"]:q for q in sx}
    sy={str(q["index"])+":"+q["name"]:q for q in sy}
    return {"hashes":{n:[hx[n],hy[n]] for n in hx},
            "elf_equal":x==y,"different_file_byte_positions":changed_positions(x,y),
            "different_section_records":[k for k in sorted(sx.keys()|sy.keys()) if sx.get(k)!=sy.get(k)],
            "appdesc_equal":hx["appdesc.bin"]==hy["appdesc.bin"],
            "raw_link_identity_verified":True}

def selftest():
    # Construct an independent synthetic ELF; no target firmware is used.
    names=b"\0.shstrtab\0.flash.appdesc\0.bss\0"
    desc=b"TEST"
    blob=bytearray(52+4*40+len(names)+len(desc))
    blob[:7]=b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HH",blob,16,2,243)
    struct.pack_into("<I",blob,32,52)
    struct.pack_into("<HHH",blob,46,40,4,1)
    off=52+4*40
    struct.pack_into("<10I",blob,92,1,3,0,0,off,len(names),0,0,1,0)
    struct.pack_into("<10I",blob,132,11,1,2,0,off+len(names),4,0,0,1,0)
    struct.pack_into("<10I",blob,172,26,8,3,0,0xffffffff,4096,0,0,4,0)
    blob[off:off+len(names)]=names
    blob[off+len(names):]=desc
    raw=bytes(blob)
    rows=sections(raw)
    tests={"descriptor_exact":appdesc(raw,rows)==desc,
           "nobits_no_file_payload":rows[3]["payload_sha256"] is None,
           "byte_difference_count":changed_positions(b"ab",b"acx")==2,
           "read_only_bytes":sha(raw)==sha(bytes(blob)),
           "section_hash_exact":rows[2]["payload_sha256"]==sha(desc)}
    def rejected(fn):
        try:
            fn()
            return False
        except (ValueError,UnicodeDecodeError,struct.error):
            return True
    tests["truncated_elf_rejected"]=rejected(lambda:sections(raw[:80]))
    wrong=bytearray(raw); struct.pack_into("<H",wrong,18,62)
    tests["wrong_machine_rejected"]=rejected(lambda:sections(bytes(wrong)))
    wrong=bytearray(raw); struct.pack_into("<I",wrong,132+16,0xffffffff)
    tests["out_of_bounds_rejected"]=rejected(lambda:sections(bytes(wrong)))
    tests["duplicate_descriptor_rejected"]=rejected(lambda:appdesc(raw,rows+[rows[2]]))
    tests["missing_descriptor_rejected"]=rejected(lambda:appdesc(raw,rows[:2]))
    import tempfile
    with tempfile.TemporaryDirectory() as path:
        d=pathlib.Path(path)
        (d/"app.elf").write_bytes(raw)
        (d/"linked-elf.sha256").write_text(sha(raw))
        for n in ("app.map","sdkconfig","size.txt"):
            (d/n).write_text("fixture")
        tests["raw_identity_accepts_exact_copy"]=read_attempt(d)[2]["app.elf"]==sha(raw)
        (d/"linked-elf.sha256").write_text("0"*64)
        tests["raw_identity_mismatch_rejected"]=rejected(lambda:read_attempt(d))
    require(all(tests.values()),str(tests))
    print("WF03_REPRO_PARSER "+json.dumps(tests,sort_keys=True))

if __name__=="__main__":
    selftest()
    if "--selftest" not in sys.argv:
        root=pathlib.Path("/project/evidence")
        result={p:compare(root,p) for p in ("PICOLIBC","NEWLIB")}
        print("WF03_REPRO_RESULT "+json.dumps({"profiles":result,
          "fixed_source_date_epoch":1798156800,
          "probe_sha256":sha(pathlib.Path("/project/main/probe.cpp").read_bytes()),
          "all_elf_equal":all(x["elf_equal"] for x in result.values()),
          "scope":"Raw original linker bytes, verified copies, same-path clean links in one runner; not cross-runner or product evidence."},sort_keys=True))
