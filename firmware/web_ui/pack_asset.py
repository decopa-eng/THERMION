"""Build-time only deterministic gzip asset; no vendor data, no device actions."""
import argparse
import hashlib
import json
import pathlib
import struct
import zlib

MAX_RAW=16384
MAX_GZIP=8192

def require(ok,msg):
    if not ok: raise ValueError(msg)

def encode(raw,level=9):
    require(0<len(raw)<=MAX_RAW,"raw asset size")
    raw.decode("utf-8",errors="strict")
    obj=zlib.compressobj(level,zlib.DEFLATED,-15)
    result=b"\x1f\x8b\x08\x00\x00\x00\x00\x00\x02\xff"+obj.compress(raw)+obj.flush()+struct.pack("<II",zlib.crc32(raw),len(raw))
    require(len(result)<=MAX_GZIP,"compressed asset size")
    require(zlib.decompress(result,31)==raw,"gzip roundtrip")
    return result

def generate(src,dest):
    raw=src.read_bytes()
    compressed=encode(raw)
    require(compressed==encode(raw),"determinism")
    values=",\n".join("    "+",".join(str(x) for x in compressed[i:i+16]) for i in range(0,len(compressed),16))
    header="#pragma once\n#include <array>\n#include <cstdint>\nnamespace thm::web_asset {\ninline constexpr std::array<std::uint8_t,"+str(len(compressed))+"> gzip{\n"+values+"\n};\n}\n"
    dest.parent.mkdir(parents=True,exist_ok=True)
    dest.write_text(header,encoding="ascii",newline="\n")
    return {"raw_bytes":len(raw),"gzip_bytes":len(compressed),"raw_sha256":hashlib.sha256(raw).hexdigest(),"gzip_sha256":hashlib.sha256(compressed).hexdigest(),"zlib":zlib.ZLIB_RUNTIME_VERSION,"level":9,"identity_fallback_stored":False}

def selftest():
    raw="THERMION tanı önizlemesi\n".encode()*100
    require(encode(raw)==encode(raw) and zlib.decompress(encode(raw),31)==raw,"positive fixture")
    count=0
    for bad in (b"",b"x"*(MAX_RAW+1),b"\xff"):
        try: encode(bad)
        except ValueError: count+=1
        else: raise ValueError("invalid input accepted")
    print("THERMION_WEB_PACK_SELFTEST "+json.dumps({"negative_cases":count},sort_keys=True))

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--selftest",action="store_true")
    parser.add_argument("--source",type=pathlib.Path)
    parser.add_argument("--output",type=pathlib.Path)
    args=parser.parse_args()
    if args.selftest: selftest()
    else:
        require(args.source is not None and args.output is not None,"source/output required")
        print("THERMION_WEB_ASSET "+json.dumps(generate(args.source,args.output),sort_keys=True))
